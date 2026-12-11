#ifndef UTIL_EXECUTE_AND_CATCH_EXCEPTIONS_HPP
#define UTIL_EXECUTE_AND_CATCH_EXCEPTIONS_HPP

namespace cucumber_cpp::library::util
{
    struct TestStepResult;

    void HandleErrors(TestStepResult& testStepResult);
}

#endif
