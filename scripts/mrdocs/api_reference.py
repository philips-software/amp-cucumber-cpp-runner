"""ProperDocs hook that puts the API reference into the navigation of the site.

`scripts/mrdocs/run.py` generates the reference as Markdown pages below `API_DIR`. This hook
replaces the entry of `nav` in `properdocs.yml` that points at `INDEX` by a tree of those pages:
every scope (namespace, class, enum) is a section with its members, and every overload set a
section with its overloads, in the order in which their pages list them. Being generated, the
pages get no edit button.
"""

from __future__ import annotations

import html
import posixpath
import re
from pathlib import Path, PurePosixPath
from typing import Any

API_DIR = PurePosixPath("reference/api_reference/mrdocs")
INDEX = API_DIR / "index.md"

# Keep in sync with scripts/mrdocs/run.py.
OVERLOAD_SET_HEADING = "\n## Synopses\n"

_TITLE = re.compile(r'\A---\ntitle: "(.*)"\n---\n')
# Links between pages, which the generator writes relative to the page that is served.
_PAGE_LINK = re.compile(r'<a href="([^":#?]+/)"')
# The link of an overload set to the page of one of its overloads.
_OVERLOAD_LINK = re.compile(r'<span class="small"><a href="([^":#?]+/)">')
_SYNOPSIS = re.compile(r'<pre class="mrdocs-synopsis"><code[^>]*>(.*?)</code></pre>', re.DOTALL)
_TAG = re.compile(r"<[^>]+>")
_HEADING = re.compile(r"^# `(.+)`$", re.MULTILINE)
_SUBHEADING = re.compile(r"^## (.+)$", re.MULTILINE)
# What symbol/name-text of Mr.Docs calls a class, struct, union or enum without a name.
_UNNAMED = re.compile(r"\AUnnamed \w+\Z")
# The heading under which the index lists the namespaces, which stay at the top of the reference.
NAMESPACES = "Namespaces"

# The navigation and the table of contents of a page, which Material renders with a lot of
# indentation. Neither contains whitespace that matters, such as a `<pre>`.
_SIDEBARS = re.compile(r'<div class="md-sidebar md-sidebar--primary".*?(?=<div class="md-content")', re.DOTALL)
_BETWEEN_TAGS = re.compile(r">\s+<")
_WHITESPACE = re.compile(r"\s+")

NavEntry = dict[str, Any]


def served_directory(uri: PurePosixPath) -> PurePosixPath:
    """Return the URL path ProperDocs serves a page from: `a/b.md` and `a/b/index.md` from `a/b`."""
    return uri.parent if uri.name == "index.md" else uri.with_name(uri.name[: -len(".md")])


def resolve(directory: PurePosixPath, link: str) -> PurePosixPath:
    """Return the URL path a relative `link` on a page served from `directory` points at."""
    return PurePosixPath(posixpath.normpath(str(directory / link)))


def scope_of(name: str) -> str:
    """Return the qualified name of the scope that declares `name`."""
    return name.rpartition("::")[0]


def relative_name(name: str, scope: str) -> str:
    """Return `name` without the qualification of its enclosing `scope`."""
    prefix = f"{scope}::"
    return name[len(prefix) :] if scope and name.startswith(prefix) else name


def signature(name: str, synopsis: str) -> str:
    """Return the declarator `name(parameters) qualifiers` of a function synopsis.

    The text of the synopsis is HTML, and so is the result: it ends up in the navigation verbatim.
    """
    code = " ".join(html.unescape(_TAG.sub("", synopsis)).split())
    bare = html.unescape(name)
    start = code.find(f"{bare}(")
    if start < 0:
        return name

    depth = 0
    end = start + len(bare)
    for end in range(start + len(bare), len(code)):
        depth += {"(": 1, ")": -1}.get(code[end], 0)
        if depth == 0:
            break
    qualifiers = code[end + 1 :].split(";", 1)[0].split(" requires ", 1)[0]
    return html.escape(f"{code[start : end + 1]}{qualifiers}".strip(), quote=False)


