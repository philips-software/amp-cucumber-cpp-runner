"""Tests for compile_commands.py: python3 -m unittest discover -s scripts/mrdocs"""

import contextlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import compile_commands

LIBRARY = compile_commands.ROOT / "cucumber_cpp" / "library"


class CompileCommandsTest(unittest.TestCase):
    def test_relative_output_dir_yields_absolute_aggregate_path(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            work = Path(temp).resolve()
            build = work / "build"
            build.mkdir()
            source = (LIBRARY / "Application.cpp").as_posix()
            database = [
                {
                    "directory": build.as_posix(),
                    "command": f"c++ -std=c++17 -o app.o -c {source}",
                    "file": source,
                    "output": "app.o",
                }
            ]
            (build / "compile_commands.json").write_text(json.dumps(database))

            argv = [
                "compile_commands.py",
                "--build-dir",
                "build",
                "--output-dir",
                "docs",
            ]
            with (
                contextlib.chdir(work),
                mock.patch.object(sys, "argv", argv),
                contextlib.redirect_stdout(io.StringIO()),
            ):
                compile_commands.main()

            (entry,) = json.loads((work / "docs" / "compile_commands.json").read_text())
            aggregate = (work / "docs" / compile_commands.AGGREGATE_NAME).as_posix()
            self.assertEqual(entry["file"], aggregate)
            self.assertEqual(
                entry["command"], f"c++ -std=c++17 -o app.o -c {aggregate}"
            )
            self.assertEqual(entry["directory"], build.as_posix())


if __name__ == "__main__":
    unittest.main()
