# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""
Counts the findings of every review and writes the numbers into Docs/Reviews/README.md and draws its chart.

Run it after changing a finding's status (Python 3.9 or later, standard library only; the engine's
bundled Python works too); it finds the documents from its own folder:
    python Tools/update_review_counts.py

The "Finding status" table in each review is the only place a status is written by hand. In the
README's table, a row whose first cell links to "<review>.md#finding-status" gets its four counts
from that table; the last cell, "What remains", is text and stays as it is. The chart
is drawn from the same counts as two SVG pictures, for GitHub's light and dark themes, and the lines
between the two marker comments show the one that fits. Line endings are kept.

Tools/check_docs.py runs the same count and fails when the README or a picture is out of date or when a document
with a "Finding status" table has no row. A row with an unknown status is an error, never skipped.
"""

import html
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INDEX = "Docs/Reviews/README.md"
# In the order of the README's columns.
STATUSES = ("🔴 Open", "⚠️ Partial", "⏸️ Deferred", "✅ Done")
STATUS_HEADING = "## Finding status"
TABLE_HEADER = "| Finding | Status | Follow-up |"
INDEX_ROW = re.compile(
    r"^(?P<link>\| \[(?P<title>[^\]]+)\]\((?P<path>[^)#]+)#finding-status\) \|)"
    r"(?: *\d+ *\|){4}(?P<rest>.*)$",
    re.MULTILINE,
)
CHART_START = "<!-- Written by Tools/update_review_counts.py: start -->"
CHART_END = "<!-- Written by Tools/update_review_counts.py: end -->"
CHART = re.compile(re.escape(CHART_START) + ".*?" + re.escape(CHART_END), re.DOTALL)
THEMES = {
    "light": {
        "file": "ReviewFindings-Light.svg", "card": "#ffffff", "line": "#dfe3e8", "ink": "#1c2430", "muted": "#5b6572",
        "statuses": ("#c43d32", "#e0952a", "#a3abb5", "#0b8a7c"),
    },
    "dark": {
        "file": "ReviewFindings-Dark.svg", "card": "#12171f", "line": "#2b333e", "ink": "#e8ecf1", "muted": "#98a2ae",
        "statuses": ("#cf3f3a", "#d29a2c", "#66707c", "#1aa893"),
    },
}
FONT = "-apple-system, BlinkMacSystemFont, 'Segoe UI', 'Noto Sans', Helvetica, Arial, sans-serif"
# Done, partial, open, deferred: the places of the statuses in STATUSES, from the left of a bar.
DRAWN_ORDER = (3, 1, 0, 2)
BAR_LEFT = 210
BAR_WIDTH = 430
ROWS_TOP = 134
ROW_HEIGHT = 32
TITLE_ENDING = re.compile(r" (?:review|audit)\b.*$")


def has_status_table(markdown):
    return STATUS_HEADING in markdown.splitlines()


def count_statuses(path, markdown):
    """Return the number of findings per status, in the order of STATUSES."""
    lines = markdown.splitlines()
    if not has_status_table(markdown):
        raise ValueError(f"{path}: no '{STATUS_HEADING}' heading")
    start = lines.index(STATUS_HEADING) + 1
    if TABLE_HEADER not in lines[start:]:
        raise ValueError(f"{path}: no '{TABLE_HEADER}' table under '{STATUS_HEADING}'")
    counts = dict.fromkeys(STATUSES, 0)
    first_row = lines.index(TABLE_HEADER, start) + 2
    for number, line in enumerate(lines[first_row:], first_row + 1):
        if not line.startswith("|"):
            break
        status = line.split(" | ")[1].strip() if line.count(" | ") >= 2 else ""
        if status not in counts:
            # ascii(), since a Windows console may not be able to print the emoji.
            raise ValueError(f"{path}:{number}: unknown finding status {status!a}")
        counts[status] += 1
    return tuple(counts.values())


def draw_chart(reviews, theme):
    """Draw the overall progress and one bar per review as an SVG picture, 760 units wide."""
    totals = [sum(column) for column in zip(*(counts for _, counts in reviews))]
    everything = sum(totals)
    done = totals[-1]
    unfinished = sum(1 for _, counts in reviews if sum(counts) > counts[-1])
    height = ROWS_TOP + ROW_HEIGHT * len(reviews) + 14
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="760" height="{height}" viewBox="0 0 760 {height}" '
        f'font-family="{FONT}">',
        f'<rect x="0.5" y="0.5" width="759" height="{height - 1}" rx="12" fill="{theme["card"]}" stroke="{theme["line"]}"/>',
        # Rounded down, so it says 100% only when nothing is left.
        f'<text x="28" y="66" font-size="44" font-weight="600" fill="{theme["ink"]}">{100 * done // everything}%</text>',
        f'<text x="158" y="45" font-size="16" font-weight="600" fill="{theme["ink"]}">{done} of {everything} findings done</text>',
        f'<text x="158" y="66" font-size="14" fill="{theme["muted"]}">{everything - done} left, in {unfinished} of {len(reviews)} reviews</text>',
    ]
    for place, column in enumerate(DRAWN_ORDER):
        x = 28 + place * 130
        parts.append(f'<circle cx="{x + 5}" cy="101" r="5" fill="{theme["statuses"][column]}"/>')
        parts.append(f'<text x="{x + 17}" y="106" font-size="13" fill="{theme["muted"]}">'
                     f'{STATUSES[column].split()[-1]} <tspan font-weight="600" fill="{theme["ink"]}">{totals[column]}</tspan></text>')
    parts.append(f'<line x1="28" y1="124.5" x2="732" y2="124.5" stroke="{theme["line"]}"/>')
    unit = BAR_WIDTH / max(sum(counts) for _, counts in reviews)
    for row, (title, counts) in enumerate(reviews):
        middle = ROWS_TOP + ROW_HEIGHT * row + ROW_HEIGHT // 2
        name = html.escape(TITLE_ENDING.sub("", title))
        parts.append(f'<text x="28" y="{middle + 5}" font-size="14" fill="{theme["ink"]}">{name}</text>')
        parts.append(f'<clipPath id="row{row}"><rect x="{BAR_LEFT}" y="{middle - 7}" '
                     f'width="{sum(counts) * unit:.1f}" height="14" rx="4"/></clipPath>')
        parts.append(f'<g clip-path="url(#row{row})">')
        drawn = 0
        for column in DRAWN_ORDER:
            if counts[column]:
                # The card shows through the 2 units left between two parts.
                gap = 2 if drawn + counts[column] < sum(counts) else 0
                parts.append(f'<rect x="{BAR_LEFT + drawn * unit:.1f}" y="{middle - 7}" '
                             f'width="{counts[column] * unit - gap:.1f}" height="14" fill="{theme["statuses"][column]}"/>')
                drawn += counts[column]
        left = sum(counts) - counts[-1]
        parts.append('</g>')
        parts.append(f'<text x="{BAR_LEFT + sum(counts) * unit + 12:.1f}" y="{middle + 5}" font-size="13" '
                     f'fill="{theme["ink" if left else "muted"]}">{f"{left} left" if left else "All done"}</text>')
    return "\n".join((*parts, "</svg>", ""))


def show_chart(reviews):
    """Return the README lines that show the picture for the reader's theme."""
    done = sum(counts[-1] for _, counts in reviews)
    everything = sum(sum(counts) for _, counts in reviews)
    return "\n".join((
        CHART_START,
        "<picture>",
        f'  <source media="(prefers-color-scheme: dark)" srcset="{THEMES["dark"]["file"]}">',
        f'  <img src="{THEMES["light"]["file"]}" width="760" '
        f'alt="{done} of {everything} findings done, {everything - done} left. The table above has the numbers per review.">',
        "</picture>",
        CHART_END,
    ))


