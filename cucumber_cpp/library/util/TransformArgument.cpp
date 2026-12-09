
#include "cucumber_cpp/library/util/TransformArgument.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/messages/Group.hpp"
#include "cucumber/messages/StepMatchArgument.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include <algorithm>
#include <iterator>
#include <optional>
#include <string>

namespace cucumber_cpp::library::util
{
    namespace
    {
        std::optional<std::string> ToString(const cucumber::messages::Group& group)
        {
            return group.value;
        }

        cucumber::cucumber_expressions::ConvertFunctionArg GroupToArgumentGroup(const cucumber::messages::Group& group)
        {
            if (!group.children.has_value() || group.children->empty())
                return { group.value };

            cucumber::cucumber_expressions::ConvertFunctionArg strings;
            strings.reserve(group.children->size());
            std::transform(group.children->begin(), group.children->end(), std::back_inserter(strings), [](const auto& child)
                {
                    return ToString(child);
                });

            return strings;
        }
    }

    Argument ToArgument(const cucumber::messages::StepMatchArgument& argument)
    {
        return {
            argument.parameterTypeName.value_or(""),
            GroupToArgumentGroup(argument.group),
        };
    }
}
