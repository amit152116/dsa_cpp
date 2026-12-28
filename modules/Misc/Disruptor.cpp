
#include <emmintrin.h>

#include "utils/logger.hpp"

#include <algorithm>
#include <atomic>
#include <functional>
#include <iostream>
#include <thread>
#include <utility>

namespace Disruptor {

    template <class T>
    class Disruptor {
       public:
        struct Consumer {
            int                         id;
            std::function<void(T, int)> handler;

            Consumer(int id, std::function<void(T, int)> handler)
                : id(id),
                  handler(std::forward<std::function<void(T, int)>>(handler)) {}
        };

        explicit Disruptor(int capacity)
            : size(nextPowerOfTwo(capacity)), mask(size - 1) {
            buffers.resize(size);
        }

        auto addConsumer(std::function<void(T, int)> handler) {
            consumers.emplace_back(std::make_unique<Consumer>(
                static_cast<int>(consumers.size()),
                std::forward<std::function<void(T, int)>>(handler)));
        }

        auto push(T value) -> bool {
            while (true) {
                // Relaxed load of the current write sequence
                auto claimed = this->claimSeq_.load();
                auto nextSeq = claimed + 1;

                // Relaxed load of the minimum consumer sequence
                auto minConsumerSeq = readSeq_.load();

                if (nextSeq - minConsumerSeq > static_cast<int>(this->size)) {
                    std::this_thread::yield();  // avoid busy spinning
                    continue;                   // buffer full
                }
                auto idx = claimed & mask;

                // Weak CAS with release ordering on success, relaxed on failure
                if (claimSeq_.compare_exchange_weak(
                        claimed, nextSeq)) {  // failure: relaxed, no
                                              // ordering needed
                    // write data after sequence increment
                    buffers[idx] = value;
                    // ✅ PUBLISH with release semantics
                    // This creates synchronization with consumers' acquire load
                    publishSeq_.store(nextSeq);
                    return true;
                }
            }
        }

        auto startConsumer(size_t consumerIdx) {
            if (consumerIdx >= consumers.size()) {
                throw std::runtime_error("Invalid consumer index");
            }

            consumerThreads.emplace_back(&Disruptor::consume, this,
                                         std::ref(*consumers[consumerIdx]));
        }

        auto startAllConsumers() {
            for (size_t i = 0; i < consumers.size(); i++) {
                startConsumer(i);
            }
        }

        // Join all consumer threads
        void joinConsumers() {
            for (auto& thread : consumerThreads) {
                if (thread.joinable()) {
                    thread.join();
                }
            }
        }

        void close() {
            done.store(true);
            joinConsumers();
        }

        ~Disruptor() {
            joinConsumers();
        }

       private:
        std::vector<T>                         buffers;
        std::vector<std::unique_ptr<Consumer>> consumers;
        std::vector<std::thread>               consumerThreads;
        std::atomic<int>                       claimSeq_{};
        std ::atomic<int>                      publishSeq_{};
        std::atomic<int>                       readSeq_{};
        size_t                                 size;
        int                                    mask;
        std::atomic<bool>                      done{false};

        auto nextPowerOfTwo(int val) -> int {
            int msb_index = 32 - __builtin_clz(val);  // For 32-bit integers
            return 1 << msb_index;
        }

        auto getMinConsumerSeq() -> int {
            if (consumers.empty()) {
                return claimSeq_.load();
            }

            int minSeq = std::numeric_limits<int>::max();
            for (auto& consumer : consumers) {
                int seq = readSeq_.load();
                minSeq  = std::min(seq, minSeq);
            }
            return minSeq;
        }

        auto consume(Consumer& consumer) {
            while (true) {
                auto currentSeq = readSeq_.load();
                auto pubSeq     = publishSeq_.load();

                if (currentSeq == pubSeq) {
                    if (done.load()) {
                        return;
                    }
                    std::this_thread::yield();  // avoid busy spinning
                    continue;                   // buffer full
                }
                auto nextSeq = currentSeq + 1;

                if (!readSeq_.compare_exchange_weak(currentSeq, nextSeq)) {
                    continue;  // another consumer took it
                }

                // Read the item at the NEXT sequence position
                auto idx  = currentSeq & mask;
                auto item = buffers[idx];

                // Call handler
                consumer.handler(item, currentSeq);
            }
        }
    };
}  // namespace Disruptor

auto main(int argc, char* argv[]) -> int {
    Disruptor::Disruptor<int> ring(1000);

    auto maxRange = 200000;
    auto handler  = [](int item, int seq) -> void { auto x = item * item; };
    ring.addConsumer(handler);

    auto now = std::chrono::system_clock::now();
    ring.startAllConsumers();

    // Producer thread
    std::thread producer([&ring, maxRange]() -> void {
        for (int i = 0; i < maxRange; ++i) {
            ring.push(i);
        }
    });

    producer.join();
    ring.close();

    auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now() - now)
                         .count();

    now = std::chrono::system_clock::now();
    for (int i = 0; i < maxRange; ++i) {
        handler(i, i);
    }

    auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now() - now)
                         .count();

    print("Duration1:", duration1);
    print("Duration2: ", duration2);
    return 0;
}
