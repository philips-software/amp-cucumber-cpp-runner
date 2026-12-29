#ifndef CUCUMBER_CPP_HOOKS_HPP
#define CUCUMBER_CPP_HOOKS_HPP

// IWYU pragma: private, include "cucumber_cpp/Steps.hpp"
// IWYU pragma: friend cucumber_cpp/.*

#include "cucumber_cpp/library/BodyMacro.hpp"
#include "cucumber_cpp/library/engine/Hook.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"

#define HOOK_(matcher, type, base) BODY(matcher, type, (), cucumber_cpp::library::support::DefinitionRegistration::Register, base)

/// Defines a hook that runs once, before any scenario is executed.
///
/// @code
/// HOOK_BEFORE_ALL("Start the simulator")
/// {
///     context.EmplaceAt<Simulator>("simulator");
/// }
/// @endcode
///
/// @param ... Optional name and order, in that order.
#define HOOK_BEFORE_ALL(...)                                         \
    HOOK_(                                                           \
        (cucumber_cpp::library::support::GlobalHook{ __VA_ARGS__ }), \
        cucumber_cpp::library::util::HookType::beforeAll,            \
        cucumber_cpp::library::engine::GlobalHookImpl)

/// Defines a hook that runs once, after all scenarios have been executed.
///
/// Takes the same arguments as HOOK_BEFORE_ALL.
#define HOOK_AFTER_ALL(...)                                          \
    HOOK_(                                                           \
        (cucumber_cpp::library::support::GlobalHook{ __VA_ARGS__ }), \
        cucumber_cpp::library::util::HookType::afterAll,             \
        cucumber_cpp::library::engine::GlobalHookImpl)

/// Defines a hook that runs before the first scenario of every feature file.
///
/// This hook is not part of the Cucumber specification and only runs when
/// `--feature-hooks` is passed on the command line.
///
/// @param ... Optional tag expression, name and order, in that order. The hook only
///            runs for features matching the tag expression.
#define HOOK_BEFORE_FEATURE(...)                               \
    HOOK_(                                                     \
        (cucumber_cpp::library::support::Hook{ __VA_ARGS__ }), \
        cucumber_cpp::library::util::HookType::beforeFeature,  \
        cucumber_cpp::library::engine::GlobalHookImpl)

/// Defines a hook that runs after the last scenario of every feature file.
///
/// Takes the same arguments as HOOK_BEFORE_FEATURE.
#define HOOK_AFTER_FEATURE(...)                                \
    HOOK_(                                                     \
        (cucumber_cpp::library::support::Hook{ __VA_ARGS__ }), \
        cucumber_cpp::library::util::HookType::afterFeature,   \
        cucumber_cpp::library::engine::GlobalHookImpl)

/// Defines a hook that runs before every scenario.
///
/// @param ... Optional tag expression, name and order, in that order. The hook only
///            runs for scenarios matching the tag expression.
#define HOOK_BEFORE_SCENARIO(...)                              \
    HOOK_(                                                     \
        (cucumber_cpp::library::support::Hook{ __VA_ARGS__ }), \
        cucumber_cpp::library::util::HookType::before,         \
        cucumber_cpp::library::engine::HookImpl)

/// Defines a hook that runs after every scenario, also when a before hook failed.
///
/// Takes the same arguments as HOOK_BEFORE_SCENARIO.
#define HOOK_AFTER_SCENARIO(...)                               \
    HOOK_(                                                     \
        (cucumber_cpp::library::support::Hook{ __VA_ARGS__ }), \
        cucumber_cpp::library::util::HookType::after,          \
        cucumber_cpp::library::engine::HookImpl)

/// Defines a hook that runs before every step.
///
/// Takes the same arguments as HOOK_BEFORE_SCENARIO.
#define HOOK_BEFORE_STEP(...)                                  \
    HOOK_(                                                     \
        (cucumber_cpp::library::support::Hook{ __VA_ARGS__ }), \
        cucumber_cpp::library::util::HookType::beforeStep,     \
        cucumber_cpp::library::engine::HookImpl)

/// Defines a hook that runs after every step.
///
/// Takes the same arguments as HOOK_BEFORE_SCENARIO.
#define HOOK_AFTER_STEP(...)                                   \
    HOOK_(                                                     \
        (cucumber_cpp::library::support::Hook{ __VA_ARGS__ }), \
        cucumber_cpp::library::util::HookType::afterStep,      \
        cucumber_cpp::library::engine::HookImpl)

#endif