class Reference:
    """The pages of the generated reference, read below the `docs_dir` of the site."""

    def __init__(self, docs_dir: Path) -> None:
        self.docs_dir = docs_dir
        self.placed: set[PurePosixPath] = {INDEX}
        self.sections: dict[PurePosixPath, list[NavEntry | str]] = {}

    def text(self, uri: PurePosixPath) -> str:
        return (self.docs_dir / uri).read_text(encoding="utf-8")

    def title(self, uri: PurePosixPath) -> str:
        """Return the qualified name of the symbol of a page, as HTML."""
        match = _TITLE.match(self.text(uri))
        return match.group(1) if match else uri.stem

    def page(self, url: PurePosixPath) -> PurePosixPath | None:
        for candidate in (url / "index.md", url.with_name(f"{url.name}.md")):
            if (self.docs_dir / candidate).is_file():
                return candidate
        return None

    def members(self, uri: PurePosixPath) -> tuple[list[PurePosixPath], bool]:
        """Return the pages a page lists as its members, and whether those are overloads.

        A scope owns the pages in its own directory; an overload set links to its overloads,
        which are pages next to it.
        """
        text = self.text(uri)
        here = served_directory(uri)
        overloads = OVERLOAD_SET_HEADING in text
        links = (_OVERLOAD_LINK if overloads else _PAGE_LINK).findall(text)

        members = []
        for link in links:
            url = resolve(here, link)
            if not overloads and url.parent != here:
                continue
            page = self.page(url)
            if page is not None and page not in self.placed:
                self.placed.add(page)
                members.append(page)
        return members, overloads

    def synopsis(self, uri: PurePosixPath) -> str:
        match = _SYNOPSIS.search(self.text(uri))
        return match.group(1) if match else ""

    def declarators(self, record: PurePosixPath, members: list[PurePosixPath], titles: list[str]) -> list[str]:
        """Return the titles of the `members` whose synopsis has the unnamed `record` as type."""
        target = served_directory(record)
        return [
            title
            for member, title in zip(members, titles, strict=True)
            if any(resolve(served_directory(member), link) == target for link in _PAGE_LINK.findall(self.synopsis(member)))
        ]

    def entry(self, uri: PurePosixPath, title: str) -> NavEntry:
        members, overloads = self.members(uri)
        # The page of a scope heads a section even without members, as `navigation` may still
        # put the unlisted pages of its directory into it.
        if not members and (overloads or uri.name != "index.md"):
            return {title: str(uri)}

        name = self.title(uri)
        if overloads:
            bare = relative_name(name, scope_of(name))
            titles = [signature(bare, self.synopsis(member)) for member in members]
        else:
            titles = [relative_name(self.title(member), name) for member in members]
            # Mr.Docs gives every unnamed type the same name, so name it after what it declares.
            for index, member in enumerate(members):
                if _UNNAMED.match(titles[index]):
                    declared = self.declarators(member, members, titles)
                    if declared:
                        titles[index] = f"{titles[index]} ({', '.join(declared)})"

        children: list[NavEntry | str] = [str(uri)]
        children.extend(self.entry(member, member_title) for member, member_title in zip(members, titles, strict=True))
        if not overloads:
            self.sections[served_directory(uri)] = children
        return {title: children}

    def unlisted(self) -> list[PurePosixPath]:
        root = self.docs_dir / API_DIR
        pages = (PurePosixPath(page.relative_to(self.docs_dir).as_posix()) for page in root.rglob("*.md"))
        return sorted((page for page in pages if page not in self.placed), key=lambda page: (len(page.parts), page))

    def headings(self, uri: PurePosixPath) -> dict[PurePosixPath, str]:
        """Return, for every URL a page links to, the `##` heading it is first listed under."""
        here = served_directory(uri)
        parts = _SUBHEADING.split(self.text(uri))
        result: dict[PurePosixPath, str] = {}
        for heading, body in zip(parts[1::2], parts[2::2], strict=True):
            for link in _PAGE_LINK.findall(body):
                result.setdefault(resolve(here, link), heading)
        return result

    def group(self, children: list[NavEntry | str]) -> list[NavEntry | str]:
        """Put the members of the index into a section per heading, except for the namespaces.

        The pruned navigation of Material shows every member of the sections of the current page,
        so the many macros would otherwise be in the navigation of every page.
        """
        headings = self.headings(INDEX)
        grouped = children[:1]
        sections: dict[str, list[NavEntry | str]] = {}
        for child in children[1:]:
            (value,) = child.values()
            page = PurePosixPath(value if isinstance(value, str) else value[0])
            heading = headings.get(served_directory(page), NAMESPACES)
            if heading == NAMESPACES:
                grouped.append(child)
            else:
                sections.setdefault(heading, []).append(child)
        grouped.extend({heading: entries} for heading, entries in sections.items())
        return grouped

    def navigation(self, title: str) -> NavEntry:
        """Return the `nav` entry of the whole reference, with `INDEX` as the page of its section."""
        root = self.entry(INDEX, title)
        root[title] = self.group(root[title]) if isinstance(root[title], list) else [str(INDEX)]
        self.sections[API_DIR] = root[title]

        # A page no other page lists as its member still gets into the navigation, in the section
        # of its directory, so that no page of the reference is left without one.
        for page in self.unlisted():
            if page in self.placed:
                continue
            self.placed.add(page)
            directory = served_directory(page).parent
            while directory not in self.sections and directory != API_DIR:
                directory = directory.parent
            section = self.sections[directory]
            section_title = self.title(PurePosixPath(section[0]))
            section.append(self.entry(page, relative_name(self.title(page), section_title)))
        collapse(root[title])
        return root


