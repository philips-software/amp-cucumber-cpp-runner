# Bindings

A binding groups steps and [hooks](hooks.md) around one fixture. Unlike a
[step fixture](steps.md#step-fixtures), a binding is constructed only once per run, so its members
keep their values between steps, scenarios and features. Bindings are defined with the `BINDING_F`
and `BINDING` macros from `cucumber_cpp/Bindings.hpp`, which also provides the step and hook
macros, so both styles can be mixed.

```cpp
#include "cucumber_cpp/Bindings.hpp"
#include "gmock/gmock.h"
#include <cstdint>

struct Counter
{
    void Add(std::int32_t amount)
    {
        value += amount;
    }

    std::int32_t value{ 0 };
};

BINDING_F(Counter)
{
    BeforeScenario([this]()
        {
            value = 0;
        });

    Given("the counter increases by {int}", &Counter::Add);

    Then("the counter is {int}", [this](std::int32_t expected)
        {
            ASSERT_THAT(value, testing::Eq(expected));
        });
}
```

`BINDING_F` takes the fixture: the class that holds the state of the binding. The fixture must be
default constructible and must not derive from `cucumber_cpp::Binding`. The macro generates a class
derived from the fixture, and the body that follows the macro is its `Load()` function, so `this`
and the members of the fixture are available in it. Every `BINDING_F` defines a binding of its own,
with its own instance of the fixture, also when two of them use the same fixture.

`BINDING` defines a binding without a fixture, for steps and hooks that need no state of their
own. It takes the name of the generated class. The class is declared in an anonymous namespace, so
the name only has to be unique within its source file.

```cpp
BINDING(Greetings)
{
    Given("a greeting for {word}", [](cucumber_cpp::StepContext& step, const std::string& name)
        {
            step.Context().InsertAt("greeting", "hello " + name);
        });
}
```

## Registering steps and hooks

`Load()` registers the steps and hooks of the binding with the functions below. They may only be
called inside `Load()`; anywhere else they throw `std::logic_error`. Registering a step or hook does
not call it. The examples in this section are part of the `Load()` body of the `Counter` binding
above.

| Function         | Registers the same as  |
|------------------|------------------------|
| `Given`          | `GIVEN`                |
| `When`           | `WHEN`                 |
| `Then`           | `THEN`                 |
| `Step`           | `STEP`                 |
| `BeforeAll`      | `HOOK_BEFORE_ALL`      |
| `AfterAll`       | `HOOK_AFTER_ALL`       |
| `BeforeFeature`  | `HOOK_BEFORE_FEATURE`  |
| `AfterFeature`   | `HOOK_AFTER_FEATURE`   |
| `BeforeScenario` | `HOOK_BEFORE_SCENARIO` |
| `AfterScenario`  | `HOOK_AFTER_SCENARIO`  |
| `BeforeStep`     | `HOOK_BEFORE_STEP`     |
| `AfterStep`      | `HOOK_AFTER_STEP`      |

The step functions take the expression and the step. The hook functions take the hook, optionally
followed by the same [arguments](hooks.md#arguments) as the hook macros, in braces:
`{ name, order }` for `BeforeAll` and `AfterAll`, and `{ tagExpression, name, order }` for the other
hooks. The feature hooks only run when `--feature-hooks` is passed on the command line.

```cpp
BeforeScenario([this]()
    {
        value = 10;
    },
    { "@start:10" });
```

A step or hook is a lambda, a free function or a member function of the fixture. A member function
is called on the binding; select one overload of an overloaded member function with `static_cast`:

```cpp
Given("the counter increases by {int}", static_cast<void (Counter::*)(std::int32_t)>(&Counter::Add));
```

## Step and hook parameters

The parameters of a step match the parameters in the expression, in order, as values or `const`
references, and the step returns `void`. A capture group of a regular expression that may not
participate in the match is received as a `std::optional`. A generic lambda (a lambda with `auto`
parameters) has no parameter types to match, so wrap it in `cucumber_cpp::WithSignature`:

```cpp
Given("the counter is set to {int}", cucumber_cpp::WithSignature<void(std::int32_t)>([this](auto amount)
    {
        value = amount;
    }));
```

The parameters are checked against the expression when the bindings are loaded. A mismatch fails
the run before the first scenario, also for a step that no scenario uses and with `--dry-run`.

A step can take a `cucumber_cpp::StepContext&` before the expression parameters, and a hook can take
a `cucumber_cpp::HookContext&` as its only parameter:

| `StepContext` member | Description                                                                             |
|----------------------|-----------------------------------------------------------------------------------------|
| `Context()`          | The [context](context.md) used to share data between steps, hooks and scenarios.        |
| `DataTable()`        | The `std::optional<cucumber_cpp::Table>` passed to the step, if any.                    |
| `DocString()`        | The `std::optional<cucumber_cpp::DocString>` passed to the step, if any.                |
| `Step()`             | Runs another step by its text, see [Calling other steps](steps.md#calling-other-steps). |

| `HookContext` member | Description                                                                                                |
|----------------------|------------------------------------------------------------------------------------------------------------|
| `Context()`          | The [context](context.md) used to share data between steps, hooks and scenarios.                           |
| `ScenarioInfo()`     | The name and tags of the scenario; empty in `BeforeAll`, `AfterAll` and feature hooks.                     |
| `HasError()`         | In an `AfterScenario` hook, whether a step of the scenario failed, or was undefined, pending or ambiguous. |

## Lifetime

The runner constructs every binding and calls its `Load()` once per run, before the `BeforeAll`
hooks, and destroys it after the `AfterAll` hooks, also when a step failed. The state of a binding
is therefore shared by all features, scenarios, retries and repeats of the run, and by the steps
that a step calls. Reset it in a `BeforeScenario` hook when scenarios must not see each other's
state.

With `--dry-run`, the bindings are constructed and loaded, but no step or hook runs.
`--list-scenarios` does not construct the bindings at all.

Bindings in a [plugin](plugins.md) behave the same.
