#include "pqueue.h"
#include "disk_queue.h"
#include "ram_queue.h"
#include <memory>


PQueue::PQueue(const QString& fileName, qint32 upperBound, qint32 timeToSave) {
    mDiskQueue = std::make_unique<DiskQueue>(fileName, upperBound);
    mRamQueue = std::make_unique<RamQueue>(timeToSave);

    if ((upperBound > 0) && (timeToSave > 0)) {
        qDebug() << "Persistent queue stores to" << fileName <<  "at" << timeToSave << "ms. Queue upper limit" << upperBound;
        connect(mRamQueue.get(), &RamQueue::timeout, this, &PQueue::onSaveRequests);
    } else {
        qDebug() << "Queue persistency disabled. Working in RAM only";
    }
}

PQueue::~PQueue() = default;


/**
 * first flush any old unsaved data
 * then check the ram queue
 */
QList<Item> PQueue::next() {
    auto sameTopic = [count=0](const auto& item1, const auto& item2) {return (count < 500) && (item1.topic == item2.topic);};
    bool finished;
    if (auto data = mDiskQueue->readNextGroup(sameTopic, finished); data.size()) {
        mLastQueue = Disk;
        return data;
    }
    mLastQueue = Ram;
    return mRamQueue->readNextGroup(sameTopic);
}

bool PQueue::append(const QString& topic, const QString& key, const QByteArray& payload) {
    mRamQueue->append({epochMilliSeconds(), topic, key, payload});
    return true; // RAM operations don't fail
}


void PQueue::onSaveRequests() {
    if (mDiskQueue->append(mRamQueue->get())) {
        qDebug() << "RAM queue persisted to disk. Disk queue size is: " << mDiskQueue->count();
        mRamQueue->clear();
    } else {
        qWarning() << "Failed to persist RAM queue to disk - keeping data in RAM";
    }
}


PQueue::Statistics PQueue::statistics() const {
    quint32 ramSize = mRamQueue->get().size();
    quint32 diskSize = mDiskQueue->count();
    return {ramSize, diskSize};
}


quint32 PQueue::size() const {
    auto stat = statistics();
    return stat.ramQueueSize + stat.diskQueueSize;
}

bool PQueue::confirm() {
    bool success = true;
    switch(mLastQueue) {
    case Disk:
        success = mDiskQueue->confirm();
        break;
    case Ram:
        mRamQueue->confirm();
        break;
    case None:
        qWarning() << "No queue needs confirmation";
        success = false;
        break;
    }
    mLastQueue = None;
    return success;
}
