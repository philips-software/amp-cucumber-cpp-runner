"""ProperDocs hook for the changelog page.

`docs/changelog.md` is a symbolic link to `CHANGELOG.md`, which release-please
writes. The page gets no edit button, because nobody edits that file by hand.
"""

from properdocs.exceptions import PluginError
from properdocs.structure.files import Files

CHANGELOG_PAGE = "changelog.md"


def on_files(files: Files, **_: object) -> Files:
    changelog = files.get_file_from_path(CHANGELOG_PAGE)
    if changelog is None:
        message = f"docs/{CHANGELOG_PAGE} is missing, update scripts/changelog.py"
        raise PluginError(message)
    changelog.edit_uri = None
    return files
