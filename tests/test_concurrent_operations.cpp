#include <gtest/gtest.h>
#include "lock_free_queue.h"
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <algorithm>
#include <set>

class ConcurrentLockFreeQueueTest : public ::testing::Test {
protected:
    void SetUp() override {
        queue = std::make_unique<LockFreeQueue<int>>(1024);
        small_queue = std::make_unique<LockFreeQueue<int>>(8);
    }

    void TearDown() override {
        queue.reset();
        small_queue.reset();
    }

    std::unique_ptr<LockFreeQueue<int>> queue;
    std::unique_ptr<LockFreeQueue<int>> small_queue;
};


TEST_F(ConcurrentLockFreeQueueTest, TestParallel) {
    const int num_producers = 3;
    const int num_consumers = 3;
    const int items_per_producer = 1000;
    const int total_items = num_producers * items_per_producer;
    
    std::atomic<int> producers_done{0};
    std::vector<std::vector<int>> consumed_per_thread(num_consumers);
    
    std::vector<std::thread> producers;
    for (int p = 0; p < num_producers; ++p) {
        producers.emplace_back([&, p]() {
            int offset = p * items_per_producer;
            for (int i = 0; i < items_per_producer; ++i) {
                int value = offset + i;
                while (!queue->push(value)) {
                    std::this_thread::yield();
                }
            }
            producers_done.fetch_add(1);
        });
    }
    
    std::vector<std::thread> consumers;
    for (int c = 0; c < num_consumers; ++c) {
        consumers.emplace_back([&, c]() {
            int item;
            while (producers_done.load() < num_producers || !queue->empty()) {
                if (queue->pop(item)) {
                    consumed_per_thread[c].push_back(item);
                } else {
                    std::this_thread::yield();
                }
            }
        });
    }
    
    for (auto& producer : producers) {
        producer.join();
    }
    for (auto& consumer : consumers) {
        consumer.join();
    }
    
    // Collect all items
    std::vector<int> all_consumed;
    for (int c = 0; c < num_consumers; ++c) {
        all_consumed.insert(all_consumed.end(),
        consumed_per_thread[c].begin(),
        consumed_per_thread[c].end());
    }
    
    EXPECT_EQ(all_consumed.size(), total_items);
    EXPECT_TRUE(queue->empty());
    
    // Check that all items from 0 to total_items-1 are present
    std::sort(all_consumed.begin(), all_consumed.end());
    for (int i = 0; i < total_items; ++i) {
        EXPECT_EQ(all_consumed[i], i);
    }
}

const int duration_ms = 10000;
const int num_producers = 4;
const int num_consumers = 4;

TEST_F(ConcurrentLockFreeQueueTest, LoadTest) {
    
    std::atomic<bool> stop{false};
    std::atomic<int> items_produced{0};
    std::atomic<int> items_consumed{0};
    std::atomic<int> next_value{0};
    
    auto start_time = std::chrono::steady_clock::now();
    
    std::vector<std::thread> producers;
    for (int p = 0; p < num_producers; ++p) {
        producers.emplace_back([&]() {
            int produced = 0;
            while (!stop.load()) {
                int value = next_value.fetch_add(1);
                if (queue->push(value)) {
                    produced++;
                } else {
                    std::this_thread::yield();
                }
            }
            items_produced.fetch_add(produced);
        });
    }
    
    std::vector<std::thread> consumers;
    for (int c = 0; c < num_consumers; ++c) {
        consumers.emplace_back([&]() {
            int consumed = 0;
            int item;
            while (!stop.load() || !queue->empty()) {
                if (queue->pop(item)) {
                    consumed++;
                } else {
                    std::this_thread::yield();
                }
            }
            items_consumed.fetch_add(consumed);
        });
    }
    
    // Let it run for specified duration, then stop producing and finish consuming the remaining elements
    std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms));
    stop.store(true);
    
    for (auto& producer : producers) {
        producer.join();
    }
    for (auto& consumer : consumers) {
        consumer.join();
    }
    
    auto end_time = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    
    std::cout << "  Duration: " << elapsed.count() << " ms" << std::endl;
    std::cout << "  Items produced: " << items_produced.load() << std::endl;
    std::cout << "  Items consumed: " << items_consumed.load() << std::endl;
    std::cout << "  Throughput: " << (items_consumed.load()) / elapsed.count() << " items/ms" << std::endl;
    
    EXPECT_EQ(items_produced.load(), items_consumed.load());
    EXPECT_TRUE(queue->empty());
    EXPECT_GT(items_consumed.load(), 0);
}
