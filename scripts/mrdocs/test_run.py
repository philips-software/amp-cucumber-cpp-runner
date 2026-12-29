"""Tests of the post-processing of the generated API reference."""

import tempfile
import unittest
from pathlib import Path

import run


class NestSectionPagesTest(unittest.TestCase):
    def test_moves_the_pages_of_scopes_and_overload_sets_into_their_folder(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            pages = {
                "index.md": "# Global namespace\n",
                "ns.md": "# ns\n",
                "ns/Klass.md": "# ns::Klass\n",
                "ns/Klass/member.md": "# ns::Klass::member\n",
                "ns/Get-01.md": f"# ns::Get\n{run.OVERLOAD_SET_HEADING}",
                "ns/Get-02.md": "# ns::Get\n",
            }
            for uri, text in pages.items():
                (root / uri).parent.mkdir(parents=True, exist_ok=True)
                (root / uri).write_text(text, encoding="utf-8")

            moved = run.nest_section_pages(root)

            result = {page.relative_to(root).as_posix(): page.read_text(encoding="utf-8") for page in root.rglob("*.md")}

        self.assertEqual(moved, 3)
        self.assertEqual(
            result,
            {
                "index.md": "# Global namespace\n",
                "ns/index.md": "# ns\n",
                "ns/Klass/index.md": "# ns::Klass\n",
                "ns/Klass/member.md": "# ns::Klass::member\n",
                "ns/Get-01/index.md": f"# ns::Get\n{run.OVERLOAD_SET_HEADING}",
                "ns/Get-02.md": "# ns::Get\n",
            },
        )


if __name__ == "__main__":
    unittest.main()
