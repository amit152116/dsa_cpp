
#include "utils/logger.hpp"

#include <emmintrin.h>

#include <algorithm>
#include <atomic>
#include <functional>
#include <iostream>
#include <thread>
#include <utility>

namespace disruptor {

template <class T>
class Disruptor {
  public:

    struct Consumer {
        int id;
        std::function<void(T, int)> handler;

        Consumer(int id, std::function<void(T, int)> handler)
            : id(id),
              handler(std::forward<std::function<void(T, int)>>(handler)) {}
    };

    explicit Disruptor(int capacity)
        : size_(next_power_of_two(capacity)), mask_(size_ - 1) {
        buffers_.resize(size_);
    }

    auto add_consumer(std::function<void(T, int)> handler) {
        consumers_.emplace_back(std::make_unique<Consumer>(
            static_cast<int>(consumers_.size()),
            std::forward<std::function<void(T, int)>>(handler)));
    }

    auto push(T value) -> bool {
        while (true) {
            // Relaxed load of the current write sequence
            auto claimed = this->claim_seq_.load();
            auto next_seq = claimed + 1;

            // Relaxed load of the minimum consumer sequence
            auto min_consumer_seq = read_seq_.load();

            if (next_seq - min_consumer_seq > static_cast<int>(this->size_)) {
                std::this_thread::yield();  // avoid busy spinning
                continue;                   // buffer full
            }
            auto idx = claimed & mask_;

            // Weak CAS with release ordering on success, relaxed on failure
            if (claim_seq_.compare_exchange_weak(
                    claimed, next_seq)) {  // failure: relaxed, no
                                           // ordering needed
                // write data after sequence increment
                buffers_[idx] = value;
                // ✅ PUBLISH with release semantics
                // This creates synchronization with consumers' acquire load
                publish_seq_.store(next_seq);
                return true;
            }
        }
    }

    auto start_consumer(size_t consumer_idx) {
        if (consumer_idx >= consumers_.size()) {
            throw std::runtime_error("Invalid consumer index");
        }

        consumer_threads_.emplace_back(&Disruptor::consume, this,
                                       std::ref(*consumers_[consumer_idx]));
    }

    auto start_all_consumers() {
        for (size_t i = 0; i < consumers_.size(); i++) {
            start_consumer(i);
        }
    }

    // Join all consumer threads
    void join_consumers() {
        for (auto& thread : consumer_threads_) {
            if (thread.joinable()) { thread.join(); }
        }
    }

    void close() {
        done_.store(true);
        join_consumers();
    }

    ~Disruptor() { join_consumers(); }

  private:

    std::vector<T> buffers_;
    std::vector<std::unique_ptr<Consumer>> consumers_;
    std::vector<std::thread> consumer_threads_;
    std::atomic<int> claim_seq_{};
    std ::atomic<int> publish_seq_{};
    std::atomic<int> read_seq_{};
    size_t size_;
    int mask_;
    std::atomic<bool> done_{false};

    auto next_power_of_two(int val) -> int {
        int msb_index = 32 - __builtin_clz(val);  // For 32-bit integers
        return 1 << msb_index;
    }

    auto get_min_consumer_seq() -> int {
        if (consumers_.empty()) { return claim_seq_.load(); }

        int min_seq = std::numeric_limits<int>::max();
        for (auto& consumer : consumers_) {
            int seq = read_seq_.load();
            min_seq = std::min(seq, min_seq);
        }
        return min_seq;
    }

    auto consume(Consumer& consumer) {
        while (true) {
            auto current_seq = read_seq_.load();
            auto pub_seq = publish_seq_.load();

            if (current_seq == pub_seq) {
                if (done_.load()) { return; }
                std::this_thread::yield();  // avoid busy spinning
                continue;                   // buffer full
            }
            auto next_seq = current_seq + 1;

            if (!read_seq_.compare_exchange_weak(current_seq, next_seq)) {
                continue;  // another consumer took it
            }

            // Read the item at the NEXT sequence position
            auto idx = current_seq & mask_;
            auto item = buffers_[idx];

            // Call handler
            consumer.handler(item, current_seq);
        }
    }
};
}  // namespace disruptor

auto main(int /*argc*/, char* /*argv*/[]) -> int {
    disruptor::Disruptor<int> ring(1000);

    auto max_range = 200000;
    auto handler = [](int item, int /*seq*/) -> void { auto x = item * item; };
    ring.add_consumer(handler);

    auto now = std::chrono::system_clock::now();
    ring.start_all_consumers();

    // Producer thread
    std::thread producer([&ring, max_range]() -> void {
        for (int i = 0; i < max_range; ++i) {
            ring.push(i);
        }
    });

    producer.join();
    ring.close();

    auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now() - now)
                         .count();

    now = std::chrono::system_clock::now();
    for (int i = 0; i < max_range; ++i) {
        handler(i, i);
    }

    auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now() - now)
                         .count();

    print("Duration1:", duration1);
    print("Duration2: ", duration2);
    return 0;
}
