#!/usr/bin/env python3
"""Regenerate the API reference under docs/reference/api_reference/mrdocs/.

    cmake --preset host-fetch-deps
    python scripts/mrdocs/run.py

The pinned Mr.Docs build is downloaded and cached on first use. Set MRDOCS to use a
different binary, MRDOCS_CACHE_DIR to move the cache, and MRDOCS_SOURCE_REF to choose the
tag or commit the source links of the reference point at.

Plain Python with the standard library only, so it runs the same from a Unix shell,
PowerShell and cmd.exe.
"""

import hashlib
import os
import platform
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

# The generated pages move between Mr.Docs releases, so an unpinned version would change
# the published site without anything in this repository changing.
#
# To upgrade: bump VERSION, replace the checksums from
# https://github.com/cppalliance/mrdocs/releases, regenerate, and review the result.
VERSION = "2026.11.10"

# platform -> (archive suffix, sha256)
RELEASES = {
    "Linux": ("tar.xz", "c7e24b9986ec27740582a01b8ca6f86efcda105d0eaedb5faf10d9acf563ef14"),
    "Darwin": ("tar.xz", "43531f3071be4291c54e8fe0658fd9daafd2079c75584c4af76854d1df28a4b5"),
    "win64": ("zip", "e1d4e2c492dfbc871cefbb2d6cf29768738c90ff6a95618662f6ed091119266b"),
}

DOWNLOAD_URL = "https://github.com/cppalliance/mrdocs/releases/download"
SOURCE_URL = "https://github.com/philips-software/amp-cucumber-cpp-runner/blob"

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUTPUT = ROOT / "docs" / "reference" / "api_reference" / "mrdocs"
CONFIG = HERE / "mrdocs.yml"

# The heading under which the page of an overload set shows the declaration of each overload.
# Keep in sync with scripts/mrdocs/api_reference.py.
OVERLOAD_SET_HEADING = "\n## Synopses\n"


def target_platform() -> str:
    system = platform.system()
    if system == "Windows":
        return "win64"
    if system in RELEASES:
        return system
    sys.exit(f"error: no pinned Mr.Docs build for {system}; install Mr.Docs {VERSION} and set MRDOCS")


def cache_root() -> Path:
    override = os.environ.get("MRDOCS_CACHE_DIR")
    if override:
        return Path(override)
    if platform.system() == "Windows":
        base = os.environ.get("LOCALAPPDATA") or Path.home() / "AppData" / "Local"
    elif platform.system() == "Darwin":
        base = Path.home() / "Library" / "Caches"
    else:
        base = os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache"
    return Path(base) / "amp-cucumber-cpp-runner" / "mrdocs"


def installed_version(binary: str) -> str:
    try:
        output = subprocess.run([binary, "--version"], capture_output=True, text=True, timeout=30, check=False).stdout
    except (OSError, subprocess.SubprocessError):
        return ""
    for line in output.splitlines():
        if line.startswith("Release:"):
            return line.split(":", 1)[1].strip()
    return ""


def extract(archive: Path, destination: Path) -> None:
    """Unpack and drop the single top-level directory, which is named after Mr.Docs' own version."""
    staging = destination.parent / "staging"
    staging.mkdir(parents=True)
    if archive.suffix == ".zip":
        with zipfile.ZipFile(archive) as zip_file:
            zip_file.extractall(staging)
    else:
        with tarfile.open(archive) as tar_file:
            tar_file.extractall(staging, filter="data")

    entries = list(staging.iterdir())
    top = entries[0] if len(entries) == 1 and entries[0].is_dir() else staging
    shutil.move(str(top), str(destination))


def executable() -> str:
    return "mrdocs.exe" if target_platform() == "win64" else "mrdocs"


def installed_binary() -> Path | None:
    """Return the pinned Mr.Docs binary if it is already there, without downloading it."""
    override = os.environ.get("MRDOCS")
    if override:
        return Path(override)

    binary = cache_root() / VERSION / "bin" / executable()
    if binary.is_file():
        return binary

    # An installed Mr.Docs is only used at the pinned version; any other version would make
    # the published site depend on whoever runs the build.
    found = shutil.which(executable())
    if found and installed_version(found) == VERSION:
        return Path(found)
    return None


