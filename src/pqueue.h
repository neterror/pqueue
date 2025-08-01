#pragma once
#include <QtCore>
#include "item.h"

class DiskQueue;
class RamQueue;

class PQueue : public QObject {
    Q_OBJECT
    std::unique_ptr<DiskQueue> mDiskQueue;
    std::unique_ptr<RamQueue> mRamQueue;

    enum QueueType {
        Disk, Ram, None
    } mLastQueue = None;

    inline quint64 epochMilliSeconds() {
        auto t = std::chrono::system_clock::now().time_since_epoch();
        return std::chrono::duration_cast<std::chrono::milliseconds>(t).count();
    }

    struct Statistics {
        quint32 ramQueueSize;
        quint32 diskQueueSize;
    };


     
private slots:
    void onSaveRequests();
public:
    PQueue(const QString& fileName, qint32 upperBound, qint32 timeToSave);
    ~PQueue();
    bool append(const QString& topic, const QString& key, const QByteArray& payload);
    QList<Item> next();
    bool confirm();

    Statistics statistics() const;
    quint32 size() const;
};
