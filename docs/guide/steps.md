# Steps

Steps are defined with the `GIVEN`, `WHEN`, `THEN` or `STEP` macros from
`cucumber_cpp/Steps.hpp`. The macros register the step with the runner when the executable starts
(or when a [plugin](plugins.md) is loaded). All four behave the same; use them to make your step
definitions read like your scenarios. `STEP` matches regardless of the Gherkin keyword.

```cpp
#include "cucumber_cpp/Steps.hpp"

// A Cucumber expression without captures
STEP("a cucumber expression without captures")
{
    // body
}

// A Cucumber expression with a parameter
STEP("a cucumber expression with an {int}", (std::int32_t arg))
{
    // body
}

// A regular expression, recognised by a leading ^ or a trailing $
STEP(R"(^a (regular|unregular) expression with ([1-2]) capture groups$)", (const std::string& type, const std::string& nrOfGroups))
{
    // body
}
```

The argument list has to match the parameters in the expression, in order. See
[Parameter types](parameters.md) for the supported types and for defining your own.

## What is available in a step body

The macro generates a class derived from `cucumber_cpp::StepBase`. Inside the body you can use its
members:

| Member      | Description                                                                      |
|-------------|----------------------------------------------------------------------------------|
| `context`   | The [context](context.md) used to share data between steps, hooks and scenarios. |
| `dataTable` | The `std::optional<cucumber_cpp::Table>` passed to the step, if any.             |
| `docString` | The `std::optional<cucumber_cpp::DocString>` passed to the step, if any.         |

```cpp
GIVEN("a simple data table")
{
    const auto firstCell = dataTable->rows[0].cells[0].value;
}
```

## Assertions

GoogleTest and GoogleMock are used for assertions. A failed `ASSERT_*` (fatal) fails the step and
stops it. A failed `EXPECT_*` (non-fatal) marks the step as failed as well, but lets the step
continue so that more failures can be reported.

```cpp
THEN("the value should be {string}", (const std::string& expected))
{
    const auto& actual = context.Get<std::string>("cell");

    ASSERT_THAT(actual, testing::StrEq(expected));
}
```

Throwing an exception from a step also fails it, so you can use exceptions when asserting or
expecting is not an option.

## Calling other steps

A step can run another step by its text with `Step()`:

```cpp
WHEN("a step calls another step")
{
    Step("a step");
}
```

## Step fixtures

When several steps share setup code, derive your own base class from `StepBase` and use the
`GIVEN_F`, `WHEN_F`, `THEN_F` or `STEP_F` macros. They take the base class as first argument:

```cpp
struct CustomFixture : cucumber_cpp::StepBase
{
    using StepBase::StepBase;

    const LoadMeOnConstruction& alwaysAvailable{ context.Get<LoadMeOnConstruction>() };
};

GIVEN_F(CustomFixture, "a custom fixture background step")
{
    alwaysAvailable.Tadaa();
}
```

A new fixture instance is constructed for every execution of the step. Override the virtual
`SetUp()` and `TearDown()` members to run code before and after the step body. To keep one
fixture instance for the whole run, shared by steps, hooks and scenarios, use a
[binding](bindings.md).
