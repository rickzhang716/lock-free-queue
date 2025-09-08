#include <iostream>
#include <queue>
#include <thread>
#include <mutex>
#include <chrono>
#include <atomic>
#include <cassert>
#include <vector>
#include <sstream>
#include <fstream>
#include "lock_free_queue.h"


template <typename T>
class MutexQueue {
private:
    std::queue<T> queue;
    std::mutex mtx;
    
public:
    bool push(const T& value) {
        std::lock_guard<std::mutex> lock(mtx);
        queue.push(value);
        return true;
    }

    bool pop(T& item) {
        std::lock_guard<std::mutex> lock(mtx);
        if (queue.empty()) {
            return false;
        }
        item = queue.front();
        queue.pop();
        return true;
    }
};



template <typename Queue>
double benchmark_queue(Queue& queue, const std::string queue_type, size_t num_producers, size_t num_consumers, size_t items_per_producer) {
    
    const size_t total_items = num_producers * items_per_producer;
    std::cout<<"total items: "<<total_items<<std::endl;
    std::atomic<size_t> items_produced{0};
    std::atomic<size_t> items_consumed{0};
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    std::vector<std::thread> producers;
    for (size_t p = 0; p < num_producers; ++p) {
        producers.emplace_back([&, p]() {
            for (size_t i = 0; i < items_per_producer; ++i) {
                int value = p * items_per_producer + i;
                while(!queue.push(value)){
                    std::this_thread::yield();
                }
                items_produced.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }
    
    std::vector<std::thread> consumers;
    for (size_t c = 0; c < num_consumers; ++c) {
        consumers.emplace_back([&]() {
            int item;
            while (items_consumed.load(std::memory_order_relaxed) < total_items) {
                if (queue.pop(item)) {
                    items_consumed.fetch_add(1, std::memory_order_relaxed);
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
    
    auto end_time = std::chrono::steady_clock::now();
    std::chrono::duration<double> elapsedTime = end_time - start_time;
    
    double throughput = total_items / elapsedTime.count();
    
    std::cout << queue_type << " - Producers: " << num_producers 
              << ", Consumers: " << num_consumers 
              << ", Total Items: " << total_items 
              << ", Time: " << elapsedTime.count() << "s"
              << ", Throughput: " << throughput << " ops/s" << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    return throughput;
}



int main() {
    const size_t items_per_producer = 1e6;
    
    std::vector<std::pair<size_t, size_t>> thread_configs = {
        {1, 1},
        {2, 2},
        {4, 4},
        {8, 8},
        {4, 1},
        {1, 4}
    };
    
    std::string results;
    std::stringstream ss(results);
    ss << "capacity,num_producers,num_consumers,lockfree,mutex\n";

    for (const auto& config : thread_configs) {
        size_t num_producers = config.first;
        size_t num_consumers = config.second;
        auto mutex_queue = MutexQueue<int>();
        std::vector<int> capacities = {1 << 10, 1 << 16, 1 << 20};
        for (int capacity : capacities) {
            auto lock_free_queue = LockFreeQueue<int>(capacity);
            double lock_free_throughput = benchmark_queue<LockFreeQueue<int>>(lock_free_queue, "LockFreeQueue", num_producers, num_consumers, items_per_producer);
            ss << capacity << "," << num_producers << "," << num_consumers << "," << lock_free_throughput << std::endl;
        }
        double mutex_throughput = benchmark_queue<MutexQueue<int>>(mutex_queue, "MutexQueue", num_producers, num_consumers, items_per_producer);
        ss << -1 << "," << num_producers << "," << num_consumers << "," << mutex_throughput << std::endl;
    }

    std::ofstream outfile("benchmark_results.csv");
    outfile << ss.str();
    outfile.close();
    
    return 0;
}