def mrdocs_binary() -> Path:
    """Return the pinned Mr.Docs binary, downloading it on first use."""
    installed = installed_binary()
    if installed is not None:
        return installed

    target = target_platform()
    suffix, expected = RELEASES[target]
    prefix = cache_root() / VERSION

    archive_name = f"MrDocs-{VERSION}-{target}.{suffix}"
    url = f"{DOWNLOAD_URL}/{VERSION}/{archive_name}"
    print(f"Downloading Mr.Docs {VERSION} for {target}: {url}", file=sys.stderr)

    with tempfile.TemporaryDirectory() as temporary:
        archive = Path(temporary) / archive_name
        with urllib.request.urlopen(url) as response, archive.open("wb") as out:  # noqa: S310
            shutil.copyfileobj(response, out)

        actual = hashlib.sha256(archive.read_bytes()).hexdigest()
        if actual != expected:
            sys.exit(f"error: checksum mismatch for {archive_name}\n  expected {expected}\n  actual   {actual}")

        unpacked = Path(temporary) / "mrdocs"
        extract(archive, unpacked)
        prefix.parent.mkdir(parents=True, exist_ok=True)
        # One move, so an interrupted run does not leave a half-populated cache.
        if prefix.exists():
            shutil.rmtree(prefix)
        shutil.move(str(unpacked), str(prefix))

    print(f"Installed to {prefix}", file=sys.stderr)
    return prefix / "bin" / executable()


def git(*arguments: str) -> str:
    try:
        result = subprocess.run(["git", *arguments], cwd=ROOT, capture_output=True, text=True, check=False)
    except OSError:
        return ""
    return result.stdout.strip() if result.returncode == 0 else ""


def source_ref() -> str:
    """Return the ref the source links point at: an exact tag when there is one, else the commit.

    The line numbers come from the working tree, so a moving ref such as `main` would make the
    links drift; released docs link to the released code instead.
    """
    return os.environ.get("MRDOCS_SOURCE_REF") or git("describe", "--tags", "--exact-match") or git("rev-parse", "HEAD") or "main"


def section_pages(root: Path) -> list[Path]:
    """Return the pages that head a section of the navigation.

    Those are the pages of a scope (a namespace, class or enum), whose members are in the directory
    of the same name, and the pages of an overload set, which link to the page of each overload.
    """
    return sorted(
        page
        for page in root.rglob("*.md")
        if page.name != "index.md"
        and (page.with_suffix("").is_dir() or OVERLOAD_SET_HEADING in page.read_text(encoding="utf-8"))
    )


def nest_section_pages(root: Path) -> int:
    """Move every page that heads a section to `<name>/index.md`; return how many moved.

    The `navigation.indexes` feature of Material only makes a page the link of its section when it
    is an `index.md`. ProperDocs serves `a/b.md` and `a/b/index.md` both from `a/b/`, so the links
    between the pages stay valid.
    """
    pages = section_pages(root)
    for page in pages:
        directory = page.with_suffix("")
        directory.mkdir(exist_ok=True)
        page.rename(directory / "index.md")
    return len(pages)


def main() -> None:
    binary = mrdocs_binary()

    subprocess.run([sys.executable, str(HERE / "compile_commands.py")], check=True)

    # Stale pages of removed symbols must not survive a regeneration.
    if OUTPUT.exists():
        shutil.rmtree(OUTPUT)

    subprocess.run([str(binary), f"--config={CONFIG}", f"--base-url={SOURCE_URL}/{source_ref()}/"], check=True)

    if not (OUTPUT / "index.md").is_file():
        sys.exit(f"error: Mr.Docs did not produce {OUTPUT / 'index.md'}")
    print(f"Moved {nest_section_pages(OUTPUT)} pages that head a section to index.md")
    print(f"API reference written to {OUTPUT}")


if __name__ == "__main__":
    main()
