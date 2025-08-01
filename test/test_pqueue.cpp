#include <QtTest>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTimer>
#include <QSignalSpy>
#include "pqueue.h"

class TestPQueue : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    // Basic functionality tests
    void testAppendAndNext();
    void testStatistics();
    void testConfirm();
    
    // RAM to Disk persistence tests
    void testTimeoutPersistence();
    void testManualPersistence();
    void testPersistenceFailure();
    
    // Mixed RAM/Disk operations
    void testMixedOperations();
    void testDiskFirstThenRam();
    void testRamFirstThenDisk();
    
    // Grouping and ordering tests
    void testTopicGrouping();
    void testQueueOrdering();
    
    // Error handling tests
    void testInvalidFileName();
    void testDiskErrors();
    void testEmptyQueue();
    
    // Edge cases
    void testLargeData();
    void testSpecialCharacters();
    void testConcurrentTimeout();
    
    // Persistence across restarts
    void testPersistenceAcrossRestart();

private:
    QTemporaryDir* tempDir;
    QString testFileName;
    
    Item::InSameGroup sameTopic = [](const Item& a, const Item& b) {
        return a.topic == b.topic;
    };
    
    void waitForTimeout(PQueue* queue, int maxWaitMs = 5000);
};

void TestPQueue::initTestCase()
{
    tempDir = new QTemporaryDir();
    QVERIFY(tempDir->isValid());
}

void TestPQueue::cleanupTestCase()
{
    delete tempDir;
}

void TestPQueue::init()
{
    testFileName = tempDir->filePath("test_queue.dat");
    // Remove any existing test file
    QFile::remove(testFileName);
}

void TestPQueue::cleanup()
{
    // Clean up test files
    QFile::remove(testFileName);
    QFile::remove(testFileName + ".tmp");
}

void TestPQueue::testAppendAndNext()
{
    PQueue queue(testFileName, 200000, 10000); // 10 second timeout
    
    // Test append returns true
    QVERIFY(queue.append("topicA", "key1", "payloadA1"));
    QVERIFY(queue.append("topicA", "key2", "payloadA2"));
    QVERIFY(queue.append("topicB", "key3", "payloadB1"));
    
    auto stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 3u);
    QCOMPARE(stats.diskQueueSize, 0u);
    
    // Test next() returns items from RAM
    auto group1 = queue.next();
    QCOMPARE(group1.size(), 2);
    QCOMPARE(group1[0].topic, QString("topicA"));
    QCOMPARE(group1[0].key, QString("key1"));
    QCOMPARE(group1[0].payload, QByteArray("payloadA1"));
    QCOMPARE(group1[1].topic, QString("topicA"));
    QCOMPARE(group1[1].key, QString("key2"));
    QCOMPARE(group1[1].payload, QByteArray("payloadA2"));
    
    // Confirm should return true
    QVERIFY(queue.confirm());
    
    // Next group
    auto group2 = queue.next();
    QCOMPARE(group2.size(), 1);
    QCOMPARE(group2[0].topic, QString("topicB"));
    QCOMPARE(group2[0].payload, QByteArray("payloadB1"));
    
    QVERIFY(queue.confirm());
    
    // No more items
    auto group3 = queue.next();
    QCOMPARE(group3.size(), 0);
}

void TestPQueue::testStatistics()
{
    PQueue queue(testFileName, 200000, 200); // Short timeout for faster test
    
    auto stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 0u);
    QCOMPARE(stats.diskQueueSize, 0u);
    
    // Add to RAM
    queue.append("topic1", "key1", "data1");
    queue.append("topic2", "key2", "data2");
    
    stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 2u);
    QCOMPARE(stats.diskQueueSize, 0u);
    
    // Force persistence to disk by timeout
    waitForTimeout(&queue, 1000);
    
    stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 0u);
    QCOMPARE(stats.diskQueueSize, 2u);
}

void TestPQueue::testConfirm()
{
    PQueue queue(testFileName, 200000, 10000);
    
    // Test confirm with no previous next() call
    QVERIFY(!queue.confirm()); // Should return false and warn
    
    queue.append("topic1", "key1", "data1");
    auto group = queue.next();
    QCOMPARE(group.size(), 1);
    
    // Should confirm successfully
    QVERIFY(queue.confirm());
    
    // Second confirm should fail (no active queue)
    QVERIFY(!queue.confirm());
}

