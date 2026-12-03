#pragma once

#include <QLabel>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSettings>

#include "nickelstorygraph.h"

class SyncQueue : public QObject {
  Q_OBJECT

public:
  SyncQueue(QObject *parent = nullptr);

  // Reads the open book's progress into the queue. `page` is the argument of the
  // reading view's pageChanged signal, or -1 when called for another reason.
  // A jump to 100% from well below is held back until a reading on a different
  // page confirms it: Kobo's Adobe renderer (plain EPUBs) can report 100% on the
  // first reading after a long book opens, before it has counted its pages.
  void updateReadProgress(QString contentId, int page = -1);
  int getReadProgress(QString contentId);
  bool checkThreshold(QString contentId, int threshold);

  // `reread`: the user agreed to start a reread if the book is finished on
  // StoryGraph. Without it, a finished book isn't synced: a manual sync then
  // asks, an auto-sync just remembers the status for the prompt on opening.
  void run(QString contentId, bool manual = false, bool reread = false);

  // Asks whether to start a reread of a book finished on StoryGraph. On
  // "Start reread", syncs with a reread and turns auto-sync on for the book
  // if `enableAutoSync` or auto-sync is on by default. "Not now" changes nothing.
  void showRereadPrompt(QString contentId, bool enableAutoSync = false);

  // Fired independently of auto-sync/threshold state, the moment a book's
  // reading progress first reaches 100% - offers to write a review or mark
  // the book finished without requiring a server round-trip first.
  void showCompletionPrompt(QString contentId);

public Q_SLOTS:
  void prepareNext();
  void success();
  void closeDialog();

Q_SIGNALS:
  void finished();

private:
  ConfirmationDialog *dialog = nullptr;

  QString contentId;
  int lastProgress = 0;
  QHash<QString, int> queue;
  QHash<QString, int> retryCount;

  // The last reading accepted per book, for the jump-to-100% guard.
  QHash<QString, int> lastReading;
  // Books with a 100% reading awaiting confirmation, and the page it was on.
  QHash<QString, int> unconfirmedFullPage;

  bool pendingShelfConfirmation = false;
  int pendingShelfProgress = 0;

  void showShelfConfirmation();
  void startReread(QString contentId, bool enableAutoSync);
};
