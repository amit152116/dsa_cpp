#pragma once

// Internals of utils/benchmark.hpp: the counters of the processor

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#ifdef __linux__
#include <fmt/format.h>
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <ctime>
#include <fstream>
#endif

namespace benchmark_detail {

// What the processor can count. The processors that were tested cannot count
// the reads and the writes of L2 and L3 at the same time.
enum class Event {
    INSTRUCTIONS,
    CYCLES,
    BRANCH_MISSES,
    L1_MISSES,
    L2_READS,  // reads that were not in the L2 cache
    L2_WRITES,
    L3_READS,
    L3_WRITES
};
constexpr size_t kEvents = 8;

struct PerfReading {
    // In the order in which the events of the set were opened
    std::array<uint64_t, kEvents> values{};
    uint64_t enabled = 0;  // time for which the set was on
    uint64_t running = 0;  // time in which it really counted
};

// What the counters need from the system. The tests use another one.
class PerfSystem {
  public:

    PerfSystem() = default;
    virtual ~PerfSystem() = default;
    PerfSystem(const PerfSystem&) = delete;
    PerfSystem(PerfSystem&&) = delete;
    auto operator=(const PerfSystem&) -> PerfSystem& = delete;
    auto operator=(PerfSystem&&) -> PerfSystem& = delete;

    // Adds an event to the set of the leader, or starts a new set that is off
    // if leader is -1. Returns a file descriptor, or an error number below 0.
    virtual auto open(Event event, int leader) -> int = 0;
    virtual void close(int fd) = 0;
    virtual void turn(int leader, bool on) = 0;
    virtual auto read(int leader, PerfReading& reading) -> bool = 0;

    // The setting kernel.perf_event_paranoid
    virtual auto paranoid() -> std::optional<int> = 0;
    // True if the meaning of the events for L2 and L3 is known
    virtual auto knows_l3_events() -> bool = 0;
    virtual auto caches() -> std::string = 0;
    // Processor time of all other threads of this program
    virtual auto other_threads_seconds() -> double = 0;
};

#ifdef __linux__
class LinuxPerf : public PerfSystem {
  public:

    auto open(Event event, int leader) -> int override {
        perf_event_attr attributes{};
        attributes.size = sizeof(attributes);
        attributes.type = type_of(event);
        attributes.config = config_of(event);
        attributes.disabled = leader < 0 ? 1 : 0;
        // Counting inside Linux needs more rights
        attributes.exclude_kernel = 1;
        attributes.exclude_hv = 1;
        attributes.read_format = PERF_FORMAT_GROUP |
                                 PERF_FORMAT_TOTAL_TIME_ENABLED |
                                 PERF_FORMAT_TOTAL_TIME_RUNNING;
        const long fd = syscall(SYS_perf_event_open, &attributes, 0, -1, leader,
                                PERF_FLAG_FD_CLOEXEC);
        return fd < 0 ? -errno : static_cast<int>(fd);
    }

    void close(int fd) override { ::close(fd); }

    void turn(int leader, bool on) override {
        // Not ioctl(), because its header defines macros such as CTRL
        syscall(SYS_ioctl, leader,
                on ? PERF_EVENT_IOC_ENABLE : PERF_EVENT_IOC_DISABLE, 0);
    }

    auto read(int leader, PerfReading& reading) -> bool override {
        // The number of events, two times and the values
        std::array<uint64_t, 3 + kEvents> data{};
        if (::read(leader, data.data(), sizeof(data)) <= 0) { return false; }
        reading.enabled = data[1];
        reading.running = data[2];
        std::copy(data.begin() + 3, data.end(), reading.values.begin());
        return true;
    }

    auto paranoid() -> std::optional<int> override {
        std::ifstream file("/proc/sys/kernel/perf_event_paranoid");
        int level = 0;
        if (!(file >> level)) { return std::nullopt; }
        return level;
    }

