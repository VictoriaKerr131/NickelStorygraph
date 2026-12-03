#include <NickelHook.h>
#include <QDateTime>
#include <QLabel>
#include <QSettings>
#include <QTimer>

#include "cli.h"
#include "settings.h"
#include "synccontroller.h"

SyncController *SyncController::instance = nullptr;

SyncController *SyncController::getInstance() {
  if (instance == nullptr) {
    instance = new SyncController();
  };

  return instance;
};

SyncController::SyncController(QObject *parent) : QObject(parent) {};

void SyncController::currentViewIndexChanged(int index) {
  if (index < 0)
    return;

  MainWindowController *mwc = MainWindowController__sharedInstance();
  QWidget *cv = MainWindowController__currentView(mwc);
  if (!cv) return;
  QString name = cv->objectName();
  nh_log("Current view changed to %s last view was %s", qPrintable(name), qPrintable(lastViewName));

  if (name != lastViewName) {
    currentViewChanged(name);
  }

  QDateTime alarm = getAlarm();
  if (name.endsWith("DragonPowerView") && alarm.isValid()) {
    nh_log("Alarm set for %s", qPrintable(alarm.toString()));
  }

  if (notRealBook) {
    lastViewName = name;
    return;
  }

  Settings *settings = Settings::getInstance();
  if (lastViewName == "ReadingView" && settings->isEnabled(contentId)) {
    if (queue->checkThreshold(contentId, settings->getCloseThreshold())) {
      nh_log("Triggered on close auto-sync");
      queue->run(contentId);
    }
  }

  if (name == "ReadingView") {
    queue->updateReadProgress(contentId);

    QObject::connect(cv, SIGNAL(pageChanged(int)), this, SLOT(pageChanged(int)), Qt::UniqueConnection);

    // Once per opening, not when returning from a menu or dialog. Uses the saved
    // status, so it needs no network; a book marked read on the website is only
    // known to be finished after a sync has seen it.
    if (checkRereadOnView) {
      checkRereadOnView = false;
      if (settings->getAutoSyncDefault() && settings->getStatus(contentId) == 3) {
        nh_log("Book is finished on StoryGraph, offering a reread");
        QString id = contentId;
        QTimer::singleShot(500, this, [this, id]() {
          if (contentId == id) queue->showRereadPrompt(id);
        });
      }
    }
  }

  lastViewName = name;
}

void SyncController::bookOpened() { checkRereadOnView = true; }

void SyncController::offerReread(bool enableAutoSync) { queue->showRereadPrompt(contentId, enableAutoSync); }

void SyncController::pageChanged(int page) {
  nh_log("SyncController::pageChanged(%d)", page);

  if (notRealBook)
    return;

  MainWindowController *mwc = MainWindowController__sharedInstance();
  QWidget *cv = MainWindowController__currentView(mwc);
  if (!cv) return;
  QString name = cv->objectName();
  if (name == "ReadingView") {
    queue->updateReadProgress(contentId, page);
  }

  Settings *settings = Settings::getInstance();

  // Independent of the per-book auto-sync toggle below - completion is a
  // one-time user prompt, not a recurring background sync, so it shouldn't
  // require the user to have opted a book into auto-sync just to be asked
  // whether they finished it.
  if (settings->getCompletionPrompt() && queue->getReadProgress(contentId) == 100 &&
      !settings->getCompletionPrompted(contentId)) {
    settings->setCompletionPrompted(contentId, true);
    queue->showCompletionPrompt(contentId);
  }

  if (!settings->isEnabled(contentId))
    return;

  int syncDaily = settings->getSyncDaily();

  if (timer != nullptr && (PowerTimer__timeRemaining(timer) <= 0 || syncDaily != lastSyncDaily)) {
    timer->deleteLater();
    timer = nullptr;
  }

  lastSyncDaily = syncDaily;

  if (timer == nullptr && syncDaily > 0 && queue->checkThreshold(contentId, 1)) {
    timer = construct_PowerTimer("NickelStorygraph-alarm", this);

    QDateTime time = QDateTime::currentDateTime();
    if (time.time().hour() >= syncDaily) {
      time = time.addDays(1);
    }
    time.setTime(QTime(syncDaily, 0));
    nh_log("Setting alarm for %s", qPrintable(time.toString()));

    PowerTimer__fireAt(timer, time);
    QObject::connect(timer, SIGNAL(timeout()), this, SLOT(alarm()));
  }

  if ((queue->getReadProgress(contentId) == 100 && settings->getLastProgress(contentId) != 100) ||
      queue->checkThreshold(contentId, settings->getPageThreshold())) {
    nh_log("Triggered threshold auto-sync");
    queue->run(contentId);
  }
}

void SyncController::alarm() {
  nh_log("SyncController::alarm()");

  timer->deleteLater();
  timer = nullptr;
  queue->prepareNext();
}

int SyncController::getReadProgress() { return queue->getReadProgress(contentId); }

void SyncController::manualSync() {
  nh_log("SyncController::manualSync()");
  queue->run(contentId, true);
}

QDateTime SyncController::getAlarm() {
  if (timer != nullptr && PowerTimer__timeRemaining(timer) > 0) {
    return QDateTime::currentDateTime().addMSecs(PowerTimer__timeRemaining(timer));
  }

  return QDateTime();
}
