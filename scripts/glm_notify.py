#!/usr/bin/env python3
"""Relay a pending GLM review request.

Default (relay): write the message body to
``INTERCAMBIO/work/GLM-MESSAGE-<timestamp>.md``, mark the request as relayed,
and print it so the maintainer can paste it to GLM.

Explicit ``--post``: publish it as a comment on the tracker issue via ``gh``.

The file header carries ``Status: pending`` (or ``relayed``/``sent``),
``Repo:`` and ``Issue:``. Everything after the first ``---`` line is the
message sent to GLM.
"""

from __future__ import annotations

import argparse
import datetime as dt
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_FILE = ROOT / "GLM_REVIEW.md"
DEFAULT_OUTBOX = ROOT.parent / "INTERCAMBIO" / "work"
STATUS_RE = re.compile(r"^Status:\s*(.*)$", re.MULTILINE)


def meta(text: str, key: str) -> str | None:
    m = re.search(rf"^{re.escape(key)}:\s*(\S.*?)\s*$", text, re.MULTILINE)
    return m.group(1) if m else None


def body_after_header(text: str) -> str:
    lines = text.splitlines()
    for i, line in enumerate(lines):
        if line.strip() == "---":
            return "\n".join(lines[i + 1 :]).strip() + "\n"
    return text.strip() + "\n"


def set_status(path: Path, text: str, status: str) -> None:
    path.write_text(
        STATUS_RE.sub(lambda _m: f"Status: {status}", text, count=1), encoding="utf-8"
    )


def post_to_github(repo: str, issue: int, body: str) -> int:
    gh = shutil.which("gh")
    if not gh:
        print("gh CLI not found on PATH.", file=sys.stderr)
        return 1

    with tempfile.NamedTemporaryFile("w", encoding="utf-8", suffix=".md", delete=False) as fh:
        fh.write(body)
        tmp = Path(fh.name)
    try:
        proc = subprocess.run(
            [gh, "issue", "comment", str(issue), "--repo", repo, "--body-file", str(tmp)],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
    finally:
        tmp.unlink(missing_ok=True)

    if proc.returncode != 0:
        if proc.stdout:
            print(proc.stdout, end="")
        if proc.stderr:
            print(proc.stderr, end="", file=sys.stderr)
        return proc.returncode
    url = proc.stdout.strip().splitlines()[-1] if proc.stdout.strip() else ""
    print(f"Posted: {url}" if url else "Posted.")
    return 0


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--file", default=str(DEFAULT_FILE))
    ap.add_argument("--repo", help="owner/name; defaults to the Repo: header")
    ap.add_argument("--issue", type=int, help="issue number; defaults to the Issue: header")
    ap.add_argument("--out-dir", default=str(DEFAULT_OUTBOX), help="relay output directory")
    ap.add_argument("--post", action="store_true", help="post to GitHub instead of relaying")
    ap.add_argument("--dry-run", action="store_true", help="print the body, do not relay or post")
    args = ap.parse_args()

    path = Path(args.file)
    if not path.is_file():
        print(f"Not found: {path}", file=sys.stderr)
        return 1

    text = path.read_text(encoding="utf-8")
    status = (meta(text, "Status") or "").strip()
    if not status.lower().startswith("pending"):
        print(f"Nothing to send: Status is {status!r}. Set 'Status: pending' to send again.")
        return 0

    body = body_after_header(text)
    if args.dry_run:
        print(body)
        return 0

    if args.post:
        repo = args.repo or meta(text, "Repo")
        issue_raw = args.issue or meta(text, "Issue")
        try:
            issue = int(issue_raw) if issue_raw is not None else 0
        except ValueError:
            issue = 0
        if not repo or issue <= 0:
            print("Missing or invalid Repo:/Issue: in the header.", file=sys.stderr)
            return 1
        rc = post_to_github(repo, issue, body)
        if rc != 0:
            return rc
        stamp = dt.datetime.now().astimezone().isoformat(timespec="seconds")
        set_status(path, text, f"sent {stamp}")
        return 0

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    now = dt.datetime.now()
    out = out_dir / f"GLM-MESSAGE-{now.strftime('%Y%m%d-%H%M%S')}.md"
    out.write_text(body, encoding="utf-8")
    stamp = now.astimezone().isoformat(timespec="seconds")
    set_status(path, text, f"relayed {stamp} {out}")
    print(f"Relay file: {out}")
    print("---8<---")
    print(body, end="")
    print("--->8---")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
