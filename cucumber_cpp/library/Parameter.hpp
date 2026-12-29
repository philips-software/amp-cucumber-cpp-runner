#ifndef LIBRARY_PARAMETER_HPP
#define LIBRARY_PARAMETER_HPP

// IWYU pragma: private, include "cucumber_cpp/Steps.hpp"
// IWYU pragma: friend cucumber_cpp/.*

// IWYU pragma: begin_keep
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber_cpp/library/support/DefinitionRegistration.hpp"
#include <cstddef>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

// IWYU pragma: end_keep

namespace cucumber_cpp::library::detail
{
    template<class T>
    T TransformParameterArg([[maybe_unused]] const T& _, const std::optional<std::string>& arg)
    {
        return arg.value();
    }

    template<class T>
    std::optional<T> TransformParameterArg([[maybe_unused]] const std::optional<T>& _, const std::optional<std::string>& arg)
    {
        return arg;
    }
}

#define CONCAT_(lhs, rhs) lhs##rhs
#define CONCAT(lhs, rhs) CONCAT_(lhs, rhs)

#define PARAMETER_UNPAREN(...) __VA_ARGS__
#define PARAMETER_STRUCT CONCAT(ParameterImpl, __LINE__)

#define PARAMETER_BODY(Type, Info, Args)                                                                                                                                                                                        \
    namespace                                                                                                                                                                                                                   \
    {                                                                                                                                                                                                                           \
        struct PARAMETER_STRUCT                                                                                                                                                                                                 \
        {                                                                                                                                                                                                                       \
            static std::optional<Type> Transform(const cucumber::cucumber_expressions::ConvertFunctionArg& group)                                                                                                               \
            {                                                                                                                                                                                                                   \
                return TransformFn(group, static_cast<void(*) Args>(nullptr));                                                                                                                                                  \
            }                                                                                                                                                                                                                   \
                                                                                                                                                                                                                                \
            template<class... TArgs>                                                                                                                                                                                            \
            static std::optional<Type> TransformFn(const cucumber::cucumber_expressions::ConvertFunctionArg& group, void (* /* unused */)(TArgs...))                                                                            \
            {                                                                                                                                                                                                                   \
                return TransformFn<TArgs...>(group, std::make_index_sequence<sizeof...(TArgs)>{});                                                                                                                              \
            }                                                                                                                                                                                                                   \
                                                                                                                                                                                                                                \
            template<class... TArgs, std::size_t... I>                                                                                                                                                                          \
            static std::optional<Type> TransformFn(const cucumber::cucumber_expressions::ConvertFunctionArg& group, std::index_sequence<I...> /*unused*/)                                                                       \
            {                                                                                                                                                                                                                   \
                return TransformFn(cucumber_cpp::library::detail::TransformParameterArg(std::decay_t<TArgs>{}, group.at(I))...);                                                                                                \
            }                                                                                                                                                                                                                   \
            static std::optional<Type> TransformFn Args;                                                                                                                                                                        \
            static std::size_t Register(cucumber::cucumber_expressions::SourceLocation location) noexcept                                                                                                                       \
            {                                                                                                                                                                                                                   \
                return cucumber_cpp::library::support::DefinitionRegistration::Register<PARAMETER_STRUCT, std::optional<Type>>(cucumber::cucumber_expressions::CustomParameterEntryParams{ PARAMETER_UNPAREN Info }, location); \
            }                                                                                                                                                                                                                   \
                                                                                                                                                                                                                                \
            static const std::size_t ID;                                                                                                                                                                                        \
        };                                                                                                                                                                                                                      \
    }                                                                                                                                                                                                                           \
    const std::size_t PARAMETER_STRUCT::ID = PARAMETER_STRUCT::Register(cucumber::cucumber_expressions::SourceLocation::current());                                                                                             \
    std::optional<Type> PARAMETER_STRUCT::TransformFn Args

/// Defines a custom parameter type that Cucumber expressions can refer to by name.
///
/// The body converts the captured text into the value that is passed to the step.
/// The number of arguments in `Args` has to match the number of top-level capture
/// groups of the regular expression. Use `std::optional<std::string>` for an
/// optional capture group.
///
/// @code
/// PARAMETER(Flight, ("flight", "([A-Z]{3})-([A-Z]{3})", true), (const std::string& from, const std::string& to))
/// {
///     return Flight{ from, to };
/// }
///
/// STEP("{flight} has been delayed", (const Flight& flight))
/// {
/// }
/// @endcode
///
/// @param Type The type of the value that is produced.
/// @param Info The parenthesized tuple `(name, regular expression, use for snippets)`.
///             Using the parameter for snippets is not supported yet.
/// @param Args The parenthesized list of arguments that receive the capture groups.
#define PARAMETER(Type, Info, Args) PARAMETER_BODY(Type, Info, Args)

#endif