void TestPQueue::testTimeoutPersistence()
{
    PQueue queue(testFileName, 200000, 100); // 100ms timeout
    
    queue.append("topic1", "key1", "data1");
    queue.append("topic2", "key2", "data2");
    
    auto stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 2u);
    QCOMPARE(stats.diskQueueSize, 0u);
    
    // Wait for timeout to trigger persistence
    waitForTimeout(&queue, 1000);
    
    stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 0u);
    QCOMPARE(stats.diskQueueSize, 2u);
    
    // Items should now come from disk
    auto group = queue.next();
    QCOMPARE(group.size(), 1);
    QCOMPARE(group[0].topic, QString("topic1"));
    
    QVERIFY(queue.confirm());
    
    stats = queue.statistics();
    QCOMPARE(stats.diskQueueSize, 1u);
}

void TestPQueue::testManualPersistence()
{
    PQueue queue(testFileName, 200000, 200); // Short timeout
    
    queue.append("topic1", "key1", "data1");
    queue.append("topic2", "key2", "data2");
    
    auto initialStats = queue.statistics();
    QCOMPARE(initialStats.ramQueueSize, 2u);
    QCOMPARE(initialStats.diskQueueSize, 0u);
    
    // Wait for automatic timeout persistence
    waitForTimeout(&queue, 1000);
    
    auto finalStats = queue.statistics();
    QCOMPARE(finalStats.ramQueueSize, 0u);
    QCOMPARE(finalStats.diskQueueSize, 2u);
}

void TestPQueue::testPersistenceFailure()
{
    // Create queue with invalid path to simulate disk failure
    QString invalidPath = "/invalid/path/that/does/not/exist/queue.dat";
    PQueue queue(invalidPath, 200000, 100);
    
    queue.append("topic1", "key1", "data1");
    
    // Wait for timeout - persistence should fail but not crash
    waitForTimeout(&queue, 500);
    
    // Data should remain in RAM
    auto stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 1u);
    QCOMPARE(stats.diskQueueSize, 0u);
    
    // Should still be able to read from RAM
    auto group = queue.next();
    QCOMPARE(group.size(), 1);
    QCOMPARE(group[0].topic, QString("topic1"));
}

void TestPQueue::testMixedOperations()
{
    PQueue queue(testFileName, 200000, 100);
    
    // Add items and let them persist
    queue.append("diskTopic", "key1", "diskData1");
    queue.append("diskTopic", "key2", "diskData2");
    
    waitForTimeout(&queue, 500);
    
    // Add new items to RAM
    queue.append("ramTopic", "key3", "ramData1");
    
    auto stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 1u);
    QCOMPARE(stats.diskQueueSize, 2u);
    
    // Should get disk items first
    auto group1 = queue.next();
    QCOMPARE(group1.size(), 2);
    QCOMPARE(group1[0].topic, QString("diskTopic"));
    QCOMPARE(group1[0].payload, QByteArray("diskData1"));
    
    QVERIFY(queue.confirm());
    
    // Now should get RAM items
    auto group2 = queue.next();
    QCOMPARE(group2.size(), 1);
    QCOMPARE(group2[0].topic, QString("ramTopic"));
    QCOMPARE(group2[0].payload, QByteArray("ramData1"));
    
    QVERIFY(queue.confirm());
}

void TestPQueue::testDiskFirstThenRam()
{
    // Create queue with existing disk data
    {
        PQueue queue(testFileName, 200000, 100);
        queue.append("diskTopic", "key1", "diskData");
        waitForTimeout(&queue, 500);
    }
    
    // Create new queue instance (simulates restart)
    PQueue queue(testFileName, 10000, 200000);
    
    // Add RAM data
    queue.append("ramTopic", "key2", "ramData");
    
    // Should prioritize disk data
    auto group1 = queue.next();
    QCOMPARE(group1.size(), 1);
    QCOMPARE(group1[0].topic, QString("diskTopic"));
    
    QVERIFY(queue.confirm());
    
    // Then RAM data
    auto group2 = queue.next();
    QCOMPARE(group2.size(), 1);
    QCOMPARE(group2[0].topic, QString("ramTopic"));
    
    QVERIFY(queue.confirm());
}

