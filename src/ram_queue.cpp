#include "ram_queue.h"

RamQueue::RamQueue(quint32 timeout) : mReturnedItems(0) {
    mTimer.setInterval(timeout);
    mTimer.setSingleShot(false); //periodically check for stalled items 
    connect(&mTimer, &QTimer::timeout, this, &RamQueue::onCheckStalledItems);
}

void RamQueue::append(Item item) {
    if (!mTimer.isActive()) {
        mTimer.start();
    }

    mQueue.emplaceBack(item);
}

QList<Item> RamQueue::readNextGroup(Item::InSameGroup inSameGroup) {
    if (mQueue.isEmpty()) {
	return {};
    }
    
    // Skip already returned items
    if (mReturnedItems >= mQueue.size()) {
        return {};
    }
    
    const auto& first = mQueue[mReturnedItems];
    auto i = mReturnedItems + 1;
    for (; i < mQueue.size(); ++i) {
	if (!inSameGroup(first, mQueue[i])) {
	    break;
	}
    }
    
    auto groupSize = i - mReturnedItems;
    auto result = mQueue.mid(mReturnedItems, groupSize);
    mReturnedItems = i;
    return result;
}

void RamQueue::confirm() {
    mQueue = mQueue.mid(mReturnedItems);
    mReturnedItems = 0;
    
    // Only restart timer if there are still items
    if (!mQueue.isEmpty()) {
        mTimer.start();
    } else {
        mTimer.stop();
    }
}


void RamQueue::clear() {
    mQueue.clear();
    mReturnedItems = 0;
}

void RamQueue::onCheckStalledItems() {
    if (!mQueue.isEmpty()) {
	emit timeout();
    }
}