    auto knows_l3_events() -> bool override {
#if defined(__x86_64__) || defined(__i386__)
        __builtin_cpu_init();
        return __builtin_cpu_is("intel") && cache_size(3) > 0;
#else
        return false;
#endif
    }

    auto caches() -> std::string override {
        std::string text;
        for (int level = 1; level <= 3; level++) {
            const double size = static_cast<double>(cache_size(level)) / 1024;
            if (size <= 0) { continue; }
            text += fmt::format("{}L{} {:.3g} {}", text.empty() ? "" : ", ",
                                level, size < 1024 ? size : size / 1024,
                                size < 1024 ? "KB" : "MB");
        }
        return text;
    }

    auto other_threads_seconds() -> double override {
        const double all = processor_seconds(CLOCK_PROCESS_CPUTIME_ID);
        return all - processor_seconds(CLOCK_THREAD_CPUTIME_ID);
    }

  private:

    static auto type_of(Event event) -> uint32_t {
        const bool is_cache = event >= Event::L1_MISSES;
        return is_cache ? PERF_TYPE_HW_CACHE : PERF_TYPE_HARDWARE;
    }

    // Linux translates these general events for each processor
    static auto config_of(Event event) -> uint64_t {
        constexpr auto kL3 = PERF_COUNT_HW_CACHE_LL;
        constexpr auto kRead = PERF_COUNT_HW_CACHE_OP_READ;
        constexpr auto kWrite = PERF_COUNT_HW_CACHE_OP_WRITE;
        // What asks the L3 cache was not in the L2 cache
        constexpr auto kAll = PERF_COUNT_HW_CACHE_RESULT_ACCESS;
        constexpr auto kMiss = PERF_COUNT_HW_CACHE_RESULT_MISS;
        switch (event) {
            case Event::INSTRUCTIONS : return PERF_COUNT_HW_INSTRUCTIONS;
            case Event::CYCLES       : return PERF_COUNT_HW_CPU_CYCLES;
            case Event::BRANCH_MISSES: return PERF_COUNT_HW_BRANCH_MISSES;
            case Event::L1_MISSES:
                return cache(PERF_COUNT_HW_CACHE_L1D, kRead, kMiss);
            case Event::L2_READS : return cache(kL3, kRead, kAll);
            case Event::L2_WRITES: return cache(kL3, kWrite, kAll);
            case Event::L3_READS : return cache(kL3, kRead, kMiss);
            case Event::L3_WRITES: return cache(kL3, kWrite, kMiss);
        }
        return 0;
    }

    static constexpr auto cache(uint64_t id, uint64_t operation,
                                uint64_t result) -> uint64_t {
        return id | (operation << 8U) | (result << 16U);
    }

    // In bytes, 0 if it is unknown
    static auto cache_size([[maybe_unused]] int level) -> long {
#ifdef _SC_LEVEL3_CACHE_SIZE
        return std::max(0L, sysconf(level == 1   ? _SC_LEVEL1_DCACHE_SIZE
                                    : level == 2 ? _SC_LEVEL2_CACHE_SIZE
                                                 : _SC_LEVEL3_CACHE_SIZE));
#else
        return 0;
#endif
    }

    static auto processor_seconds(clockid_t clock) -> double {
        timespec time{};
        clock_gettime(clock, &time);
        return static_cast<double>(time.tv_sec) +
               static_cast<double>(time.tv_nsec) * 1e-9;
    }
};

using RealPerf = LinuxPerf;
#else
// Only Linux has these counters
class NoPerf : public PerfSystem {
  public:

    auto open(Event /*event*/, int /*leader*/) -> int override {
        return -ENOSYS;
    }

    void close(int /*fd*/) override {}

    void turn(int /*leader*/, bool /*on*/) override {}

    auto read(int /*leader*/, PerfReading& /*reading*/) -> bool override {
        return false;
    }

    auto paranoid() -> std::optional<int> override { return std::nullopt; }

    auto knows_l3_events() -> bool override { return false; }

