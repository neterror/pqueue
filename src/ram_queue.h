#pragma once
#include "item.h"
#include <QObject>

//if no one takes elements from the queue for the specified amount of time or the message grows too much, send notification

class RamQueue : public QObject {
    Q_OBJECT
    QList<Item> mQueue;
    QTimer mTimer;

    quint32 mReturnedItems;
private slots:
    void onCheckStalledItems();
public:
    explicit RamQueue(quint32 timeout = 10000);
    void append(Item item);
    void confirm();
    const QList<Item>& get() const {return mQueue;}
    QList<Item> readNextGroup(Item::InSameGroup inSameGroup);
    void clear();
signals:
    void timeout();
};
