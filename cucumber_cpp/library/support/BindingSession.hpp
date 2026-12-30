#ifndef SUPPORT_BINDING_SESSION_HPP
#define SUPPORT_BINDING_SESSION_HPP

#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber/gherkin/IdGenerator.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include <functional>
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace cucumber_cpp::library::support
{
    struct DefinitionRegistration;
    struct BindingSession;

    struct BindingInstance
    {
        virtual ~BindingInstance() = default;
        virtual void LoadInto(BindingSession& session) = 0;
    };

    struct BindingDescriptor
    {
        using Factory = std::function<std::unique_ptr<BindingInstance>()>;

        Factory factory;
        std::string name;
        cucumber::cucumber_expressions::SourceLocation location;
    };

    struct BindingSession
    {
        BindingSession() = default;
        BindingSession(const BindingSession&) = delete;
        BindingSession& operator=(const BindingSession&) = delete;
        BindingSession(BindingSession&&) = delete;
        BindingSession& operator=(BindingSession&&) = delete;

        void Load(const DefinitionRegistration& registration);
        /// Checks the argument types of every step that declares them against its expression and the registered converters.
        /// @param parameters The parameter registry; all custom parameters must already be loaded.
        /// @throws std::runtime_error naming the step's location and pattern when the expression is invalid or an argument count or type does not match.
        void Validate(cucumber::cucumber_expressions::ParameterRegistry& parameters) const;
        void LoadIds(const cucumber::gherkin::IdGeneratorPtr& idGenerator);
        void RegisterDefinitions(const SupportCodeLibrary& supportCodeLibrary) const;
        void Add(Entry entry);

        [[nodiscard]] const std::list<Entry>& Entries() const;

    private:
        // Instances outlive callbacks captured by entry factories.
        std::vector<std::unique_ptr<BindingInstance>> instances;
        std::list<std::string> hookStrings;
        // A list keeps entries at stable addresses: the registries reference them.
        std::list<Entry> entries;
    };
}

#endif