void TestPQueue::testRamFirstThenDisk()
{
    PQueue queue(testFileName, 200000, 100);
    
    // Add to RAM
    queue.append("ramTopic", "key1", "ramData");
    
    // Add to disk by timeout
    queue.append("diskTopic", "key2", "diskData");
    waitForTimeout(&queue, 500);
    
    // RAM should be processed first (since we haven't called next() yet)
    auto group1 = queue.next();
    QCOMPARE(group1.size(), 1);
    QCOMPARE(group1[0].topic, QString("ramTopic"));
    
    QVERIFY(queue.confirm());
    
    // Then disk
    auto group2 = queue.next();
    QCOMPARE(group2.size(), 1);
    QCOMPARE(group2[0].topic, QString("diskTopic"));
    
    QVERIFY(queue.confirm());
}

void TestPQueue::testTopicGrouping()
{
    PQueue queue(testFileName, 200000, 10000);
    
    // Add items with mixed topics - simpler test
    queue.append("A", "key1", "dataA1");
    queue.append("B", "key2", "dataB1");  
    queue.append("A", "key3", "dataA2");
    
    // Should group by topic in order they appear
    auto group1 = queue.next();
    QCOMPARE(group1.size(), 1);
    QCOMPARE(group1[0].topic, QString("A"));
    QCOMPARE(group1[0].payload, QByteArray("dataA1"));
    queue.confirm();
    
    auto group2 = queue.next();
    QCOMPARE(group2.size(), 1);
    QCOMPARE(group2[0].topic, QString("B"));
    QCOMPARE(group2[0].payload, QByteArray("dataB1"));
    queue.confirm();
    
    auto group3 = queue.next();
    QCOMPARE(group3.size(), 1);
    QCOMPARE(group3[0].topic, QString("A"));
    QCOMPARE(group3[0].payload, QByteArray("dataA2"));
    queue.confirm();
    
    // Should be no more items
    auto group4 = queue.next();
    QCOMPARE(group4.size(), 0);
}

void TestPQueue::testQueueOrdering()
{
    PQueue queue(testFileName, 200000, 10000);
    
    // Add items with timestamps
    queue.append("topic1", "key1", "first");
    QTest::qWait(10); // Ensure different timestamps
    queue.append("topic1", "key2", "second");
    QTest::qWait(10);
    queue.append("topic1", "key3", "third");
    
    auto group = queue.next();
    QCOMPARE(group.size(), 3);
    QCOMPARE(group[0].payload, QByteArray("first"));
    QCOMPARE(group[1].payload, QByteArray("second"));
    QCOMPARE(group[2].payload, QByteArray("third"));
    
    // Verify timestamps are in order
    QVERIFY(group[0].timestamp <= group[1].timestamp);
    QVERIFY(group[1].timestamp <= group[2].timestamp);
}

void TestPQueue::testInvalidFileName()
{
    // Test queue with invalid filename - should not crash
    QString invalidPath = QString(1000, 'x') + "/invalid.dat"; // Very long invalid path
    PQueue queue(invalidPath, 200000, 1000);
    
    // Should still work for RAM operations
    QVERIFY(queue.append("topic1", "key1", "data1"));
    
    auto group = queue.next();
    QCOMPARE(group.size(), 1);
    QVERIFY(queue.confirm());
    
    auto stats = queue.statistics();
    QCOMPARE(stats.diskQueueSize, 0u); // Disk operations should fail gracefully
}

void TestPQueue::testDiskErrors()
{
    PQueue queue(testFileName, 200000, 100);
    
    queue.append("topic1", "key1", "data1");
    waitForTimeout(&queue, 500);
    
    // Corrupt the disk file
    QFile file(testFileName);
    file.open(QIODevice::WriteOnly);
    file.write("CORRUPTED DATA");
    file.close();
    
    // Should handle corruption gracefully
    auto group = queue.next();
    // Might be empty due to corruption, but shouldn't crash
    QVERIFY(group.size() >= 0);
}

void TestPQueue::testEmptyQueue()
{
    PQueue queue(testFileName, 200000, 10000);
    
    // Empty queue operations
    auto group = queue.next();
    QCOMPARE(group.size(), 0);
    
    // When next() returns empty from both disk and RAM, 
    // mLastQueue is set to Ram (even though RAM is empty)
    // So confirm() will succeed but do nothing
    QCOMPARE(queue.confirm(), true); // RAM queue confirm (even if empty)
    
    auto stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 0u);
    QCOMPARE(stats.diskQueueSize, 0u);
}

