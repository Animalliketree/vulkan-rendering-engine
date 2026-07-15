#ifndef SRC_UTILS_EXIT_CODES_HPP_
#define SRC_UTILS_EXIT_CODES_HPP_

namespace utils {
enum class ExitCode {
    Success = 0,
    ErrorUnknown = 1,
    ErrorBadUnwrap = 2,
    ErrorIO = 3,
    ErrorFileDoesNotExist = 4,
};
}  // namespace utils
#endif  // SRC_UTILS_EXIT_CODES_HPP_