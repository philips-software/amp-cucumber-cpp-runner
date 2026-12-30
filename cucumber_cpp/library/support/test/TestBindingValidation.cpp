#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber/cucumber-expressions/SourceLocation.hpp"
#include "cucumber_cpp/library/support/BindingValidation.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <vector>

namespace cucumber_cpp::library::support
{
    namespace
    {
        namespace expressions = cucumber::cucumber_expressions;

        struct Colour
        {};

        class BindingValidationTest : public testing::Test
        {
        protected:
            BindingValidationTest()
                : previousConverters{ &expressions::ConverterRegistry::Instance() }
            {
                expressions::ConverterRegistry::SetInstance(&converters);
                registry = std::make_unique<expressions::ParameterRegistry>(
                    std::set<expressions::CustomParameterEntry, std::less<>>{});
            }

            ~BindingValidationTest() override
            {
                expressions::ConverterRegistry::SetInstance(previousConverters);
            }

            void Validate(const std::string& pattern, const std::vector<std::type_index>& types)
            {
                ValidateBindingStep(pattern, types, *registry,
                    expressions::SourceLocation::current("binding_steps.cpp", 42));
            }

            std::string Error(const std::string& pattern, const std::vector<std::type_index>& types)
            {
                try
                {
                    Validate(pattern, types);
                }
                catch (const std::runtime_error& error)
                {
                    return error.what();
                }
                ADD_FAILURE() << "Expected binding validation failure";
                return {};
            }

            void AddColour()
            {
                registry->AddParameter<Colour>("colour", { "red|blue" },
                    [](const expressions::ConvertFunctionArg&)
                    {
                        return Colour{};
                    });
            }

            expressions::ConverterMap* previousConverters;
            expressions::ConverterMap converters;
            std::unique_ptr<expressions::ParameterRegistry> registry;
        };
    }

    TEST_F(BindingValidationTest, AcceptsExactBuiltinTypes)
    {
        EXPECT_NO_THROW(Validate(
            "{int} {float} {word} {string} {} {bigdecimal} {double} {biginteger} {long} {byte} {short} {bool}",
            { typeid(std::int32_t), typeid(float), typeid(std::string), typeid(std::string), typeid(std::string),
                typeid(double), typeid(double), typeid(std::int64_t), typeid(std::int64_t), typeid(std::int8_t),
                typeid(std::int16_t), typeid(bool) }));
        EXPECT_NO_THROW(Validate("", {}));
        EXPECT_NO_THROW(Validate("a plain step", {}));
    }

    TEST_F(BindingValidationTest, InfersCustomTypeFromRegisteredConverter)
    {
        AddColour();
        EXPECT_NO_THROW(Validate("a {colour} {int} item", { typeid(Colour), typeid(std::int32_t) }));
        EXPECT_NO_THROW(Validate("^(red|blue)$", { typeid(Colour) }));
    }

    TEST_F(BindingValidationTest, CountsLogicalParametersRatherThanStringInternalCaptures)
    {
        EXPECT_NO_THROW(Validate("{string} and {string} and {int}",
            { typeid(std::string), typeid(std::string), typeid(std::int32_t) }));
        EXPECT_THAT(Error("{string}", { typeid(std::string), typeid(std::string) }),
            testing::HasSubstr("expected 1 expression arguments, actual 2"));

        registry->AddParameter<std::string>("pair", { "(red)-(blue)" },
            [](const expressions::ConvertFunctionArg&)
            {
                return std::string{};
            });
        EXPECT_NO_THROW(Validate("{pair}", { typeid(std::string) }));
        EXPECT_NO_THROW(Validate("^((red)-(blue))$", { typeid(std::string) }));
    }

    TEST_F(BindingValidationTest, ReportsTooFewAndTooManyArguments)
    {
        EXPECT_THAT(Error("{int} {word}", { typeid(std::int32_t) }),
            testing::HasSubstr("expected 2 expression arguments, actual 1"));
        EXPECT_THAT(Error("{int}", { typeid(std::int32_t), typeid(std::string) }),
            testing::HasSubstr("expected 1 expression arguments, actual 2"));
        EXPECT_THAT(Error("plain", { typeid(std::string) }),
            testing::HasSubstr("expected 0 expression arguments, actual 1"));
    }

    TEST_F(BindingValidationTest, ReportsPatternLocationAndParameterForWrongOrder)
    {
        EXPECT_THAT(Error("{int} {string}", { typeid(std::string), typeid(std::int32_t) }),
            testing::AllOf(
                testing::StartsWith("Binding step at binding_steps.cpp:42 for pattern '{int} {string}': parameter 1 {int}: expected int, actual "),
                testing::ContainsRegex("actual .*basic_string")));

        EXPECT_THAT(Error("{int} {float}", { typeid(std::int32_t), typeid(double) }),
            testing::HasSubstr("parameter 2 {float}: expected float, actual double"));
    }

