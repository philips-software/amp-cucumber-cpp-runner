"""Tests of the ProperDocs hook that puts the API reference into the navigation."""

import importlib.util
import tempfile
import textwrap
import unittest
from pathlib import Path
from types import SimpleNamespace

import api_reference

API = "reference/api_reference/mrdocs"


def write(docs_dir: Path, uri: str, title: str, body: str = "") -> None:
    page = docs_dir / API / uri
    page.parent.mkdir(parents=True, exist_ok=True)
    page.write_text(f'---\ntitle: "{title}"\n---\n\n# `{title}`\n\n{textwrap.dedent(body)}', encoding="utf-8")


def synopsis(code: str) -> str:
    return f'<pre class="mrdocs-synopsis"><code class="source-code cpp">{code}</code></pre>\n'


def write_reference(docs_dir: Path) -> None:
    """Write a small reference the way scripts/mrdocs/run.py leaves it."""
    write(
        docs_dir,
        "index.md",
        "Global namespace",
        """\
        ## Namespaces

        <tr><td><a href="ns/"><code>ns</code></a></td></tr>

        ## Macros

        <tr><td><a href="MACRO/"><code>MACRO</code></a></td></tr>

        ## <a href="ns/">ns</a> namespace

        <tr><td><a href="ns/Klass/"><code>Klass</code></a></td></tr>
        """,
    )
    write(docs_dir, "MACRO.md", "MACRO")
    write(
        docs_dir,
        "ns/index.md",
        "ns",
        '<tr><td><a href="Klass/"><code>Klass</code></a></td></tr>\n<tr><td><a href="Key/"><code>Key</code></a></td></tr>\n',
    )
    write(docs_dir, "ns/Key.md", "ns::Key")
    write(
        docs_dir,
        "ns/Klass/index.md",
        "ns::Klass",
        """\
        <tr><td><a href="_01record-0a/"><code>Unnamed struct</code></a></td></tr>
        <tr><td><a href="Get-01/"><code>Get</code></a></td><td>Uses a <a href="../Key/">Key</a>.</td></tr>
        <tr><td><a href="data/"><code>data</code></a></td></tr>
        """,
    )
    write(docs_dir, "ns/Klass/_01record-0a/index.md", "ns::Klass::Unnamed struct", '<a href="all/"><code>all</code></a>\n')
    write(docs_dir, "ns/Klass/_01record-0a/all.md", "ns::Klass::Unnamed struct::all")
    write(docs_dir, "ns/Klass/data.md", "ns::Klass::data", synopsis('<a href="../_01record-0a/"></a> data;'))
    write(
        docs_dir,
        "ns/Klass/Get-01/index.md",
        "ns::Klass::Get",
        f"""\
        {api_reference.OVERLOAD_SET_HEADING}
        <span class="small"><a href="../Get-02/"><em>» more...</em></a></span>
        <span class="small"><a href="../Get-03/"><em>» more...</em></a></span>
        """,
    )
    write(docs_dir, "ns/Klass/Get-02.md", "ns::Klass::Get", synopsis("int&amp; Get() const;"))
    write(
        docs_dir,
        "ns/Klass/Get-03.md",
        "ns::Klass::Get",
        synopsis('template&lt;class T&gt;\nT Get(<a href="../../Key/">Key</a> const&amp; key)\nrequires std::is_object_v&lt;T&gt;;'),
    )
    write(docs_dir, "ns/Klass/hidden.md", "ns::Klass::hidden")


