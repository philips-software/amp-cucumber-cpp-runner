#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber/gherkin/IdGenerator.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/StepType.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/util/HookData.hpp"
#include "cucumber_cpp/library/util/HookFactory.hpp"
#include "cucumber_cpp/library/util/StepFactory.hpp"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace cucumber_cpp::library::support
{
    bool SourceLocationOrder::operator()(const cucumber::cucumber_expressions::SourceLocation& lhs, const cucumber::cucumber_expressions::SourceLocation& rhs) const
    {
        return std::make_tuple(std::string_view{ lhs.file_name() }, lhs.line()) < std::make_tuple(std::string_view{ rhs.file_name() }, rhs.line());
    }

    DefinitionRegistration& DefinitionRegistration::Instance()
    {
        static DefinitionRegistration instance;
        return instance;
    }

    void DefinitionRegistration::RegisterPlugin(DefinitionRegistration& plugin)
    {
        if (&plugin == this)
            return;

        if (std::find(plugins.begin(), plugins.end(), &plugin) != plugins.end())
        {
            return;
        }

        plugins.push_back(&plugin);
    }

    void DefinitionRegistration::UnregisterPlugins()
    {
        plugins.clear();
        registry.clear();
        customParameters.clear();
    }

    void DefinitionRegistration::TakeSnapshot()
    {
        if (staticRegistry.empty() && staticCustomParameters.empty())
        {
            staticRegistry = std::move(registry);
            staticCustomParameters = std::move(customParameters);
        }
    }

    void DefinitionRegistration::LoadIds(cucumber::gherkin::IdGeneratorPtr idGenerator)
    {
        const auto assignGenerator = [&idGenerator](auto& entry)
        {
            entry.id = idGenerator->NextId();
        };

        for (auto& [key, item] : staticRegistry)
            std::visit(assignGenerator, item);

        for (auto& [key, item] : registry)
            std::visit(assignGenerator, item);

        for (auto* plugin : plugins)
            for (auto& [key, item] : plugin->registry)
                std::visit(assignGenerator, item);
    }

    std::vector<HookEntry> DefinitionRegistration::GetHooks()
    {
        std::vector<HookEntry> result;

        auto collectHooks = [&result](auto& reg)
        {
            for (auto& [key, entry] : reg)
                if (std::holds_alternative<HookEntry>(entry))
                    result.push_back(std::get<HookEntry>(entry));
        };

        collectHooks(staticRegistry);
        collectHooks(registry);

        for (auto* plugin : plugins)
            collectHooks(plugin->registry);

        return result;
    }

    std::set<cucumber::cucumber_expressions::CustomParameterEntry, std::less<>> DefinitionRegistration::GetRegisteredParameters() const
    {
        auto result = staticCustomParameters;
        result.insert(customParameters.begin(), customParameters.end());

        for (const auto* plugin : plugins)
            result.insert(plugin->customParameters.begin(), plugin->customParameters.end());

        return result;
    }

    std::size_t DefinitionRegistration::Register(Hook hook, util::HookType hookType, util::HookFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation)
    {
        registry.try_emplace(sourceLocation, HookEntry{ hookType, hook, factory, sourceLocation });
        return registry.size();
    }

    std::size_t DefinitionRegistration::Register(GlobalHook hook, util::HookType hookType, util::HookFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation)
    {
        registry.try_emplace(sourceLocation, HookEntry{ hookType, hook, factory, sourceLocation });
        return registry.size();
    }

    std::size_t DefinitionRegistration::Register(std::string_view matcher, StepType stepType, util::StepFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation)
    {
        registry.try_emplace(sourceLocation, StepStringRegistration::Entry{ stepType, std::string{ matcher }, factory, sourceLocation });
        return registry.size();
    }
}
