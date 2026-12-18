/*
 * ScopeTimer - lightweight C++20 scope timing utility
 * Copyright (C) 2025 Steve Clarke <stephenlclarke@mac.com> https://xyzzy.tools
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * In accordance with section 13 of the AGPL, if you modify this program,
 * your modified version must prominently offer all users interacting with it
 * remotely through a computer network an opportunity to receive the source
 * code of your version.
 */

// The unit suite exercises the debug-only implementation, including private
// helpers exposed to the friend test class, in every CMake build configuration.
#ifdef NDEBUG
#undef NDEBUG
#endif

#include "ScopeTimer.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <future>
#include <latch>
#include <optional>
#include <thread>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <cerrno>
#include <fcntl.h>

using namespace std::chrono_literals;

// All unit tests are now methods of a class that can be declared as a
// friend inside ScopeTimer.hpp (e.g., `friend class ScopeTimer_TestFriend;`).
// We DO NOT modify ScopeTimer.hpp here.
namespace xyzzy { namespace scopetimer {

static_assert(sizeof(detail::HotPathTimer) < sizeof(ScopeTimer));
static_assert(!std::is_copy_constructible_v<ScopeTimer>);
static_assert(!std::is_copy_assignable_v<ScopeTimer>);
static_assert(!std::is_move_constructible_v<ScopeTimer>);
static_assert(!std::is_move_assignable_v<ScopeTimer>);

// Deliberately destroyed after the atexit handler registered by buffered or
// async modes. Child probes below exercise static-lifetime teardown ordering.
static ScopeTimer staticLifetimeTimer("tests:static:lifetime", "tests:static:lifetime");

class ScopeTimer_TestFriend {
public:
    // Entry point that runs the whole suite and returns the number of failures.
    static int run_all(int argc, char** argv) {
        init_exe_path(argc, argv);
        if (int rc = child_probe_main_if_requested(); rc >= 0) return rc;
        if (!initialize_test_log_directory()) {
            std::fprintf(stderr, "FAIL: unable to create isolated test log directory\n");
            return 1;
        }
        configure_test_environment();

        test_is_disabled_env_non_disabled_branch();
        test_simple_scope();
        test_nested_scopes();
        test_conditional_timer();
        test_temporary_and_array_labels();
        test_late_thread_local_logging();
        test_async_large_threshold_delivery();
        test_async_backpressure_preserves_records();
        test_public_flush_and_drop_counts();
        test_async_transfers_buffer_ownership();
        test_default_sink_rejects_fifo();
        test_conditional_timer_spans_scope();
        test_parse_elapsed_millis_invalid_inputs();
        test_read_elapsed_millis_missing_file();
        test_child_probe_unknown_mode();
        test_init_exe_path_default_path();
        test_labelarg_temporary_string();
        test_labelarg_literal_and_pointer_variants();
        test_label_array_lifetime_is_owned();
        test_labeldata_manual_empty_view();
        test_labelarg_empty_literal_to_labeldata();
        test_labeldata_constructor_default_view();
        test_labelarg_owned_to_labeldata();
        test_log_directory_caching();
        test_public_log_sink_captures_output();
        test_public_log_sink_default_flush_is_noop();
        test_public_log_sink_supports_buffered_mode();
        test_public_log_sink_supports_async_mode();
        test_public_log_sink_supports_zero_flush_thresholds();
        test_memory_sink_captures_output();
        test_memory_sink_output_is_plain_text();
        test_memory_sink_without_flush();
        test_custom_sink_reentrancy_is_safe();
        test_custom_sink_configuration_is_quiescent();
        test_custom_sink_flush_reentrancy_is_safe();
        test_long_log_line_truncates_but_still_emits();
        test_summarize_script_handles_nanos();
        test_default_sink_write_short_circuits();
        test_ensure_log_fd_reuses_existing_handle();
        test_default_sink_write_handles_closed_fd();
        test_label_storage_uses_local_buffer();
        test_labelarg_pointer_copies_input();
        test_threadlocal_format_buffers_reused();
        test_scope_timer_string_view_ctor();
        test_scope_timer_literal_ctor_borrows_label();
        test_scope_timer_copies_dynamic_where();
        test_looped_work();
        test_threaded();
        test_env_format_variants();
        test_env_format_unset_and_empty();
        test_empty_label();
        test_seconds_format_branch();
        test_boolean_setting_normalization_branches();
        test_thread_buffered_sink_flushes_on_size_threshold();
        test_thread_buffered_sink_defers_target_flush_until_disable();
        test_thread_buffered_sink_flushes_on_disable();
        test_thread_buffered_sink_flushes_on_thread_exit();
        test_thread_buffer_registry_does_not_accumulate_dead_entries();
        test_sink_flush_size_is_bounded();
        test_async_sink_flushes_on_disable();
        test_async_sink_flush_calls_custom_sink();
        test_async_sink_worker_can_restart_after_self_shutdown();
        test_async_sink_reconfiguration_keeps_worker_running();
        test_custom_sink_reconfiguration_is_synchronized();
        test_hot_path_timer_emits_compact_line();
        test_performance_overhead();
        test_fmt_auto_seconds_branch();
        test_fmt_auto_nanos_branch();
        test_buffer_append_helpers_cover_edge_cases();
        test_reserved_buffer_helpers_cover_large_thread_ids();
        test_format_elapsed_impl_covers_small_buffer_failures();
        test_fmt_nanos_handles_truncation_and_zero_buffer();
        test_log_line_builders_handle_zero_buffers();
        test_sink_write_helpers_ignore_empty_payloads();
        test_conditional_timer_direct_true_branch();
        test_default_sink_skips_custom_flush_bookkeeping();
        test_flush_active_sink_covers_all_sink_kinds();
        test_default_sink_write_batches_cover_error_and_chunking_paths();
        test_finalize_snprintf_result_branches();
        test_disabled_via_env_child_process();
        test_hot_path_disabled_via_env_child_process();
        test_thread_buffered_sink_flushes_on_process_exit();
        test_async_sink_flushes_on_process_exit();
        test_walltime_disable_omits_timestamps();
        test_disabled_case_insensitivity_child_process();
        test_bad_env_values_child_process();
        test_flushN_variants_child_process();
        test_direct_sink_flush_counter_cadence_child_process();
        test_logdir_edge_cases_child_process();
        test_logfile_null_branch();
        test_logfile_failure_cache_branch();
        test_default_sink_rejects_symlink_logfile();
        test_default_sink_rejects_hard_linked_logfile();
        test_static_lifetime_child_probes();
        test_log_fd_has_cloexec();

        const int failures = s_failures;
        if (failures == 0) {
            std::fprintf(stdout, "All ScopeTimer tests passed.\n");
        }
        cleanup_test_log_directory();
        return failures;
    }

private:
    static bool labelUsesLocalBufferForTests(const ScopeTimer& timer) noexcept {
        return timer.label_.data() == timer.labelBuffer_.data();
    }

    static bool labelUsesBorrowedStorageForTests(const ScopeTimer& timer) noexcept {
        const bool usesHeap = !timer.labelHeapStorage_.empty()
            && timer.label_.data() == timer.labelHeapStorage_.data();
        return !labelUsesLocalBufferForTests(timer) && !usesHeap;
    }

    // ------------------ tiny test harness ------------------
    static inline void expect(bool cond, const char* msg) {
        if (!cond) {
            std::fprintf(stderr, "FAIL: %s\n", msg);
            ++s_failures;
        } else {
            std::fprintf(stdout, "OK  : %s\n", msg);
        }
    }

    static inline void busyFor(std::chrono::microseconds us) {
        std::this_thread::sleep_for(us);
    }

    template <typename Fn>
    static std::chrono::nanoseconds measureLoopDuration(int iterations, Fn&& fn) {
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < iterations; ++i) {
            fn();
        }
        return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start);
    }

    static void verifyLabelResult(
        const char* scenario,
        std::string_view expected,
        bool expectLocal,
        bool expectBorrowed,
        ::xyzzy::scopetimer::detail::LabelArg arg
    ) {
        verifyLabelDataResult(scenario, expected, expectLocal, expectBorrowed, std::move(arg).toLabelData());
    }

    static void verifyLabelDataResult(
        const char* scenario,
        std::string_view expected,
        bool expectLocal,
        bool expectBorrowed,
        ::xyzzy::scopetimer::detail::LabelData data
    ) {
        ::xyzzy::scopetimer::ScopeTimer timer("tests:label:probe", std::move(data));
        bool local = labelUsesLocalBufferForTests(timer);
        bool borrowed = labelUsesBorrowedStorageForTests(timer);
        std::string ownMsg = std::string(scenario) + " (local buffer)";
        expect(local == expectLocal, ownMsg.c_str());
        std::string borrowedMsg = std::string(scenario) + " (borrowed)";
        expect(borrowed == expectBorrowed, borrowedMsg.c_str());
        std::string txtMsg = std::string(scenario) + " (text)";
        expect(timer.label_ == expected, txtMsg.c_str());
        timer.disabled_ = true; // avoid destructor logging so tests stay quiet
    }

    static inline std::string& sinkCaptureBuffer() {
        static std::string buf;
        return buf;
    }

    static inline std::size_t& sinkFlushCount() {
        static std::size_t count = 0U;
        return count;
    }

    static void testSinkWrite(const char* data, std::size_t len) noexcept {
        sinkCaptureBuffer().append(data, len);
    }

    static void testSinkFlush() noexcept {
        ++sinkFlushCount();
    }

    class CapturingLogSink final : public ::xyzzy::scopetimer::ScopeTimer::LogSink {
    public:
        void write(const char* data, std::size_t len) noexcept override {
            ScopeTimer_TestFriend::testSinkWrite(data, len);
        }

        void flush() noexcept override {
            ScopeTimer_TestFriend::testSinkFlush();
        }
    };

    class WriteOnlyLogSink final : public ::xyzzy::scopetimer::ScopeTimer::LogSink {
    public:
        void write(const char* data, std::size_t len) noexcept override {
            ScopeTimer_TestFriend::testSinkWrite(data, len);
        }
    };

    class AtomicLogSink final : public ::xyzzy::scopetimer::ScopeTimer::LogSink {
    public:
        void write(const char*, std::size_t) noexcept override {
            writes.fetch_add(1U, std::memory_order_relaxed);
        }

        void flush() noexcept override {
            flushes.fetch_add(1U, std::memory_order_relaxed);
        }

        std::atomic<std::size_t> writes{0U};
        std::atomic<std::size_t> flushes{0U};
    };

    static double parseElapsedMillis(const std::string& line) {
        const std::string needle = "elapsed=";
        const auto pos = line.find(needle);
        if (pos == std::string::npos) {
            return -1.0;
        }
        const auto valuePos = pos + needle.size();
        const auto endPos = line.find_first_of(" \t\r\n", valuePos);
        const std::string token = line.substr(valuePos, endPos == std::string::npos ? std::string::npos : endPos - valuePos);

        if (token.size() < 2 || token.substr(token.size() - 2) != "ms") {
            return -1.0;
        }

        std::string numeric = token.substr(0, token.size() - 2);
        char* endPtr = nullptr;
        const double value = std::strtod(numeric.c_str(), &endPtr);
        if (!endPtr || *endPtr != '\0') {
            return -1.0;
        }
        return value;
    }

    static double readElapsedMillisFromLog(const std::string& path, const std::string& label) {
        std::ifstream in(path);
        if (!in) {
            return -1.0;
        }
        std::string line;
        double latest = -1.0;
        while (std::getline(in, line)) {
            if (line.find(label) != std::string::npos) {
                const double candidate = parseElapsedMillis(line);
                if (candidate >= 0.0) {
                    latest = candidate;
                }
            }
        }
        return latest;
    }

    static std::string shellEscape(const std::string& s) {
        std::string out = "'";
        for (char c : s) {
            if (c == '\'') { out += "'\\''"; } else { out += c; }
        }
        out += "'";
        return out;
    }

    static std::string runShellCommandCapture(const std::string& cmd) {
        std::string output;
        FILE* pipe = ::popen(cmd.c_str(), "r");
        if (!pipe) {
            return output;
        }

        char buffer[256];
        while (::fgets(buffer, sizeof(buffer), pipe)) {
            output += buffer;
        }
        (void)::pclose(pipe);
        return output;
    }

    // ------------------ individual tests ------------------
    static void test_is_disabled_env_non_disabled_branch() {
        ::setenv("SCOPE_TIMER", "maybe", 1);
        bool disabled = ScopeTimer::isDisabled();
        expect(!disabled, "isDisabled returns false for unrecognized env value");
        ::unsetenv("SCOPE_TIMER");
    }

    static void test_simple_scope() {
        // These log assertions hit the real filesystem because ScopeTimer's contract is to
        // append plain-text entries; parsing the actual log exercises the same path end users get.
        const std::string& logDir = s_test_log_directory;
        const std::string logPath = logDir + "/ScopeTimer.log";
        std::remove(logPath.c_str());
        ::setenv("SCOPE_TIMER_DIR", logDir.c_str(), 1);
        ::setenv("SCOPE_TIMER_FLUSH_N", "1", 1);
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(logDir);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        {
            SCOPE_TIMER("tests:simple_scope");
            busyFor(2000us);
        }

        double elapsedMs = readElapsedMillisFromLog(logPath, "tests:simple_scope");
        expect(elapsedMs >= 2.0, "simple scope emitted log entry with elapsed >= 2ms");
        std::remove(logPath.c_str());
    }

