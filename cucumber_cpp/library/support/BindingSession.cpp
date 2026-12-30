#include "cucumber_cpp/library/support/BindingSession.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/gherkin/IdGenerator.hpp"
#include "cucumber_cpp/library/support/BindingValidation.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include "cucumber_cpp/library/support/HookRegistry.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include <exception>
#include <list>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace cucumber_cpp::library::support
{
    void BindingSession::Load(const DefinitionRegistration& registration)
    {
        if (!instances.empty())
        {
            throw std::logic_error{ "Bindings have already been loaded for this run" };
        }

        for (const auto& descriptor : registration.GetBindings())
        {
            try
            {
                instances.push_back(descriptor.factory());
                instances.back()->LoadInto(*this);
            }
            catch (const std::exception& error)
            {
                throw std::runtime_error{ "Cannot load binding " + descriptor.name + " at " +
                                          descriptor.location.file_name() + ":" + std::to_string(descriptor.location.line()) + ": " + error.what() };
            }
        }
    }

    void BindingSession::Validate(cucumber::cucumber_expressions::ParameterRegistry& parameters) const
    {
        for (const auto& entry : entries)
        {
            if (const auto* step = std::get_if<StepStringRegistration::Entry>(&entry); step != nullptr && step->argumentTypes)
            {
                ValidateBindingStep(step->regex, *step->argumentTypes, parameters, step->sourceLocation);
            }
        }
    }

    void BindingSession::LoadIds(const cucumber::gherkin::IdGeneratorPtr& idGenerator)
    {
        for (auto& entry : entries)
        {
            std::visit([&idGenerator](auto& definition)
                {
                    definition.id = idGenerator->NextId();
                },
                entry);
        }
    }

    void BindingSession::RegisterDefinitions(const SupportCodeLibrary& supportCodeLibrary) const
    {
        for (const auto& entry : entries)
        {
            if (const auto* step = std::get_if<StepStringRegistration::Entry>(&entry))
            {
                supportCodeLibrary.stepRegistry.Register(*step);
            }
            else
            {
                supportCodeLibrary.hookRegistry.Register(std::get<HookEntry>(entry));
            }
        }
    }

    void BindingSession::Add(Entry entry)
    {
        if (auto* hook = std::get_if<HookEntry>(&entry))
        {
            if (hook->expression)
            {
                hookStrings.emplace_back(*hook->expression);
                hook->expression = hookStrings.back();
            }
            if (hook->name)
            {
                hookStrings.emplace_back(*hook->name);
                hook->name = hookStrings.back();
            }
        }
        entries.push_back(std::move(entry));
    }

    const std::list<Entry>& BindingSession::Entries() const
    {
        return entries;
    }
}
