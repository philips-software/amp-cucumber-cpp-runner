#ifndef SUPPORT_DEFINITION_REGISTRATION_HPP
#define SUPPORT_DEFINITION_REGISTRATION_HPP

#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber/gherkin/IdGenerator.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/StepType.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/util/HookData.hpp"
#include "cucumber_cpp/library/util/HookFactory.hpp"
#include "cucumber_cpp/library/util/StepFactory.hpp"
#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <string_view>
#include <variant>
#include <vector>

namespace cucumber_cpp::library::support
{
    struct DefinitionRegistration
    {
    private:
        DefinitionRegistration() = default;

    public:
        static DefinitionRegistration& Instance();

        void RegisterPlugin(DefinitionRegistration& plugin);
        void UnregisterPlugins();

        void TakeSnapshot();

        void LoadIds(cucumber::gherkin::IdGeneratorPtr idGenerator);

        template<class T>
        void ForEachRegisteredStep(const T& func);

        template<class T>
        void ForEachRegisteredEntry(const T& func) const;

        std::vector<HookEntry> GetHooks();

        [[nodiscard]] std::set<cucumber::cucumber_expressions::CustomParameterEntry, std::less<>> GetRegisteredParameters() const;

        template<class T>
        static std::size_t Register(Hook hook, util::HookType hookType, cucumber::cucumber_expressions::SourceLocation sourceLocation = cucumber::cucumber_expressions::SourceLocation::current()) noexcept(true);

        template<class T>
        static std::size_t Register(GlobalHook hook, util::HookType hookType, cucumber::cucumber_expressions::SourceLocation sourceLocation = cucumber::cucumber_expressions::SourceLocation::current()) noexcept(true);

        template<class T>
        static std::size_t Register(std::string_view matcher, StepType stepType, cucumber::cucumber_expressions::SourceLocation sourceLocation = cucumber::cucumber_expressions::SourceLocation::current()) noexcept(true);

        template<class Transformer, class TReturn>
        static std::size_t Register(cucumber::cucumber_expressions::CustomParameterEntryParams params, cucumber::cucumber_expressions::SourceLocation location = cucumber::cucumber_expressions::SourceLocation::current()) noexcept(true);

    private:
        std::size_t Register(Hook hook, util::HookType hookType, util::HookFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation);
        std::size_t Register(GlobalHook hook, util::HookType hookType, util::HookFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation);
        std::size_t Register(std::string_view matcher, StepType stepType, util::StepFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation);

        std::map<cucumber::cucumber_expressions::SourceLocation, Entry, SourceLocationOrder> registry;
        std::set<cucumber::cucumber_expressions::CustomParameterEntry, std::less<>> customParameters;

        std::vector<DefinitionRegistration*> plugins;

        std::map<cucumber::cucumber_expressions::SourceLocation, Entry, SourceLocationOrder> staticRegistry;
        std::set<cucumber::cucumber_expressions::CustomParameterEntry, std::less<>> staticCustomParameters;
    };

    //////////////////////////
    //    implementation    //
    //////////////////////////

    template<class T>
    void DefinitionRegistration::ForEachRegisteredStep(const T& func)
    {
        auto forEachStep = [&func](auto& reg)
        {
            for (const auto& [key, entry] : reg)
            {
                if (std::holds_alternative<StepStringRegistration::Entry>(entry))
                {
                    func(std::get<StepStringRegistration::Entry>(entry));
                }
            }
        };

        forEachStep(staticRegistry);
        forEachStep(registry);

        for (auto* plugin : plugins)
            forEachStep(plugin->registry);
    }

    template<class T>
    void DefinitionRegistration::ForEachRegisteredEntry(const T& func) const
    {
        auto forEachEntry = [&func](const auto& reg)
        {
            for (const auto& [key, entry] : reg)
            {
                func(entry);
            }
        };

        forEachEntry(staticRegistry);
        forEachEntry(registry);

        for (const auto* plugin : plugins)
            forEachEntry(plugin->registry);
    }

    template<class T>
    std::size_t DefinitionRegistration::Register(Hook hook, util::HookType hookType, cucumber::cucumber_expressions::SourceLocation sourceLocation) noexcept(true)
    {
        return Instance().Register(hook, hookType, util::HookBodyFactory<T>, sourceLocation);
    }

    template<class T>
    std::size_t DefinitionRegistration::Register(GlobalHook hook, util::HookType hookType, cucumber::cucumber_expressions::SourceLocation sourceLocation) noexcept(true)
    {
        return Instance().Register(hook, hookType, util::HookBodyFactory<T>, sourceLocation);
    }

    template<class T>
    std::size_t DefinitionRegistration::Register(std::string_view matcher, StepType stepType, cucumber::cucumber_expressions::SourceLocation sourceLocation) noexcept(true)
    {
        return Instance().Register(matcher, stepType, util::StepBodyFactory<T>, sourceLocation);
    }

    template<class Transformer, class TReturn>
    std::size_t DefinitionRegistration::Register(cucumber::cucumber_expressions::CustomParameterEntryParams params, cucumber::cucumber_expressions::SourceLocation location) noexcept(true)
    {
        auto& instance = Instance();
        instance.customParameters.emplace(params, instance.customParameters.size() + 1, location);

        cucumber::cucumber_expressions::ConverterTypeMap<TReturn>::Instance()[params.name] = Transformer::Transform;

        return instance.customParameters.size();
    }
}

#endif
