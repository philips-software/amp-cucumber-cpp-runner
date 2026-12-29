"""Tests of the Markdown generator in scripts/mrdocs/addons, run through the pinned Mr.Docs."""

import json
import subprocess
import tempfile
import textwrap
import unittest
from pathlib import Path

import run

MRDOCS = run.installed_binary()


@unittest.skipIf(MRDOCS is None, "needs Mr.Docs, which scripts/mrdocs/run.py downloads")
class MarkdownGeneratorTest(unittest.TestCase):
    def generate(self, root: Path, header: str) -> Path:
        """Generate the reference of a public `header` with scripts/mrdocs/mrdocs.yml; return its output."""
        (root / "cucumber_cpp").mkdir()
        (root / "cucumber_cpp" / "Header.hpp").write_text(textwrap.dedent(header), encoding="utf-8")
        source = root / "Header.cpp"
        source.write_text('#include "cucumber_cpp/Header.hpp"\n', encoding="utf-8")
        database = root / "compile_commands.json"
        command = {
            "directory": root.as_posix(),
            "command": f"c++ -std=c++17 -I. -c {source.as_posix()}",
            "file": source.as_posix(),
        }
        database.write_text(json.dumps([command]), encoding="utf-8")

        output = root / "reference"
        result = subprocess.run(
            [
                str(MRDOCS),
                f"--config={run.CONFIG}",
                f"--source-root={root}",
                f"--compilation-database={database}",
                f"--input={root / 'cucumber_cpp'}",
                f"--output={output}",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return output

    def test_writes_the_paragraphs_inside_html_blocks_as_html(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            output = self.generate(
                Path(directory).resolve(),
                """\
                #pragma once

                namespace cucumber_cpp
                {
                    /// Does nothing.
                    ///
                    /// @note A note.
                    /// - An item.
                    void DoNothing();
                }
                """,
            )
            page = (output / "cucumber_cpp" / "DoNothing.md").read_text(encoding="utf-8")

        # Markdown makes no paragraphs inside an HTML block, such as an admonition or a list.
        self.assertIn('<p class="admonition-title">Note</p>\n<p>A note.</p>', page)
        self.assertIn("<li><p>An item.</p>", page)


if __name__ == "__main__":
    unittest.main()
