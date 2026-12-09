#ifndef UTIL_GET_WORST_TEST_STEP_RESULT_HPP
#define UTIL_GET_WORST_TEST_STEP_RESULT_HPP

#include "cucumber/messages/TestStepResult.hpp"
#include <vector>

namespace cucumber_cpp::library::util
{
    cucumber::messages::TestStepResult GetWorstTestStepResult(const std::vector<cucumber::messages::TestStepResult>& testStepResults);
}

#endif
