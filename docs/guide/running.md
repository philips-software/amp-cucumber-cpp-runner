# Running tests

Your runner executable is a regular command line program. The examples below use the `example`
executable from the repository, but any runner built from your own `main()` accepts the same
options. Use `--help` to list all of them.

```sh
# runs all features in ./features with the default summary formatter
example

# uses the pretty formatter
example --format pretty

# writes the pretty output to output.txt instead of the console
example --format pretty:output.txt

# writes to output.txt and also prints the pretty output to the console
example --format pretty:output.txt pretty

# sets the theme for all pretty formatters to plain
example --format pretty --format-options "{ \"pretty\": {\"theme\" : \"plain\"} }"

# runs the features in two folders
example --format pretty -- ./feature/acceptance ./feature/integration

# runs only the scenarios matching a tag expression
example --format pretty --tags "@smoke and not @ignore" -- ./feature/acceptance ./feature/integration

# runs only the scenarios whose name matches a regular expression
example --name "cucumbers"

# lists the scenarios and exits
example --list-scenarios

# loads steps, hooks and parameters from shared libraries before running
example --load myhooks.so myparameters.so allmysteps/ -- ./feature
```

Everything after `--` is a path to a folder or feature file. Without paths the runner uses
`./features`. On Windows, enclose tag expressions in quotes.

## Formatters

`--format` selects one or more formatters: `junit`, `message`, `pretty`, `progress`,
`progressbar`, `summary` and `usage`. Append `:<path>` to write a formatter's output to a file.

## Useful options

| Option                          | Description                                                      |
|---------------------------------|------------------------------------------------------------------|
| `-d`, `--dry-run`               | Go through the scenarios without executing the steps.            |
| `--fail-fast`                   | Stop execution on the first failure.                             |
| `--fail-global-hook-fast`       | Stop execution on the first failure of a global hook.            |
| `--order`                       | Run the scenarios in `defined` (the default) or `reverse` order. |
| `--strict`, `--no-strict`       | Fail (or not) when there are pending steps. Strict by default.   |
| `--feature-hooks`               | Run `HOOK_BEFORE_FEATURE` and `HOOK_AFTER_FEATURE` hooks.        |
| `--recursive`, `--no-recursive` | Search feature folders recursively (the default) or not.         |
| `--retry N`                     | Retry failed scenarios up to `N` times.                          |
| `--repeat N`                    | Execute each scenario exactly `N` times.                         |
| `--language <code>`             | Default language of the feature files. Defaults to `en`.         |

## Configuration file

Options can also be read from a file named `cucumber.toml` in the working directory, or from the
file passed to `--config`. Options given on the command line take precedence.

```toml
format = "pretty"
fail-fast = 1
```

## Retrying scenarios

`--retry N` runs a failed scenario again, up to `N` more times, and stops at the first pass.
`--retry-tag-filter` restricts retrying to scenarios matching a tag expression.

## Repeating scenarios

`--repeat N` executes each selected scenario exactly `N` times, including the initial execution,
whatever the outcome of each execution. `N` must be a positive integer.

```sh
example --repeat 3 -- ./features
example --repeat 3 --repeat-tag-filter "@sample and not @slow" -- ./features
```

- `--repeat-tag-filter` requires `--repeat`. Selected scenarios that do not match the filter run
  once.
- `--repeat` and `--retry` are mutually exclusive, including when one comes from the command line
  and the other from `cucumber.toml`.
- A failing execution is retained in the overall run result, even if a later execution passes. The
  `--strict` policy still applies to pending results.
- Every execution gets an incrementing attempt number, a fresh scenario [context](context.md)
  and its own run of the scenario hooks. `willBeRetried` is true until the final attempt.
- Summaries count one scenario, but the formatters report the result of the final attempt, which
  can differ from the aggregate exit result when an earlier attempt failed. The `message` output
  keeps the actual result of every attempt.
- Dry-run and fail-fast-skipped scenarios produce only one skipped attempt. A repeated scenario
  completes all its attempts before fail-fast skips the subsequent scenarios.

## Exit code

The runner returns a non-zero exit code when a scenario fails or has undefined steps, and, while
`--strict` is active, when there are pending steps.
