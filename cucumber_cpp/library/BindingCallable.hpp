#ifndef LIBRARY_BINDING_CALLABLE_HPP
#define LIBRARY_BINDING_CALLABLE_HPP

#include "cucumber/cucumber-expressions/Argument.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <typeindex>
#include <utility>
#include <vector>

namespace cucumber_cpp::library::detail
{
    template<class T, class = void>
    struct CallableTraits
    {
        static_assert(!std::is_same_v<T, T>, "Binding callables need a concrete signature; use WithSignature for generic lambdas and select member overloads explicitly");
    };

    template<class R, class... Args>
    struct CallableTraits<R(Args...), void>
    {
        using Return = R;
        using Arguments = std::tuple<Args...>;
    };

    template<class R, class... Args>
    struct CallableTraits<R (*)(Args...), void> : CallableTraits<R(Args...)>
    {};

    template<class R, class... Args>
    struct CallableTraits<R (*)(Args...) noexcept, void> : CallableTraits<R(Args...)>
    {};

    template<class R, class C, class... Args>
    struct CallableTraits<R (C::*)(Args...), void> : CallableTraits<R(Args...)>
    {};

    template<class R, class C, class... Args>
    struct CallableTraits<R (C::*)(Args...) const, void> : CallableTraits<R(Args...)>
    {};

    template<class R, class C, class... Args>
    struct CallableTraits<R (C::*)(Args...) noexcept, void> : CallableTraits<R(Args...)>
    {};

    template<class R, class C, class... Args>
    struct CallableTraits<R (C::*)(Args...) const noexcept, void> : CallableTraits<R(Args...)>
    {};

    template<class R, class C, class... Args>
    struct CallableTraits<R (C::*)(Args...) &, void> : CallableTraits<R(Args...)>
    {};

    template<class R, class C, class... Args>
    struct CallableTraits<R (C::*)(Args...) const&, void> : CallableTraits<R(Args...)>
    {};

    template<class R, class C, class... Args>
    struct CallableTraits<R (C::*)(Args...) & noexcept, void> : CallableTraits<R(Args...)>
    {};

    template<class R, class C, class... Args>
    struct CallableTraits<R (C::*)(Args...) const & noexcept, void> : CallableTraits<R(Args...)>
    {};

    template<class F>
    struct CallableTraits<F, std::void_t<decltype(&F::operator())>> : CallableTraits<decltype(&F::operator())>
    {};

    template<class Signature, class F>
    struct SignatureCallable;

    template<class R, class... Args, class F>
    struct SignatureCallable<R(Args...), F>
    {
        static_assert(std::is_invocable_r_v<R, F&, Args...>, "Callable cannot be invoked with the explicit binding signature");
        static_assert(std::is_same_v<R, std::invoke_result_t<F&, Args...>>, "Callable return type must match the explicit binding signature");

        F callable;

        R operator()(Args... args)
        {
            return std::invoke(callable, std::forward<Args>(args)...);
        }
    };

    template<class T>
    struct ParameterValue
    {
        using Type = T;
    };

    template<class T>
    struct ParameterValue<std::optional<T>>
    {
        using Type = T;
    };

    template<class Context, class Tuple>
    struct ContextOffset : std::integral_constant<std::size_t, 0>
    {};

    template<class Context, class First, class... Rest>
    struct ContextOffset<Context, std::tuple<First, Rest...>>
        : std::integral_constant<std::size_t, std::is_same_v<std::decay_t<First>, Context> ? 1 : 0>
    {};

    template<class Context, class Tuple, std::size_t... I>
    std::vector<std::type_index> ArgumentTypes(std::index_sequence<I...>)
    {
        constexpr auto offset = ContextOffset<Context, Tuple>::value;
        static_assert(((!std::is_reference_v<std::tuple_element_t<I + offset, Tuple>> ||
                           (std::is_lvalue_reference_v<std::tuple_element_t<I + offset, Tuple>> &&
                               std::is_const_v<std::remove_reference_t<std::tuple_element_t<I + offset, Tuple>>>)) &&
                          ...),
            "Binding expression arguments must be values or const lvalue references");
        return { typeid(typename ParameterValue<std::decay_t<std::tuple_element_t<I + offset, Tuple>>>::Type)... };
    }

    template<class Context, class F>
    std::vector<std::type_index> ArgumentTypes()
    {
        using Traits = CallableTraits<F>;
        using Tuple = typename Traits::Arguments;
        static_assert(std::is_same_v<typename Traits::Return, void>, "Binding implementations must return void");
        constexpr auto offset = ContextOffset<Context, Tuple>::value;
        if constexpr (offset != 0)
        {
            using First = std::tuple_element_t<0, Tuple>;
            static_assert(std::is_lvalue_reference_v<First>, "Binding execution contexts must be passed by reference");
        }
        return ArgumentTypes<Context, Tuple>(std::make_index_sequence<std::tuple_size_v<Tuple> - offset>{});
    }

    template<class F, class T, class... Args>
    void InvokeBinding(F& callable, T& binding, Args&&... args)
    {
        if constexpr (std::is_member_function_pointer_v<F>)
        {
            static_assert(std::is_invocable_v<F&, T*, Args...>, "Binding member must belong to this binding or its fixture base and accept the declared arguments");
            std::invoke(callable, &binding, std::forward<Args>(args)...);
        }
        else
        {
            static_assert(std::is_invocable_v<F&, Args...>, "Binding callable cannot accept the declared arguments");
            std::invoke(callable, std::forward<Args>(args)...);
        }
    }

    template<class Context, class F, class T, std::size_t... I>
    void InvokeArguments(F& callable, T& binding, Context& context, const util::ExecuteArgs& args, std::index_sequence<I...>)
    {
        using Tuple = typename CallableTraits<F>::Arguments;
        constexpr auto offset = ContextOffset<Context, Tuple>::value;
        if (args.size() != sizeof...(I))
        {
            throw std::runtime_error{ "Binding invocation argument count differs from its registered signature" };
        }
        if constexpr (offset != 0)
        {
            InvokeBinding(callable, binding, context,
                cucumber::cucumber_expressions::TransformArg<std::decay_t<std::tuple_element_t<I + offset, Tuple>>>(args[I].converterName, args[I].converterArgs)...);
        }
        else
        {
            InvokeBinding(callable, binding,
                cucumber::cucumber_expressions::TransformArg<std::decay_t<std::tuple_element_t<I, Tuple>>>(args[I].converterName, args[I].converterArgs)...);
        }
    }

    template<class Context, class F, class T>
    void InvokeArguments(F& callable, T& binding, Context& context, const util::ExecuteArgs& args)
    {
        using Tuple = typename CallableTraits<F>::Arguments;
        constexpr auto offset = ContextOffset<Context, Tuple>::value;
        InvokeArguments(callable, binding, context, args, std::make_index_sequence<std::tuple_size_v<Tuple> - offset>{});
    }
}

#endif
