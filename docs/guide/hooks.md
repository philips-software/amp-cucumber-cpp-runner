# Hooks

Hooks run code around steps, scenarios, features and the whole test run. They are defined with
macros from `cucumber_cpp/Steps.hpp`, just like [steps](steps.md), and have the same `context`
available in their body. A [binding](bindings.md) registers the same hooks with functions instead
of macros.

| Macro                  | Runs                                           | Standard Cucumber |
|------------------------|------------------------------------------------|-------------------|
| `HOOK_BEFORE_ALL`      | once, before any test is executed              | yes               |
| `HOOK_AFTER_ALL`       | once, after all tests have been executed       | yes               |
| `HOOK_BEFORE_FEATURE`  | before the first scenario of each feature file | no                |
| `HOOK_AFTER_FEATURE`   | after the last scenario of each feature file   | no                |
| `HOOK_BEFORE_SCENARIO` | before every scenario                          | yes               |
| `HOOK_AFTER_SCENARIO`  | after every scenario                           | yes               |
| `HOOK_BEFORE_STEP`     | before every step                              | yes               |
| `HOOK_AFTER_STEP`      | after every step                               | yes               |

!!! warning
    The feature hooks are not part of the Cucumber specification and are not supported by Cucumber
    messages. They only run when `--feature-hooks` is passed on the command line.

## Arguments

All hook macros take optional arguments. Arguments are positional, so to set a later argument you
have to provide the earlier ones as well.

```cpp
// BEFORE_ALL and AFTER_ALL: optional name and order
HOOK_BEFORE_ALL()
{
}

HOOK_BEFORE_ALL("Custom Name", -1)
{
}

HOOK_AFTER_ALL("Custom After All hook")
{
}

HOOK_AFTER_ALL("", 10)
{
}

// All other hooks: optional tag expression, name and order
HOOK_BEFORE_FEATURE()
{
}

HOOK_BEFORE_FEATURE("@smoke", "custom name", 10)
{
}

HOOK_AFTER_FEATURE("@dummy")
{
}

HOOK_AFTER_FEATURE("", "after feature name")
{
}

HOOK_BEFORE_SCENARIO()
{
}

HOOK_AFTER_STEP()
{
}
```

A hook with a tag expression only runs for the scenarios or features matching that expression.

## Ordering

Hooks run in order of appearance, sorted by file name and line number. `HOOK_AFTER_SCENARIO` and
`HOOK_AFTER_ALL` hooks run in reverse order, so that they clean up in the opposite order of the
matching `BEFORE` hooks. `HOOK_AFTER_FEATURE` and `HOOK_AFTER_STEP` hooks are not reversed: they
run in order of appearance, like the `BEFORE` hooks.

If any `BEFORE` hook has been executed, then all matching `AFTER` hooks are executed as well, even
if a `BEFORE` hook failed.

!!! note
    The `order` argument is accepted by every hook macro, but it does not influence the execution
    order yet.
