#ifndef LOCKFREE_QUEUE_H
#define LOCKFREE_QUEUE_H

#include <vector>
#include <atomic>
#include <cstddef>

template <typename T>
class LockFreeQueue {
private:
    std::vector<T> buffer;
    std::atomic<size_t> head;
    std::atomic<size_t> tail;
    std::size_t capacity;

public:
    LockFreeQueue(std::size_t capacity);
    bool enqueue(const T& item);
    bool dequeue(T& item);  // Return bool to indicate success/failure
    bool empty() const;     // Check if queue is empty
};

#endif