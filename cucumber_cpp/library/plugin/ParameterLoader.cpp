#include "cucumber_cpp/library/plugin/ParameterLoader.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include <string>

namespace cucumber_cpp::library::plugin
{
    void ParameterLoader::Load(const support::DefinitionRegistration& registration, cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry)
    {
        const auto& existingParameters = parameterRegistry.GetParameters();

        for (const auto& parameter : registration.GetRegisteredParameters())
        {
            if (existingParameters.count(parameter.params.name) == 0)
            {
                parameterRegistry.AddParameter(
                    cucumber::cucumber_expressions::ParameterType{
                        parameter.params.name,
                        { std::string(parameter.params.regex) },
                        /* isBuiltin */ false,
                        parameter.params.useForSnippets,
                        /* preferForRegexMatch */ false,
                        parameter.location,
                    });
            }
        }
    }
}
