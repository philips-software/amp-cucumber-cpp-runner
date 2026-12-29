#ifndef CUCUMBER_CPP_STEPSMACRO_HPP
#define CUCUMBER_CPP_STEPSMACRO_HPP

// IWYU pragma: private, include "cucumber_cpp/Steps.hpp"
// IWYU pragma: friend cucumber_cpp/.*

#include "cucumber_cpp/library/BodyMacro.hpp"
#include "cucumber_cpp/library/engine/Step.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include "cucumber_cpp/library/support/StepRegistry.hpp"

#define STEP_(matcher, type, args, fixture) BODY(matcher, type, args, cucumber_cpp::library::support::DefinitionRegistration::Register, fixture)

#define STEP_TYPE_(fixture, type, ...)  \
    STEP_(                              \
        BODY_MATCHER(__VA_ARGS__, ""),  \
        type,                           \
        BODY_ARGS(__VA_ARGS__, (), ()), \
        fixture)

/// Defines a `Given` step that runs in a fixture.
///
/// The fixture is a class derived from cucumber_cpp::StepBase. A new instance is
/// constructed for every execution of the step. Takes the same arguments as GIVEN
/// after the fixture.
///
/// @param fixture The base class of the step.
/// @param ... The expression, optionally followed by the parameter list.
#define GIVEN_F(fixture, ...) STEP_TYPE_(fixture, cucumber_cpp::library::support::StepType::given, __VA_ARGS__)

/// Defines a `When` step that runs in a fixture. See GIVEN_F.
#define WHEN_F(fixture, ...) STEP_TYPE_(fixture, cucumber_cpp::library::support::StepType::when, __VA_ARGS__)

/// Defines a `Then` step that runs in a fixture. See GIVEN_F.
#define THEN_F(fixture, ...) STEP_TYPE_(fixture, cucumber_cpp::library::support::StepType::then, __VA_ARGS__)

/// Defines a step with any keyword that runs in a fixture. See GIVEN_F.
#define STEP_F(fixture, ...) STEP_TYPE_(fixture, cucumber_cpp::library::support::StepType::any, __VA_ARGS__)

/// Defines a step that matches the text of a `Given` step.
///
/// The first argument is a Cucumber expression, or a regular expression when it
/// starts with `^` or ends with `$`. The optional second argument is the list of
/// parameters that receive the captured values. The step body follows the macro
/// and can use `context`, `dataTable` and `docString`.
///
/// @code
/// GIVEN("there are {int} cucumbers", (std::int32_t count))
/// {
///     context.InsertAt("cucumbers", count);
/// }
/// @endcode
///
/// @param ... The expression, optionally followed by the parameter list.
#define GIVEN(...) GIVEN_F(cucumber_cpp::library::engine::StepBase, __VA_ARGS__)

/// Defines a step that matches the text of a `When` step.
///
/// Takes the same arguments as GIVEN.
#define WHEN(...) WHEN_F(cucumber_cpp::library::engine::StepBase, __VA_ARGS__)

/// Defines a step that matches the text of a `Then` step.
///
/// Takes the same arguments as GIVEN.
#define THEN(...) THEN_F(cucumber_cpp::library::engine::StepBase, __VA_ARGS__)

/// Defines a step that matches the text of a step with any keyword.
///
/// Takes the same arguments as GIVEN.
#define STEP(...) STEP_F(cucumber_cpp::library::engine::StepBase, __VA_ARGS__)

#endif