    auto caches() -> std::string override { return ""; }

    auto other_threads_seconds() -> double override { return 0; }
};

using RealPerf = NoPerf;
#endif

// Two sets of counters, one with the reads and one with the writes of L2 and
// L3. All other events are in both. At most one set is on, because the
// processor would switch between them.
class Counters {
  public:

    // The difference of two readings, for each event
    using Values = std::array<double, kEvents>;

    explicit Counters(PerfSystem& system) : system_(system) {
        const int first = system.open(Event::INSTRUCTIONS, -1);
        if (first < 0) {
            messages_ = {"no counters: " + reason(-first)};
            return;
        }
        system.close(first);

        std::vector<const Column*> columns;
        std::string unsupported;
        for (const Column& column : kColumns) {
            if (is_supported(column)) {
                columns.push_back(&column);
            } else {
                add_name(unsupported, column.name);
            }
        }
        if (!unsupported.empty()) {
            messages_.push_back(unsupported +
                                ": not supported by this processor");
        }

        // Leaves out the last column until the rest fits
        std::string left_out;
        while (!open_sets(columns)) {
            if (columns.empty() || error_ != 0) {
                messages_ = {"no counters: " +
                             (error_ != 0 ? reason(error_)
                                          : "all are in use, for example by "
                                            "another program")};
                return;
            }
            const std::string name = columns.back()->name;
            left_out = name + (left_out.empty() ? "" : ", ") + left_out;
            columns.pop_back();
        }
        if (!left_out.empty()) {
            messages_.push_back(left_out +
                                ": not enough free counters, other programs or "
                                "kernel.nmi_watchdog may use them");
        }
    }

    ~Counters() { close_sets(); }

    Counters(const Counters&) = delete;
    Counters(Counters&&) = delete;
    auto operator=(const Counters&) -> Counters& = delete;
    auto operator=(Counters&&) -> Counters& = delete;

    [[nodiscard]] auto is_available() const -> bool {
        return !sets_[0].events.empty();
    }

    [[nodiscard]] auto messages() const -> const std::vector<std::string>& {
        return messages_;
    }

    [[nodiscard]] auto has(size_t set, Event event) const -> bool {
        const auto& events = sets_[set].events;
        return std::find(events.begin(), events.end(), event) != events.end();
    }

    // 0 for the reads, 1 for the writes
    void start(size_t set) {
        current_ = &sets_[set];
        system_.turn(current_->fds.front(), true);
    }

    void stop() { system_.turn(current_->fds.front(), false); }

    // Between start() and stop(), directly before and after a run. The run lies
    // between the second reading of one call and the first reading of the next
    // one. So the first reading before it has already brought the code and data
    // of the counting into the caches.
    void read() {
        before_ = ready_;
        others_before_ = others_after_;
        is_read_ = system_.read(current_->fds.front(), after_);
        others_after_ = system_.other_threads_seconds();
        is_read_ = system_.read(current_->fds.front(), ready_) && is_read_;
    }

    // What was counted between the last two calls of read(). Empty if the
    // counters did not run all of the time.
    [[nodiscard]] auto last() const -> std::optional<Values> {
        if (!is_read_ || !is_running(before_, after_)) { return std::nullopt; }
        Values values{};
        for (size_t i = 0; i < current_->events.size(); i++) {
            values[static_cast<size_t>(current_->events[i])] =
                static_cast<double>(after_.values[i] - before_.values[i]);
        }
        return values;
    }

    // Processor time of all other threads between the last two calls of read()
    [[nodiscard]] auto last_other_threads() const -> double {
        return others_after_ - others_before_;
    }

  private:

    struct Column {
        const char* name;
        Event read;  // in the first set
        Event write;
    };

    // The last ones are left out first
    static constexpr std::array<Column, 5> kColumns = {
        {{"per cycle", Event::CYCLES, Event::CYCLES},
         {"branch misses", Event::BRANCH_MISSES, Event::BRANCH_MISSES},
         {"L1 misses", Event::L1_MISSES, Event::L1_MISSES},
         {"L2 misses", Event::L2_READS, Event::L2_WRITES},
         {"L3 misses", Event::L3_READS, Event::L3_WRITES}}
    };

