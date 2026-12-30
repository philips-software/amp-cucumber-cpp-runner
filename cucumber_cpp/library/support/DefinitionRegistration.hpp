#ifndef SUPPORT_DEFINITION_REGISTRATION_HPP
#define SUPPORT_DEFINITION_REGISTRATION_HPP

#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber_cpp/library/support/BindingSession.hpp"
#include "cucumber_cpp/library/support/HookRegistry.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/StepType.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/util/HookData.hpp"
#include "cucumber_cpp/library/util/HookFactory.hpp"
#include "cucumber_cpp/library/util/StepFactory.hpp"
#include <cstddef>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <typeinfo>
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

        std::size_t RegisterBinding(BindingDescriptor descriptor);
        [[nodiscard]] std::vector<BindingDescriptor> GetBindings() const;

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
        std::size_t Register(Entry entry, std::string name, cucumber::cucumber_expressions::SourceLocation sourceLocation);

        std::set<cucumber::cucumber_expressions::CustomParameterEntry, std::less<>> customParameters;

        std::vector<DefinitionRegistration*> plugins;

        std::set<cucumber::cucumber_expressions::CustomParameterEntry, std::less<>> staticCustomParameters;
        std::vector<BindingDescriptor> bindings;
        std::vector<BindingDescriptor> staticBindings;
    };

    //////////////////////////
    //    implementation    //
    //////////////////////////

    template<class T>
    std::size_t DefinitionRegistration::Register(Hook hook, util::HookType hookType, cucumber::cucumber_expressions::SourceLocation sourceLocation) noexcept(true)
    {
        return Instance().Register(HookEntry{ hookType, hook, util::HookBodyFactory<T>, sourceLocation }, typeid(T).name(), sourceLocation);
    }

    template<class T>
    std::size_t DefinitionRegistration::Register(GlobalHook hook, util::HookType hookType, cucumber::cucumber_expressions::SourceLocation sourceLocation) noexcept(true)
    {
        return Instance().Register(HookEntry{ hookType, hook, util::HookBodyFactory<T>, sourceLocation }, typeid(T).name(), sourceLocation);
    }

    template<class T>
    std::size_t DefinitionRegistration::Register(std::string_view matcher, StepType stepType, cucumber::cucumber_expressions::SourceLocation sourceLocation) noexcept(true)
    {
        return Instance().Register(StepStringRegistration::Entry{ stepType, std::string{ matcher }, util::StepBodyFactory<T>, sourceLocation }, typeid(T).name(), sourceLocation);
    }

    template<class Transformer, class TReturn>
    std::size_t DefinitionRegistration::Register(cucumber::cucumber_expressions::CustomParameterEntryParams params, cucumber::cucumber_expressions::SourceLocation location) noexcept(true)
    {
        auto& instance = Instance();
        instance.customParameters.emplace(params, instance.customParameters.size() + 1, location);

        cucumber::cucumber_expressions::ConverterTypeMap<TReturn>::Instance().Emplace(params.name, Transformer::Transform);

        return instance.customParameters.size();
    }
}

#endif
