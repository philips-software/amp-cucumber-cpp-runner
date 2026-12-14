#ifndef CUCUMBER_CPP_BODYMACRO_HPP
#define CUCUMBER_CPP_BODYMACRO_HPP

#include "cucumber/cucumber-expressions/Argument.hpp"
#include "cucumber/cucumber-expressions/ParameterRegistry.hpp"
#include "cucumber_cpp/library/util/Body.hpp"
#include "cucumber_cpp/library/util/HandleErrors.hpp"
#include "cucumber_cpp/library/util/TestStepResult.hpp"
#include "cucumber_cpp/library/util/TestStepResultStatus.hpp"
#include "gtest/gtest.h"
#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

namespace cucumber_cpp::library::detail
{
    template<typename Obj, typename Func, typename... Args>
    void HandleExceptions(util::TestStepResult& testStepResult, Obj& obj, Func func, Args&&... args)
    {
        try
        {
            std::invoke(func, obj, std::forward<Args>(args)...);
        }
        catch (...)
        {
            util::HandleErrors(testStepResult);
        }
    }

    template<class T>
    T TransformArg(const std::string& parameterName, const cucumber::cucumber_expressions::ConvertFunctionArg& parameterArgs)
    {
        return cucumber::cucumber_expressions::TransformArg(T{}, parameterName, parameterArgs);
    }

    template<class Base>
    struct BodyCrtp : util::Body
    {
    private:
        explicit BodyCrtp(util::TestStepResult& testStepResult)
            : util::Body{ testStepResult }
            , testStepResult{ testStepResult }
        {
        }

        friend Base;

    public:
        void Execute(const util::ExecuteArgs& args) override
        {
            HandleExceptions(testStepResult, *static_cast<Base*>(this), &Base::SetUp);

            if (testStepResult.status == util::TestStepResultStatus::PASSED)
                HandleExceptions(testStepResult, *this, &BodyCrtp::ExecuteWithArgs, args);

            HandleExceptions(testStepResult, *static_cast<Base*>(this), &Base::TearDown);
        }

    private:
        void ExecuteWithArgs(const util::ExecuteArgs& args)
        {
            ExecuteImpl(&Base::ExecuteImpl, args);
        }

        template<class... TArgs>
        void ExecuteImpl(void (Base::* /*unused*/)(TArgs...), const util::ExecuteArgs& args)
        {
            ExecuteImpl<TArgs...>(args, std::index_sequence_for<TArgs...>{});
        }

        template<class... TArgs, std::size_t... I>
        void ExecuteImpl(const util::ExecuteArgs& args, std::index_sequence<I...> /*unused*/)
        {
            static_cast<Base*>(this)->ExecuteImpl(TransformArg<std::decay_t<TArgs>>(args[I].converterName, args[I].converterArgs)...);
        }

        util::TestStepResult& testStepResult;
    };
}

#define BODY_MATCHER(matcher, ...) matcher
#define BODY_ARGS(matcher, args, ...) args

#define CONCAT_(lhs, rhs) lhs##rhs
#define CONCAT(lhs, rhs) CONCAT_(lhs, rhs)

#define BODY_STRUCT CONCAT(BodyImpl, __LINE__)

#define BODY(matcher, type, targs, registration, base)                                                                   \
    namespace                                                                                                            \
    {                                                                                                                    \
        struct BODY_STRUCT : cucumber_cpp::library::detail::BodyCrtp<BODY_STRUCT> /* NOLINT misc-multiple-inheritance */ \
            , base                                                                /* NOLINT bugprone-macro-parentheses*/ \
        {                                                                                                                \
            /* Workaround namespaces in `base`. For example `base` = Foo::Bar. */                                        \
            /* Then the result would be Foo::Bar::Foo::Bar which is invalid */                                           \
            using myBase = base;                                                                                         \
            using myBase::myBase;                                                                                        \
            template<typename... CTArgs>                                                                                 \
            BODY_STRUCT(cucumber_cpp::library::util::TestStepResult& testStepResult, CTArgs&&... args)                   \
                : BodyCrtp<BODY_STRUCT>{ testStepResult }                                                                \
                , myBase{ std::forward<CTArgs>(args)... }                                                                \
            {}                                                                                                           \
                                                                                                                         \
        private:                                                                                                         \
            friend BodyCrtp;                                                                                             \
            void ExecuteImpl targs;                                                                                      \
            static const std::size_t ID;                                                                                 \
        };                                                                                                               \
    }                                                                                                                    \
    const std::size_t BODY_STRUCT::ID = registration<BODY_STRUCT>(matcher, type);                                        \
    void BODY_STRUCT::ExecuteImpl targs

#endif