class NavigationTest(unittest.TestCase):
    def test_lists_every_page_below_its_scope_in_the_order_of_the_scope(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            docs_dir = Path(directory)
            write_reference(docs_dir)

            navigation = api_reference.Reference(docs_dir).navigation("API reference")

        klass = f"{API}/ns/Klass"
        self.assertEqual(
            navigation,
            {
                "API reference": [
                    f"{API}/index.md",
                    {
                        "ns": [
                            f"{API}/ns/index.md",
                            {
                                "Klass": [
                                    f"{klass}/index.md",
                                    {
                                        "Unnamed struct (data)": [
                                            f"{klass}/_01record-0a/index.md",
                                            {"all": f"{klass}/_01record-0a/all.md"},
                                        ]
                                    },
                                    {
                                        "Get": [
                                            f"{klass}/Get-01/index.md",
                                            {"Get() const": f"{klass}/Get-02.md"},
                                            {"Get(Key const&amp; key)": f"{klass}/Get-03.md"},
                                        ]
                                    },
                                    {"data": f"{klass}/data.md"},
                                    {"hidden": f"{klass}/hidden.md"},
                                ]
                            },
                            {"Key": f"{API}/ns/Key.md"},
                        ]
                    },
                    {"Macros": [{"MACRO": f"{API}/MACRO.md"}]},
                ]
            },
        )

    def test_puts_the_unlisted_pages_of_a_scope_without_members_into_its_section(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            docs_dir = Path(directory)
            write(
                docs_dir,
                "index.md",
                "Global namespace",
                """\
                ## Namespaces

                <tr><td><a href="ns/"><code>ns</code></a></td></tr>
                <tr><td><a href="other/"><code>other</code></a></td></tr>
                """,
            )
            write(docs_dir, "ns/index.md", "ns")
            write(docs_dir, "ns/hidden.md", "ns::hidden")
            write(docs_dir, "other/index.md", "other")

            navigation = api_reference.Reference(docs_dir).navigation("API reference")

        self.assertEqual(
            navigation,
            {
                "API reference": [
                    f"{API}/index.md",
                    {"ns": [f"{API}/ns/index.md", {"hidden": f"{API}/ns/hidden.md"}]},
                    {"other": f"{API}/other/index.md"},
                ]
            },
        )


class SignatureTest(unittest.TestCase):
    def test_keeps_the_parameters_and_qualifiers_of_the_declaration(self) -> None:
        cases = [
            ("Context", "Context(Context&amp;&amp; other) = default;", "Context(Context&amp;&amp; other) = default"),
            ("Run", "virtual void Run() const override;", "Run() const override"),
            (
                "Get",
                "template&lt;class T&gt;\nT&amp;\nGet(\n    std::string_view key) const\nrequires C&lt;T&gt;;",
                "Get( std::string_view key) const",
            ),
            ("operator&lt;&lt;", "std::ostream&amp; operator&lt;&lt;(std::ostream&amp; os);", "operator&lt;&lt;(std::ostream&amp; os)"),
        ]
        for name, code, expected in cases:
            with self.subTest(code=code):
                self.assertEqual(api_reference.signature(name, code), expected)

    def test_falls_back_to_the_name_without_a_declaration_of_it(self) -> None:
        self.assertEqual(api_reference.signature("Get", "void Other();"), "Get")


class OnConfigTest(unittest.TestCase):
    def test_replaces_the_nav_entry_of_the_reference(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            write_reference(Path(directory))
            nav = [{"Home": "index.md"}, {"Reference": [{"API": f"{API}/index.md"}]}]

            api_reference.on_config({"nav": nav, "docs_dir": directory})

        (entry,) = nav[1]["Reference"]
        self.assertEqual(list(entry), ["API"])
        self.assertEqual(entry["API"][0], f"{API}/index.md")
        self.assertEqual(list(entry["API"][1]), ["ns"])

    def test_keeps_the_nav_entry_without_a_generated_reference(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            nav = [{"API": f"{API}/index.md"}]

            api_reference.on_config({"nav": nav, "docs_dir": directory})

        self.assertEqual(nav, [{"API": f"{API}/index.md"}])

    @unittest.skipUnless(importlib.util.find_spec("properdocs"), "needs ProperDocs")
    def test_fails_without_a_nav_entry_of_the_reference(self) -> None:
        from properdocs.exceptions import PluginError  # noqa: PLC0415

        with self.assertRaises(PluginError):
            api_reference.on_config({"nav": [{"Home": "index.md"}], "docs_dir": "docs"})


class OnFilesTest(unittest.TestCase):
    def test_removes_the_edit_button_of_the_reference_pages(self) -> None:
        files = [
            SimpleNamespace(src_uri=f"{API}/ns/Klass/index.md", edit_uri=f"edit/main/docs/{API}/ns/Klass/index.md"),
            SimpleNamespace(src_uri="guide/steps.md", edit_uri="edit/main/docs/guide/steps.md"),
        ]

        self.assertIs(api_reference.on_files(files), files)
        self.assertEqual([file.edit_uri for file in files], [None, "edit/main/docs/guide/steps.md"])


def page(src_uri: str) -> SimpleNamespace:
    return SimpleNamespace(file=SimpleNamespace(src_uri=src_uri))


class OnPageMarkdownTest(unittest.TestCase):
    def test_unescapes_the_heading_of_a_reference_page(self) -> None:
        markdown = "# `ns::operator&lt;&lt;`\n\n<code>a &amp;&amp; b</code>\n"

        self.assertEqual(
            api_reference.on_page_markdown(markdown, page(f"{API}/ns/operator_lshift.md")),
            "# `ns::operator<<`\n\n<code>a &amp;&amp; b</code>\n",
        )
        self.assertEqual(api_reference.on_page_markdown(markdown, page("guide/steps.md")), markdown)


class OnPostPageTest(unittest.TestCase):
    def test_removes_the_indentation_of_the_sidebars_of_a_reference_page(self) -> None:
        output = (
            '<div class="md-sidebar md-sidebar--primary">\n  <ul>\n    <li>\n      Context\n    </li>\n  </ul>\n</div>\n'
            '<div class="md-content"><pre>a\n  b</pre></div>'
        )

        self.assertEqual(
            api_reference.on_post_page(output, page(f"{API}/index.md")),
            '<div class="md-sidebar md-sidebar--primary"><ul><li> Context </li></ul></div> <div class="md-content"><pre>a\n  b</pre></div>',
        )
        self.assertEqual(api_reference.on_post_page(output, page("index.md")), output)


if __name__ == "__main__":
    unittest.main()