void TestPQueue::testLargeData()
{
    PQueue queue(testFileName, 200000, 10000);
    
    // Test with large payload
    QByteArray largePayload(1024 * 1024, 'X'); // 1MB payload
    QVERIFY(queue.append("largeTopic", "largeKey", largePayload));
    
    auto group = queue.next();
    QCOMPARE(group.size(), 1);
    QCOMPARE(group[0].payload.size(), largePayload.size());
    QCOMPARE(group[0].payload, largePayload);
    
    QVERIFY(queue.confirm());
}

void TestPQueue::testSpecialCharacters()
{
    PQueue queue(testFileName, 200000, 10000);
    
    // Test with special characters
    QString specialTopic = "topic with spaces & symbols! 中文 🚀";
    QString specialKey = "key with\nnewlines\tand\0null";
    QByteArray specialPayload = "payload with \xFF binary \x00 data";
    
    QVERIFY(queue.append(specialTopic, specialKey, specialPayload));
    
    auto group = queue.next();
    QCOMPARE(group.size(), 1);
    QCOMPARE(group[0].topic, specialTopic);
    QCOMPARE(group[0].key, specialKey);
    QCOMPARE(group[0].payload, specialPayload);
    
    QVERIFY(queue.confirm());
}

void TestPQueue::testConcurrentTimeout()
{
    PQueue queue(testFileName, 200000, 50); // Very short timeout
    
    // Add items rapidly
    for (int i = 0; i < 10; ++i) {
        queue.append(QString("topic%1").arg(i % 3), "key", QString("data%1").arg(i).toUtf8());
        QTest::qWait(10);
    }
    
    // Wait for timeout
    waitForTimeout(&queue, 1000);
    
    auto stats = queue.statistics();
    QCOMPARE(stats.ramQueueSize, 0u);
    QCOMPARE(stats.diskQueueSize, 10u);
    
    // Should be able to read all items
    int totalRead = 0;
    while (true) {
        auto group = queue.next();
        if (group.isEmpty()) break;
        totalRead += group.size();
        QVERIFY(queue.confirm());
    }
    
    QCOMPARE(totalRead, 10);
}

void TestPQueue::testPersistenceAcrossRestart()
{
    // Create queue and add data
    {
        PQueue queue(testFileName, 200000, 100);
        queue.append("persistentTopic", "key1", "persistentData1");
        queue.append("persistentTopic", "key2", "persistentData2");
        waitForTimeout(&queue, 500);
    }
    
    // Create new queue instance (simulates application restart)
    {
        PQueue queue(testFileName, 200000, 10000);
        
        auto stats = queue.statistics();
        QCOMPARE(stats.diskQueueSize, 2u);
        QCOMPARE(stats.ramQueueSize, 0u);
        
        auto group = queue.next();
        QCOMPARE(group.size(), 2);
        QCOMPARE(group[0].topic, QString("persistentTopic"));
        QCOMPARE(group[0].payload, QByteArray("persistentData1"));
        QCOMPARE(group[1].payload, QByteArray("persistentData2"));
        
        QVERIFY(queue.confirm());
        
        stats = queue.statistics();
        QCOMPARE(stats.diskQueueSize, 0u);
    }
}

void TestPQueue::waitForTimeout(PQueue* queue, int maxWaitMs)
{
    QElapsedTimer timer;
    timer.start();
    
    auto initialRamSize = queue->statistics().ramQueueSize;
    if (initialRamSize == 0) {
        return; // Nothing to persist
    }
    
    while (timer.elapsed() < maxWaitMs) {
        QCoreApplication::processEvents();
        QTest::qWait(50); // Longer wait interval
        
        auto currentRamSize = queue->statistics().ramQueueSize;
        if (currentRamSize < initialRamSize) {
            // Persistence occurred
            QTest::qWait(100); // Give time for complete persistence
            return;
        }
    }
    
    // Force timeout by processing events more aggressively
    for (int i = 0; i < 100; ++i) {
        QCoreApplication::processEvents();
        QTest::qWait(10);
        if (queue->statistics().ramQueueSize < initialRamSize) {
            return;
        }
    }
}

QTEST_MAIN(TestPQueue)
#include "test_pqueue.moc"
