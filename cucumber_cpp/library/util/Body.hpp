#ifndef UTIL_BODY_HPP
#define UTIL_BODY_HPP

#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber_cpp/library/util/TestStepResult.hpp"
#include "gtest/gtest.h"
#include <exception>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cucumber_cpp::library::util
{
    struct CucumberResultReporter;

    struct FatalError : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    struct StepSkipped : std::exception
    {
        StepSkipped(std::string message, cucumber::cucumber_expressions::SourceLocation sourceLocation)
            : message{ std::move(message) }
            , sourceLocation{ sourceLocation }
        {
        }

        std::string message;
        cucumber::cucumber_expressions::SourceLocation sourceLocation;
    };

    struct StepPending : std::exception
    {
        StepPending(std::string message, cucumber::cucumber_expressions::SourceLocation sourceLocation)
            : message{ std::move(message) }
            , sourceLocation{ sourceLocation }
        {
        }

        std::string message;
        cucumber::cucumber_expressions::SourceLocation sourceLocation;
    };

    struct Argument
    {
        std::string converterName;
        cucumber::cucumber_expressions::ConvertFunctionArg converterArgs;
    };

    using ExecuteArgs = std::vector<Argument>;

    struct Body;

    using BodyFactory = std::function<std::unique_ptr<Body>(TestStepResult&)>;
    TestStepResult ConstructAndExecute(const BodyFactory& bodyFactory, const ExecuteArgs& args = {});

    struct Body
    {
        explicit Body(TestStepResult& testStepResult);
        virtual ~Body();

    private:
        virtual void Execute(const ExecuteArgs& args) = 0;

        friend TestStepResult ConstructAndExecute(const BodyFactory& bodyFactory, const ExecuteArgs& args);

        std::unique_ptr<CucumberResultReporter> reportListener;
    };
}

#endif