def updated_texts(root):
    """Return the current text of the README and of each picture by path, and the reviews listed."""
    folder = (root / INDEX).parent
    markdown, _ = read_text(root / INDEX)
    reviews = []
    listed = set()

    def update_row(match):
        path = (folder / match["path"]).resolve()
        counts = count_statuses(match["path"], path.read_text(encoding="utf-8-sig"))
        reviews.append((match["title"], counts))
        listed.add(path)
        return match["link"] + "".join(f" {count} |" for count in counts) + match["rest"]

    markdown = INDEX_ROW.sub(update_row, markdown)
    if not reviews:
        raise ValueError(f"{INDEX}: no table row links to a review's #finding-status")
    if len(CHART.findall(markdown)) != 1:
        raise ValueError(f"{INDEX}: expected one chart between the marker comments")
    chart = show_chart(reviews)
    texts = {folder / theme["file"]: draw_chart(reviews, theme) for theme in THEMES.values()}
    texts[root / INDEX] = CHART.sub(lambda _: chart, markdown)
    return texts, listed


def read_text(path):
    """Return the text with plain line ends, and the line end the file has."""
    if not path.is_file():
        return None, "\n"
    with path.open(encoding="utf-8-sig", newline="") as file:
        text = file.read()
    return text.replace("\r\n", "\n"), "\r\n" if "\r\n" in text else "\n"


def check_index(root, files):
    """Return the findings for Tools/check_docs.py; files are the paths Git tracks."""
    if INDEX not in files:
        return []
    try:
        texts, listed = updated_texts(root)
    except (OSError, ValueError) as error:
        return [f"{INDEX}:1: cannot count the findings: {error}"]
    findings = []
    if any(read_text(path)[0] != text for path, text in texts.items()):
        findings.append(f"{INDEX}:1: the finding counts are out of date, run python Tools/update_review_counts.py")
    for path in sorted(files):
        document = root / path
        if (path.startswith("Docs/") and path.endswith(".md") and document.is_file()
                and document.resolve() not in listed
                and has_status_table(document.read_text(encoding="utf-8-sig"))):
            findings.append(f"{INDEX}:1: no table row for {path}, which has a '{STATUS_HEADING}' table")
    return findings


def main():
    try:
        texts, _ = updated_texts(ROOT)
        changed = False
        for path, text in texts.items():
            original, newline = read_text(path)
            if text != original:
                changed = True
                with path.open("w", encoding="utf-8", newline=newline) as file:
                    file.write(text)
    except (OSError, ValueError) as error:
        print(f"Cannot update the review counts: {error}", file=sys.stderr)
        return 1
    print(f"Updated {INDEX} and its chart." if changed else f"{INDEX} is up to date.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
