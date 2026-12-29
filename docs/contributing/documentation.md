# Writing documentation

This site combines three tools. The setup follows the one of
[mp-units](https://github.com/mpusz/mp-units).

| Tool                                                         | Produces                                                                     | Source                               |
|--------------------------------------------------------------|------------------------------------------------------------------------------|--------------------------------------|
| [ProperDocs](https://properdocs.org) with the Material theme | this site                                                                    | Markdown files in `docs/`            |
| [Mr.Docs](https://www.mrdocs.com)                            | the pages of the [API reference](../reference/api_reference/mrdocs/index.md) | `///` comments in the public headers |
| [mike](https://github.com/jimporter/mike)                    | the versions of the site, published on the `gh-pages` branch                 | the output of ProperDocs             |

ProperDocs is the site generator. Mr.Docs writes the API reference as Markdown pages into
`docs/reference/api_reference/mrdocs/`, which ProperDocs renders like the handwritten pages: with
the theme, the navigation, the search and the version selector. The hook
`scripts/mrdocs/api_reference.py` replaces the **API reference** entry of `nav` in
`properdocs.yml` by the tree of those pages, see [The API reference](#the-api-reference). The
generated reference is not committed and is ignored by git. Because of that,
`.github/linters/.lycheeignore` tells the link checker of MegaLinter to skip links into it; the
`--strict` build of ProperDocs checks the links from the handwritten pages instead.

| File                                      | Purpose                                                           |
|-------------------------------------------|-------------------------------------------------------------------|
| `properdocs.yml`                          | ProperDocs configuration: theme, navigation, version selector.    |
| `requirements.txt`                        | Pinned Python packages: ProperDocs, Material for MkDocs and mike. |
| `docs/`                                   | The handwritten pages.                                            |
| `docs/changelog.md`                       | Symbolic link to `CHANGELOG.md`, see [Changelog](#changelog).     |
| `docs/assets/images/cucumber_logo.svg`    | The Cucumber logo, used as the logo and favicon of the site.      |
| `docs/stylesheets/mrdocs.css`             | Styles the tables and declarations of the API reference.          |
| `scripts/changelog.py`                    | ProperDocs hook: removes the edit button of the changelog page.   |
| `scripts/mrdocs/run.py`                   | Downloads the pinned Mr.Docs and generates the API reference.     |
| `scripts/mrdocs/mrdocs.yml`               | Mr.Docs configuration: which symbols, which output.               |
| `scripts/mrdocs/compile_commands.py`      | Prepares the compilation database Mr.Docs reads.                  |
| `scripts/mrdocs/test_compile_commands.py` | Tests of `compile_commands.py`.                                   |
| `scripts/mrdocs/addons/generator/md/`     | Mr.Docs generator that writes the reference as Markdown pages.    |
| `scripts/mrdocs/api_reference.py`         | ProperDocs hook: puts the API reference into the navigation.      |
| `scripts/mrdocs/test_run.py`              | Tests of `run.py`.                                                |
| `scripts/mrdocs/test_api_reference.py`    | Tests of `api_reference.py`.                                      |
| `scripts/mrdocs/test_addon.py`            | Tests of the add-on, run through Mr.Docs.                         |
| `.github/workflows/documentation.yml`     | Checks every change and publishes `main` and the releases.        |

## Install the tools

ProperDocs, the theme and mike are Python packages. Install them in a virtual environment (on
Debian and Ubuntu the `python3-venv` package provides `venv`):

```sh
python3 -m venv .build/docs/venv
.build/docs/venv/bin/pip install -r requirements.txt
```

Mr.Docs is a native tool. `scripts/mrdocs/run.py` downloads the release it pins (`VERSION`),
verifies its SHA-256 checksum and caches it below `~/.cache/amp-cucumber-cpp-runner/mrdocs`
(`~/Library/Caches` on macOS, `%LOCALAPPDATA%` on Windows), so there is nothing to install. The
Linux binary needs glibc 2.31 or newer and brings its own C++ standard library. Environment
variables change the behaviour:

| Variable            | Effect                                                         |
|---------------------|----------------------------------------------------------------|
| `MRDOCS`            | Use this Mr.Docs binary instead of the pinned release.         |
| `MRDOCS_CACHE_DIR`  | Cache the download here.                                       |
| `MRDOCS_SOURCE_REF` | Tag or commit that the source links of the reference point at. |

An installed `mrdocs` on the `PATH` is used when it has the pinned version.

## Build the documentation

```sh
# 1. compilation database of the library (once, or when include paths change)
cmake --preset host-fetch-deps

# 2. API reference: Markdown pages into docs/reference/api_reference/mrdocs
python3 scripts/mrdocs/run.py

# 3. the site: site/
.build/docs/venv/bin/properdocs build --strict
```

Run step 2 before step 3, and again after changing a doc comment in a header: the strict build
fails on the link to the API reference as long as the reference does not exist. `--strict` turns
warnings, such as broken links between pages, into errors. To preview the site while you write,
use `serve` instead of `build`; it rebuilds the handwritten pages on every save:

```sh
.build/docs/venv/bin/properdocs serve
```

`serve` mounts the site below the path of `site_url`, so open
<http://127.0.0.1:8000/amp-cucumber-cpp-runner/>. The version selector only shows up on the
published site, because it reads the `versions.json` that mike writes.

## Publishing

The `Documentation` workflow (`.github/workflows/documentation.yml`) has two jobs:

- **Build** runs the tests of the scripts in `scripts/mrdocs/` and the steps above on a clean
  checkout, including the strict build. It runs on every pull request, every push to `main` and
  every release tag, so broken links, a broken navigation or a header Mr.Docs cannot parse fail
  the check. Pushes and pull requests only run it when documentation, `scripts/mrdocs/`,
  `scripts/changelog.py`, `properdocs.yml`, `requirements.txt`, `CHANGELOG.md` or a public header
  changed. Tags always run it.
- **Deploy** runs after a successful build of `main` or of a release tag, never for a pull
  request. It publishes the site to the `gh-pages` branch with mike.

The published site has one folder per version:

| URL below `https://philips-software.github.io/amp-cucumber-cpp-runner/` | Content                                                             |
|-------------------------------------------------------------------------|---------------------------------------------------------------------|
| `HEAD/`                                                                 | `main`, updated on every push to `main` that changes documentation  |
| `latest/`                                                               | an alias of `HEAD/`                                                 |
| `4.7/`, `4.8/`, ...                                                     | the documentation of the newest patch release of that minor version |
| `versions.json`                                                         | the list of versions, read by the version selector                  |
| `/`                                                                     | redirects to `latest/`                                              |

The deploy job fetches the `gh-pages` branch, lets `mike deploy` add or replace the folder of one
version, and pushes the branch again. Every other folder is left as it is, so the documentation
of a release stays available after newer releases. A tag `v4.7.1` publishes `4.7/`, which a later
`v4.7.2` replaces. The branch is rewritten as a single commit on every deployment, because its
history would only grow with every build of `main`.

Things to know:

- Publishing needs the repository setting **Settings → Pages → Build and deployment → Source**
  set to **Deploy from a branch**, with branch `gh-pages` and folder `/ (root)`. The branch is
  created by the first deployment, so change the setting after that.
- Only tags of the form `vMAJOR.MINOR.PATCH` publish a version; pre-releases do not.
- A release is built from its tag, so the documentation of a release is the documentation at the
  moment of the release. Fixing a typo afterwards only shows up in `HEAD/`, or in the next patch
  release. Releases from before the documentation existed have none.
- Deployments run one at a time, and GitHub keeps only one waiting run per concurrency group.
  When several deployments are queued, the oldest waiting one is cancelled. If that was the
  deployment of a release, its version is missing from the site: re-run the cancelled run from
  the Actions tab. It builds the tag again, so that is safe.
- **Run workflow** (`workflow_dispatch`) on `main` deploys `HEAD` again, and on a release tag it
  deploys that release again. On any other branch it only runs the build.
- Do not edit the `gh-pages` branch by hand. To remove a version, run
  `mike delete <version> --push` in a clone that has the branch.
- Every version is about 29 MB (4 MB compressed), most of it the API reference. A GitHub Pages
  site is limited to 1 GB, which leaves room for roughly 30 versions.

The versions in `requirements.txt` are kept up to date by Dependabot. To upgrade Mr.Docs, change
`VERSION` and the checksums in `scripts/mrdocs/run.py` to those of the
[Mr.Docs release](https://github.com/cppalliance/mrdocs/releases), regenerate the reference and
look through the result.

## Write handwritten pages

Add a Markdown file below `docs/` and list it under `nav` in `properdocs.yml`. The
[admonition](https://python-markdown.github.io/extensions/admonition/),
[table](https://python-markdown.github.io/extensions/tables/) and
[attribute list](https://python-markdown.github.io/extensions/attr_list/) extensions are enabled,
and code blocks are highlighted by
[Pymdown Extensions](https://facelessuser.github.io/pymdown-extensions/extensions/superfences/).
Link to other pages with relative paths to the `.md` file, so that `--strict` can check them.

Directory names have to be snake_case, as enforced by `.ls-lint.yml`.

## Changelog

The **Changelog** page is the `CHANGELOG.md` of the repository root, which release-please writes
from the commit messages on `main` (`release-please-config.json`). As in mp-units,
`docs/changelog.md` is a symbolic link to it, so there is no copy to keep up to date.

- Do not edit the page or `CHANGELOG.md` by hand: release-please owns that file. The hook
  `scripts/changelog.py` removes the edit button of the page for that reason.
- Merging a release pull request changes `CHANGELOG.md`, which publishes `HEAD/` again. The
  release tag then publishes the version, whose changelog ends at that release.
- Link to a release with the anchor of its heading, the version without dots followed by the
  date, such as [4.6.1](../changelog.md#461-2026-12-24). It does not change after the release.
- Git for Windows checks out a symbolic link as a text file containing `../CHANGELOG.md`, unless
  `core.symlinks` is enabled. Build the site on Linux or macOS, such as in the devcontainer.

## Document the API

Mr.Docs reads Javadoc and Doxygen style documentation comments from the public headers. Write a
comment starting with `///` (or a `/** ... */` block) directly above the declaration:

```cpp
/// Parses the command line, loads plugins and runs the features.
///
/// @param argc Number of command line arguments.
/// @param argv The command line arguments.
/// @return `0` when the run passed, a non-zero exit code otherwise.
[[nodiscard]] int Run(int argc, const char* const* argv);
```

The first sentence is the summary. Commands such as `@param`, `@return`, `@throws`, `@note` and
`@code` add structure; the [Mr.Docs commands
reference](https://www.mrdocs.com/docs/mrdocs/develop/commands/reference.html) lists all of them.

Macros such as `STEP` are part of the API as well. Mr.Docs only extracts macros that have a
documentation comment, so documenting a macro is what makes it show up in the reference.

### What is included

`scripts/mrdocs/compile_commands.py` creates one translation unit that includes every public
header of `cucumber_cpp/` and a compilation database with a single entry for it, using the flags
CMake already generated for the library. Headers of the tests, test helpers, benchmarks and runner
are left out. `scripts/mrdocs/mrdocs.yml` then limits the output to the `cucumber_cpp::**`
symbols, so the dependencies (such as `cucumber::messages`) do not end up in the reference.

When you add a new public header it is picked up automatically. If it should stay out of the
reference, add its folder to the exclusions in `scripts/mrdocs/compile_commands.py`. After changing
that script, run its tests with `python3 -m unittest discover -s scripts/mrdocs`.

### Warnings

Mr.Docs treats mistakes in the comments that exist as errors: a comment it cannot parse, or a
reference that cannot be resolved, such as `@throws` with a name that does not exist, fails the
build. Missing documentation is not reported, because most of the API is not documented yet. Set
`warn-if-undocumented`, `warn-no-paramdoc` and `warn-if-undoc-enum-val` to `true` in
`scripts/mrdocs/mrdocs.yml` to list the gaps.

## The API reference

Mr.Docs has no Markdown generator of its own, so `scripts/mrdocs/addons/generator/md/` adds one,
adapted from the one of mp-units. It extends the HTML generator and only replaces the layout of a
page and the markup partials, so a page of the reference is Markdown with the member tables and
declarations of the HTML generator in it. Those stay HTML, because Markdown cannot put links into
code. So do the paragraphs, because Markdown makes none inside the HTML of a note or a list. Every
page gets the qualified name of its symbol as title.

ProperDocs does not rewrite the links inside HTML, so the helper `properdocs_url.js` writes them
relative to the URL that ProperDocs serves the page from: `Context.md` is served as `Context/`.
`run.py` then moves the page of every namespace, class and overload set into its own folder as
`index.md`, which does not change its URL. The `navigation.indexes` feature of the theme only makes
a page the link of its section when it is an `index.md`.

The hook `scripts/mrdocs/api_reference.py` builds the navigation from the pages, in the order in
which they list their members:

- Every namespace, class and enum is a section with its members, every overload set a section with
  its overloads, named by their parameters. The macros are in a **Macros** section.
- An unnamed struct is named after the member it declares, such as `Unnamed struct (dataTable)`.
- A page that no other page lists still gets an entry, in the section of its folder, so every page
  of the reference is in the navigation.

The hook also removes the edit button from the pages of the reference, which are generated and not
in git.

`navigation.prune` limits the navigation of a page to the sections that lead to it. That is still
many entries, so the hook also removes the indentation from the navigation of the reference pages,
which halves the size of the site.

mp-units does more: it formats the declarations with clang-format, highlights them and resolves
references to symbols in the handwritten pages. This site does without, so there is less to keep
working with new releases of Mr.Docs. After upgrading Mr.Docs, check that the partials of the HTML
generator that the add-on replaces still exist under the same names.

`scripts/mrdocs/test_run.py` and `scripts/mrdocs/test_api_reference.py` test the moving of the
pages and the navigation on a small made-up reference; `scripts/mrdocs/test_addon.py` generates the
reference of a made-up header with the add-on. Run them after changing a script or the add-on:

```sh
.build/docs/venv/bin/python -m unittest discover -s scripts/mrdocs
```

`test_addon.py` uses the Mr.Docs that `run.py` downloads, and is skipped until then.
