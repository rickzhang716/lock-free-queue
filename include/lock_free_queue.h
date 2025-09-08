#ifndef LOCKFREE_QUEUE_H
#define LOCKFREE_QUEUE_H

#include <vector>
#include <atomic>
#include <cstddef>
#include <cassert>


/*
## What is a lock-free queue?

A lock-free queue is a concurrent data structure 
that allows multiple threads to push and pop items from the queue 
without using locks for synchronization.


## What does sequence number represent?

The sequence number is a monotonically increasing number that has different
interpretations based on whether the data is "active" (currently in the queue)
or inactive. For example, there may be garbage data in the buffer that is not actively part of the queue
(e.g. after initialization, or after an item has been dequeued).

- Inactive Data: sequence number i means that the i-th item 
  (0-indexed) to be pushed will be stored here.  

- Active Data: sequence number i means that the (i-1)-th item 
  (0-indexed) was stored here.

Note that i is a global count, not a local index within the buffer. For example, if the 
buffer capacity is 8, we can still have sequence numbers greater than 8 if 
we interleave some pops between the pushes.


## Why do we need capacity >= 2?

In this implementation, we cannot distinguish between full and empty states
when capacity is 1. This is because both full and empty states will have
head == tail. 
For example, consider the state of a queue of capacity 1 after a single push, 
head = 0, tail = 1. However, the sequence_number in the 0 index will be 1, which would
indicate that we can continue pushing onto this location.

*/
template <typename T>
class LockFreeQueue {
private:
    struct Data {
        T value{};
        std::atomic<size_t> sequence_number{0};
    };
    std::vector<Data> buffer;
    std::size_t capacity;
    std::atomic<size_t> head;
    std::atomic<size_t> tail;

public:
    explicit LockFreeQueue(std::size_t capacity) : buffer(capacity), capacity(capacity), head(0), tail(0)  {
        assert (capacity >= 2);
        for (size_t i = 0; i < capacity; ++i) {
            buffer[i].sequence_number.store(i, std::memory_order_relaxed);
        }
    }   
    LockFreeQueue(const LockFreeQueue&) = delete;
    LockFreeQueue<T>& operator=(const LockFreeQueue<T>&) = delete;


    bool push(const T& item) {
        /*
        Pushes an item to the queue, and update the sequence number 
        to indicate that this location is now storing the global (current_tail)-th item (0-indexed).

        Returns true if successful, or false if the queue is full.

        */
        Data* data; 
        size_t current_tail = tail.load(std::memory_order_relaxed);
        for (;;) {
            data = &buffer[current_tail % capacity];
            size_t sequence_number = data->sequence_number.load(std::memory_order_acquire); 
            //convert to intptr_t to use signed ints
            intptr_t diff = (intptr_t) sequence_number - (intptr_t) current_tail;
            if (diff == 0) {
                // compare and swap the tail to claim this position, then write the data.
                if (tail.compare_exchange_weak(current_tail, current_tail + 1, std::memory_order_relaxed)) {
                    data->value = item;
                    data->sequence_number.store(current_tail + 1, std::memory_order_release);
                    return true;
                }
            } else if (diff < 0) {
                /*
                Queue is full. The data stored in this location is storing the 
                sequence_number-th item, and thus cannot store the tail-th item.
                This should always be exactly -capacity as the tail must have 
                wrapped around to reach this location again.
                */ 
                return false; 
            } else {
                /*
                Current_tail is out of date. The real tail
                has moved ahead, retry with updated tail.
                */
                current_tail = tail.load(std::memory_order_relaxed);
            }
        }
    }

    
    bool pop(T& item) {
        /*
        Pops an item from the queue, and update the sequence number 
        to indicate that this location is ready for the global (current_head + capacity)-th item to be pushed.

        Returns true if successful, or false if the queue is empty.

        */

        Data* data;

        size_t current_head = head.load(std::memory_order_relaxed);
        for (;;) {
            data = &buffer[current_head % capacity];
            size_t sequence_number = data->sequence_number.load(std::memory_order_acquire);
            intptr_t diff = (intptr_t) sequence_number - (intptr_t) (current_head+1);
            if (diff == 0){
                // compare and swap the head to claim this position, then read the data.
                if (head.compare_exchange_weak(current_head, current_head + 1, std::memory_order_relaxed)) {
                    item = data->value;
                    data->sequence_number.store(current_head + capacity, std::memory_order_release);
                    return true;
                } 
            } else if (diff < 0) {
                /*
                Queue is empty. The data stored in this location is storing data that has 
                already been consumed, and thus we cannot consume the head-th item.
                */
                return false;
            } else {
                /*
                Current head is out of date. The real head has moved ahead, 
                retry with updated head.
                */
                current_head = head.load(std::memory_order_relaxed);
            }
        }
    }

    bool empty() const {
        size_t current_head = head.load(std::memory_order_acquire);
        size_t current_tail = tail.load(std::memory_order_acquire);
        return current_head == current_tail;
    }
    bool full() const {
        size_t current_head = head.load(std::memory_order_acquire);
        size_t current_tail = tail.load(std::memory_order_acquire);
        return current_head + capacity == current_tail;
    }
    size_t size() const {
         size_t current_head = head.load(std::memory_order_acquire);
        size_t current_tail = tail.load(std::memory_order_acquire);
        return current_tail - current_head;
    }
};

#endif