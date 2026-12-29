#!/usr/bin/env python3
"""Create the compilation database Mr.Docs uses to extract the API reference.

Mr.Docs parses every translation unit of the database it is given, including the
fetched third-party dependencies of a CMake build. Instead, the compile flags of one
library translation unit are reused for a single generated translation unit that
includes every public header of the library.

Configure the project first, e.g. `cmake --preset host-fetch-deps`.
"""

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
EXCLUDED_DIRECTORIES = {"test", "test_helper", "benchmark", "runner"}
AGGREGATE_NAME = "ReferenceHeaders.cpp"


def public_headers(source_dir: Path) -> list[Path]:
    return sorted(
        header
        for header in source_dir.rglob("*.hpp")
        if not EXCLUDED_DIRECTORIES.intersection(header.relative_to(source_dir).parts)
    )


def find_template(database: list[dict], library_dir: Path) -> dict:
    for entry in database:
        file = Path(entry["file"])
        if library_dir in file.parents and not EXCLUDED_DIRECTORIES.intersection(file.relative_to(library_dir).parts):
            return entry
    sys.exit(f"No translation unit of {library_dir} found in the compilation database")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--build-dir", type=Path, default=ROOT / ".build" / "host-fetch-deps")
    parser.add_argument("--output-dir", type=Path, default=ROOT / ".build" / "docs")
    args = parser.parse_args()

    database_path = args.build_dir / "compile_commands.json"
    if not database_path.is_file():
        sys.exit(f"{database_path} not found; configure the project with CMake first")

    source_dir = ROOT / "cucumber_cpp"
    template = find_template(json.loads(database_path.read_text()), source_dir / "library")

    args.output_dir.mkdir(parents=True, exist_ok=True)
    # Relative paths in a compilation database are relative to its build directory.
    aggregate = (args.output_dir / AGGREGATE_NAME).resolve()
    aggregate.write_text(
        "".join(f'#include "{header.relative_to(ROOT).as_posix()}"\n' for header in public_headers(source_dir))
    )

    entry = dict(template)
    entry["command"] = template["command"].replace(template["file"], aggregate.as_posix())
    entry["file"] = aggregate.as_posix()
    entry.pop("output", None)

    output_path = args.output_dir / "compile_commands.json"
    output_path.write_text(json.dumps([entry], indent=2) + "\n")
    print(f"Wrote {output_path}")


if __name__ == "__main__":
    main()
