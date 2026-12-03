#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPalette>
#include <QPixmap>
#include <QWidgetAction>

#include <NickelHook.h>

#include "cli.h"
#include "files.h"
#include "journal/journaldialog.h"
#include "menucontroller.h"
#include "review/reviewdialog.h"
#include "search/searchdialog.h"
#include "settings.h"
#include "settings/settingsdialog.h"
#include "synccontroller.h"

NickelTouchMenu *MenuController::showMenu(QList<Item> items, QWidget *anchor, int offset, bool checkable,
                                          bool decorated) {
  NickelTouchMenu *menu = construct_NickelTouchMenu(anchor);
  NickelTouchMenu__showDecoration(menu, decorated);

  QWidget::connect(menu, &QMenu::aboutToHide, menu, &QWidget::deleteLater);

  for (Item item : items) {
    MenuTextItem *menuItem = construct_MenuTextItem(menu, checkable, true);
    MenuTextItem__setText(menuItem, item.text);
    MenuTextItem__registerForTapGestures(menuItem);

    if (item.checked) {
      MenuTextItem__setSelected(menuItem, true);
    }

    QWidgetAction *action = new QWidgetAction(menu);
    action->setDefaultWidget(menuItem);
    action->setEnabled(true);
    action->setData(item.value);
    menu->addAction(action);

    QObject::connect(action, &QAction::triggered, menu, &QMenu::hide);
    QObject::connect(menuItem, SIGNAL(tapped(bool)), action, SIGNAL(triggered()));

    menu->addSeparator();
  }

  menu->ensurePolished();
  menu->popup(anchor->mapToGlobal(QPoint(0, anchor->height())) + QPoint(0, offset));

  return menu;
}

MenuController::MenuController(int iconHeight, QWidget *parent) : QWidget(parent), iconHeight(iconHeight) {
  icon = construct_TouchLabel(parent);
  TouchLabel__setHitStateEnabled(icon, false);
  setSelected(false);

  QWidget::connect(icon, SIGNAL(tapped(bool)), this, SLOT(showMainMenu()));
};

void MenuController::setSelected(bool selected) {
  bool dark = qApp->palette().window().color().lightness() < 128;
  const char *path = selected ? (dark ? Files::icon_hit_dark : Files::icon_hit) : Files::icon;
  icon->setPixmap(QPixmap(path).scaledToHeight(iconHeight));
}

enum MenuOption {
  BACK,
  WANT_TO_READ = 1,
  CURRENTLY_READING = 2,
  READ = 3,
  PAUSED = 4,
  DID_NOT_FINISH = 5,
  SYNC_NOW,
  TOGGLE_ENABLED,
  LINK,
  BOOK_MANAGEMENT,
  SYNC_EDITION,
  BOOK_STATUS,
  JOURNAL,
  REVIEW,
  SETTINGS,
  TOGGLE_PRIVATE,
};

void MenuController::showMainMenu() {
  nh_log("MenuController::showMainMenu()");

  setSelected(true);

  SyncController *syncController = SyncController::getInstance();
  QString contentId = syncController->contentId;
  Settings *settings = Settings::getInstance();
  bool hasLinkedId = !settings->getLinkedId(contentId).isEmpty();

  // Articles and previews can't be synced or linked, so only settings apply.
  if (syncController->notRealBook) {
    NickelTouchMenu *menu = showMenu({{"Settings", MenuOption::SETTINGS}}, icon, 6);
    QWidget::connect(menu, &QMenu::aboutToHide, icon, [this] { setSelected(false); });
    QWidget::connect(menu, &QMenu::triggered, this, &MenuController::triggered);
    return;
  }

  QList<Item> items = {
      {"Sync now", MenuOption::SYNC_NOW},
      {settings->isEnabled(contentId) ? "Disable auto-sync" : "Enable auto-sync", MenuOption::TOGGLE_ENABLED},
      {"Book management", MenuOption::BOOK_MANAGEMENT},
  };
  if (hasLinkedId) {
    items.append({"Open reading journal", MenuOption::JOURNAL});
    items.append({"Write a review", MenuOption::REVIEW});
  }
  items.append({"Settings", MenuOption::SETTINGS});

  NickelTouchMenu *menu = showMenu(items, icon, 6);
  QWidget::connect(menu, &QMenu::aboutToHide, icon, [this] { setSelected(false); });
  QWidget::connect(menu, &QMenu::triggered, this, &MenuController::triggered);

  QList<QLabel *> extraField = menu->findChildren<QLabel *>("extraField");
  if (extraField.size() > 2 && extraField[2]) {
    extraField[2]->setPixmap(QPixmap(Files::arrow_right));
  }
}

