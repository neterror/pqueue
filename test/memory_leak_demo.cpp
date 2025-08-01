// This demonstrates the memory leak bug that was fixed in RamQueue::readNextGroup()
// 
// ORIGINAL BUG: readNextGroup() would always return items from index 0,
// causing the same items to be returned repeatedly, leading to memory leaks
// 
// FIXED: readNextGroup() now properly tracks position with mReturnedItems

#include <QtCore>
#include <iostream>
#include "ram_queue.h"

void demonstrateMemoryLeakBug() {
    std::cout << "\n=== Demonstrating the FIXED RamQueue behavior ===\n";
    
    RamQueue queue(10000);
    
    // Add items with different topics
    queue.append({1000, "TopicA", "key1", "dataA1"});
    queue.append({1001, "TopicA", "key2", "dataA2"});
    queue.append({1002, "TopicB", "key3", "dataB1"});
    queue.append({1003, "TopicC", "key4", "dataC1"});
    
    auto sameTopic = [](const Item& a, const Item& b) {
        return a.topic == b.topic;
    };
    
    std::cout << "Queue has " << queue.get().size() << " items initially\n";
    
    // Demonstrate correct sequential reading
    std::cout << "\nReading groups sequentially:\n";
    int callCount = 0;
    while (true) {
        auto group = queue.readNextGroup(sameTopic);
        if (group.isEmpty()) {
            break;
        }
        
        callCount++;
        std::cout << "Call " << callCount << ": Got " << group.size() 
                  << " items with topic '" << group[0].topic.toStdString() << "'\n";
        
        // Print payload details
        for (const auto& item : group) {
            std::cout << "  - " << item.payload.toStdString() << "\n";
        }
        
        // In the BROKEN version, this would be an infinite loop
        // because the same items would be returned every time!
        if (callCount > 10) {
            std::cout << "ERROR: Too many calls - this indicates the bug is present!\n";
            break;
        }
    }
    
    std::cout << "\nQueue still has " << queue.get().size() << " items (not confirmed yet)\n";
    
    // Now confirm to actually remove the items
    queue.confirm();
    std::cout << "After confirm(): Queue has " << queue.get().size() << " items\n";
    
    std::cout << "\n=== What would happen with the ORIGINAL BUG: ===\n";
    std::cout << "1. Call 1: Would return TopicA items (dataA1, dataA2)\n";
    std::cout << "2. Call 2: Would return TopicA items AGAIN (same items!)\n";
    std::cout << "3. Call 3: Would return TopicA items AGAIN (infinite loop!)\n";
    std::cout << "4. Memory would grow infinitely because items never advance\n";
    std::cout << "5. mReturnedItems would keep growing but was never used for indexing\n";
    
    std::cout << "\n=== What happens with the FIX: ===\n";
    std::cout << "1. Call 1: Returns TopicA items (dataA1, dataA2)\n";
    std::cout << "2. Call 2: Returns TopicB items (dataB1) - ADVANCES!\n";
    std::cout << "3. Call 3: Returns TopicC items (dataC1) - ADVANCES!\n";
    std::cout << "4. Call 4: Returns empty list - done!\n";
    std::cout << "5. No memory leak, correct sequential processing\n";
}

int main() {
    demonstrateMemoryLeakBug();
    return 0;
}