    struct Set {
        std::vector<Event> events;
        std::vector<int> fds;  // the first one is the leader
    };

    static void add_name(std::string& names, const std::string& name) {
        names += (names.empty() ? "" : ", ") + name;
    }

    [[nodiscard]] auto reason(int error) const -> std::string {
        if (error == EACCES || error == EPERM) {
            const auto level = system_.paranoid();
            if (level && *level > 2) {
                return "not allowed, kernel.perf_event_paranoid is " +
                       std::to_string(*level) + " and must be 2 or lower";
            }
        }
        if (error == ENOENT || error == ENODEV || error == EOPNOTSUPP) {
            return "this computer has none, for example because it is a "
                   "virtual machine";
        }
        return std::strerror(error);
    }

    // True if the counters ran all of the time between the two readings
    static auto is_running(const PerfReading& before,
                           const PerfReading& after) -> bool {
        const auto enabled =
            static_cast<double>(after.enabled - before.enabled);
        const auto running =
            static_cast<double>(after.running - before.running);
        return enabled > 0 && running >= 0.99 * enabled;
    }

    // Errors that have nothing to do with the processor
    static auto is_shortage(int error) -> bool {
        return error == EMFILE || error == ENFILE || error == ENOMEM;
    }

    // True if each event of the column works alone
    [[nodiscard]] auto is_supported(const Column& column) const -> bool {
        if (column.read != column.write && !system_.knows_l3_events()) {
            return false;
        }
        for (Event event : {column.read, column.write}) {
            const int fd = system_.open(event, -1);
            // With a shortage, opening the sets fails too, with the right
            // reason
            if (fd < 0 && !is_shortage(-fd)) { return false; }
            if (fd >= 0) { system_.close(fd); }
        }
        return true;
    }

    // Opens both sets, or nothing. Sets error_ if fewer columns do not help.
    auto open_sets(const std::vector<const Column*>& columns) -> bool {
        for (size_t i = 0; i < sets_.size(); i++) {
            std::vector<Event> events = {Event::INSTRUCTIONS};
            for (const Column* column : columns) {
                events.push_back(i == 0 ? column->read : column->write);
            }
            for (Event event : events) {
                auto& fds = sets_[i].fds;
                const int fd =
                    system_.open(event, fds.empty() ? -1 : fds.front());
                if (fd < 0) {
                    if (is_shortage(-fd)) { error_ = -fd; }
                    close_sets();
                    return false;
                }
                fds.push_back(fd);
                sets_[i].events.push_back(event);
            }
            if (!works(sets_[i])) {
                close_sets();
                return false;
            }
        }
        return true;
    }

    // Linux also accepts a set that can never run, because others already use
    // too many of the counters
    [[nodiscard]] auto works(const Set& set) const -> bool {
        PerfReading before;
        PerfReading after;
        system_.turn(set.fds.front(), true);
        const bool is_read = system_.read(set.fds.front(), before) &&
                             system_.read(set.fds.front(), after);
        system_.turn(set.fds.front(), false);
        return is_read && is_running(before, after);
    }

    void close_sets() {
        for (Set& set : sets_) {
            // The leader last
            for (size_t i = set.fds.size(); i-- > 0;) {
                system_.close(set.fds[i]);
            }
            set = {};
        }
    }

    PerfSystem& system_;
    std::array<Set, 2> sets_;
    std::vector<std::string> messages_;
    int error_ = 0;

    Set* current_ = nullptr;
    // The run between the last two calls of read()
    PerfReading before_;
    PerfReading after_;
    double others_before_ = 0;
    double others_after_ = 0;
    PerfReading ready_;  // the start of the next run
    bool is_read_ = false;
};

}  // namespace benchmark_detail