void MenuController::showStatusMenu(QJsonObject doc) {
  int status = doc.value("status_id").toInt(0);
  bool isPrivate = doc.value("is_private").toBool(false);
  nh_log("MenuController::showStatusMenu(%d, private=%d)", status, isPrivate);

  QString contentId = SyncController::getInstance()->contentId;
  if (status > 0) {
    Settings::getInstance()->setStatus(contentId, status);
  }
  currentPrivate = isPrivate;

  setSelected(true);

  NickelTouchMenu *menu = showMenu(
      {
          {"Back", MenuOption::BACK, true},
          {"Want to Read", MenuOption::WANT_TO_READ, status == MenuOption::WANT_TO_READ},
          {"Currently Reading", MenuOption::CURRENTLY_READING, status == MenuOption::CURRENTLY_READING || status == 6},
          {"Paused", MenuOption::PAUSED, status == MenuOption::PAUSED},
          {"Read", MenuOption::READ, status == MenuOption::READ},
          {"Did Not Finish", MenuOption::DID_NOT_FINISH, status == MenuOption::DID_NOT_FINISH},
          // Privacy is a per-book flag; tapping toggles it and keeps the status.
          {isPrivate ? "Private: Yes" : "Private: No", MenuOption::TOGGLE_PRIVATE, false},
      },
      icon, 6, true);
  NickelTouchMenu__showDecoration(menu, true);

  QWidget::connect(menu, &QMenu::aboutToHide, icon, [this] { setSelected(false); });
  QWidget::connect(menu, &QMenu::triggered, this, &MenuController::triggered);

  QLabel *check = menu->findChild<QLabel *>("check");
  if (check) {
    check->setPixmap(QPixmap(Files::arrow_left));
  }
}

void MenuController::togglePrivate() {
  CLI *cli = CLI::setPrivacy(!currentPrivate);
  QObject::connect(cli, &CLI::response, this, &MenuController::showStatusMenu);
}

void MenuController::setStatus(int status) {
  // StoryGraph keeps a book's privacy when its status changes.
  CLI *cli = CLI::setUserBook(status);

  if (status != MenuOption::READ) {
    QObject::connect(cli, &CLI::response, this, &MenuController::showStatusMenu);
    return;
  }

  QObject::connect(cli, &CLI::response, this, [this](QJsonObject doc) {
    int status = doc.value("status_id").toInt(0);
    if (status > 0)
      Settings::getInstance()->setStatus(SyncController::getInstance()->contentId, status);

    ConfirmationDialog *prompt = ConfirmationDialogFactory__getConfirmationDialog(nullptr);
    ConfirmationDialog__setTitle(prompt, "Book complete!");
    ConfirmationDialog__setText(prompt, "Would you like to write a review?");
    ConfirmationDialog__setAcceptButtonText(prompt, "Yes");
    ConfirmationDialog__setRejectButtonText(prompt, "No");
    ConfirmationDialog__showCloseButton(prompt, false);
    QObject::connect(prompt, &QDialog::accepted, prompt, [prompt]() {
      ReviewDialog::show();
      prompt->deleteLater();
    });
    QObject::connect(prompt, &QDialog::rejected, prompt, &QDialog::deleteLater);
    prompt->open();
  });
}

