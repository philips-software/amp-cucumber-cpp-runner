#include "cucumber_cpp/library/util/TransformStepMatchArgumentsList.hpp"
#include "cucumber/messages/StepMatchArgumentsList.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/TransformArgument.hpp"
#include <algorithm>
#include <iterator>

namespace cucumber_cpp::library::util
{
    ExecuteArgs StepMatchArgumentsListToExecuteArgs(const cucumber::messages::StepMatchArgumentsList& args)
    {
        ExecuteArgs executeArgs;
        executeArgs.reserve(args.stepMatchArguments.size());
        std::transform(args.stepMatchArguments.begin(), args.stepMatchArguments.end(), std::back_inserter(executeArgs), [](const auto& arg)
            {
                return util::ToArgument(arg);
            });
        return executeArgs;
    }
}
