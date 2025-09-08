#include <gtest/gtest.h>
#include "lock_free_queue.h"
#include <string>
#include <vector>


class LockFreeQueueTest : public ::testing::Test {
protected:
    void SetUp() override {
        small_queue = std::make_unique<LockFreeQueue<int>>(4);
        medium_queue = std::make_unique<LockFreeQueue<int>>(16);
        string_queue = std::make_unique<LockFreeQueue<std::string>>(8);
    }

    void TearDown() override {
        small_queue.reset();
        medium_queue.reset();
        string_queue.reset();
    }

    std::unique_ptr<LockFreeQueue<int>> small_queue;
    std::unique_ptr<LockFreeQueue<int>> medium_queue;
    std::unique_ptr<LockFreeQueue<std::string>> string_queue;
};


TEST_F(LockFreeQueueTest, InitialState) {
    EXPECT_TRUE(small_queue->empty());
    EXPECT_FALSE(small_queue->full());
    EXPECT_EQ(small_queue->size(), 0);
}

TEST_F(LockFreeQueueTest, SinglePushPop) {
    int value = 42;
    int result = 0;
    
    EXPECT_TRUE(small_queue->push(value));
    EXPECT_FALSE(small_queue->empty());
    EXPECT_EQ(small_queue->size(), 1);
    
    EXPECT_TRUE(small_queue->pop(result));
    EXPECT_EQ(result, value);
    EXPECT_TRUE(small_queue->empty());
    EXPECT_EQ(small_queue->size(), 0);
}

TEST_F(LockFreeQueueTest, MultiplePushPop) {
    std::vector<int> test_values = {1, 2, 3, 4, 5, 6, 7, 8};
    
    for (size_t i = 0; i < test_values.size() && i < 16; ++i) {
        EXPECT_TRUE(medium_queue->push(test_values[i]));
        EXPECT_EQ(medium_queue->size(), i + 1);
    }
    

    int result;
    for (size_t i = 0; i < test_values.size(); ++i) {
        EXPECT_TRUE(medium_queue->pop(result));
        EXPECT_EQ(result, test_values[i]);
        EXPECT_EQ(medium_queue->size(), test_values.size() - i - 1);
    }
    
    EXPECT_TRUE(medium_queue->empty());
}

TEST_F(LockFreeQueueTest, CapacityLimits) {
    for (int i = 0; i < 4; ++i) {
        EXPECT_TRUE(small_queue->push(i));
    }
    
    EXPECT_TRUE(small_queue->full());
    EXPECT_EQ(small_queue->size(), 4);
    
    EXPECT_FALSE(small_queue->push(999));
    EXPECT_TRUE(small_queue->full());
    EXPECT_EQ(small_queue->size(), 4);
    
    int result;
    EXPECT_TRUE(small_queue->pop(result));
    EXPECT_FALSE(small_queue->full());
    EXPECT_EQ(small_queue->size(), 3);
    EXPECT_TRUE(small_queue->push(999));
    EXPECT_EQ(small_queue->size(), 4);
}

TEST_F(LockFreeQueueTest, PopFromEmpty) {
    int result;
    
    EXPECT_FALSE(small_queue->pop(result));
    EXPECT_TRUE(small_queue->push(42));
    EXPECT_TRUE(small_queue->pop(result));
    EXPECT_EQ(result, 42);
    EXPECT_FALSE(small_queue->pop(result)); 
}

TEST_F(LockFreeQueueTest, StringType) {
    std::vector<std::string> test_strings = {
        "hello", "world", "lock", "free", "queue", "test"
    };
    
    for (const auto& str : test_strings) {
        EXPECT_TRUE(string_queue->push(str));
    }
    
    std::string result;
    for (const auto& expected : test_strings) {
        EXPECT_TRUE(string_queue->pop(result));
        EXPECT_EQ(result, expected);
    }
}

TEST_F(LockFreeQueueTest, WrapAround) {
    for (int i = 0; i < 4; ++i) {
        EXPECT_TRUE(small_queue->push(i));
    }
    
    int result;
    EXPECT_TRUE(small_queue->pop(result));
    EXPECT_EQ(result, 0);
    EXPECT_TRUE(small_queue->pop(result));
    EXPECT_EQ(result, 1);
    
    EXPECT_TRUE(small_queue->push(100));
    EXPECT_TRUE(small_queue->push(101));
    
    EXPECT_EQ(small_queue->size(), 4);
    EXPECT_TRUE(small_queue->full());
    
    // test that ordering is still correct after wrap-around
    std::vector<int> expected = {2, 3, 100, 101};
    for (int expected_val : expected) {
        EXPECT_TRUE(small_queue->pop(result));
        EXPECT_EQ(result, expected_val);
    }
    
    EXPECT_TRUE(small_queue->empty());
}