def collapse(children: list[NavEntry | str]) -> None:
    """Turn every section below `children` that has nothing but its own page into that page."""
    for child in children:
        if isinstance(child, dict):
            ((title, value),) = child.items()
            if isinstance(value, list):
                if len(value) == 1 and isinstance(value[0], str):
                    child[title] = value[0]
                else:
                    collapse(value)


def splice(nav: list[Any], entry: NavEntry) -> bool:
    """Replace the entry of `nav` that points at `INDEX` by `entry`; return whether it was found."""
    for index, item in enumerate(nav):
        if isinstance(item, dict):
            for value in item.values():
                if value == str(INDEX):
                    nav[index] = entry
                    return True
                if isinstance(value, list) and splice(value, entry):
                    return True
    return False


def nav_title(nav: list[Any]) -> str | None:
    """Return the title of the entry of `nav` that points at `INDEX`."""
    for item in nav:
        if isinstance(item, dict):
            for key, value in item.items():
                if value == str(INDEX):
                    return key
                if isinstance(value, list):
                    title = nav_title(value)
                    if title is not None:
                        return title
    return None


def is_reference_file(file: Any) -> bool:
    return PurePosixPath(file.src_uri).is_relative_to(API_DIR)


def is_reference(page: Any) -> bool:
    return is_reference_file(page.file)


def compact(text: str) -> str:
    """Return `text` without the whitespace between tags, and other whitespace shortened."""
    return _WHITESPACE.sub(" ", _BETWEEN_TAGS.sub("><", text))


def on_config(config: Any, **_: object) -> Any:
    nav = config.get("nav")
    title = nav_title(nav or [])
    if title is None:
        # Imported here, so that the tests of this module run without ProperDocs installed.
        from properdocs.exceptions import PluginError  # noqa: PLC0415

        message = f"properdocs.yml has no nav entry for {INDEX}, update scripts/mrdocs/api_reference.py"
        raise PluginError(message)

    docs_dir = Path(config["docs_dir"])
    # Without a generated reference the entry stays as it is, and the strict build reports it.
    if (docs_dir / INDEX).is_file():
        splice(nav, Reference(docs_dir).navigation(title))
    return config


def on_files(files: Any, **_: object) -> Any:
    # The pages of the reference are generated and not in git, so they get no edit button.
    for file in files:
        if is_reference_file(file):
            file.edit_uri = None
    return files


def on_page_markdown(markdown: str, page: Any, **_: object) -> str:
    # The heading of a page is a code span, in which Markdown does not resolve the HTML entities
    # that the generator writes for `<`, `>` and `&`.
    if is_reference(page):
        return _HEADING.sub(lambda match: f"# `{html.unescape(match.group(1))}`", markdown, count=1)
    return markdown


def on_post_page(output: str, page: Any, **_: object) -> str:
    # Every page of the reference has dozens of entries in its navigation, which make up most of
    # the size of the page as Material indents them; this halves the size of the published site.
    if is_reference(page):
        return _SIDEBARS.sub(lambda match: compact(match.group(0)), output, count=1)
    return output