    static void test_nested_scopes() {
        SCOPE_TIMER("tests:nested:outer");
        busyFor(10us);
        {
            SCOPE_TIMER("tests:nested:inner1");
            busyFor(15us);
        }
        {
            SCOPE_TIMER("tests:nested:inner2");
            busyFor(20us);
        }
        expect(true, "nested scopes executed");
    }

    static void test_temporary_and_array_labels() {
        sinkCaptureBuffer().clear();
        ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        { SCOPE_TIMER_IF(true, std::string(200, 'x').c_str()); }
        { SCOPE_TIMER_IF(true, std::string_view(std::string(200, 'y'))); }
        const char* timer = "user-label-name";
        { SCOPE_TIMER(timer); SCOPE_TIMER_IF(true, timer); SCOPE_TIMER_HOT_PATH(timer); }
        char label[64] = "hello";
        { SCOPE_TIMER(label); }
        { ScopeTimer arrayTimer("array", label); }
        { SCOPE_TIMER_HOT_PATH(label); }
        const char unterminated[] = {'a', 'b', 'c'};
        { SCOPE_TIMER(unterminated); }
        int evaluated = 0;
        { SCOPE_TIMER_IF(false, (++evaluated, "unused")); }
        ScopeTimer::resetLogSink();
        const auto& output = sinkCaptureBuffer();
        expect(output.find(std::string(200, 'x')) != std::string::npos,
               "conditional timer owns temporary c_str label before factory returns");
        expect(output.find(std::string(200, 'y')) != std::string::npos,
               "conditional timer owns temporary string_view label before factory returns");
        expect(output.find('\0') == std::string::npos && output.find("[hello]") != std::string::npos,
               "array labels stop at the first NUL in macros and constructors");
        expect(output.find("[abc]") != std::string::npos,
               "unterminated arrays use their full bounded length");
        expect(evaluated == 0, "false conditions do not evaluate label expressions");
    }

    static void test_late_thread_local_logging() {
        struct AtExit {
            ~AtExit() { SCOPE_TIMER("late-thread-local"); }
        };
        for (const bool async : {false, true}) {
            sinkCaptureBuffer().clear();
            ScopeTimer::setLogSinkForTests(&testSinkWrite);
            if (async) ScopeTimer::enableAsyncSink();
            else ScopeTimer::enableThreadBufferedSink();
            const auto before = ScopeTimer::droppedRecords();
            std::thread([] {
                thread_local AtExit atExit;
                (void)atExit;
                SCOPE_TIMER("before-thread-exit");
            }).join();
            ScopeTimer::disableThreadBufferedSink();
            ScopeTimer::resetLogSink();
            expect(sinkCaptureBuffer().find("before-thread-exit") != std::string::npos,
                   "thread teardown flushes buffered records");
            expect(sinkCaptureBuffer().find("late-thread-local") == std::string::npos,
                   "late thread-local destructors never reuse a destroyed buffer");
            expect(ScopeTimer::droppedRecords() == before + 1U,
                   "late thread-local record is counted as dropped");
        }
    }

    static void test_async_large_threshold_delivery() {
        for (const std::size_t threshold : {16U * 1024U * 1024U, 32U * 1024U * 1024U, 64U * 1024U * 1024U}) {
            std::size_t received = 0;
            ScopeTimer::setLogSinkForTests([&received](const char*, std::size_t len) { received += len; });
            ScopeTimer::enableAsyncSink(threshold);
            const auto before = ScopeTimer::droppedRecords();
            // One full queue-budget batch followed by a partial tail. Drain
            // between them so this tests size handling, not overload policy.
            const std::string record(511U, 'x');
            for (int i = 0; i < 33000; ++i) {
                ScopeTimer::threadBufferedSinkWrite(record.data(), record.size());
                if (i == 32830) ScopeTimer::flush();
            }
            ScopeTimer::disableAsyncSink();
            ScopeTimer::resetLogSink();
            expect(received == 33000U * record.size(), "large async thresholds deliver every byte");
            expect(ScopeTimer::droppedRecords() == before, "large threshold alone does not drop records");
        }
    }

    static void test_async_backpressure_preserves_records() {
        std::latch writerEntered(1);
        std::latch releaseWriter(1);
        std::size_t received = 0U;
        ScopeTimer::setLogSinkForTests([&](const char*, std::size_t len) {
            if (received == 0U) {
                writerEntered.count_down();
                releaseWriter.wait();
            }
            received += len;
        });
        ScopeTimer::enableAsyncSinkWithBackpressure();
        const auto before = ScopeTimer::droppedRecords();
        ScopeTimer::asyncSinkWrite("a", 1U);
        writerEntered.wait();

        const auto budget = ScopeTimer::MaxAsyncSinkQueuedBytes;
        std::vector<char> queued(budget, 'b');
        ScopeTimer::enqueueAsyncSinkBatch({std::move(queued), budget});
        auto producer = std::async(std::launch::async, [] {
            ScopeTimer::asyncSinkWrite("c", 1U);
        });
        const auto status = producer.wait_for(50ms);
        releaseWriter.count_down();
        producer.get();
        ScopeTimer::disableAsyncSink();
        ScopeTimer::resetLogSink();

        expect(status == std::future_status::timeout, "async producer waits when the queue is full");
        expect(received == budget + 2U, "async producer delivers its record when queue space opens");
        expect(ScopeTimer::droppedRecords() == before, "async backpressure avoids queue-capacity drops");
    }

    static void test_public_flush_and_drop_counts() {
        for (const bool async : {false, true}) {
            sinkCaptureBuffer().clear();
            ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
            if (async) ScopeTimer::enableAsyncSink();
            else ScopeTimer::enableThreadBufferedSink();
            { SCOPE_TIMER("explicit-flush"); }
            ScopeTimer::flush();
            expect(sinkCaptureBuffer().find("explicit-flush") != std::string::npos,
                   "public flush delivers sparse buffered and async records");
            ScopeTimer::disableThreadBufferedSink();
            ScopeTimer::resetLogSink();
        }
        const auto failedWrites = ScopeTimer::droppedRecords();
        ScopeTimer::writeFdBestEffort(-1, "failed\n", 7U);
        std::vector<ScopeTimer::AsyncSinkBatch> batches;
        batches.push_back({{'f', '\n'}, 2U});
        ScopeTimer::closeLogFdForTests();
        ScopeTimer::resetLogDirectoryForTests(s_test_log_directory + "/missing");
        ScopeTimer::defaultSinkWriteBatches(batches);
        ScopeTimer::defaultSinkWrite("failed-open\n", 12U);
        ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
        expect(ScopeTimer::droppedRecords() == failedWrites + 3U,
               "file open and write failures count undelivered records");
        const auto before = ScopeTimer::droppedRecords();
        // No worker: submission must fail observably.
        ScopeTimer::asyncSinkWrite("first\nsecond\n", 13U);
        expect(ScopeTimer::droppedRecords() == before + 2U,
               "failed async submission counts every dropped record");
    }

    static void test_async_transfers_buffer_ownership() {
        const char* expected = nullptr;
        bool sameStorage = false;
        ScopeTimer::setLogSinkForTests([&](const char* data, std::size_t len) {
            sameStorage = data == expected && std::string_view(data, len) == "transferred\n";
        });
        ScopeTimer::enableAsyncSink(1024U);
        ScopeTimer::threadBufferedSinkWrite("transferred\n", 12U);
        expected = ScopeTimer::threadLocalBuffer()->data.data();
        ScopeTimer::flush();
        expect(sameStorage, "async worker receives ownership of the original thread buffer");
        ScopeTimer::disableAsyncSink();
        ScopeTimer::resetLogSink();
    }

    static void test_default_sink_rejects_fifo() {
        const std::string path = s_test_log_directory + "/blocked.fifo";
        expect(::mkfifo(path.c_str(), 0600) == 0, "FIFO fixture created");
        // A regression must fail promptly instead of hanging the test suite.
        const int rc = run_child_with_env({{"SCOPETIMER_PROBE", "fifo"}, {"SCOPETIMER_FIFO_PATH", path}});
        expect(rc == 0, "default file open rejects FIFOs without waiting for a reader");
        ::unlink(path.c_str());
    }

    static void test_conditional_timer() {
        SCOPE_TIMER_IF(true, "tests:conditional:on");
        busyFor(5us);
        SCOPE_TIMER_IF(false, "tests:conditional:off");
        busyFor(5us);
        SCOPE_TIMER_IF(true);
        busyFor(5us);
        expect(true, "conditional timer executed");
    }

    static void test_conditional_timer_spans_scope() {
        auto runScenario = [](bool forceFallbackOnly) {
            char templ[] = "/tmp/scopetimer_ifXXXXXX";
            char* dir = ::mkdtemp(templ);
            std::string tmpdir;
            bool cleanupDir = false;

            if (forceFallbackOnly && dir) {
                ::rmdir(dir);
                dir = nullptr;
            }

            if (dir) {
                tmpdir = dir;
                cleanupDir = true;
            } else {
                tmpdir = "/tmp/scopetimer_if_fallback_" + std::to_string(::getpid());
                if (::mkdir(tmpdir.c_str(), 0700) == 0) {
                    cleanupDir = true;
                } else if (errno == EEXIST) {
                    cleanupDir = false;
                } else {
                    tmpdir = "/tmp";
                    cleanupDir = false;
                }
            }

            if (forceFallbackOnly) {
                if (cleanupDir && tmpdir != "/tmp") {
                    ::rmdir(tmpdir.c_str());
                }
                return;
            }

            const std::string logfile = tmpdir + "/ScopeTimer.log";
            std::remove(logfile.c_str());

            int rc = run_child_with_env({
                {"SCOPETIMER_PROBE", "if_scope"},
                {"SCOPE_TIMER_DIR", tmpdir},
                {"SCOPE_TIMER_FORMAT", "MILLIS"},
                {"SCOPE_TIMER_FLUSH_N", "1"}
            });
            expect(rc == 0, "child process for conditional timer probe exited cleanly");

            const double elapsedMs = readElapsedMillisFromLog(logfile, "tests:conditional:lifetime");
            expect(elapsedMs >= 5.0, "SCOPE_TIMER_IF spans enclosing scope");

            std::remove(logfile.c_str());
            if (cleanupDir && tmpdir != "/tmp") {
                ::rmdir(tmpdir.c_str());
            }
        };

        runScenario(true);
        runScenario(false);
    }

    static void test_labeldata_manual_empty_view() {
        ::xyzzy::scopetimer::detail::LabelData data;
        data.view = std::string_view{};
        ::xyzzy::scopetimer::ScopeTimer timer("tests:labeldata:empty", std::move(data));
        expect(timer.label_ == std::string_view("ScopeTimer"), "LabelData empty view defaults to ScopeTimer");
        expect(timer.labelHeapStorage_.empty(), "LabelData empty view does not allocate storage");
        timer.disabled_ = true;
    }

    static void test_labelarg_empty_literal_to_labeldata() {
        ::xyzzy::scopetimer::detail::LabelArg arg{""};
        auto data = std::move(arg).toLabelData();
        expect(data.view == std::string_view("ScopeTimer"), "LabelArg empty literal defaults to ScopeTimer");
        expect(data.storage.empty(), "LabelArg empty literal does not allocate storage");
    }

    static void test_labeldata_constructor_default_view() {
        ::xyzzy::scopetimer::detail::LabelData data(std::string_view{});
        expect(data.view == std::string_view("ScopeTimer"), "LabelData ctor defaults empty inputs to ScopeTimer");
        expect(data.storage.empty(), "LabelData ctor leaves storage empty when no ownership provided");
    }

    static void test_labelarg_owned_to_labeldata() {
        std::string ownedSource = "tests:label:owned";
        ::xyzzy::scopetimer::detail::LabelArg arg{std::move(ownedSource)};
        auto data = std::move(arg).toLabelData();
        expect(data.storage == "tests:label:owned", "LabelArg owned string moves storage");
        expect(data.view == data.storage, "LabelArg owned string view references storage");
    }

    static void test_log_directory_caching() {
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests("/tmp/cached_dir");
        const std::string& first = ::xyzzy::scopetimer::ScopeTimer::logDirectory();
        expect(first == "/tmp/cached_dir/", "logDirectory uses test override with trailing slash");

        ::setenv("SCOPE_TIMER_DIR", "/tmp/ignored_change", 1);
        const std::string& second = ::xyzzy::scopetimer::ScopeTimer::logDirectory();
        expect(&first == &second, "logDirectory returns same cached reference after override");
        expect(second == "/tmp/cached_dir/", "logDirectory ignores env changes after override");

        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests("/tmp/cached_dir\\");
        expect(
            ::xyzzy::scopetimer::ScopeTimer::logDirectory() == "/tmp/cached_dir\\/",
            "POSIX log directories retain a trailing backslash as a normal path character"
        );

        ::unsetenv("SCOPE_TIMER_DIR");
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests();
    }

