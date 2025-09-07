#include "lockfree_queue.h"
#include <cstddef>

template <typename T>
LockFreeQueue<T>::LockFreeQueue(std::size_t capacity) : capacity(capacity), head(0), tail(0), buffer(capacity) {}