void MenuController::showBookManagementMenu() {
  nh_log("MenuController::showBookManagementMenu()");

  setSelected(true);

  SyncController *ctl = SyncController::getInstance();
  bool hasLinkedId = !Settings::getInstance()->getLinkedId(ctl->contentId).isEmpty();

  QList<Item> items = {
      {"Back", MenuOption::BACK, true},
      {hasLinkedId ? "Unlink book" : "Manually link book", MenuOption::LINK},
  };
  if (hasLinkedId) {
    items.append({"Sync edition from web", MenuOption::SYNC_EDITION});
    items.append({"Update book status", MenuOption::BOOK_STATUS});
  }

  NickelTouchMenu *menu = showMenu(items, icon, 6);
  QWidget::connect(menu, &QMenu::aboutToHide, icon, [this] { setSelected(false); });
  QWidget::connect(menu, &QMenu::triggered, this, &MenuController::triggered);

  QLabel *check = menu->findChild<QLabel *>("check");
  if (check) {
    check->setPixmap(QPixmap(Files::arrow_left));
  }
}

void MenuController::triggered(QAction *action) {
  int value = action->data().toInt();
  nh_log("MenuController::triggered(%d)", value);

  switch (value) {
  case MenuOption::BACK:
    showMainMenu();
    break;

  case MenuOption::WANT_TO_READ:
  case MenuOption::CURRENTLY_READING:
  case MenuOption::PAUSED:
  case MenuOption::READ:
  case MenuOption::DID_NOT_FINISH:
    setStatus(value);
    break;

  case MenuOption::TOGGLE_PRIVATE:
    togglePrivate();
    break;

  case MenuOption::SYNC_NOW:
    SyncController::getInstance()->manualSync();
    break;

  case MenuOption::TOGGLE_ENABLED: {
    QString contentId = SyncController::getInstance()->contentId;
    Settings *settings = Settings::getInstance();
    bool enable = !settings->isEnabled(contentId);
    // Auto-sync does nothing for a book finished on StoryGraph, so turning it on
    // asks about a reread first; "Not now" leaves auto-sync off.
    if (enable && settings->getStatus(contentId) == 3) {
      SyncController::getInstance()->offerReread(true);
    } else {
      settings->setEnabled(contentId, enable);
    }
    break;
  }

  case MenuOption::BOOK_MANAGEMENT:
    showBookManagementMenu();
    break;

  case MenuOption::LINK: {
    SyncController *ctl = SyncController::getInstance();

    if (Settings::getInstance()->getLinkedId(ctl->contentId).isEmpty()) {
      SearchDialog::show(ctl->contentId, ctl->title + " " + ctl->author);
    } else {
      Settings::getInstance()->clearBookLink(ctl->contentId);
    }
    break;
  }

  case MenuOption::SYNC_EDITION: {
    QString contentId = SyncController::getInstance()->contentId;
    CLI::Options options;
    options.contentId = contentId;
    CLI *cli = CLI::syncEdition(options);
    QObject::connect(cli, &CLI::response, this, [contentId](QJsonObject doc) {
      QString newBookId = doc.value("book_id").toString();
      if (newBookId.isEmpty()) return;
      QString oldBookId = Settings::getInstance()->getLinkedId(contentId);
      Settings::getInstance()->setLinkedId(contentId, newBookId);
      QString msg = (newBookId != oldBookId) ? "Edition updated from StoryGraph." : "Edition is already up to date.";
      ConfirmationDialogFactory__showErrorDialog("StoryGraph", msg);
    });
    break;
  }

  case MenuOption::BOOK_STATUS: {
    CLI *cli = CLI::getUserBook();
    QObject::connect(cli, &CLI::response, this, &MenuController::showStatusMenu);
    QObject::connect(cli, &CLI::failure, this, [this]() { setSelected(false); });
    break;
  }

  case MenuOption::JOURNAL:
    JournalDialog::show();
    break;

  case MenuOption::REVIEW:
    ReviewDialog::show();
    break;

  case MenuOption::SETTINGS:
    SettingsDialog::show();
    break;
  }
}