    TEST_F(BindingValidationTest, RejectsNumericCoercion)
    {
        EXPECT_THROW(Validate("{int}", { typeid(std::int64_t) }), std::runtime_error);
        EXPECT_THROW(Validate("{long}", { typeid(std::int32_t) }), std::runtime_error);
        EXPECT_THROW(Validate("{float}", { typeid(double) }), std::runtime_error);
        EXPECT_THROW(Validate("{double}", { typeid(float) }), std::runtime_error);
        EXPECT_THROW(Validate("{bool}", { typeid(std::int32_t) }), std::runtime_error);
    }

    TEST_F(BindingValidationTest, RequiresRegisteredNameDespiteConverter)
    {
        expressions::ConverterTypeMap<Colour>::Instance().Emplace("colour", [](const expressions::ConvertFunctionArg&)
            {
                return Colour{};
            });
        const auto error = Error("{colour}", { typeid(Colour) });
        EXPECT_THAT(error, testing::HasSubstr("invalid expression"));
        EXPECT_THAT(error, testing::HasSubstr("colour"));
        EXPECT_THAT(error, testing::HasSubstr("binding_steps.cpp:42"));
    }

    TEST_F(BindingValidationTest, RequiresPresentAndCallableConverter)
    {
        AddColour();
        converters.erase("colour");
        EXPECT_THAT(Error("{colour}", { typeid(Colour) }),
            testing::HasSubstr("parameter 1 {colour}: expected converter"));
        converters.emplace("colour", expressions::ConverterEntry{});
        EXPECT_THAT(Error("^(red|blue)$", { typeid(Colour) }), testing::HasSubstr("actual missing"));
    }

    TEST_F(BindingValidationTest, ChecksCustomTypeExactlyWithoutInvokingErasedConverter)
    {
        AddColour();
        EXPECT_THAT(Error("{colour}", { typeid(std::string) }), testing::HasSubstr("expected "));
        EXPECT_THAT(Error("{colour}", { typeid(std::string) }), testing::HasSubstr("Colour"));

        int calls = 0;
        expressions::ConverterTypeMap<Colour>::Instance().Emplace("colour", [&calls](const expressions::ConvertFunctionArg&)
            {
                ++calls;
                return Colour{};
            });
        EXPECT_NO_THROW(Validate("{colour}", { typeid(Colour) }));
        EXPECT_EQ(calls, 0);
    }

    TEST_F(BindingValidationTest, UsesTypeOfReplacedCustomConverter)
    {
        AddColour();
        expressions::ConverterTypeMap<std::optional<std::string>>::Instance().Emplace("colour", [](const expressions::ConvertFunctionArg&)
            {
                return std::optional<std::string>{};
            });

        EXPECT_NO_THROW(Validate("{colour}", { typeid(std::string) }));
        const auto error = Error("{colour}", { typeid(Colour) });
        EXPECT_THAT(error, testing::HasSubstr("parameter 1 {colour}: expected "));
        EXPECT_THAT(error, testing::HasSubstr("string"));
        EXPECT_THAT(error, testing::HasSubstr("actual "));
    }

    TEST_F(BindingValidationTest, SkipsEscapedBracesAndHandlesBackslashParity)
    {
        EXPECT_NO_THROW(Validate(R"(\{int\})", {}));
        EXPECT_NO_THROW(Validate(R"(\\{int} \{word\} {string})",
            { typeid(std::int32_t), typeid(std::string) }));
        EXPECT_NO_THROW(Validate(R"(\\\{int\} {})", { typeid(std::string) }));
        EXPECT_NO_THROW(Validate(R"({int}\\)", { typeid(std::int32_t) }));
    }

    TEST_F(BindingValidationTest, ValidatesSyntaxBeforeCountingArguments)
    {
        EXPECT_THAT(Error("{int", {}), testing::HasSubstr("invalid expression"));
        EXPECT_THAT(Error(R"(^([)$)", {}), testing::HasSubstr("invalid expression"));
        EXPECT_THAT(Error(R"(\q {int})", {}), testing::HasSubstr("invalid expression"));
    }

    TEST_F(BindingValidationTest, UsesTopLevelLogicalRegexGroups)
    {
        EXPECT_NO_THROW(Validate(R"(^((red|blue))$)", { typeid(std::string) }));
        EXPECT_NO_THROW(Validate(R"(^(?:prefix )(\d+)(?: (red|blue))?$)",
            { typeid(std::int32_t), typeid(std::string) }));
        EXPECT_NO_THROW(Validate(R"(^(?:red|blue)$)", {}));
        EXPECT_NO_THROW(Validate(R"(^(red|blue)?$)", { typeid(std::string) }));
        EXPECT_THAT(Error(R"(^((red|blue))$)", { typeid(std::string), typeid(std::string) }),
            testing::HasSubstr("expected 1 expression arguments, actual 2"));
        EXPECT_THAT(Error(R"(^(\d+)$)", { typeid(std::int64_t) }),
            testing::HasSubstr("parameter 1 {int}"));
    }

    TEST_F(BindingValidationTest, ClassifiesRegexByEitherAnchorOnly)
    {
        EXPECT_NO_THROW(Validate(R"(^(\d+))", { typeid(std::int32_t) }));
        EXPECT_NO_THROW(Validate(R"((\d+)$)", { typeid(std::int32_t) }));
        EXPECT_NO_THROW(Validate("(word)", {}));
        EXPECT_NO_THROW(Validate("a^b$c", {}));
    }
}
