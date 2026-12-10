#ifndef CUCUMBER_CPP_STEPREGISTRY_HPP
#define CUCUMBER_CPP_STEPREGISTRY_HPP

#include "cucumber/cucumber-expressions/Argument.hpp"
#include "cucumber/cucumber-expressions/Matcher.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber/gherkin/IdGenerator.hpp"
#include "cucumber_cpp/library/support/StepType.hpp"
#include "cucumber_cpp/library/util/StepFactory.hpp"
#include <any>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <functional>
#include <list>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace cucumber_cpp::library::runtime
{
    struct NestedTestCaseRunner;
}

namespace cucumber_cpp::library::support
{
    struct UndefinedParameters;
}

namespace cucumber_cpp::library::support
{

    struct StepMatch
    {
        StepMatch(util::StepFactory factory, std::variant<std::vector<std::string>, std::vector<std::any>> matches, std::string_view stepRegexStr)
            : factory(factory)
            , matches(std::move(matches))
            , stepRegexStr(stepRegexStr)
        {}

        util::StepFactory factory;
        std::variant<std::vector<std::string>, std::vector<std::any>> matches;
        std::string_view stepRegexStr;
    };

    enum class ExpressionPatternType : std::uint8_t
    {
        cucumberExpression,
        regularExpression,
    };

    struct StepRegistry
    {
        struct StepNotFoundError : std::exception
        {
            using std::exception::exception;
        };

        struct AmbiguousStepError : std::exception
        {
            explicit AmbiguousStepError(std::vector<StepMatch>&& matches)
                : matches{ std::move(matches) }
            {}

            std::vector<StepMatch> matches;
        };

        struct Definition
        {
            util::StepFactory factory;
            std::string id;
            std::size_t line;
            std::filesystem::path uri;

            StepType type;
            std::string pattern;
            cucumber::cucumber_expressions::Matcher regex;
            ExpressionPatternType patternType;

            std::uint32_t used{ 0 };
        };

        struct EntryView
        {
            EntryView(const cucumber::cucumber_expressions::Matcher& stepRegex, const std::uint32_t& used)
                : stepRegex(stepRegex)
                , used(used)
            {}

            const cucumber::cucumber_expressions::Matcher& stepRegex;
            const std::uint32_t& used;
        };

        explicit StepRegistry(cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry, support::UndefinedParameters& undefinedParameters, cucumber::gherkin::IdGeneratorPtr idGenerator);

        void LoadSteps();

        [[nodiscard]] std::pair<std::vector<std::string>, std::vector<std::vector<cucumber::cucumber_expressions::Argument>>> FindDefinitions(const std::string& expression) const;

        [[nodiscard]] std::size_t Size() const;

        [[nodiscard]] util::StepFactory GetFactoryById(const std::string& id) const;
        [[nodiscard]] const Definition& GetDefinitionById(const std::string& id) const;

        [[nodiscard]] const std::list<Definition>& StepDefinitions() const;

    private:
        void Register(const std::string& id, const std::string& matcher, StepType stepType, util::StepFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation);

        cucumber::cucumber_expressions::ParameterRegistry& parameterRegistry;
        support::UndefinedParameters& undefinedParameters;
        cucumber::gherkin::IdGeneratorPtr idGenerator;

        std::list<Definition> registry;
        std::map<std::string, std::list<Definition>::iterator, std::less<>> idToDefinitionMap;
    };

    struct StepStringRegistration
    {
    private:
        StepStringRegistration() = default;

    public:
        static StepStringRegistration& Instance();

        struct Entry
        {
            Entry(StepType type, std::string regex, util::StepFactory factory, cucumber::cucumber_expressions::SourceLocation sourceLocation)
                : type{ type }
                , regex{ std::move(regex) }
                , factory{ factory }
                , sourceLocation{ sourceLocation }
            {
            }

            StepType type{};
            std::string regex;
            util::StepFactory factory;
            cucumber::cucumber_expressions::SourceLocation sourceLocation;
            std::string id{ "unassigned" };
        };

        template<class T>
        static std::size_t Register(const std::string& matcher, StepType stepType, cucumber::cucumber_expressions::SourceLocation sourceLocation = cucumber::cucumber_expressions::SourceLocation::current());

        std::vector<Entry>& GetEntries();
        [[nodiscard]] const std::vector<Entry>& GetEntries() const;

    private:
        std::vector<Entry> registry;
    };

    //////////////////////////
    //    implementation    //
    //////////////////////////

    template<class T>
    std::size_t StepStringRegistration::Register(const std::string& matcher, StepType stepType, cucumber::cucumber_expressions::SourceLocation sourceLocation)
    {
        Instance().registry.emplace_back(stepType, matcher, util::StepBodyFactory<T>, sourceLocation);

        return Instance().registry.size();
    }
}

#endif
