Feature: Formatters

    Scenario: Only known formatters are accepted
        When I run cucumber-cpp-runner with arguments:
            | --format     |
            | doesnotexist |
        Then it fails
        And the output contains "--format: 'doesnotexist' is not a valid formatter"

    Scenario: The usage formatter reports used and unused steps
        Given a file named "usage.feature" with:
            """
Feature: Usage
    Scenario: A scenario using one step
        Given this step is used
            """
        And a library named "usage" with:
            """
            #include "cucumber_cpp/Steps.hpp"

            STEP("This step is unused")
            {
            }

            STEP("this step is used")
            {
            }
            """
        When I run cucumber-cpp-runner with "usage" and arguments:
            | --format |
            | usage    |
            | --       |
            | .        |
        Then it passes
        And the output contains "│ this step is used   │ "
        And the output contains "│   this step is used │ "
        And the output contains "│ This step is unused │ UNUSED   │"
        When I run cucumber-cpp-runner with "usage" and arguments:
            | --format  |
            | usage     |
            | --dry-run |
            | --        |
            | .         |
        Then it passes
        And the output contains "│ this step is used   │ -        │"
        And the output contains "│   this step is used │ -        │"
        And the output contains "│ This step is unused │ UNUSED   │"
        When I run cucumber-cpp-runner with "usage" and arguments:
            | --format                         |
            | usage                            |
            | --dry-run                        |
            | --format-options                 |
            | { "usage" : {"theme": "plain"} } |
            | --                               |
            | .                                |
        Then it passes
        And the output contains "| this step is used   | -        |"
        And the output contains "|   this step is used | -        |"
        And the output contains "| This step is unused | UNUSED   |"

    Scenario: The junit formatter reports passed, failed and skipped scenarios
        Given a file named "junit.feature" with:
            """
Feature: Junit report
    Scenario: A passing scenario
        Given a passing step

    Scenario: A failing scenario
        Given a failing step

    Scenario: A skipped scenario
        Given a skipped step
            """
        And a library named "junit" with:
            """
            #include "cucumber_cpp/Steps.hpp"

            HOOK_BEFORE_SCENARIO()
            {
            }

            STEP("a passing step")
            {
            }

            STEP("a failing step")
            {
            FAIL();
            }

            STEP("a skipped step")
            {
            Skipped("not applicable here");
            }
            """
        When I run cucumber-cpp-runner with "junit" and arguments:
            | --format |
            | junit    |
            | --       |
            | .        |
        Then it fails
        And the output contains:
            """
            tests="3" skipped="1" failures="1" errors="0"
            """
        And the output contains:
            """
            <testcase classname="Junit report" name="Junit report - A passing scenario"
            """
        And the output contains "Given a passing step........................................................passed"
        And the output contains "Given a failing step........................................................failed"
        And the output contains "Given a skipped step........................................................skipped"
        And the output contains:
            """
            <failure type="non-exception"
            """
        And the output contains:
            """
            <skipped message="not applicable here"><![CDATA[not applicable here]]></skipped>
            """
