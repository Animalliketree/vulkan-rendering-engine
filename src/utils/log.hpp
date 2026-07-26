#ifndef SRC_UTILS_LOG_HPP_
#define SRC_UTILS_LOG_HPP_

#include <cstdio>
#include <chrono>
#include <format>
#include <string>

namespace utils {
class Logger {
 public:
    enum class Rank {
        /* Useful for bug tracking */
        Trace,
        /* Information relevant to troubleshooting */
        Debug,
        /* User-driven or system-specific information */
        Info,
        /* Notable event */
        Notice,
        /* Undesired behaviour but not an error */
        Warn,
        /* Any errors returned by APIs, etc. */
        Error,
        /* Requires immediate action, signifies end of program. */
        Fatal
    };

    Logger() noexcept {
        log_file_ = fopen(
            std::format("../../{0:%F}_{0:%H}_{0:%M}_{0:%S}", std::chrono::utc_clock::now()).data(),
            "a"
        );
        if (log_file_ == nullptr) {
            printf("[FATAL] Failed to open log file: Unknown reason\n");
            std::abort();
        }
    }
    ~Logger() noexcept {
        if (log_file_ != nullptr)
            fclose(log_file_);

        log_file_ = nullptr;
    }

    void
    log(const Rank rank, const std::string str) noexcept {
        const std::string datetime = std::format("{0:%F} {0:%T}", std::chrono::utc_clock::now());
        std::string msg = datetime + " [" + to_string(rank).data() + "] " + str + "\n";
        printf("%s", msg.data());
        fwrite(msg.data(), 1, msg.size(), log_file_);
    }

    template<class... Args>
    void
    log(const Rank rank, const std::format_string<Args...> fmt, Args&&... args) noexcept {
        const std::string datetime = std::format("{0:%F} {0:%T}", std::chrono::utc_clock::now());
        std::string msg =
            datetime
            + " [" + to_string(rank).data() + "] "
            + std::vformat(fmt.get(), std::make_format_args(args...))
            + "\n";
        printf("%s", msg.data());
        fwrite(msg.data(), 1, msg.size(), log_file_);
    }

 private:
    constexpr std::string_view to_string(Rank r) {
        switch (r) {
            case Rank::Trace:  return "TRACE";
            case Rank::Debug:  return "DEBUG";
            case Rank::Info:   return "INFO";
            case Rank::Notice: return "NOTICE";
            case Rank::Warn:   return "WARN";
            case Rank::Error:  return "ERROR";
            case Rank::Fatal:  return "FATAL";
            default: abort();
        }
    }

    FILE *log_file_ = nullptr;
};
}  // namespace utils

#endif  // SRC_UTILS_LOG_HPP_
