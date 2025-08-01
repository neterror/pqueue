#pragma once
#include <QtCore>
#include "item.h"

class DiskQueue {
    quint32 mRecordsCount;
    QString mFileName;
    quint32 readRecordCount();

    qint64 mLastOffset;
    quint32 mUpperBound;
public:
    DiskQueue(const QString& fileName, quint32 upperBound);

    const quint32 count() const {return mRecordsCount;}

    void resetReadPos();
    QList<Item> readNextGroup(Item::InSameGroup check, bool& finished);

    bool append(const QList<Item>& items);
    void removeAll();
    bool confirm();
};
