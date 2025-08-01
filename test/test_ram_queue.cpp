#include <QtTest>
#include <QCoreApplication>
#include "ram_queue.h"

class TestRamQueue : public QObject
{
    Q_OBJECT

private slots:
    void testSequentialReading();
    void testMemoryManagement();
    void testGrouping();
    void testConfirmBehavior();
    void testEmptyQueue();

private:
    Item::InSameGroup sameTopic = [](const Item& a, const Item& b) {
        return a.topic == b.topic;
    };
};

void TestRamQueue::testSequentialReading()
{
    RamQueue queue(10000); // 10 second timeout
    
    // Add items with different topics
    queue.append({1000, "topicA", "key1", "payloadA1"});
    queue.append({1001, "topicA", "key2", "payloadA2"});
    queue.append({1002, "topicB", "key3", "payloadB1"});
    queue.append({1003, "topicB", "key4", "payloadB2"});
    queue.append({1004, "topicC", "key5", "payloadC1"});
    
    // First call should return topicA items
    auto group1 = queue.readNextGroup(sameTopic);
    QCOMPARE(group1.size(), 2);
    QCOMPARE(group1[0].topic, QString("topicA"));
    QCOMPARE(group1[0].payload, QByteArray("payloadA1"));
    QCOMPARE(group1[1].topic, QString("topicA"));
    QCOMPARE(group1[1].payload, QByteArray("payloadA2"));
    
    // Second call should return topicB items (NOT topicA again!)
    auto group2 = queue.readNextGroup(sameTopic);
    QCOMPARE(group2.size(), 2);
    QCOMPARE(group2[0].topic, QString("topicB"));
    QCOMPARE(group2[0].payload, QByteArray("payloadB1"));
    QCOMPARE(group2[1].topic, QString("topicB"));
    QCOMPARE(group2[1].payload, QByteArray("payloadB2"));
    
    // Third call should return topicC items
    auto group3 = queue.readNextGroup(sameTopic);
    QCOMPARE(group3.size(), 1);
    QCOMPARE(group3[0].topic, QString("topicC"));
    QCOMPARE(group3[0].payload, QByteArray("payloadC1"));
    
    // Fourth call should return empty (no more items)
    auto group4 = queue.readNextGroup(sameTopic);
    QCOMPARE(group4.size(), 0);
}

void TestRamQueue::testMemoryManagement()
{
    RamQueue queue(10000);
    
    // Add 100 items to simulate memory pressure
    for (int i = 0; i < 100; ++i) {
        QString topic = QString("topic%1").arg(i % 10); // 10 different topics
        queue.append({static_cast<quint64>(i), topic, "key", QString("payload%1").arg(i).toUtf8()});
    }
    
    int totalItemsRead = 0;
    int callCount = 0;
    
    // Read all groups without confirming
    while (true) {
        auto group = queue.readNextGroup(sameTopic);
        if (group.isEmpty()) {
            break;
        }
        totalItemsRead += group.size();
        callCount++;
        
        // Since topics are interleaved (topic0, topic1, ..., topic9, topic0, ...),
        // each call should return exactly 1 item, so we expect 100 calls for 100 items
        QVERIFY(callCount <= 100);
    }
    
    // Should have read all 100 items exactly once
    QCOMPARE(totalItemsRead, 100);
    
    // Queue should still contain all items (not confirmed yet)
    QCOMPARE(queue.get().size(), 100);
    
    // After confirm, items should be removed
    queue.confirm();
    QCOMPARE(queue.get().size(), 0);
}

void TestRamQueue::testGrouping()
{
    RamQueue queue(10000);
    
    // Add items in mixed order
    queue.append({1000, "A", "key1", "data1"});
    queue.append({1001, "B", "key2", "data2"});
    queue.append({1002, "A", "key3", "data3"});
    queue.append({1003, "A", "key4", "data4"});
    queue.append({1004, "B", "key5", "data5"});
    
    // First group should be just the first A
    auto group1 = queue.readNextGroup(sameTopic);
    QCOMPARE(group1.size(), 1);
    QCOMPARE(group1[0].topic, QString("A"));
    QCOMPARE(group1[0].payload, QByteArray("data1"));
    
    // Second group should be just the first B
    auto group2 = queue.readNextGroup(sameTopic);
    QCOMPARE(group2.size(), 1);
    QCOMPARE(group2[0].topic, QString("B"));
    QCOMPARE(group2[0].payload, QByteArray("data2"));
    
    // Third group should be the remaining A items
    auto group3 = queue.readNextGroup(sameTopic);
    QCOMPARE(group3.size(), 2);
    QCOMPARE(group3[0].topic, QString("A"));
    QCOMPARE(group3[0].payload, QByteArray("data3"));
    QCOMPARE(group3[1].topic, QString("A"));
    QCOMPARE(group3[1].payload, QByteArray("data4"));
}

void TestRamQueue::testConfirmBehavior()
{
    RamQueue queue(10000);
    
    // Add test items
    queue.append({1000, "A", "key1", "data1"});
    queue.append({1001, "A", "key2", "data2"});
    queue.append({1002, "B", "key3", "data3"});
    
    QCOMPARE(queue.get().size(), 3);
    
    // Read first group
    auto group1 = queue.readNextGroup(sameTopic);
    QCOMPARE(group1.size(), 2);
    QCOMPARE(queue.get().size(), 3); // Items still in queue
    
    // Confirm - should remove the 2 items we read
    queue.confirm();
    QCOMPARE(queue.get().size(), 1); // Only B item left
    
    // Read remaining item
    auto group2 = queue.readNextGroup(sameTopic);
    QCOMPARE(group2.size(), 1);
    QCOMPARE(group2[0].topic, QString("B"));
    
    // Confirm again
    queue.confirm();
    QCOMPARE(queue.get().size(), 0); // All items removed
}

void TestRamQueue::testEmptyQueue()
{
    RamQueue queue(10000);
    
    // Reading from empty queue should return empty list
    auto group = queue.readNextGroup(sameTopic);
    QCOMPARE(group.size(), 0);
    
    // Confirming empty queue should not crash
    queue.confirm();
    QCOMPARE(queue.get().size(), 0);
}

QTEST_MAIN(TestRamQueue)
#include "test_ram_queue.moc"