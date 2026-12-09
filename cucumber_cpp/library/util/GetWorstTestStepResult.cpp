#include "cucumber_cpp/library/util/GetWorstTestStepResult.hpp"
#include "cucumber/messages/TestStepResult.hpp"
#include "cucumber/messages/TestStepResultStatus.hpp"
#include <algorithm>
#include <type_traits>
#include <vector>

namespace cucumber_cpp::library::util
{
    namespace
    {
        const auto to_underlying = [](const auto& value)
        {
            return static_cast<std::underlying_type_t<std::decay_t<decltype(value)>>>(value);
        };

        const auto compare = [](const cucumber::messages::TestStepResult& a, const cucumber::messages::TestStepResult& b)
        {
            return to_underlying(a.status) < to_underlying(b.status);
        };
    }

    cucumber::messages::TestStepResult GetWorstTestStepResult(const std::vector<cucumber::messages::TestStepResult>& testStepResults)
    {
        if (testStepResults.empty())
        {
            cucumber::messages::TestStepResult testStepResult{};
            testStepResult.status = cucumber::messages::TestStepResultStatus::PASSED;
            return testStepResult;
        }

        return *std::max_element(testStepResults.begin(), testStepResults.end(), compare);
    }
}
