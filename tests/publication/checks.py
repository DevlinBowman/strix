"""Exercise publication failures with synthetic content outside the checkout."""

import os
import sys
import tarfile
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/publication"))

from archives import package
from audit import Audit, check_links
from source import stage


class PublicationChecks(unittest.TestCase):
    def setUp(self):
        temporary = TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.work = Path(temporary.name).resolve()
        self.root = self.work / "input"
        self.root.mkdir()

    def test_external_rules_apply_to_names_text_and_binary_data(self):
        rules = self.work / "terms"
        rules.write_text("# one synthetic case\nhidden[ _]example\n", encoding="utf-8")
        audit = Audit([self.root], rules)
        audit.check("readme.md", b"an example")

        with self.assertRaisesRegex(ValueError, "line 2"):
            audit.check("Hidden_Example.cpp", b"")
        with self.assertRaisesRegex(ValueError, "line 2"):
            audit.check("readme.md", b"a hidden example")
        with self.assertRaisesRegex(ValueError, "line 2"):
            audit.check("bin/tool", b"\x00HIDDEN_EXAMPLE\xff")

        rules.write_text("# skipped\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "no checks"):
            Audit([], rules)

        rules.write_text("[", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "Invalid private pattern"):
            Audit([], rules)

    def test_local_paths_are_rejected_without_external_rules(self):
        audit = Audit([self.root])
        paths = [self.root / "main.cpp", Path("/") / "home" / "author" / "code", Path("/") / "tmp" / "work"]
        for path in paths:
            with self.subTest(path=path), self.assertRaises(ValueError):
                audit.check("bin/tool", b"\xff\x00" + os.fsencode(path))

    def test_staging_excludes_unrelated_components_and_builds(self):
        docs = self.root / "docs"
        (docs / "build").mkdir(parents=True)
        (docs / "build/stale").touch()
        (self.root / "local.md").touch()
        (docs / "guide.md").write_text("Contents", encoding="utf-8")

        output = self.work / "output"
        self.assertEqual(stage(self.root, output, ["docs"], Audit([])), 1)
        self.assertTrue((output / "docs/guide.md").exists())
        self.assertFalse((output / "local.md").exists())
        self.assertFalse((output / "docs/build").exists())

    @unittest.skipIf(os.name == "nt", "symlinks require a Windows permission")
    def test_staging_rejects_links_and_linked_parents(self):
        outside = self.work / "outside"
        outside.mkdir()
        (outside / "file.md").touch()
        (self.root / "docs").symlink_to(outside, target_is_directory=True)

        for component in ("docs", "docs/file.md"):
            with self.subTest(component=component), self.assertRaisesRegex(ValueError, "symlink"):
                stage(self.root, self.work / "output", [component], Audit([]))

    def test_links_resolve_inside_the_archive(self):
        guide = self.root / "guide.md"
        guide.write_text("# A title\n[Example](#a-title)\n", encoding="utf-8")
        check_links(self.root)

        (self.work / "outside.md").touch()
        for link in ("#missing", "../outside.md", "missing.md"):
            guide.write_text(f"[Lost]({link})", encoding="utf-8")
            with self.subTest(link=link), self.assertRaisesRegex(ValueError, "Unresolved"):
                check_links(self.root)

    def test_archive_round_trip_has_neutral_metadata(self):
        file = self.root / "guide.md"
        file.write_text("Strix\n", encoding="utf-8")

        archive = self.work / "source.tar.gz"
        copy = package(self.root, archive, "strix", self.work / "unpack")
        self.assertEqual((copy / file.name).read_bytes(), file.read_bytes())

        with tarfile.open(archive) as bundle:
            self.assertEqual(bundle.getnames(), ["strix/guide.md"])
            entry = bundle.getmembers()[0]
            self.assertEqual((entry.uid, entry.gid, entry.mtime), (0, 0, 0))
            self.assertFalse(entry.uname or entry.gname)


if __name__ == "__main__":
    unittest.main()
