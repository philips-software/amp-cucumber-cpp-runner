#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber_cpp/library/support/BindingSession.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace cucumber_cpp::library::support
{
    namespace
    {
        class LegacyDefinitionBinding : public BindingInstance
        {
        public:
            explicit LegacyDefinitionBinding(Entry entry)
                : entry{ std::move(entry) }
            {}

            void LoadInto(BindingSession& session) override
            {
                session.Add(entry);
            }

        private:
            Entry entry;
        };
    }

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
        {
            return;
        }

        if (std::find(plugins.begin(), plugins.end(), &plugin) != plugins.end())
        {
            return;
        }

        plugins.push_back(&plugin);
    }

    void DefinitionRegistration::UnregisterPlugins()
    {
        plugins.clear();
        customParameters.clear();
        bindings.clear();
    }

    void DefinitionRegistration::TakeSnapshot()
    {
        if (staticBindings.empty() && staticCustomParameters.empty())
        {
            staticCustomParameters = std::move(customParameters);
            staticBindings = std::move(bindings);
        }
    }

    std::size_t DefinitionRegistration::RegisterBinding(BindingDescriptor descriptor)
    {
        bindings.push_back(std::move(descriptor));
        return bindings.size();
    }

    std::vector<BindingDescriptor> DefinitionRegistration::GetBindings() const
    {
        std::vector<BindingDescriptor> result;
        const auto appendBindings = [&result](const auto& descriptors)
        {
            auto sorted = descriptors;
            std::stable_sort(sorted.begin(), sorted.end(), [](const BindingDescriptor& lhs, const BindingDescriptor& rhs)
                {
                    return SourceLocationOrder{}(lhs.location, rhs.location);
                });
            result.insert(result.end(), sorted.begin(), sorted.end());
        };
        appendBindings(staticBindings);
        appendBindings(bindings);
        for (const auto* plugin : plugins)
        {
            appendBindings(plugin->bindings);
        }
        return result;
    }

    std::set<cucumber::cucumber_expressions::CustomParameterEntry, std::less<>> DefinitionRegistration::GetRegisteredParameters() const
    {
        auto result = staticCustomParameters;
        result.insert(customParameters.begin(), customParameters.end());

        for (const auto* plugin : plugins)
        {
            result.insert(plugin->customParameters.begin(), plugin->customParameters.end());
        }

        return result;
    }

    std::size_t DefinitionRegistration::Register(Entry entry, std::string name, cucumber::cucumber_expressions::SourceLocation sourceLocation)
    {
        return RegisterBinding({ [entry = std::move(entry)]()
            {
                return std::make_unique<LegacyDefinitionBinding>(entry);
            },
            std::move(name), sourceLocation });
    }
}
