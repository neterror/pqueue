#include "disk_queue.h"

DiskQueue::DiskQueue(const QString& fileName, quint32 upperBound) : mFileName(fileName), mUpperBound(upperBound) {
    resetReadPos();
}

bool DiskQueue::append(const QList<Item>& items) {
    if (items.isEmpty()) {
        return true;
    }

    if (mRecordsCount + items.count() > mUpperBound) {
        qWarning() << "exceeded upper bound of " << mUpperBound << "messages. Data dropped";
        return false;
    }
    
    QFile f(mFileName);
    if (!f.open(QIODevice::Append)) {
	qWarning() << "Failed to open queue file for append:" << mFileName;
	return false;
    }

    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);
    for (const auto& item: items) {
	stream << item;
    }
    
    qint64 bytesWritten = f.write(data);
    f.close();
    
    if (bytesWritten == -1) {
        qWarning() << "Failed to write data to queue file";
        return false;
    }

    mRecordsCount += items.count();
    return true;
}

void DiskQueue::resetReadPos() {
    mLastOffset = -1;
    mRecordsCount = readRecordCount();
    qDebug() << "there are total" << mRecordsCount << "records in the disk queue";
}

QList<Item> DiskQueue::readNextGroup(Item::InSameGroup inSameGroup, bool& finished) {
    if (!mRecordsCount) {
	finished = true;
	return {};
    }

    QFile f(mFileName);
    if (!f.open(QIODevice::ReadOnly)) {
	mLastOffset = -1;
	mRecordsCount = 0;
	finished = true;
	return {};
    }

    if (mLastOffset != -1) {
	f.seek(mLastOffset);
    }

    QList<Item> result;
    Item firstItem;
    QDataStream stream(&f);
    
    if (!stream.atEnd()) {
	stream >> firstItem;
	if (stream.status() != QDataStream::Ok) {
	    qWarning() << "Failed to read first item from disk queue";
	    finished = true;
	    return {};
	}
	result << firstItem;
	mLastOffset = f.pos();
    }
    
    while (!stream.atEnd()) {
	Item item;
	stream >> item;
	
	if (stream.status() != QDataStream::Ok) {
	    qWarning() << "Stream error while reading disk queue";
	    finished = true;
	    return result; // Return what we've read so far
	}

	if (!inSameGroup(item, firstItem)) {
	    finished = false;
	    return result;
	}
	result << item;
	mLastOffset = f.pos();
    }

    finished = true;
    mLastOffset = -1;
    mRecordsCount = 0;
    return result;
}

quint32 DiskQueue::readRecordCount() {
    QFile f(mFileName);
    if (!f.open(QIODevice::ReadOnly)) {
        return 0;
    }

    quint32 result = 0;
    QDataStream stream(&f);
    while (!stream.atEnd()) {
        Item item;
        stream >> item;
        if (stream.status() != QDataStream::Ok) {
            qWarning() << "Stream error while counting records in disk queue";
            break;
        }
        result += 1;
    }
    f.close();
    return result;
}


void DiskQueue::removeAll() {
    QFile f(mFileName);
    f.resize(0);
    f.close();
    mRecordsCount = 0;
    mLastOffset = -1;
}

bool DiskQueue::confirm() {
    if (mLastOffset == -1) {
	removeAll();
	return true;
    }
    
    // Use atomic file operation to prevent data corruption
    QString tempFileName = mFileName + ".tmp";
    QFile sourceFile(mFileName);
    QFile tempFile(tempFileName);
    
    if (!sourceFile.open(QIODevice::ReadOnly) || !tempFile.open(QIODevice::WriteOnly)) {
	qWarning() << "Failed to open files for confirm operation";
	return false;
    }

    sourceFile.seek(mLastOffset);
    QByteArray remainingData = sourceFile.readAll();
    sourceFile.close();
    
    if (tempFile.write(remainingData) == -1) {
        qWarning() << "Failed to write to temp file during confirm";
        tempFile.close();
        QFile::remove(tempFileName);
        return false;
    }
    tempFile.close();

    // Atomic rename operation
    if (QFile::remove(mFileName) && QFile::rename(tempFileName, mFileName)) {
        mRecordsCount = readRecordCount();
        mLastOffset = -1;
        return true;
    } else {
        qWarning() << "Failed to atomically replace queue file";
        QFile::remove(tempFileName);
        return false;
    }
}
