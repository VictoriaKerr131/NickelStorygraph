#pragma once

#include <QLabel>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSettings>

#include "nickelstorygraph.h"
#include "syncqueue.h"

class SyncController : public QObject {
  Q_OBJECT

public:
  static SyncController *getInstance();

  QString title;
  QString author;
  QString contentId;
  // The open volume isn't a book (an Instapaper article or a store preview).
  bool notRealBook = false;
  QNetworkAccessManager *network = new QNetworkAccessManager();

  int getReadProgress();
  void manualSync();
  QDateTime getAlarm();

  // Called when a book is opened: once its reading view shows, a book finished
  // on StoryGraph gets the reread prompt (if auto-sync is on by default).
  void bookOpened();

  // Shows the reread prompt for the current book (see SyncQueue::showRereadPrompt).
  void offerReread(bool enableAutoSync);

public Q_SLOTS:
  void currentViewIndexChanged(int index);
  // `page`: the reading view's pageChanged argument (Kobo's page position).
  void pageChanged(int page);
  void alarm();

Q_SIGNALS:
  void currentViewChanged(QString name);

private:
  SyncController(QObject *parent = nullptr);

  static SyncController *instance;

  PowerTimer *timer = nullptr;
  SyncQueue *queue = new SyncQueue(this);

  QString lastViewName;
  int lastSyncDaily = 0;
  bool checkRereadOnView = false;
};
