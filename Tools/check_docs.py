# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""Check repository Markdown links, licensing coverage, SPDX notices, review counts and AGENTS.md's size.

Run python Tools/check_docs.py with Python 3.9+ and Git, or pass --root for
another checkout. The Git index supplies the file names and their exact case. The
checker reads the working files so it can catch errors before they are staged.
It recognizes inline links and images, reference definitions, and HTML anchor
and image tags. Markdown fragments match ATX and setext headings or explicit
anchor tags. The checker uses the syntax found in this repository, with no
network requests or full Markdown rendering.
"""

import argparse
import bisect
import html
import posixpath
import re
import string
import subprocess
import sys
import unicodedata
from html.parser import HTMLParser
from itertools import takewhile
from pathlib import Path, PurePosixPath
from urllib.parse import unquote

import update_review_counts


# This audit intentionally links to the project's old FarmSim files.
HISTORICAL_AUDITS = {"Docs/Reviews/CodingGuidelinesAudit.md", "Docs/Reviews/ResolvedFindingsArchive.md"}
ESCAPE = re.compile(r"\\([" + re.escape(string.punctuation) + r"])")
FENCE = re.compile(r"^[ \t]*(`{3,}|~{3,})([^\n]*)$")
QUOTE_MARKER = re.compile(r" {0,3}>[ \t]?")
ATX_HEADING = re.compile(r"^ {0,3}#{1,6}(?:[ \t]+(.*)|$)")
SETEXT_UNDERLINE = re.compile(r"^ {0,3}(?:=+|-+)[ \t]*$")
LIST_ITEM = re.compile(r"^( {0,3})(?:[-+*]|\d+[.)])[ \t]+")
REFERENCE = re.compile(r"^ {0,3}\[((?:\\.|[^\[\]\\\n])+)\]:", re.MULTILINE)
LINK_TITLE = re.compile(r'''"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\((?:\\.|[^()\\])*\)''')
BLANK_LINE = re.compile(r"\n[ \t]*\n")
HTML_TAG = r"""</?[A-Za-z][A-Za-z0-9-]*(?=[ \t\r\n/>])(?:[^<>'"]|"[^"]*"|'[^']*')*>"""
INLINE_COMMENT = r"<!--(?:(?!-->|\n[ \t]*\n).)*-->"
INLINE = re.compile(INLINE_COMMENT + "|" + ESCAPE.pattern + r"|`+|" + HTML_TAG + r"|[\[\]]", re.DOTALL)
EXTERNAL = re.compile(r"^(?:[a-zA-Z][a-zA-Z0-9+.-]*:|//)")
# Every agent loads this file, and some tools cut a longer one off without a warning.
INSTRUCTIONS_FILE = "AGENTS.md"
INSTRUCTIONS_LIMIT = 12000
LICENSING_FILE = "Docs/LicensingRecords.md"
LICENSING_HEADING = "## Records"
LICENSING_ROOTS = ("Art/", "Content/Vestige/")
PATH_CELL = re.compile(r"^\|\s*([^|]*?)\s*\|")
PATH_TOKEN = re.compile(r"`([^`]+)`")
RANGE_NAME = re.compile(r"(.*?)([0-9]+)(\.[^/]+)")
ROW_EXCEPTION = re.compile(r"\s*\(except `([^`/]+)`, below\)$")
PLAIN_GPL = "GPL-3.0-or-later"
UNREAL_GPL = PLAIN_GPL + " WITH AdditionRef-Vestige-Unreal-Exception"
# The template and mixed source files named in the licensing records keep Epic's notice.
EPIC_SOURCE = {
    "Source/Vestige.Target.cs",
    "Source/VestigeEditor.Target.cs",
    "Source/Vestige/Vestige.Build.cs",
    "Source/Vestige/Core/Vestige.cpp",
    "Source/Vestige/Core/Vestige.h",
    "Source/Vestige/Template/VestigeCharacter.cpp",
    "Source/Vestige/Template/VestigeCharacter.h",
}


class LinkTag(HTMLParser):
    """Read attributes from inline HTML anchors and images."""

    def __init__(self):
        super().__init__()
        self.anchors = []
        self.destination = None

    def handle_starttag(self, tag, attributes):
        attributes = dict(attributes)
        if tag == "a":
            self.anchors = [attributes[key] for key in ("id", "name") if attributes.get(key)]
            self.destination = attributes.get("href")
        elif tag == "img":
            self.destination = attributes.get("src")


def quote_content(line, limit=None):
    depth = 0
    position = 0
    while (limit is None or depth < limit) and (marker := QUOTE_MARKER.match(line, position)):
        depth += 1
        position = marker.end()
    return depth, line[position:]


def indentation(line):
    expanded = line.expandtabs(4)
    return len(expanded) - len(expanded.lstrip(" "))


def prose_lines(markdown):
    """Replace code blocks with empty lines to preserve diagnostic line numbers."""
    fence = None
    fence_indent = 0
    fence_quotes = 0
    list_indent = 0
    previous_quotes = 0
    indented_code = False
    previous_blank = True
    in_comment = False
    for line in markdown.splitlines():
        quote_depth, content = quote_content(line, fence_quotes if fence else None)
        indent = indentation(content)
        if fence:
            if quote_depth < fence_quotes or (content.strip() and indent < fence_indent):
                fence = None
                quote_depth, content = quote_content(line)
                indent = indentation(content)
            else:
                marker = FENCE.fullmatch(content)
                if marker and indent < fence_indent + 4 and marker[1].startswith(fence) and not marker[2].strip():
                    fence = None
                yield ""
                continue
        if quote_depth != previous_quotes:
            list_indent = 0
            indented_code = False
        previous_quotes = quote_depth
        item = LIST_ITEM.match(content)
        if item:
            list_indent = item.end()
        elif content.strip() and indent < list_indent:
            list_indent = 0
        if content.strip():
            indented_code = indent >= list_indent + 4 and (previous_blank or indented_code)
        previous_blank = not content.strip()
        block_content = content[item.end():] if item else content
        marker = FENCE.fullmatch(block_content)
        if in_comment or (indent < list_indent + 4 and block_content.lstrip().startswith("<!--")):
            in_comment = "-->" not in line
            yield ""
        elif indented_code:
            yield ""
        elif marker and indent < list_indent + 4 and (marker[1][0] == "~" or "`" not in marker[2]):
            fence = marker[1]
            fence_indent = list_indent
            fence_quotes = quote_depth
            yield ""
        else:
            yield line


def read_destination(text, position):
    """Read the optional angle brackets or balanced parentheses of a destination."""
    angled = text.startswith("<", position)
    if angled:
        position += 1
    start = position
    depth = 0
    while position < len(text):
        escaped = ESCAPE.match(text, position)
        if escaped:
            position = escaped.end()
            continue
        character = text[position]
        if angled:
            if character == ">":
                return text[start:position], position + 1
            if character in "\n<":
                return None
        elif character.isspace() or (character == ")" and depth == 0):
            break
        elif character == "(":
            depth += 1
        elif character == ")":
            depth -= 1
        position += 1
    if not angled and depth == 0:
        return text[start:position], position
    return None


def skip_space(text, position):
    while position < len(text) and text[position] in " \t\n":
        position += 1
    return position


def read_inline_link(text, position):
    start = skip_space(text, position)
    parsed = read_destination(text, start)
    if parsed is None:
        return None
    destination, end = parsed
    close = skip_space(text, end)
    title = LINK_TITLE.match(text, close) if close > end else None
    if title:
        close = skip_space(text, title.end())
    if text.startswith(")", close) and not BLANK_LINE.search(text, position, close):
        return destination, close + 1
    return None


def inline_tokens(text):
    """Yield link destinations, raw tags and spans to omit from block parsing."""
    position = 0
    brackets = []
    while match := INLINE.search(text, position):
        if BLANK_LINE.search(text, position, match.start()):
            brackets.clear()
        position = match.end()
        token = match[0]
        if token == "[":
            brackets.append(match.start())
        elif token == "]" and brackets:
            start = brackets.pop()
            if text.startswith("(", position):
                parsed = read_inline_link(text, position + 1)
                if parsed is not None:
                    destination, position = parsed
                    yield "link", start, position, (match.start(), destination)
        elif token.startswith("<!--"):
            yield "comment", match.start(), position, token
        elif token.startswith("<"):
            yield "html", match.start(), position, token
        elif token.startswith("`"):
            pattern = re.compile(r"(?<!`)" + token + r"(?!`)")
            blank = BLANK_LINE.search(text, position)
            closing = pattern.search(text, position, blank.start() if blank else len(text))
            if closing:
                position = closing.end()
                yield "code", match.start(), position, token


def headings(lines):
    paragraph = []
    for line in lines:
        match = ATX_HEADING.fullmatch(line)
        if match:
            yield re.sub(r"[ \t]+#+[ \t]*$", "", match[1] or "")
            paragraph.clear()
        elif SETEXT_UNDERLINE.fullmatch(line):
            if paragraph:
                yield " ".join(paragraph)
            paragraph.clear()
        elif not line.strip() or LIST_ITEM.match(line) or line.lstrip().startswith(("<", ">", "|")):
            paragraph.clear()
        else:
            paragraph.append(line.strip())


def heading_slug(heading):
    # Inline formatting contributes its visible text to the heading ID.
    for kind, start, end, value in reversed(list(inline_tokens(heading))):
        if kind == "link":
            heading = heading[:value[0]] + heading[end:]
        elif kind in {"html", "comment"}:
            heading = heading[:start] + heading[end:]
        elif kind == "code":
            code = heading[start + len(value):end - len(value)].replace("_", "&#95;")
            heading = heading[:start] + code + heading[end:]
    heading = re.sub(r"(?<!\w)(_+)(\S(?:.*?\S)?)\1(?!\w)", r"\2", heading)
    heading = html.unescape(ESCAPE.sub(r"\1", heading)).strip().lower()
    return "".join(
        "-" if character == " " else character
        for character in heading
        if character in " _-" or unicodedata.category(character)[0] in "LMN"
    )


def reference_destinations(prose):
    labels = set()
    for reference in REFERENCE.finditer(prose):
        start = skip_space(prose, reference.end())
        if prose.count("\n", reference.end(), start) > 1:
            continue
        parsed = read_destination(prose, start)
        if parsed is None:
            continue
        destination, end = parsed
        if end == start:
            continue
        line_end = prose.find("\n", end)
        tail = prose[end:] if line_end == -1 else prose[end:line_end]
        if tail.strip() and not (tail[0].isspace() and LINK_TITLE.fullmatch(tail.strip())):
            continue
        label = " ".join(reference[1].split()).casefold()
        if label not in labels:
            labels.add(label)
            yield reference.start(), end, destination


def markdown_details(markdown):
    prose = "\n".join(prose_lines(markdown))
    offsets = [match.end() for match in re.finditer("\n", prose)]
    links = []
    explicit_anchors = set()
    masked = list(prose)
    for kind, start, end, value in inline_tokens(prose):
        if kind == "link":
            _, destination = value
            links.append((start, html.unescape(ESCAPE.sub(r"\1", destination))))
        elif kind == "html":
            tag = LinkTag()
            tag.feed(value)
            explicit_anchors.update(tag.anchors)
            if tag.destination is not None:
                links.append((start, tag.destination))
        elif kind == "comment":
            # Keep the offsets for reference diagnostics, then remove comments
            # entirely when deriving heading text.
            masked[start:end] = ["\n" if char == "\n" else "\0" for char in prose[start:end]]
        elif "\n" in prose[start:end]:
            masked[start:end] = ["\n" if char == "\n" else " " for char in prose[start:end]]

    # Reference-style links and images share these destinations. Checking the
    # definitions also gives a single repair location for every broken target.
    cleaned = "".join(masked).replace("\0", " ")
    for start, end, destination in reference_destinations(cleaned):
        links.append((start, html.unescape(ESCAPE.sub(r"\1", destination))))
        masked[start:end] = ["\n" if char == "\n" else " " for char in cleaned[start:end]]

    heading_anchors = set()
    for heading in headings("".join(masked).replace("\0", "").splitlines()):
        slug = heading_slug(heading)
        anchor = slug
        number = 1
        while anchor in heading_anchors:
            anchor = f"{slug}-{number}"
            number += 1
        heading_anchors.add(anchor)
    return explicit_anchors | heading_anchors, [
        (bisect.bisect_right(offsets, offset) + 1, destination)
        for offset, destination in sorted(links)
    ]


def tracked_paths(root):
    prefix = subprocess.run(
        ["git", "rev-parse", "--show-prefix"],
        cwd=root,
        capture_output=True,
        check=True,
    )
    if prefix.stdout.strip():
        raise ValueError(f"{root} is not the root of a Git checkout")
    result = subprocess.run(
        ["git", "-c", "core.fsmonitor=false", "ls-files", "--cached", "--full-name", "-z"],
        cwd=root,
        capture_output=True,
        check=True,
    )
    return set(result.stdout.decode("utf-8", errors="surrogateescape").split("\0")) - {""}


def check_markdown(root, files):
    directories = {parent.as_posix() for path in files for parent in PurePosixPath(path).parents}
    markdown_paths = {path for path in files if PurePosixPath(path).suffix.lower() == ".md"}
    documents = {}
    findings = []
    for path in sorted(markdown_paths):
        if (root / path).is_file():
            documents[path] = markdown_details((root / path).read_text(encoding="utf-8-sig"))

    for source in sorted(markdown_paths - HISTORICAL_AUDITS):
        if source not in documents:
            findings.append(f"{source}:1: tracked Markdown file is missing")
            continue
        for line, destination in documents[source][1]:
            if not destination or EXTERNAL.match(destination):
                continue
            path, _, fragment = destination.partition("#")
            path = unquote(path.partition("?")[0])
            if path.startswith("/"):
                target = posixpath.normpath(path.lstrip("/"))
            elif path:
                target = posixpath.normpath(posixpath.join(posixpath.dirname(source), path))
            else:
                target = source
            if target in directories and (root / target).is_dir():
                continue
            prefix = f"{source}:{line}: {destination!r}"
            if target not in files or path.endswith("/") or not (root / target).is_file():
                findings.append(f"{prefix}: target does not exist")
            elif fragment and target in documents and unquote(fragment) not in documents[target][0]:
                findings.append(f"{prefix}: anchor does not exist in {target}")

    return len(markdown_paths - HISTORICAL_AUDITS), findings


def licensing_path_cells(markdown):
    """Yield the path column of every path table under the licensing heading.

    The tables can sit under subheadings; other tables there are ignored.
    """
    lines = iter(enumerate(prose_lines(markdown), 1))
    for _, line in lines:
        if line.strip() == LICENSING_HEADING:
            break
    section = takewhile(lambda item: not re.match(r"^#{1,2}\s", item[1]), lines)
    table_count = 0
    for _, line in section:
        cell = PATH_CELL.match(line)
        if not cell or cell[1] != "Path":
            continue
        table_count += 1
        line_number, separator = next(section, (0, ""))
        cell = PATH_CELL.match(separator)
        if not cell or not re.fullmatch(r":?-+:?", cell[1]):
            raise ValueError(f"{LICENSING_FILE}:{line_number}: missing path table separator")
        for line_number, line in section:
            cell = PATH_CELL.match(line)
            if not cell:
                break
            yield line_number, cell[1]
    if table_count == 0:
        raise ValueError(f"{LICENSING_FILE}: missing path table under {LICENSING_HEADING}")


def licensing_range(start, end):
    """Compile an inclusive numeric range with equal-width endpoints."""
    first = RANGE_NAME.fullmatch(start)
    last = RANGE_NAME.fullmatch(end)
    if not first or not last:
        raise ValueError(f"invalid path range `{start}` through `{end}`")
    prefix, lower, suffix = first.groups()
    end_prefix, upper, end_suffix = last.groups()
    # A shorthand end can repeat the basename or just the suffix of its stem.
    shorthand = "/" not in end and prefix.rsplit("/", 1)[-1].endswith(end_prefix)
    if (prefix != end_prefix and not shorthand) or suffix != end_suffix or len(lower) != len(upper) or lower > upper:
        raise ValueError(f"invalid path range `{start}` through `{end}`")
    return re.compile(re.escape(prefix) + rf"([0-9]{{{len(lower)}}})" + re.escape(suffix)), lower, upper


def licensing_patterns(markdown):
    """Read case-sensitive paths from backticks in the Path column.

    A trailing slash includes descendants; * stays within a path component.
    Padded numeric endpoints joined by "through" form an inclusive range.
    A trailing "(except `Name`, below)" excludes that stem from its row.
    """
    for line, cell in licensing_path_cells(markdown):
        exception = ROW_EXCEPTION.search(cell)
        path_cell = cell[:exception.start()] if exception else cell
        tokens = iter(PATH_TOKEN.finditer(path_cell))
        token = next(tokens, None)
        while token is not None:
            following = next(tokens, None)
            pattern, lower, upper = None, None, None
            if following and path_cell[token.end():following.start()].strip() == "through":
                if token[1].startswith(LICENSING_ROOTS):
                    try:
                        pattern, lower, upper = licensing_range(token[1], following[1])
                    except ValueError as error:
                        raise ValueError(f"{LICENSING_FILE}:{line}: {error}") from error
                following = next(tokens, None)
            elif token[1].startswith(LICENSING_ROOTS):
                escaped = re.escape(token[1]).replace(r"\*", "[^/]*")
                pattern = re.compile(escaped + (".+" if token[1].endswith("/") else ""))
            if pattern is not None:
                yield pattern, lower, upper, exception[1] if exception else None
            token = following


def has_licensing_record(path, patterns):
    stem = PurePosixPath(path).stem
    for pattern, lower, upper, exception in patterns:
        match = pattern.fullmatch(path)
        if match and stem != exception and (lower is None or lower <= match[1] <= upper):
            return True
    return False


def required_spdx(path):
    suffix = PurePosixPath(path).suffix.lower()
    if path.startswith("Source/") and suffix in {".h", ".cpp", ".cs"} and path not in EPIC_SOURCE:
        return "//", UNREAL_GPL
    if path.startswith("EditorScripts/") and suffix == ".py":
        return "#", UNREAL_GPL
    if (path.startswith("Art/") and suffix == ".py") or (path.startswith("Tools/") and suffix in {".py", ".ps1"}):
        return "#", PLAIN_GPL
    return None


def spdx_finding(root, path, comment, expression):
    source = root / path
    if not source.is_file():
        return f"{path}:1: tracked source file is missing"
    prefix = f"{comment} SPDX-License-Identifier:"
    with source.open(encoding="utf-8-sig") as stream:
        for line_number, line in enumerate(stream, 1):
            line = line.rstrip()
            if not line.startswith(comment):
                break
            if line.startswith(prefix):
                if line == f"{prefix} {expression}":
                    return None
                return f"{path}:{line_number}: expected SPDX-License-Identifier: {expression}"
    return f"{path}:1: missing SPDX-License-Identifier (expected {expression})"


def check_licensing(root, files):
    scoped_paths = sorted(path for path in files if path.startswith(LICENSING_ROOTS))
    findings = []
    if scoped_paths:
        if LICENSING_FILE not in files:
            raise ValueError(f"{LICENSING_FILE}: licensing table must be tracked")
        markdown = (root / LICENSING_FILE).read_text(encoding="utf-8-sig")
        patterns = list(licensing_patterns(markdown))
        for path in scoped_paths:
            if not has_licensing_record(path, patterns):
                findings.append(f"{path}:1: no matching path in the {LICENSING_FILE} path table")

    notice_count = 0
    for path in sorted(files):
        if notice := required_spdx(path):
            notice_count += 1
            if finding := spdx_finding(root, path, *notice):
                findings.append(finding)
    return len(scoped_paths), notice_count, findings


def check_instructions(root, files):
    if INSTRUCTIONS_FILE not in files:
        return []
    text = (root / INSTRUCTIONS_FILE).read_text(encoding="utf-8")
    # A Windows checkout ends each line with two characters, so count that on every system.
    size = len(text) + text.count("\n")
    if size <= INSTRUCTIONS_LIMIT:
        return []
    return [f"{INSTRUCTIONS_FILE}: {size} characters, over the limit of {INSTRUCTIONS_LIMIT}. "
            "Move what not every task needs into the documents it links."]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    try:
        files = tracked_paths(args.root)
        count, findings = check_markdown(args.root, files)
        asset_count, notice_count, licensing_findings = check_licensing(args.root, files)
        review_findings = update_review_counts.check_index(args.root, files)
        instruction_findings = check_instructions(args.root, files)
    except subprocess.CalledProcessError as error:
        print(error.stderr.decode(errors="replace").strip(), file=sys.stderr)
        return 2
    except (OSError, ValueError) as error:
        print(f"Cannot use docs checker: {error}", file=sys.stderr)
        return 2
    for finding in findings:
        print(finding)
    print(f"Checked {count} Markdown files, found {len(findings)} broken links or missing files.")
    for finding in licensing_findings:
        print(finding)
    print(f"Checked {asset_count} paths for licensing coverage and {notice_count} SPDX notices, "
          f"found {len(licensing_findings)} errors.")
    for finding in review_findings:
        print(finding)
    print(f"Checked the review index, found {len(review_findings)} errors.")
    for finding in instruction_findings:
        print(finding)
    print(f"Checked the size of {INSTRUCTIONS_FILE}, found {len(instruction_findings)} errors.")
    return int(bool(findings or licensing_findings or review_findings or instruction_findings))


if __name__ == "__main__":
    sys.exit(main())
