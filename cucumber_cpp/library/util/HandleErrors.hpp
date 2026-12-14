#ifndef UTIL_HANDLE_ERRORS_HPP
#define UTIL_HANDLE_ERRORS_HPP

#include <string_view>

namespace cucumber_cpp::library::util
{
    struct TestStepResult;

    // Exception type for errors that do not originate from an exception, e.g. GoogleTest assertion failures
    inline constexpr std::string_view nonExceptionErrorType = "non-exception";

    // Records an error in testStepResult.exception and mirrors it to testStepResult.message.
    // Later errors are appended to both, and the exception keeps the type of the first error.
    void AppendError(TestStepResult& testStepResult, std::string_view type, std::string_view message);

    void HandleErrors(TestStepResult& testStepResult);
}

#endif
