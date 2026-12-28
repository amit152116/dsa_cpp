#include "utils/logger.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace disruptor {

// Bounded ring buffer for many producers and many consumers.
// Consumers share the work: each item is handled by exactly one of them.
//
// Every slot carries its own sequence number, which says who may touch it:
//   sequence == pos             free, a producer may claim position pos
//   sequence == pos + 1         published, a consumer may claim position pos
//   sequence == pos + capacity  consumed, free again for the next lap
// A single global "published" counter is not enough: a fast producer could
// publish past a slower one's unwritten slot, and a consumer could still be
// reading a slot that a producer has already started to overwrite.
template <class T>
class Disruptor {
  public:

    using Sequence = std::int64_t;
    using Handler = std::function<void(T, Sequence)>;

    explicit Disruptor(int capacity)
        : size_(next_power_of_two(capacity)),
          mask_(size_ - 1),
          slots_(static_cast<size_t>(size_)) {
        for (Sequence i = 0; i < size_; ++i) {
            slots_[i].sequence.store(i, std::memory_order_relaxed);
        }
    }

    Disruptor(const Disruptor&) = delete;
    Disruptor(Disruptor&&) = delete;
    auto operator=(const Disruptor&) -> Disruptor& = delete;
    auto operator=(Disruptor&&) -> Disruptor& = delete;

    ~Disruptor() { close(); }

    void add_consumer(Handler handler) {
        consumers_.push_back(std::make_unique<Handler>(std::move(handler)));
    }

    // Blocks (yielding) while the buffer is full
    void push(T value) {
        auto pos = claim_seq_.load(std::memory_order_relaxed);
        while (true) {
            auto& slot = slots_[pos & mask_];
            auto diff = slot.sequence.load(std::memory_order_acquire) - pos;

            if (diff == 0) {
                // On failure, pos is reloaded with the current claim sequence
                if (claim_seq_.compare_exchange_weak(
                        pos, pos + 1, std::memory_order_relaxed)) {
                    slot.value = std::move(value);
                    // Publish: pairs with the acquire load in consume()
                    slot.sequence.store(pos + 1, std::memory_order_release);
                    return;
                }
                continue;
            }
            if (diff < 0) { std::this_thread::yield(); }  // buffer full
            pos = claim_seq_.load(std::memory_order_relaxed);
        }
    }

    void start_consumer(size_t consumer_idx) {
        if (consumer_idx >= consumers_.size()) {
            throw std::runtime_error("Invalid consumer index");
        }
        consumer_threads_.emplace_back(&Disruptor::consume, this,
                                       std::ref(*consumers_[consumer_idx]));
    }

    void start_all_consumers() {
        for (size_t i = 0; i < consumers_.size(); i++) {
            start_consumer(i);
        }
    }

    // Call after all producers have finished. Consumers drain the buffer first.
    void close() {
        done_.store(true);
        for (auto& thread : consumer_threads_) {
            if (thread.joinable()) { thread.join(); }
        }
    }

  private:

    struct Slot {
        std::atomic<Sequence> sequence{0};
        T value{};
    };

    Sequence size_;
    Sequence mask_;
    std::vector<Slot> slots_;
    std::vector<std::unique_ptr<Handler>> consumers_;
    std::vector<std::thread> consumer_threads_;
    std::atomic<Sequence> claim_seq_{0};
    std::atomic<Sequence> read_seq_{0};
    std::atomic<bool> done_{false};

    static auto next_power_of_two(int val) -> Sequence {
        // At least 2: with one slot, "published" and "free" would look the same
        Sequence power = 2;
        while (power < val) {
            power *= 2;
        }
        return power;
    }

    void consume(Handler& handler) {
        auto pos = read_seq_.load(std::memory_order_relaxed);
        while (true) {
            auto& slot = slots_[pos & mask_];
            auto diff =
                slot.sequence.load(std::memory_order_acquire) - (pos + 1);

            if (diff == 0) {
                // On failure, another consumer took it and pos is reloaded
                if (read_seq_.compare_exchange_weak(
                        pos, pos + 1, std::memory_order_relaxed)) {
                    T item = std::move(slot.value);
                    // Free the slot only after the item has been moved out
                    slot.sequence.store(pos + size_, std::memory_order_release);
                    handler(std::move(item), pos);
                    pos = read_seq_.load(std::memory_order_relaxed);
                }
                continue;
            }
            if (diff < 0) {
                // Empty: stop once closed and nothing claimed is still pending
                if (done_.load() && pos == claim_seq_.load()) { return; }
                std::this_thread::yield();
            }
            pos = read_seq_.load(std::memory_order_relaxed);
        }
    }
};
}  // namespace disruptor

auto main(int /*argc*/, char* /*argv*/[]) -> int {
    disruptor::Disruptor<int> ring(1000);

    auto max_range = 200000;
    auto handler = [](int item, std::int64_t /*seq*/) -> void {
        [[maybe_unused]] volatile auto x =
            static_cast<std::int64_t>(item) * item;
    };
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
