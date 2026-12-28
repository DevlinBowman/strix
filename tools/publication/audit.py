"""Check the bytes and names to be distributed without including private terms in Strix."""

import os
import re
from urllib.parse import unquote, urlsplit


class Audit:
    def __init__(self, paths, forbidden=None):
        self.roots = {os.fsencode(path.resolve()) for path in paths if len(path.parts) > 1}
        self.rules = []
        if forbidden is not None:
            for number, line in enumerate(forbidden.read_text(encoding="utf-8").splitlines(), 1):
                pattern = line.strip()
                if not pattern or pattern.startswith("#"):
                    continue

                try:
                    rule = re.compile(pattern.encode(), re.IGNORECASE)
                except re.error as error:
                    raise ValueError(f"Invalid private pattern on line {number}") from error
                self.rules.append((number, rule))

            if not self.rules:
                raise ValueError("The supplied pattern file has no checks")

    def check(self, name, content):
        path = os.fsencode(name)
        for data in (path, content):
            if any(root in data for root in self.roots):
                raise ValueError(f"Local build or checkout path in {name}")

            if re.search(rb"[/\\](?:Users|home)[/\\][^/\\\x00\s]+[/\\]", data):
                raise ValueError(f"Absolute home directory in {name}")

            if re.search(rb"/(?:private/)?(?:tmp|var/(?:tmp|folders))/", data):
                raise ValueError(f"Absolute temporary directory in {name}")

            for number, rule in self.rules:
                if rule.search(data):
                    raise ValueError(f"Forbidden pattern on line {number} matches {name}")


def links_in(document):
    fenced = False
    for line in document.read_text(encoding="utf-8").splitlines():
        if line.strip().startswith(("```", "~~~")):
            fenced = not fenced
        elif not fenced:
            yield from re.findall(r"\[[^]]*\]\(([^()\s]+)\)", line)


def headings(document):
    for line in document.read_text(encoding="utf-8").splitlines():
        if line.startswith("#"):
            title = line.lstrip("#").strip().lower()
            yield re.sub(r"[^\w -]", "", title).replace(" ", "-")


def check_links(source):
    missing = []
    for document in source.rglob("*.md"):
        for link in links_in(document):
            url = urlsplit(link)
            if url.scheme in ("https", "http", "mailto"):
                continue

            target = (document.parent / unquote(url.path)).resolve() if url.path else document
            if source not in (target, *target.parents) or not target.exists():
                missing.append((document, link))
            elif target.suffix == ".md" and url.fragment and unquote(url.fragment) not in headings(target):
                missing.append((document, link))

    if missing:
        details = "\n".join(f"  {file.relative_to(source)} -> {link}" for file, link in missing)
        raise ValueError("Unresolved local documentation links\n" + details)