    static void test_threadlocal_format_buffers_reused() {
        const char* first = ::xyzzy::scopetimer::ScopeTimer::endBufferAddressForTests();
        const char* second = ::xyzzy::scopetimer::ScopeTimer::endBufferAddressForTests();
        expect(first == second, "thread-local format buffers reuse the same memory per thread");
    }

    static void test_memory_sink_captures_output() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        {
            SCOPE_TIMER("tests:memory_sink");
            busyFor(150us);
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        expect(sinkCaptureBuffer().find("tests:memory_sink") != std::string::npos,
               "custom log sink captured scope output");
    }

    static void test_memory_sink_output_is_plain_text() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        {
            SCOPE_TIMER("tests:memory_sink_plain_text");
            busyFor(50us);
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        expect(sinkCaptureBuffer().find('\0') == std::string::npos,
               "custom log sink output has no embedded NUL bytes");
    }

    static void test_memory_sink_without_flush() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, nullptr);
        {
            SCOPE_TIMER("tests:memory_sink_no_flush");
            busyFor(50us);
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        expect(sinkCaptureBuffer().find("tests:memory_sink_no_flush") != std::string::npos,
               "custom log sink without flush still captures output");
    }

    static void test_custom_sink_reentrancy_is_safe() {
        std::size_t writeCount = 0U;
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(
            [&writeCount](const char*, std::size_t) {
                ++writeCount;
                SCOPE_TIMER("tests:custom_sink:nested");
            },
            {}
        );
        {
            SCOPE_TIMER("tests:custom_sink:outer");
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);

        expect(writeCount == 1U,
               "custom sink callbacks can create nested timers without deadlocking or recursing");

        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(
            [](const char*, std::size_t) { throw std::runtime_error("test callback failure"); },
            {}
        );
        {
            SCOPE_TIMER("tests:custom_sink:throwing");
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        expect(true, "throwing custom sink callbacks do not terminate ScopeTimer users");

    }

    static void test_custom_sink_configuration_is_quiescent() {
        std::size_t activeWriteCount = 0U;
        std::size_t replacementWriteCount = 0U;
        CapturingLogSink replacementSink;
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(
            [&activeWriteCount, &replacementWriteCount, &replacementSink](const char*, std::size_t) {
                ++activeWriteCount;
                ::xyzzy::scopetimer::ScopeTimer::enableThreadBufferedSink();
                ::xyzzy::scopetimer::ScopeTimer::disableThreadBufferedSink();
                ::xyzzy::scopetimer::ScopeTimer::enableAsyncSink();
                ::xyzzy::scopetimer::ScopeTimer::setLogSink(replacementSink);
                ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(
                    [&replacementWriteCount](const char*, std::size_t) {
                        ++replacementWriteCount;
                    },
                    {}
                );
            },
            {}
        );
        {
            SCOPE_TIMER("tests:custom_sink:configuration");
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);

        expect(activeWriteCount == 1U,
               "custom sink configuration attempts leave the active callback intact");
        expect(replacementWriteCount == 0U,
               "custom sink configuration is deferred until the callback has returned");
    }

    static void test_custom_sink_flush_reentrancy_is_safe() {
        std::size_t flushCount = 0U;
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(
            {},
            [&flushCount] {
                ++flushCount;
                ::xyzzy::scopetimer::ScopeTimer::flushActiveSink(
                    ::xyzzy::scopetimer::ScopeTimer::ActiveSink::Custom
                );
            }
        );
        ::xyzzy::scopetimer::ScopeTimer::flushActiveSink(
            ::xyzzy::scopetimer::ScopeTimer::ActiveSink::Custom
        );
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);

        expect(flushCount == 1U,
               "custom sink flush callbacks cannot recurse into themselves");
    }

    static void test_public_log_sink_captures_output() {
        sinkCaptureBuffer().clear();
        CapturingLogSink sink;
        ::xyzzy::scopetimer::ScopeTimer::setLogSink(sink);
        {
            SCOPE_TIMER("tests:public_sink");
            busyFor(50us);
        }
        ::xyzzy::scopetimer::ScopeTimer::resetLogSink();
        expect(sinkCaptureBuffer().find("tests:public_sink") != std::string::npos,
               "public log sink captured scope output");
    }

    static void test_public_log_sink_default_flush_is_noop() {
        sinkCaptureBuffer().clear();
        sinkFlushCount() = 0U;
        WriteOnlyLogSink sink;
        ::xyzzy::scopetimer::ScopeTimer::setLogSink(sink);
        ::xyzzy::scopetimer::ScopeTimer::writeToActiveSink(
            ::xyzzy::scopetimer::ScopeTimer::ActiveSink::Custom,
            "x",
            1U
        );
        ::xyzzy::scopetimer::ScopeTimer::flushActiveSink(
            ::xyzzy::scopetimer::ScopeTimer::ActiveSink::Custom
        );
        ::xyzzy::scopetimer::ScopeTimer::resetLogSink();

        expect(sinkCaptureBuffer() == "x", "public write-only log sink records data");
        expect(sinkFlushCount() == 0U, "public log sink default flush is a no-op");
    }

    static void test_public_log_sink_supports_buffered_mode() {
        sinkCaptureBuffer().clear();
        CapturingLogSink sink;
        ::xyzzy::scopetimer::ScopeTimer::setLogSink(sink);
        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(64U * 1024U);
        {
            SCOPE_TIMER("tests:public_sink:buffered");
            busyFor(50us);
        }
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
        ::xyzzy::scopetimer::ScopeTimer::resetLogSink();
        expect(sinkCaptureBuffer().find("tests:public_sink:buffered") != std::string::npos,
               "public log sink receives thread-buffered output");
    }

    static void test_public_log_sink_supports_async_mode() {
        sinkCaptureBuffer().clear();
        CapturingLogSink sink;
        ::xyzzy::scopetimer::ScopeTimer::setLogSink(sink);
        SCOPE_TIMER_ENABLE_ASYNC_SINK(4096U);
        {
            SCOPE_TIMER("tests:public_sink:async");
            busyFor(50us);
        }
        SCOPE_TIMER_DISABLE_ASYNC_SINK();
        ::xyzzy::scopetimer::ScopeTimer::resetLogSink();
        expect(sinkCaptureBuffer().find("tests:public_sink:async") != std::string::npos,
               "public log sink receives async output");
    }

    static void test_public_log_sink_supports_zero_flush_thresholds() {
        sinkCaptureBuffer().clear();
        CapturingLogSink sink;
        ::xyzzy::scopetimer::ScopeTimer::setLogSink(sink);

        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(0U);
        {
            SCOPE_TIMER("tests:public_sink:buffered_zero");
            busyFor(25us);
        }
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();

        SCOPE_TIMER_ENABLE_ASYNC_SINK(0U);
        {
            SCOPE_TIMER("tests:public_sink:async_zero");
            busyFor(25us);
        }
        SCOPE_TIMER_DISABLE_ASYNC_SINK();
        ::xyzzy::scopetimer::ScopeTimer::resetLogSink();

        expect(sinkCaptureBuffer().find("tests:public_sink:buffered_zero") != std::string::npos,
               "thread-buffered sink accepts zero flush threshold by using the default");
        expect(sinkCaptureBuffer().find("tests:public_sink:async_zero") != std::string::npos,
               "async sink accepts zero flush threshold by using the default");
    }

    static void test_long_log_line_truncates_but_still_emits() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        const std::string longLabel(700, 'L');
        for (int i = 0; i < 2; ++i) {
            ::xyzzy::scopetimer::ScopeTimer timer("tests:long_label_scope", longLabel);
            busyFor(20us);
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);

        expect(!sinkCaptureBuffer().empty(), "overlong log line still emits output");
        expect(sinkCaptureBuffer().find(std::string(32, 'L')) != std::string::npos,
               "overlong log line preserves the leading label prefix");
        expect(sinkCaptureBuffer().find('\0') == std::string::npos,
               "overlong log line remains plain text");
        expect(sinkCaptureBuffer().find("elapsed=") != std::string::npos,
               "overlong log line retains elapsed timing data");
        expect(sinkCaptureBuffer().back() == '\n',
               "overlong log line retains its terminating newline");
        expect(std::count(sinkCaptureBuffer().begin(), sinkCaptureBuffer().end(), '\n') == 2,
               "consecutive overlong log lines remain separate records");
    }

    static void test_summarize_script_handles_nanos() {
        const std::string script = std::string(SCOPETIMER_SOURCE_DIR) + "/scripts/summarize_scope_times.sh";
        const std::string cmd =
            "printf '%s\\n' '[ScopeTimer] fn | elapsed=500ns' | " + shellEscape(script);
        const std::string output = runShellCommandCapture(cmd);

        expect(output.find("count=1") != std::string::npos,
               "summarize_scope_times.sh counts nanosecond entries");
        expect(output.find("500ns") != std::string::npos,
               "summarize_scope_times.sh preserves nanosecond formatting");

        const std::string hotPathCmd =
            "printf '%s\\n' '[tests:hot] elapsed=750ns' | " + shellEscape(script);
        const std::string hotPathOutput = runShellCommandCapture(hotPathCmd);
        expect(hotPathOutput.find("count=1") != std::string::npos
               && hotPathOutput.find("750ns") != std::string::npos,
               "summarize_scope_times.sh includes hot-path records");
    }

    static void test_default_sink_write_short_circuits() {
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr); // ensure default sink active
        ::xyzzy::scopetimer::ScopeTimer::defaultSinkWrite("ignored", 0);

        std::string bogus = "/tmp/scopetimer_default_sink_" + std::to_string(::getpid());
        ::setenv("SCOPE_TIMER_DIR", bogus.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(bogus);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        ::xyzzy::scopetimer::ScopeTimer::defaultSinkWrite("abc", 3);
        expect(::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests() == -1,
               "default sink write leaves fd closed when directory invalid");

        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
    }

    static void test_ensure_log_fd_reuses_existing_handle() {
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        bool opened = ::xyzzy::scopetimer::ScopeTimer::ensureLogFdOpen();
        expect(opened, "ensureLogFdOpen opens fd for valid directory");
        int fd = ::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests();
        expect(fd >= 0, "default sink exposes opened fd");

        bool reused = ::xyzzy::scopetimer::ScopeTimer::ensureLogFdOpen();
        expect(reused, "ensureLogFdOpen returns true when fd already open");
        expect(::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests() == fd,
               "ensureLogFdOpen leaves existing fd untouched");

        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
    }

    static void test_default_sink_write_handles_closed_fd() {
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        std::string bogus = "/tmp/scopetimer_default_sink_fail_" + std::to_string(::getpid());
        ::setenv("SCOPE_TIMER_DIR", bogus.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(bogus);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        ::xyzzy::scopetimer::ScopeTimer::defaultSinkWrite("xyz", 3);
        expect(::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests() == -1,
               "defaultSinkWrite returns quickly when fd cannot open");

        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
    }

    static void test_label_storage_uses_local_buffer() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        std::string dynamicLabel = "tests:pmr_label:" + std::to_string(::getpid());
        {
            ::xyzzy::scopetimer::ScopeTimer timer("tests:pmr_scope", dynamicLabel);
            expect(labelUsesLocalBufferForTests(timer),
                   "label stored in timer-local buffer for dynamic label when it fits");
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
    }

    static void test_scope_timer_string_view_ctor() {
        std::string_view svLabel = "tests:label:ctor_sv";
        ::xyzzy::scopetimer::ScopeTimer timer("tests:label:ctor_scope", svLabel);
        expect(timer.label_ == svLabel, "ScopeTimer string_view ctor copies label text");
        expect(timer.labelHeapStorage_.empty(), "ScopeTimer string_view ctor reuses provided storage");
        timer.disabled_ = true;
    }

    static void test_scope_timer_literal_ctor_borrows_label() {
        ::xyzzy::scopetimer::ScopeTimer timer("tests:label:ctor_scope", "tests:label:ctor_literal");
        expect(labelUsesLocalBufferForTests(timer),
               "ScopeTimer literal ctor owns label storage");
        timer.disabled_ = true;
    }

    static void test_scope_timer_copies_dynamic_where() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);

        std::optional<::xyzzy::scopetimer::ScopeTimer> timer;
        {
            std::string dynamicWhere = "tests:where:temporary:" + std::to_string(::getpid());
            timer.emplace(std::string_view{dynamicWhere}, "tests:where:lifetime");
        }
        std::vector<std::string> overwriteFreedStorage(32U, std::string(256U, 'x'));
        (void)overwriteFreedStorage;
        timer.reset();

        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        expect(sinkCaptureBuffer().find("tests:where:temporary:") != std::string::npos,
               "ScopeTimer copies dynamic where text until destruction");
    }

    static void test_labelarg_temporary_string() {
        verifyLabelResult("temporary std::string rvalue", "tests:label:temporary",
                          true, false, ::xyzzy::scopetimer::detail::LabelArg{std::string("tests:label:temporary")});

        std::string lvalue = "tests:label:lvalue";
        verifyLabelResult("std::string lvalue copy", "tests:label:lvalue",
                          true, false, ::xyzzy::scopetimer::detail::LabelArg{lvalue});

        std::string moveSrc = "tests:label:moved";
        verifyLabelResult("std::string rvalue move", "tests:label:moved",
                          true, false, ::xyzzy::scopetimer::detail::LabelArg{std::move(moveSrc)});

        std::string_view sv = "tests:label:sv";
        verifyLabelResult("std::string_view copy", "tests:label:sv",
                          true, false, ::xyzzy::scopetimer::detail::LabelArg{sv});
    }

    static void test_labelarg_literal_and_pointer_variants() {
        verifyLabelDataResult("string literal", "tests:label:literal",
                              true, false, ::xyzzy::scopetimer::detail::makeLabelData("tests:label:literal"));

        verifyLabelDataResult("string literal empty", "ScopeTimer",
                              false, true, ::xyzzy::scopetimer::detail::makeLabelData(""));

        const char* ptr = "tests:label:ptr";
        verifyLabelResult("const char* pointer", "tests:label:ptr",
                          true, false, ::xyzzy::scopetimer::detail::LabelArg{ptr});

        const char* emptyPtr = "";
        verifyLabelResult("const char* empty string", "ScopeTimer",
                          false, true, ::xyzzy::scopetimer::detail::LabelArg{emptyPtr});

        const char* nullPtr = nullptr;
        verifyLabelResult("const char* null pointer", "ScopeTimer",
                          false, true, ::xyzzy::scopetimer::detail::LabelArg{nullPtr});

        verifyLabelResult("default LabelArg", "ScopeTimer",
                          false, true, ::xyzzy::scopetimer::detail::LabelArg{});
    }

    static void test_label_array_lifetime_is_owned() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);

        std::optional<::xyzzy::scopetimer::ScopeTimer> timer;
        {
            char localLabel[] = "tests:label:automatic";
            timer.emplace("tests:label:array_lifetime", localLabel);
            localLabel[0] = 'X';
        }
        timer.reset();

        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        expect(sinkCaptureBuffer().find("tests:label:automatic") != std::string::npos,
               "automatic char-array labels are copied until timer destruction");
    }

    static void test_labelarg_pointer_copies_input() {
        std::string src = "tests:label:ephemeral";
        const char* ptr = src.c_str();
        ::xyzzy::scopetimer::detail::LabelArg arg{ptr};
        auto data = std::move(arg).toLabelData();
        expect(data.view.data() == ptr, "LabelArg keeps pointer view without copying");
        expect(data.storage.empty(), "LabelArg const char* avoids heap storage");
    }

    static void test_parse_elapsed_millis_invalid_inputs() {
        double val = parseElapsedMillis("no elapsed field");
        expect(val < 0.0, "parseElapsedMillis returns -1 when marker missing");

        val = parseElapsedMillis("elapsed=12us");
        expect(val < 0.0, "parseElapsedMillis returns -1 when units not ms");

        val = parseElapsedMillis("[ScopeTimer] elapsed=abcdms");
        expect(val < 0.0, "parseElapsedMillis returns -1 when numeric parse fails");
    }

    static void test_read_elapsed_millis_missing_file() {
        std::string path = "/tmp/scopetimer_missing_" + std::to_string(::getpid()) + ".log";
        std::remove(path.c_str());
        double val = readElapsedMillisFromLog(path, "tests:missing");
        expect(val < 0.0, "readElapsedMillisFromLog returns -1 when file missing");
    }

    static void test_looped_work() {
        SCOPE_TIMER("tests:looped:total");
        for (int i = 0; i < 1000; ++i) {
            SCOPE_TIMER("tests:looped:iter");
            busyFor(5us);
        }
        expect(true, "looped work executed");
    }

    static void test_threaded() {
        SCOPE_TIMER("tests:threaded:total");
        constexpr int WorkerCount = 24;
        std::atomic<int> active{0};
        std::atomic<int> maxActive{0};
        std::atomic<int> completed{0};
        std::vector<std::thread> tg;
        tg.reserve(WorkerCount);
        for (int i = 0; i < WorkerCount; ++i) {
            tg.emplace_back([&active, &maxActive, &completed]() {
                SCOPE_TIMER("tests:threaded:worker");
                const int currentActive = active.fetch_add(1, std::memory_order_relaxed) + 1;
                int observedMax = maxActive.load(std::memory_order_relaxed);
                while (currentActive > observedMax
                       && !maxActive.compare_exchange_weak(
                           observedMax,
                           currentActive,
                           std::memory_order_relaxed
                       )) {
                }
                std::this_thread::sleep_for(1000us);
                active.fetch_sub(1, std::memory_order_relaxed);
                completed.fetch_add(1, std::memory_order_relaxed);
            });
        }
        for (auto& t : tg) t.join();
        expect(completed.load(std::memory_order_relaxed) == WorkerCount,
               "threaded work completes every worker");
        expect(maxActive.load(std::memory_order_relaxed) > 1,
               "threaded work overlaps multiple workers");
    }

    static void test_env_format_variants() {
        ::setenv("SCOPE_TIMER_FORMAT", "MICROS", 1);
        { SCOPE_TIMER("tests:format:micros"); busyFor(1us); }
        ::setenv("SCOPE_TIMER_FORMAT", "MILLIS", 1);
        { SCOPE_TIMER("tests:format:millis"); busyFor(1us); }
        ::setenv("SCOPE_TIMER_FORMAT", "SECONDS", 1);
        { SCOPE_TIMER("tests:format:seconds"); busyFor(1us); }
        ::setenv("SCOPE_TIMER_FORMAT", "NANOS", 1);
        { SCOPE_TIMER("tests:format:nanos"); busyFor(1us); }
        ::setenv("SCOPE_TIMER_FORMAT", "BOGUS", 1);
        { SCOPE_TIMER("tests:format:bogus"); busyFor(1us); }
        expect(true, "env format variants executed");
    }

    static void test_env_format_unset_and_empty() {
        ::unsetenv("SCOPE_TIMER_FORMAT");
        { SCOPE_TIMER("tests:format:unset"); busyFor(1us); }
        ::setenv("SCOPE_TIMER_FORMAT", "", 1);
        { SCOPE_TIMER("tests:format:empty"); busyFor(1us); }
        ::setenv("SCOPE_TIMER_FORMAT", "MICROS", 1);
        expect(true, "env format unset/empty executed");
    }

    static void test_empty_label() {
        ::setenv("SCOPE_TIMER_FORMAT", "MICROS", 1);
        { SCOPE_TIMER(""); busyFor(1us); }
        expect(true, "empty label handled");
    }

    static void test_seconds_format_branch() {
        ::setenv("SCOPE_TIMER_FORMAT", "SECONDS", 1);
        { SCOPE_TIMER("tests:format:seconds:zero"); busyFor(0us); }
        { SCOPE_TIMER("tests:format:seconds:short"); busyFor(1100us); }
        { SCOPE_TIMER("tests:format:seconds:long"); busyFor(10ms); }
        expect(true, "seconds format branch executed");
        ::setenv("SCOPE_TIMER_FORMAT", "MICROS", 1);
    }

    static void test_boolean_setting_normalization_branches() {
        std::string empty = ::xyzzy::scopetimer::ScopeTimer::normalizeBooleanSetting(" \t ");
        expect(empty.empty(), "boolean setting normalization trims whitespace-only values");

        ::setenv("SCOPETIMER_TEST_BOOL", " \t ", 1);
        bool defaultFalse = ::xyzzy::scopetimer::ScopeTimer::isTruthySetting("SCOPETIMER_TEST_BOOL", false);
        bool defaultTrue = ::xyzzy::scopetimer::ScopeTimer::isTruthySetting("SCOPETIMER_TEST_BOOL", true);
        expect(!defaultFalse && defaultTrue, "blank boolean setting falls back to caller default");

        ::setenv("SCOPETIMER_TEST_BOOL", "maybe", 1);
        bool truthy = ::xyzzy::scopetimer::ScopeTimer::isTruthySetting("SCOPETIMER_TEST_BOOL", false);
        expect(truthy, "unrecognized non-empty boolean setting is truthy");
        ::unsetenv("SCOPETIMER_TEST_BOOL");
    }

    static void test_thread_buffered_sink_flushes_on_size_threshold() {
        sinkCaptureBuffer().clear();
        sinkFlushCount() = 0U;
        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(8U);
        ::xyzzy::scopetimer::ScopeTimer::setBufferedSinkTargetForTests(&testSinkWrite);
        ::xyzzy::scopetimer::ScopeTimer::threadBufferedSinkWrite("abc", 3U);
        expect(sinkCaptureBuffer().empty(), "thread-buffered sink keeps sub-threshold bytes local");
        ::xyzzy::scopetimer::ScopeTimer::threadBufferedSinkWrite("defgh", 5U);
        expect(sinkCaptureBuffer() == "abcdefgh", "thread-buffered sink flushes once threshold is reached");
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
        ::xyzzy::scopetimer::ScopeTimer::setBufferedSinkTargetForTests(nullptr);
    }

    static void test_thread_buffered_sink_defers_target_flush_until_disable() {
        sinkCaptureBuffer().clear();
        sinkFlushCount() = 0U;
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(8U);
        sinkFlushCount() = 0U;
        ::xyzzy::scopetimer::ScopeTimer::threadBufferedSinkWrite("abc", 3U);
        expect(sinkCaptureBuffer().empty(), "thread-buffered sink keeps target untouched before threshold");
        expect(sinkFlushCount() == 0U, "thread-buffered sink does not flush target before threshold");
        ::xyzzy::scopetimer::ScopeTimer::threadBufferedSinkWrite("defgh", 5U);
        expect(sinkCaptureBuffer() == "abcdefgh", "thread-buffered sink writes completed batch at threshold");
        expect(sinkFlushCount() == 0U, "thread-buffered sink defers final target flush on threshold handoff");
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
        expect(sinkFlushCount() == 1U, "thread-buffered sink flushes target once when disabled");
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
    }

    static void test_thread_buffered_sink_flushes_on_disable() {
        sinkCaptureBuffer().clear();
        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(64U * 1024U);
        ::xyzzy::scopetimer::ScopeTimer::setBufferedSinkTargetForTests(&testSinkWrite);
        {
            SCOPE_TIMER("tests:buffered:disable_flush");
            busyFor(20us);
        }
        expect(sinkCaptureBuffer().empty(), "thread-buffered sink defers writes before disable");
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
        ::xyzzy::scopetimer::ScopeTimer::setBufferedSinkTargetForTests(nullptr);
        expect(sinkCaptureBuffer().find("tests:buffered:disable_flush") != std::string::npos,
               "thread-buffered sink flushes current-thread data on disable");
    }

    static void test_thread_buffered_sink_flushes_on_thread_exit() {
        sinkCaptureBuffer().clear();
        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(64U * 1024U);
        ::xyzzy::scopetimer::ScopeTimer::setBufferedSinkTargetForTests(&testSinkWrite);
        std::thread worker([] {
            SCOPE_TIMER("tests:buffered:thread_exit");
            std::this_thread::sleep_for(50us);
        });
        worker.join();
        expect(sinkCaptureBuffer().find("tests:buffered:thread_exit") != std::string::npos,
               "thread-buffered sink flushes worker-thread data on thread exit");
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
        ::xyzzy::scopetimer::ScopeTimer::setBufferedSinkTargetForTests(nullptr);
    }

    static void test_thread_buffer_registry_does_not_accumulate_dead_entries() {
        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(1024U);
        const auto baseline = ::xyzzy::scopetimer::ScopeTimer::snapshotThreadBuffers().size();

        {
            auto expiredState = std::make_shared<::xyzzy::scopetimer::ScopeTimer::ThreadBufferState>();
            {
                std::lock_guard lock(::xyzzy::scopetimer::ScopeTimer::threadBufferRegistryMutex());
                ::xyzzy::scopetimer::ScopeTimer::threadBufferRegistry().emplace_back(expiredState);
            }
        }
        const auto afterExpiredEntry = ::xyzzy::scopetimer::ScopeTimer::snapshotThreadBuffers().size();
        expect(afterExpiredEntry == baseline,
               "thread-buffer registry prunes expired weak entries during snapshots");

        std::thread worker([] {
            ::xyzzy::scopetimer::ScopeTimer::threadBufferedSinkWrite("x", 1U);
        });
        worker.join();

        const auto afterWorker = ::xyzzy::scopetimer::ScopeTimer::snapshotThreadBuffers().size();
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
        expect(afterWorker == baseline,
               "thread-buffer registry removes entries as worker threads exit");
    }

    static void test_sink_flush_size_is_bounded() {
        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(std::numeric_limits<std::size_t>::max());
        expect(
            ::xyzzy::scopetimer::ScopeTimer::threadBufferFlushBytes()
                == ::xyzzy::scopetimer::ScopeTimer::MaxSinkFlushBytes,
            "thread-buffered sink clamps oversized flush thresholds"
        );
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();

        SCOPE_TIMER_ENABLE_ASYNC_SINK(std::numeric_limits<std::size_t>::max());
        expect(
            ::xyzzy::scopetimer::ScopeTimer::threadBufferFlushBytes()
                == ::xyzzy::scopetimer::ScopeTimer::MaxAsyncSinkQueuedBytes,
            "async sink clamps oversized flush thresholds"
        );
        SCOPE_TIMER_DISABLE_ASYNC_SINK();

        auto& asyncState = ::xyzzy::scopetimer::ScopeTimer::asyncSinkState();
        {
            std::lock_guard lock(asyncState.mutex);
            asyncState.queue.clear();
            asyncState.queuedBytes = ::xyzzy::scopetimer::ScopeTimer::MaxAsyncSinkQueuedBytes;
            asyncState.running = true;
        }
        ::xyzzy::scopetimer::ScopeTimer::asyncSinkWrite("drop", 4U);
        bool queueStayedBounded = false;
        {
            std::lock_guard lock(asyncState.mutex);
            queueStayedBounded = asyncState.queue.empty()
                && asyncState.queuedBytes == ::xyzzy::scopetimer::ScopeTimer::MaxAsyncSinkQueuedBytes;
            asyncState.queuedBytes = 0U;
            asyncState.running = false;
        }
        expect(queueStayedBounded, "async sink drops records when its queue budget is exhausted");

        const std::string oversized(ScopeTimer::MaxAsyncSinkQueuedBytes + 1U, 'x');
        const auto before = ScopeTimer::droppedRecords();
        ScopeTimer::asyncSinkWrite(oversized.data(), oversized.size());
        expect(ScopeTimer::droppedRecords() == before + 1U,
               "async sink counts records rejected for exceeding the queue budget");
    }

    static void test_async_sink_flushes_on_disable() {
        char templ[] = "/tmp/scopetimer_async_disableXXXXXX";
        char* tdir = ::mkdtemp(templ);
        std::string tmpdir = tdir ? std::string(tdir) : s_test_log_directory;
        const std::string logfile = tmpdir + "/ScopeTimer.log";
        std::remove(logfile.c_str());

        ::setenv("SCOPE_TIMER_DIR", tmpdir.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(tmpdir);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        SCOPE_TIMER_ENABLE_ASYNC_SINK(4096U);
        {
            SCOPE_TIMER("tests:async:disable_flush");
            busyFor(50us);
        }
        SCOPE_TIMER_DISABLE_ASYNC_SINK();

        std::ifstream in(logfile, std::ios::binary);
        std::string content;
        if (in) {
            content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        expect(content.find("tests:async:disable_flush") != std::string::npos,
               "async sink flushes pending data on disable");

        std::remove(logfile.c_str());
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
        if (tdir) {
            ::rmdir(tmpdir.c_str());
        }
    }

    static void test_async_sink_flush_calls_custom_sink() {
        sinkCaptureBuffer().clear();
        sinkFlushCount() = 0U;
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        SCOPE_TIMER_ENABLE_ASYNC_SINK(1U);
        sinkFlushCount() = 0U;
        {
            SCOPE_TIMER("tests:async:custom_flush");
            busyFor(20us);
        }
        ::xyzzy::scopetimer::ScopeTimer::asyncSinkFlush();
        expect(sinkCaptureBuffer().find("tests:async:custom_flush") != std::string::npos,
               "async sink flush publishes pending custom-sink output");
        expect(sinkFlushCount() == 1U, "async sink flush calls the active custom sink flush");
        SCOPE_TIMER_DISABLE_ASYNC_SINK();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
    }

    static void test_async_sink_worker_can_restart_after_self_shutdown() {
        std::atomic<std::size_t> writeCount{0U};
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(
            [&writeCount](const char*, std::size_t) {
                writeCount.fetch_add(1U, std::memory_order_relaxed);
                ::xyzzy::scopetimer::ScopeTimer::asyncSinkFlush();
                ::xyzzy::scopetimer::ScopeTimer::shutdownAsyncSink();
            },
            {}
        );
        SCOPE_TIMER_ENABLE_ASYNC_SINK(1U);
        ::xyzzy::scopetimer::ScopeTimer::asyncSinkWrite("x", 1U);
        ::xyzzy::scopetimer::ScopeTimer::asyncSinkFlush();

        bool restarted = false;
        for (int attempt = 0; attempt < 100 && !restarted; ++attempt) {
            {
                auto& state = ::xyzzy::scopetimer::ScopeTimer::asyncSinkState();
                std::lock_guard lock(state.mutex);
                restarted = state.running && state.worker.joinable() && !state.stop;
            }
            if (!restarted) {
                std::this_thread::sleep_for(1ms);
            }
        }

        expect(writeCount.load(std::memory_order_relaxed) == 1U,
               "async sink worker invokes the custom sink once before self-shutdown");
        expect(restarted,
               "async sink worker restarts after a callback requests self-shutdown");
        SCOPE_TIMER_DISABLE_ASYNC_SINK();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
    }

    static void test_async_sink_reconfiguration_keeps_worker_running() {
        sinkCaptureBuffer().clear();
        sinkFlushCount() = 0U;
        SCOPE_TIMER_ENABLE_ASYNC_SINK(1U);
        ::xyzzy::scopetimer::ScopeTimer::ensureAsyncSinkRunning();
        ::xyzzy::scopetimer::ScopeTimer::ensureAsyncSinkRunning();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        {
            SCOPE_TIMER("tests:async:reconfigured");
            busyFor(1us);
        }
        ::xyzzy::scopetimer::ScopeTimer::asyncSinkFlush();
        expect(sinkCaptureBuffer().find("tests:async:reconfigured") != std::string::npos,
               "async sink remains running after custom sink reconfiguration");
        ::xyzzy::scopetimer::ScopeTimer::publishBufferedSinkPayload(
            nullptr,
            0U,
            ::xyzzy::scopetimer::ScopeTimer::BufferedSinkFlushMode::Forced
        );
        expect(true, "async buffered target accepts forced empty flush");
        SCOPE_TIMER_DISABLE_ASYNC_SINK();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
    }

    static void test_custom_sink_reconfiguration_is_synchronized() {
        AtomicLogSink firstSink;
        AtomicLogSink secondSink;
        ::xyzzy::scopetimer::ScopeTimer::setLogSink(firstSink);

        std::thread writer([] {
            for (int i = 0; i < 500; ++i) {
                SCOPE_TIMER("tests:custom_sink:concurrent");
            }
        });
        std::thread reconfigure([&firstSink, &secondSink] {
            for (int i = 0; i < 100; ++i) {
                if ((i % 2) == 0) {
                    ::xyzzy::scopetimer::ScopeTimer::setLogSink(secondSink);
                } else {
                    ::xyzzy::scopetimer::ScopeTimer::setLogSink(firstSink);
                }
            }
        });

        writer.join();
        reconfigure.join();
        ::xyzzy::scopetimer::ScopeTimer::resetLogSink();

        const std::size_t totalWrites = firstSink.writes.load(std::memory_order_relaxed)
            + secondSink.writes.load(std::memory_order_relaxed);
        expect(totalWrites > 0U, "custom sink writes remain synchronized during reconfiguration");
    }

    static void test_hot_path_timer_emits_compact_line() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        {
            SCOPE_TIMER_HOT_PATH("tests:hot_path");
            busyFor(50us);
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);

        expect(sinkCaptureBuffer().find("tests:hot_path") != std::string::npos,
               "hot-path timer emits the label");
        expect(sinkCaptureBuffer().find("elapsed=") != std::string::npos,
               "hot-path timer emits elapsed data");
        expect(sinkCaptureBuffer().find("start=") == std::string::npos,
               "hot-path timer omits wall-clock timestamps");
        expect(sinkCaptureBuffer().find("end=") == std::string::npos,
               "hot-path timer omits end timestamps");
        expect(sinkCaptureBuffer().find("TID=") == std::string::npos,
               "hot-path timer omits thread ids");
    }

    static void test_performance_overhead() {
        struct CountingSink {
            static std::size_t& counter() noexcept {
                static std::size_t bytes = 0;
                return bytes;
            }
            static void reset() noexcept { counter() = 0; }
            static void write(const char*, std::size_t len) noexcept { counter() += len; }
            static void flush() noexcept {}
        };
        struct NoopSink {
            static void write(const char*, std::size_t) noexcept {}
            static void flush() noexcept {}
        };

        CountingSink::reset();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&CountingSink::write, &CountingSink::flush);

        constexpr int iterations = 20000;

        const char* modeEnv = ::getenv("SCOPETIMER_PERF_MODE");
        const std::string mode = modeEnv ? modeEnv : "";
        const std::string modeLabel = mode.empty() ? "ALL" : mode;
        const bool defaultOnly  = mode == "DEFAULT_ONLY";
        const bool bufferedOnly = mode == "BUFFERED_ONLY";
        const bool noopOnly     = mode == "NOOP_ONLY";
        const bool allModes     = mode.empty() || mode == "ALL";
        if (!defaultOnly && !bufferedOnly && !noopOnly && !allModes) {
            expect(true, "performance overhead skipped (mode filter)");
            ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
            return;
        }

        auto baseline = measureLoopDuration(iterations, []() noexcept {
            volatile int guard = 0;
            guard += 1;
            (void)guard;
        });

        const bool runDefault = allModes || defaultOnly;
        const bool runBuffered = allModes || bufferedOnly;
        const bool runNoop = allModes || noopOnly;

        double perCallUs = 0.0;
        if (runDefault) {
            auto timed = measureLoopDuration(iterations, []() noexcept {
                SCOPE_TIMER("tests:perf:overhead");
                volatile int guard = 0;
                guard += 1;
                (void)guard;
            });

            long long overheadNs = (timed - baseline).count();
            if (overheadNs < 0) {
                overheadNs = 0;
            }
            perCallUs = (static_cast<double>(overheadNs) / iterations) / 1000.0;

            expect(CountingSink::counter() > 0, "performance overhead sink observed log writes");
            std::string msg = "SCOPE_TIMER overhead under 50us per call (actual " + std::to_string(perCallUs) + "us) [PERF_MODE=" + modeLabel + "]";
            expect(perCallUs < 50.0, msg.c_str());
        } else {
            expect(true, "performance overhead default sink skipped by mode");
        }

        if (runNoop) {
            ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&NoopSink::write, &NoopSink::flush);
            auto noopTimed = measureLoopDuration(iterations, []() noexcept {
                SCOPE_TIMER("tests:perf:noop");
                volatile int guard = 0;
                guard += 1;
                (void)guard;
            });
            ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&CountingSink::write, &CountingSink::flush);

            long long noopOverheadNs = (noopTimed - baseline).count();
            if (noopOverheadNs < 0) {
                noopOverheadNs = 0;
            }
            const double noopPerCallUs = (static_cast<double>(noopOverheadNs) / iterations) / 1000.0;
            std::string noopMsg = "SCOPE_TIMER noop sink under 50us per call (actual " + std::to_string(noopPerCallUs) + "us) [PERF_MODE=" + modeLabel + "]";
            expect(noopPerCallUs < 50.0, noopMsg.c_str());
            if (runDefault) {
                expect(noopPerCallUs <= perCallUs + 0.5, "noop sink not materially slower than default");
            }
        } else {
            expect(true, "performance overhead noop sink skipped by mode");
        }

        if (runBuffered) {
            CountingSink::reset();
            SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(16 * 1024);
            ::xyzzy::scopetimer::ScopeTimer::setBufferedSinkTargetForTests(&CountingSink::write);
            auto bufferedTimed = measureLoopDuration(iterations, []() noexcept {
                SCOPE_TIMER("tests:perf:buffered");
                volatile int guard = 0;
                guard += 1;
                (void)guard;
            });
            SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
            ::xyzzy::scopetimer::ScopeTimer::setBufferedSinkTargetForTests(nullptr);

            long long bufferedOverheadNs = (bufferedTimed - baseline).count();
            if (bufferedOverheadNs < 0) {
                bufferedOverheadNs = 0;
            }
            const double bufferedPerCallUs = (static_cast<double>(bufferedOverheadNs) / iterations) / 1000.0;

            expect(CountingSink::counter() > 0, "thread-buffered sink observed log writes");
            std::string bufferedMsg = "Thread-buffered SCOPE_TIMER under 50us per call (actual " + std::to_string(bufferedPerCallUs) + "us) [PERF_MODE=" + modeLabel + "]";
            expect(bufferedPerCallUs < 50.0, bufferedMsg.c_str());
            if (runDefault) {
                expect(bufferedPerCallUs <= (perCallUs * 1.2) + 0.5, "thread-buffered sink is not materially slower than default");
            }
        } else {
            expect(true, "performance overhead buffered sink skipped by mode");
        }

        // Restore default sink for subsequent tests.
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
    }

    // --- tests that touch internal helpers via namespace ---
    static void test_fmt_auto_seconds_branch() {
        char buf[64];
        long long ns = 2500000000LL; // 2.5s -> seconds branch
        for (auto &c : buf) c = '\0';
        xyzzy::scopetimer::ScopeTimer::fmtAuto(ns, buf, sizeof(buf));
        const std::string out(buf);
        expect(out.find("ms") == std::string::npos, "fmtAuto(seconds): not milliseconds");
        expect(out.find("us") == std::string::npos, "fmtAuto(seconds): not microseconds");
        expect(out.find("ns") == std::string::npos, "fmtAuto(seconds): not nanoseconds");
        expect(out.find('s') != std::string::npos,   "fmtAuto(seconds): seconds unit present");
    }

    static void test_fmt_auto_nanos_branch() {
        char buf[64];
        long long ns = 500; // < 1000 ns triggers fmtNanos
        for (auto &c : buf) c = '\0';
        xyzzy::scopetimer::ScopeTimer::fmtAuto(ns, buf, sizeof(buf));
        const std::string out(buf);
        expect(out.find("ns") != std::string::npos, "fmtAuto(nanos): nanoseconds unit present");
        expect(out.find("us") == std::string::npos, "fmtAuto(nanos): not microseconds");
        expect(out.find("ms") == std::string::npos, "fmtAuto(nanos): not milliseconds");
        expect(out.find('s') == std::string::npos || out.find("ns") != std::string::npos,
               "fmtAuto(nanos): no plain seconds suffix");
    }

    static void test_buffer_append_helpers_cover_edge_cases() {
        char fixed[8] = {};
        char* out = fixed;
        bool ok = ::xyzzy::scopetimer::ScopeTimer::appendFixedDigits(out, fixed + sizeof(fixed), 42U, 4U);
        expect(ok && std::string_view(fixed, 4) == "0042",
               "appendFixedDigits writes zero-padded output");

        out = fixed;
        ok = ::xyzzy::scopetimer::ScopeTimer::appendFixedDigits(out, fixed + sizeof(fixed), 7U, 11U);
        expect(!ok, "appendFixedDigits rejects oversized widths");

        char tinyFixed[2] = {};
        out = tinyFixed;
        ok = ::xyzzy::scopetimer::ScopeTimer::appendFixedDigits(out, tinyFixed + 1, 7U, 2U);
        expect(!ok, "appendFixedDigits rejects buffers smaller than the requested width");

        char chars[2] = {};
        out = chars;
        ok = ::xyzzy::scopetimer::ScopeTimer::appendCharToBuffer(out, chars + 1, 'A');
        expect(ok && chars[0] == 'A', "appendCharToBuffer writes when space exists");
        ok = ::xyzzy::scopetimer::ScopeTimer::appendCharToBuffer(out, chars + 1, 'B');
        expect(!ok, "appendCharToBuffer reports failure at the end of the buffer");

        char words[4] = {};
        out = words;
        ok = ::xyzzy::scopetimer::ScopeTimer::appendStrToBuffer(out, words + sizeof(words), "ab", 2U);
        expect(ok && std::string_view(words, 2) == "ab", "appendStrToBuffer copies bytes when capacity exists");
        out = words + 3;
        ok = ::xyzzy::scopetimer::ScopeTimer::appendStrToBuffer(out, words + sizeof(words), "xy", 2U);
        expect(!ok, "appendStrToBuffer reports failure when the remaining capacity is too small");

        char trunc[4] = {};
        out = trunc;
        ::xyzzy::scopetimer::ScopeTimer::appendBytesTruncating(out, trunc + sizeof(trunc), "abcdef", 6U);
        expect(std::string_view(trunc, sizeof(trunc)) == "abcd",
               "appendBytesTruncating copies as much data as fits");

        char* endOut = trunc + sizeof(trunc);
        ::xyzzy::scopetimer::ScopeTimer::appendBytesTruncating(endOut, trunc + sizeof(trunc), "z", 1U);
        expect(endOut == trunc + sizeof(trunc), "appendBytesTruncating is a no-op at the end of the buffer");

        out = trunc;
        ::xyzzy::scopetimer::ScopeTimer::appendBytesTruncating(out, trunc + sizeof(trunc), "ignored", 0U);
        expect(out == trunc, "appendBytesTruncating ignores empty writes");

        endOut = trunc + sizeof(trunc);
        ::xyzzy::scopetimer::ScopeTimer::appendCharTruncating(endOut, trunc + sizeof(trunc), 'q');
        expect(endOut == trunc + sizeof(trunc), "appendCharTruncating is a no-op at the end of the buffer");

        char none[1] = {};
        char* noneOut = none;
        ::xyzzy::scopetimer::ScopeTimer::appendBytesTruncating(noneOut, none, "z", 1U);
        expect(noneOut == none, "appendBytesTruncating ignores writes when no space remains");

        char threadId[8] = {};
        out = threadId;
        ::xyzzy::scopetimer::ScopeTimer::appendThreadIdTruncating(out, threadId + sizeof(threadId), 1001U);
        expect(std::string_view(threadId, 4U) == "1001",
               "appendThreadIdTruncating formats thread ids above the fixed-width range");
    }

    static void test_reserved_buffer_helpers_cover_large_thread_ids() {
        char reserved[4] = {};
        char* reservedOut = reserved;
        ::xyzzy::scopetimer::ScopeTimer::appendBytesTruncatingReserved(
            reservedOut,
            reserved + sizeof(reserved),
            "payload",
            7U,
            sizeof(reserved)
        );
        expect(reservedOut == reserved,
               "appendBytesTruncatingReserved preserves fully reserved output space");

        char* exhaustedOut = reserved + sizeof(reserved);
        ::xyzzy::scopetimer::ScopeTimer::appendBytesTruncatingReserved(
            exhaustedOut,
            reserved + sizeof(reserved),
            "ignored",
            7U,
            0U
        );
        expect(exhaustedOut == reserved + sizeof(reserved),
               "appendBytesTruncatingReserved ignores writes after the output buffer is exhausted");

        char threadId[16] = {};
        char* threadIdOut = threadId;
        ::xyzzy::scopetimer::ScopeTimer::appendThreadIdTruncatingReserved(
            threadIdOut,
            threadId + sizeof(threadId),
            1001U,
            0U
        );
        expect(std::string_view(threadId, static_cast<std::size_t>(threadIdOut - threadId)) == "1001",
               "appendThreadIdTruncatingReserved formats thread ids beyond the fixed-width range");
    }

    static void test_format_elapsed_impl_covers_small_buffer_failures() {
        char zeroBuf[1] = {'x'};
        std::size_t len = ::xyzzy::scopetimer::ScopeTimer::formatElapsedImpl(1ULL, 2U, 'm', zeroBuf, 0U);
        expect(len == 0U, "formatElapsedImpl returns zero when the output buffer is empty");

        char wholeBuf[1] = {'x'};
        len = ::xyzzy::scopetimer::ScopeTimer::formatElapsedImpl(123ULL, 2U, 'm', wholeBuf, sizeof(wholeBuf));
        expect(len == 0U && wholeBuf[0] == '\0',
               "formatElapsedImpl clears the buffer when the whole value does not fit");

        char dotBuf[1] = {'x'};
        len = ::xyzzy::scopetimer::ScopeTimer::formatElapsedImpl(1ULL, 2U, 'm', dotBuf, sizeof(dotBuf));
        expect(len == 0U && dotBuf[0] == '\0',
               "formatElapsedImpl clears the buffer when the decimal point does not fit");

        char fracBuf[4] = {'x', 'x', 'x', 'x'};
        len = ::xyzzy::scopetimer::ScopeTimer::formatElapsedImpl(1ULL, 2U, 'm', fracBuf, sizeof(fracBuf));
        expect(len == 0U && fracBuf[0] == '\0',
               "formatElapsedImpl clears the buffer when the fractional digits do not fit");

        char suffix1Buf[5] = {'x', 'x', 'x', 'x', 'x'};
        len = ::xyzzy::scopetimer::ScopeTimer::formatElapsedImpl(1ULL, 2U, 'm', suffix1Buf, sizeof(suffix1Buf));
        expect(len == 0U && suffix1Buf[0] == '\0',
               "formatElapsedImpl clears the buffer when the primary suffix does not fit");

        char suffix2Buf[6] = {'x', 'x', 'x', 'x', 'x', 'x'};
        len = ::xyzzy::scopetimer::ScopeTimer::formatElapsedImpl(1ULL, 2U, 'm', suffix2Buf, sizeof(suffix2Buf));
        expect(len == 0U && suffix2Buf[0] == '\0',
               "formatElapsedImpl clears the buffer when the secondary suffix does not fit");

        char okBuf[8] = {};
        len = ::xyzzy::scopetimer::ScopeTimer::formatElapsedImpl(1ULL, 2U, 'm', okBuf, sizeof(okBuf));
        expect(len == 7U && std::string_view(okBuf) == "1.002ms",
               "formatElapsedImpl succeeds when the whole value, fraction, and suffix fit");

        char exactBuf[6] = {'x', 'x', 'x', 'x', 'x', 'x'};
        len = ::xyzzy::scopetimer::ScopeTimer::formatElapsedImpl(1ULL, 2U, 's', exactBuf, sizeof(exactBuf));
        expect(len == sizeof(exactBuf) - 1U && std::string_view(exactBuf, len) == "1.002"
               && exactBuf[sizeof(exactBuf) - 1U] == '\0',
               "formatElapsedImpl reports the payload length without the terminator");
    }

    static void test_fmt_nanos_handles_truncation_and_zero_buffer() {
        char zeroBuf[1] = {'x'};
        std::size_t len = ::xyzzy::scopetimer::ScopeTimer::fmtNanos(9LL, zeroBuf, 0U);
        expect(len == 0U, "fmtNanos returns zero when the output buffer is empty");

        char tinyBuf[1] = {'x'};
        len = ::xyzzy::scopetimer::ScopeTimer::fmtNanos(9LL, tinyBuf, sizeof(tinyBuf));
        expect(len == 0U && tinyBuf[0] == '\0',
               "fmtNanos excludes the terminator when the numeric part fills the buffer");

        char okBuf[8] = {};
        len = ::xyzzy::scopetimer::ScopeTimer::fmtNanos(42LL, okBuf, sizeof(okBuf));
        expect(len == 4U && std::string_view(okBuf) == "42ns",
               "fmtNanos appends the nanosecond suffix when the buffer is large enough");
    }

    static void test_log_line_builders_handle_zero_buffers() {
        char ignored = 'x';
        ::xyzzy::scopetimer::ScopeTimer::LogLineFields fields{
            "label", 1001U, "where", "start", "end", "1us", true
        };
        std::size_t len = ::xyzzy::scopetimer::ScopeTimer::buildLogLine(&ignored, 0U, fields);
        expect(len == 0U, "buildLogLine returns zero for empty output buffers");

        char oneByte = 'x';
        len = ::xyzzy::scopetimer::ScopeTimer::buildLogLine(&oneByte, 1U, fields);
        expect(len == 0U && oneByte == '\0',
               "buildLogLine clears buffers too small for newline and terminator");

        len = ::xyzzy::scopetimer::ScopeTimer::buildHotPathLogLine(&ignored, 0U, "label", "1ns", 3U);
        expect(len == 0U, "buildHotPathLogLine returns zero for empty output buffers");

        oneByte = 'x';
        len = ::xyzzy::scopetimer::ScopeTimer::buildHotPathLogLine(&oneByte, 1U, "label", "1ns", 3U);
        expect(len == 0U && oneByte == '\0',
               "buildHotPathLogLine clears buffers too small for newline and terminator");

        char timeIgnored = 'x';
        len = ::xyzzy::scopetimer::ScopeTimer::formatTime(std::chrono::system_clock::now(), &timeIgnored, 0U);
        expect(len == 0U, "formatTime returns zero for empty output buffers");
    }

    static void test_sink_write_helpers_ignore_empty_payloads() {
        ::xyzzy::scopetimer::ScopeTimer::threadBufferedSinkWrite("", 0U);
        ::xyzzy::scopetimer::ScopeTimer::asyncSinkWrite("", 0U);
        expect(true, "sink write helpers ignore empty payloads");
    }

    static void test_conditional_timer_direct_true_branch() {
        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        {
            ::xyzzy::scopetimer::detail::ConditionalScopeTimer timer(
                true,
                [](auto& timer) {
                    timer.emplace("tests:conditional:direct", "tests:conditional:direct");
                }
            );
            busyFor(1us);
        }
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        expect(sinkCaptureBuffer().find("tests:conditional:direct") != std::string::npos,
               "direct ConditionalScopeTimer true branch constructs a timer");
    }

    static void test_default_sink_skips_custom_flush_bookkeeping() {
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        ::xyzzy::scopetimer::customSinkLineCounter() = 7U;
        {
            SCOPE_TIMER_HOT_PATH("tests:default:no_custom_flush_bookkeeping");
        }
        expect(
            ::xyzzy::scopetimer::customSinkLineCounter() == 7U,
            "default sink does not update custom sink flush bookkeeping"
        );
        ::xyzzy::scopetimer::customSinkLineCounter() = 0U;
    }

    static void test_flush_active_sink_covers_all_sink_kinds() {
        sinkCaptureBuffer().clear();
        sinkFlushCount() = 0U;
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        ::xyzzy::scopetimer::ScopeTimer::flushActiveSink(::xyzzy::scopetimer::ScopeTimer::ActiveSink::Custom);
        expect(sinkFlushCount() == 1U, "flushActiveSink routes custom sink flushes through the registered callback");
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);

        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
        ::xyzzy::scopetimer::ScopeTimer::flushActiveSink(::xyzzy::scopetimer::ScopeTimer::ActiveSink::Default);
        expect(true, "flushActiveSink handles the default sink path");

        sinkCaptureBuffer().clear();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
        SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(64U);
        ::xyzzy::scopetimer::ScopeTimer::threadBufferedSinkWrite("buffered", 8U);
        ::xyzzy::scopetimer::ScopeTimer::flushActiveSink(::xyzzy::scopetimer::ScopeTimer::ActiveSink::ThreadBuffered);
        SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        expect(sinkCaptureBuffer() == "buffered",
               "flushActiveSink forces the thread-buffered sink to publish pending bytes");
    }

    static void test_default_sink_write_batches_cover_error_and_chunking_paths() {
        const std::string invalidDir = "/tmp/scopetimer_missing_batches_" + std::to_string(::getpid());
        const std::string logPath = s_test_log_directory + "/ScopeTimer.log";

        ::setenv("SCOPE_TIMER_DIR", invalidDir.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(invalidDir);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        std::vector<::xyzzy::scopetimer::ScopeTimer::AsyncSinkBatch> invalidBatches;
        invalidBatches.push_back({});
        invalidBatches.back().data = {'x'};
        invalidBatches.back().size = 1U;
        ::xyzzy::scopetimer::ScopeTimer::defaultSinkWriteBatches(invalidBatches);
        expect(::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests() == -1,
               "defaultSinkWriteBatches leaves the fd closed when the log file cannot be opened");

        std::remove(logPath.c_str());
        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        std::vector<::xyzzy::scopetimer::ScopeTimer::AsyncSinkBatch> batches;
        batches.push_back({});
        for (int i = 0; i < 65; ++i) {
            ::xyzzy::scopetimer::ScopeTimer::AsyncSinkBatch batch;
            batch.data = {'L', static_cast<char>('0' + (i % 10)), '\n'};
            batch.size = batch.data.size();
            batches.push_back(std::move(batch));
        }
        ::xyzzy::scopetimer::ScopeTimer::defaultSinkWriteBatches(batches);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        std::ifstream in(logPath);
        const std::size_t lines = static_cast<std::size_t>(std::count(
            std::istreambuf_iterator<char>(in),
            std::istreambuf_iterator<char>(),
            '\n'
        ));
        expect(lines >= 65U, "defaultSinkWriteBatches writes both full and tail writev chunks");
        std::remove(logPath.c_str());
    }

    static void test_finalize_snprintf_result_branches() {
        using xyzzy::scopetimer::ScopeTimerDetail::finalize_snprintf_result;
        {
            char ignored = 'X';
            const size_t zeroSizeLen = finalize_snprintf_result(-1, &ignored, 0U);
            const size_t nullLen = finalize_snprintf_result(1, nullptr, 1U);
            expect(zeroSizeLen == 0U && ignored == 'X',
                   "finalize_snprintf_result: zero-size buffers are untouched");
            expect(nullLen == 0U,
                   "finalize_snprintf_result: null buffers are rejected");
        }
        {
            char buf[8]; for (auto &c : buf) c = 'X';
            size_t len = finalize_snprintf_result(-1, buf, sizeof(buf));
            expect(len == 0, "finalize_snprintf_result: n<0 returns 0");
            expect(buf[0] == '\0', "finalize_snprintf_result: n<0 zero-terminates at [0]");
        }
        {
            char buf[5]; for (auto &c : buf) c = 'Y';
            size_t len = finalize_snprintf_result(100, buf, sizeof(buf));
            expect(len == sizeof(buf) - 1, "finalize_snprintf_result: truncation returns size-1");
            expect(buf[len] == '\0', "finalize_snprintf_result: truncation enforces terminator at end");
        }
        {
            char buf[16]; for (auto &c : buf) c = 'Z';
            const int n = 5;
            size_t len = finalize_snprintf_result(n, buf, sizeof(buf));
            expect(len == static_cast<size_t>(n), "finalize_snprintf_result: exact length returned");
        }
    }

    // --- child process helpers (probe mode) ---
    static int child_probe_main_if_requested() {
        const char* probe = ::getenv("SCOPETIMER_PROBE");
        if (!probe) return -1;
        const std::string mode = probe;
        if (mode == "fifo") {
            ::alarm(3);
            const int fd = ScopeTimer::openLogFileForAppend(::getenv("SCOPETIMER_FIFO_PATH"));
            ::alarm(0);
            if (fd >= 0) ScopeTimer::closeFd(fd);
            return fd < 0 ? 0 : 1;
        }
        if (mode == "disabled_labels") {
            int calls = 0;
            { SCOPE_TIMER((++calls, std::string(200, 'x'))); }
            { SCOPE_TIMER_IF(true, (++calls, std::string(200, 'x'))); }
            { SCOPE_TIMER_HOT_PATH((++calls, std::string(200, 'x'))); }
            return calls == 0 ? 0 : 1;
        }
        if (mode == "1") {
            SCOPE_TIMER("tests:child:probe");
            busyFor(100us);
            return 0;
        }
        if (mode == "if_scope") {
            SCOPE_TIMER_IF(true, "tests:conditional:lifetime");
            busyFor(20000us);
            return 0;
        }
        if (mode == "buffered_exit") {
            SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(64U * 1024U);
            {
                SCOPE_TIMER("tests:buffered:process_exit");
                busyFor(100us);
            }
            return 0;
        }
        if (mode == "async_exit") {
            SCOPE_TIMER_ENABLE_ASYNC_SINK(4096U);
            {
                SCOPE_TIMER("tests:async:process_exit");
                busyFor(100us);
            }
            return 0;
        }
        if (mode == "static_buffered") {
            SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(4096U);
            {
                SCOPE_TIMER("tests:static:buffered");
            }
            return 0;
        }
        if (mode == "static_async") {
            SCOPE_TIMER_ENABLE_ASYNC_SINK(4096U);
            {
                SCOPE_TIMER("tests:static:async");
            }
            return 0;
        }
        if (mode == "static_failure_cache") {
            const std::string missingDir = "/tmp/scopetimer_static_missing_" + std::to_string(::getpid());
            ::rmdir(missingDir.c_str());
            ::setenv("SCOPE_TIMER_DIR", missingDir.c_str(), 1);
            ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(missingDir);
            ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
            {
                SCOPE_TIMER("tests:static:failure_cache");
            }
            return 0;
        }
        if (mode == "walltime_off") {
            SCOPE_TIMER("tests:walltime:off");
            busyFor(100us);
            return 0;
        }
        if (mode == "hotpath_disabled") {
            SCOPE_TIMER_HOT_PATH("tests:hot_path:disabled");
            busyFor(100us);
            return 0;
        }
        if (mode == "direct_flush_counter") {
            sinkCaptureBuffer().clear();
            sinkFlushCount() = 0U;
            ::xyzzy::scopetimer::customSinkLineCounter() = 0U;
            ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
            for (int i = 0; i < 3; ++i) {
                SCOPE_TIMER_HOT_PATH("tests:direct_flush_counter:before_reconfigure");
            }
            ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(&testSinkWrite, &testSinkFlush);
            const bool reconfigurationResetCounter =
                ::xyzzy::scopetimer::customSinkLineCounter() == 0U;
            // Reconfiguration deliberately flushes the outgoing sink. Measure
            // only periodic flushes issued by the newly configured sink.
            sinkFlushCount() = 0U;
            for (int i = 0; i < 10; ++i) {
                SCOPE_TIMER_HOT_PATH("tests:direct_flush_counter");
            }
            const bool cadenceIsCorrect = reconfigurationResetCounter
                && sinkFlushCount() == 2U
                && ::xyzzy::scopetimer::customSinkLineCounter() == 0U;
            if (!cadenceIsCorrect) {
                std::fprintf(
                    stderr,
                    "direct_flush_counter: reset=%d flushes=%zu pending=%u\n",
                    reconfigurationResetCounter ? 1 : 0,
                    sinkFlushCount(),
                    ::xyzzy::scopetimer::customSinkLineCounter()
                );
            }
            ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
            return cadenceIsCorrect ? 0 : 1;
        }
        return -1;
    }

    static void test_child_probe_unknown_mode() {
        ::setenv("SCOPETIMER_PROBE", "unknown-mode", 1);
        int rc = child_probe_main_if_requested();
        expect(rc == -1, "child_probe_main_if_requested returns -1 for unknown probe mode");
        ::unsetenv("SCOPETIMER_PROBE");
    }

    static int run_child_with_env(const std::vector<std::pair<std::string,std::string>>& envs) {
        std::string envBlock;
        bool probeSet = false;
        for (const auto& kv : envs) {
            if (kv.first == "SCOPETIMER_PROBE") {
                probeSet = true;
            }
            envBlock += kv.first + "=" + shellEscape(kv.second) + " ";
        }
        if (!probeSet) {
            envBlock = std::string("SCOPETIMER_PROBE=1 ") + envBlock;
        }
        std::string cmd = envBlock + shellEscape(s_exe_path);
        cmd += " >/dev/null 2>&1";
        return std::system(cmd.c_str());
    }

    static void test_disabled_via_env_child_process() {
        expect(run_child_with_env({{"SCOPETIMER_PROBE", "disabled_labels"}, {"SCOPE_TIMER", "0"}}) == 0,
               "runtime-disabled macros do not evaluate labels");
        char templ[] = "/tmp/scopetimerXXXXXX";
        char* tdir = ::mkdtemp(templ);
        std::string tmpdir = tdir ? std::string(tdir) : s_test_log_directory;
        int rc = run_child_with_env({{"SCOPE_TIMER","0"},{"SCOPE_TIMER_FORMAT","MICROS"},{"SCOPE_TIMER_DIR",tmpdir}});
        expect(rc == 0, "disabled via env executed in child process");
    }

    static void test_hot_path_disabled_via_env_child_process() {
        char templ[] = "/tmp/scopetimer_hotpath_disabledXXXXXX";
        char* tdir = ::mkdtemp(templ);
        std::string tmpdir = tdir ? std::string(tdir) : s_test_log_directory;
        const std::string logfile = tmpdir + "/ScopeTimer.log";
        std::remove(logfile.c_str());

        int rc = run_child_with_env({
            {"SCOPETIMER_PROBE", "hotpath_disabled"},
            {"SCOPE_TIMER", "0"},
            {"SCOPE_TIMER_FORMAT", "MICROS"},
            {"SCOPE_TIMER_DIR", tmpdir}
        });
        expect(rc == 0, "hot-path disabled via env executed in child process");

        std::ifstream in(logfile, std::ios::binary);
        expect(!in.good(), "hot-path disabled via env does not create a log file");

        std::remove(logfile.c_str());
        if (tdir) {
            ::rmdir(tmpdir.c_str());
        }
    }

    static void test_thread_buffered_sink_flushes_on_process_exit() {
        char templ[] = "/tmp/scopetimer_bufferedXXXXXX";
        char* tdir = ::mkdtemp(templ);
        std::string tmpdir = tdir ? std::string(tdir) : s_test_log_directory;
        const std::string logfile = tmpdir + "/ScopeTimer.log";
        std::remove(logfile.c_str());

        int rc = run_child_with_env({
            {"SCOPETIMER_PROBE", "buffered_exit"},
            {"SCOPE_TIMER_DIR", tmpdir},
            {"SCOPE_TIMER_FORMAT", "MICROS"}
        });
        expect(rc == 0, "thread-buffered sink child process exited cleanly");

        std::ifstream in(logfile, std::ios::binary);
        std::string content;
        if (in) {
            content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        expect(content.find("tests:buffered:process_exit") != std::string::npos,
               "thread-buffered sink flushes pending data on process exit");

        std::remove(logfile.c_str());
        if (tdir) {
            ::rmdir(tmpdir.c_str());
        }
    }

    static void test_async_sink_flushes_on_process_exit() {
        char templ[] = "/tmp/scopetimer_asyncXXXXXX";
        char* tdir = ::mkdtemp(templ);
        std::string tmpdir = tdir ? std::string(tdir) : s_test_log_directory;
        const std::string logfile = tmpdir + "/ScopeTimer.log";
        std::remove(logfile.c_str());

        int rc = run_child_with_env({
            {"SCOPETIMER_PROBE", "async_exit"},
            {"SCOPE_TIMER_DIR", tmpdir},
            {"SCOPE_TIMER_FORMAT", "MICROS"}
        });
        expect(rc == 0, "async sink child process exited cleanly");

        std::ifstream in(logfile, std::ios::binary);
        std::string content;
        if (in) {
            content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        expect(content.find("tests:async:process_exit") != std::string::npos,
               "async sink flushes pending data on process exit");

        std::remove(logfile.c_str());
        if (tdir) {
            ::rmdir(tmpdir.c_str());
        }
    }

    static void test_walltime_disable_omits_timestamps() {
        char templ[] = "/tmp/scopetimer_walltimeXXXXXX";
        char* tdir = ::mkdtemp(templ);
        std::string tmpdir = tdir ? std::string(tdir) : s_test_log_directory;
        const std::string logfile = tmpdir + "/ScopeTimer.log";
        std::remove(logfile.c_str());

        int rc = run_child_with_env({
            {"SCOPETIMER_PROBE", "walltime_off"},
            {"SCOPE_TIMER_DIR", tmpdir},
            {"SCOPE_TIMER_WALLTIME", "0"},
            {"SCOPE_TIMER_FORMAT", "MICROS"}
        });
        expect(rc == 0, "walltime-off child process exited cleanly");

        std::ifstream in(logfile, std::ios::binary);
        std::string content;
        if (in) {
            content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        expect(content.find("tests:walltime:off") != std::string::npos,
               "walltime-off child process emitted a log entry");
        expect(content.find("start=") == std::string::npos,
               "walltime-off logging omits start timestamp");
        expect(content.find("end=") == std::string::npos,
               "walltime-off logging omits end timestamp");

        std::remove(logfile.c_str());
        if (tdir) {
            ::rmdir(tmpdir.c_str());
        }
    }

    static void test_disabled_case_insensitivity_child_process() {
        const char* variants[] = {"off", "Off", "FALSE", "False", "nO", " off ", "\tFALSE\t"};
        for (const char* variant : variants) {
            char templ[] = "/tmp/scopetimer_disabled_variantXXXXXX";
            char* tdir = ::mkdtemp(templ);
            std::string tmpdir = tdir ? std::string(tdir) : s_test_log_directory;
            const std::string logfile = tmpdir + "/ScopeTimer.log";
            std::remove(logfile.c_str());
            std::vector<std::pair<std::string,std::string>> env = {
                {"SCOPE_TIMER", variant},
                {"SCOPE_TIMER_FORMAT", "MICROS"},
                {"SCOPE_TIMER_DIR", tmpdir}
            };
            int rc = run_child_with_env(env);
            const std::string msg = std::string("disabled env variant '") + variant + "' handled in child process";
            expect(rc == 0, msg.c_str());
            std::ifstream in(logfile, std::ios::binary);
            const std::string logMsg = std::string("disabled env variant '") + variant + "' suppresses logging";
            expect(!in.good(), logMsg.c_str());
            std::remove(logfile.c_str());
            if (tdir) {
                ::rmdir(tmpdir.c_str());
            }
        }
    }

    static void test_bad_env_values_child_process() {
        int rc = run_child_with_env({{"SCOPE_TIMER_DIR","/definitely/does/not/exist"},{"SCOPE_TIMER_FLUSH_N","bogus"},{"SCOPE_TIMER_FORMAT","WONKY"}});
        expect(rc == 0, "bad env values handled in child process");
    }

    static void test_flushN_variants_child_process() {
        const std::pair<const char*, const char*> cases[] = {
            {"SCOPE_TIMER_FLUSH_N",""}, {"SCOPE_TIMER_FLUSH_N","0"}, {"SCOPE_TIMER_FLUSH_N","1"},
            {"SCOPE_TIMER_FLUSH_N","5"}, {"SCOPE_TIMER_FLUSH_N","-1"}, {"SCOPE_TIMER_FLUSH_N","bogus"},
        };
        for (const auto& kv : cases) {
            int rc = run_child_with_env({{kv.first, kv.second},{"SCOPE_TIMER_FORMAT","MICROS"}});
            expect(rc == 0, "flush N variant executed in child process");
        }
    }

    static void test_direct_sink_flush_counter_cadence_child_process() {
        const int rc = run_child_with_env({
            {"SCOPETIMER_PROBE", "direct_flush_counter"},
            {"SCOPE_TIMER_FLUSH_N", "5"},
            {"SCOPE_TIMER_WALLTIME", "0"},
        });
        expect(rc == 0, "direct sink flush counter resets at the configured cadence");
    }

    static void test_logdir_edge_cases_child_process() {
        int rc1 = run_child_with_env({{"SCOPE_TIMER_DIR","/definitely-not-a-real-dir-xyz"},{"SCOPE_TIMER_FORMAT","MICROS"}});
        expect(rc1 == 0, "non-existent log dir handled in child process");
        char templ[] = "/tmp/scopetimer_ldirXXXXXX";
        char* tdir = ::mkdtemp(templ);
        std::string tmpdir = tdir ? std::string(tdir) : s_test_log_directory;
        int rc2 = run_child_with_env({{"SCOPE_TIMER_DIR", tmpdir},{"SCOPE_TIMER_FORMAT","MICROS"}});
        expect(rc2 == 0, "valid log dir handled in child process");
    }

    static void test_logfile_null_branch() {
        // Point log dir to a path that (very likely) does not exist so the default sink fails to open.
        std::string bogus = "/tmp/scopetimer_no_such_dir_" + std::to_string(::getpid());
        ::setenv("SCOPE_TIMER_DIR", bogus.c_str(), 1);
        ::setenv("SCOPE_TIMER_FORMAT", "MICROS", 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(bogus);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        {
            SCOPE_TIMER("tests:logfile_null_branch");
            busyFor(50us);
        }

        struct stat st{};
        int dir_rc = ::stat(bogus.c_str(), &st);
        expect(dir_rc != 0, "default sink: invalid dir not created by library");

        std::string logfile = bogus + "/scopetimer.log";
        int file_rc = ::stat(logfile.c_str(), &st);
        expect(file_rc != 0, "default sink: no logfile created when dir invalid");
        expect(::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests() == -1,
               "default sink keeps fd closed after failure");
    }

    static void test_logfile_failure_cache_branch() {
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
        std::string bogus = "/tmp/scopetimer_cached_fail_" + std::to_string(::getpid()) + "_dir";
        ::rmdir(bogus.c_str());
        ::setenv("SCOPE_TIMER_DIR", bogus.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(bogus);

        bool firstAttempt = ::xyzzy::scopetimer::ScopeTimer::ensureLogFdOpen();
        expect(!firstAttempt, "ensureLogFdOpen fails for invalid directory");
        bool secondAttempt = ::xyzzy::scopetimer::ScopeTimer::ensureLogFdOpen();
        expect(!secondAttempt, "ensureLogFdOpen skips repeated attempts for same bad path");

        std::this_thread::sleep_for(110ms);
        const int mkdirResult = ::mkdir(bogus.c_str(), 0700);
        const bool recovered = mkdirResult == 0
            && ::xyzzy::scopetimer::ScopeTimer::ensureLogFdOpen();
        expect(recovered, "ensureLogFdOpen retries and recovers after a transient failure");
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
        std::remove((bogus + "/ScopeTimer.log").c_str());
        ::rmdir(bogus.c_str());

        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
    }

    static void test_default_sink_rejects_symlink_logfile() {
        char templ[] = "/tmp/scopetimer_symlinkXXXXXX";
        char* rawDir = ::mkdtemp(templ);
        if (!rawDir) {
            expect(false, "created temporary directory for symlink log test");
            return;
        }
        const std::string dir = rawDir;
        const std::string target = dir + "/target";
        const std::string link = dir + "/ScopeTimer.log";
        {
            std::ofstream output(target, std::ios::binary);
            output << "sentinel";
        }
        const int linkResult = ::symlink(target.c_str(), link.c_str());

        ::setenv("SCOPE_TIMER_DIR", dir.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(dir);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
        ::xyzzy::scopetimer::ScopeTimer::defaultSinkWrite("must-not-follow", 15U);

        std::ifstream input(target, std::ios::binary);
        std::string content((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        expect(
            linkResult == 0
                && ::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests() == -1
                && content == "sentinel",
            "default sink refuses symlinked ScopeTimer.log files"
        );

        ::unlink(link.c_str());
        std::remove(target.c_str());
        ::rmdir(dir.c_str());
        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
    }

    static void test_default_sink_rejects_hard_linked_logfile() {
        char templ[] = "/tmp/scopetimer_hardlinkXXXXXX";
        char* rawDir = ::mkdtemp(templ);
        if (!rawDir) {
            expect(false, "created temporary directory for hard-link log test");
            return;
        }
        const std::string dir = rawDir;
        const std::string logfile = dir + "/ScopeTimer.log";
        const std::string alias = dir + "/ScopeTimer.alias";
        {
            std::ofstream output(logfile, std::ios::binary);
            output << "sentinel";
        }
        const int linkResult = ::link(logfile.c_str(), alias.c_str());

        ::setenv("SCOPE_TIMER_DIR", dir.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(dir);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
        ::xyzzy::scopetimer::ScopeTimer::defaultSinkWrite("must-not-append", 15U);

        std::ifstream input(logfile, std::ios::binary);
        std::string content((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        expect(
            linkResult == 0
                && ::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests() == -1
                && content == "sentinel",
            "default sink refuses hard-linked ScopeTimer.log files"
        );

        ::unlink(alias.c_str());
        std::remove(logfile.c_str());
        ::rmdir(dir.c_str());
        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
    }

    static void test_static_lifetime_child_probes() {
        for (const char* mode : {"static_buffered", "static_async", "static_failure_cache"}) {
            const int rc = run_child_with_env({
                {"SCOPETIMER_PROBE", mode},
                {"SCOPE_TIMER_DIR", s_test_log_directory},
            });
            const std::string message = std::string("static timer teardown probe '")
                + mode + "' exits cleanly";
            expect(rc == 0, message.c_str());
        }
    }

    static void test_log_fd_has_cloexec() {
        ::xyzzy::scopetimer::ScopeTimer::setLogSinkForTests(nullptr, nullptr);
        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
        ::xyzzy::scopetimer::ScopeTimer::resetLogDirectoryForTests(s_test_log_directory);
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();

        bool opened = ::xyzzy::scopetimer::ScopeTimer::ensureLogFdOpen();
        expect(opened, "ensureLogFdOpen opens fd for cloexec test");

        int fd = ::xyzzy::scopetimer::ScopeTimer::defaultLogFdForTests();
        int flags = ::fcntl(fd, F_GETFD);
        expect(flags != -1 && (flags & FD_CLOEXEC), "log fd has FD_CLOEXEC set");

        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
    }

    // --------- bootstrapping helpers ---------
    static bool initialize_test_log_directory() {
        char templ[] = "/tmp/scopetimer_suiteXXXXXX";
        if (char* directory = ::mkdtemp(templ)) {
            s_test_log_directory = directory;
            return true;
        }
        return false;
    }

    static void configure_test_environment() {
        // Formatter and wall-time settings are cached on first use. Pin them
        // before any timer is constructed so ambient developer/CI variables
        // cannot change the meaning of filesystem assertions later in the run.
        ::setenv("SCOPE_TIMER_FORMAT", "MILLIS", 1);
        ::setenv("SCOPE_TIMER_WALLTIME", "1", 1);
        ::setenv("SCOPE_TIMER_FLUSH_N", "1", 1);
        ::setenv("SCOPE_TIMER_DIR", s_test_log_directory.c_str(), 1);
    }

    static void cleanup_test_log_directory() {
        ::xyzzy::scopetimer::ScopeTimer::closeLogFdForTests();
        if (!s_test_log_directory.empty()) {
            const std::string logPath = s_test_log_directory + "/ScopeTimer.log";
            std::remove(logPath.c_str());
            ::rmdir(s_test_log_directory.c_str());
            s_test_log_directory.clear();
        }
    }

    static void init_exe_path(int argc, char** argv) {
        if (argc > 0 && argv && argv[0]) {
            char buf[4096];
            if (::realpath(argv[0], buf)) s_exe_path = buf; else s_exe_path = argv[0];
        } else {
            s_exe_path = "./scopetimer_tests";
        }
    }

    static void test_init_exe_path_default_path() {
        std::string original = s_exe_path;
        init_exe_path(0, nullptr);
        expect(s_exe_path == "./scopetimer_tests", "init_exe_path falls back to default binary path");

        if (!original.empty()) {
            std::vector<char> buf(original.begin(), original.end());
            buf.push_back('\0');
            char* fakeArgv[] = { buf.data() };
            init_exe_path(1, fakeArgv);
        }
    }

    // state
    static inline int s_failures;
    static inline std::string s_exe_path;
    static inline std::string s_test_log_directory;
};

}} // namespace xyzzy::scopetimer

namespace {
[[maybe_unused]] void compile_public_thread_buffered_sink_macros() {
#ifndef NDEBUG
    SCOPE_TIMER_ENABLE_THREAD_BUFFERED_SINK(1024U);
    SCOPE_TIMER_DISABLE_THREAD_BUFFERED_SINK();
    SCOPE_TIMER_ENABLE_ASYNC_SINK(1024U);
    SCOPE_TIMER_DISABLE_ASYNC_SINK();
    {
        SCOPE_TIMER_HOT_PATH("tests:compile:hot_path");
    }
#endif
}
} // namespace

// C-style main that forwards to our friend-test class driver.
int main(int argc, char** argv) {
    return xyzzy::scopetimer::ScopeTimer_TestFriend::run_all(argc, argv) == 0 ? 0 : 1;
}
