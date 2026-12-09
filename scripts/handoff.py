#!/usr/bin/env python3
"""Handoff entre OpenCode y Freebuff para ionosphere-live-3d.

Uso:
  python scripts/handoff.py status [--lines N]
  python scripts/handoff.py check
  python scripts/handoff.py log --tool freebuff --summary "..." \
      [--files "a.kt,b.kt"] [--verified "..."] [--next "..."] \
      [--blocked "..."] [--session "..."] [--timestamp "ISO-8601"]

`status` muestra el estado de los dos repos, el APK, el emulador, las ultimas
entradas del log y los archivos modificados DESPUES del ultimo registro.
`check` devuelve exit 1 si hay cambios sin registrar; sirve para que OpenCode
detecte trabajo hecho desde Freebuff antes de continuar.
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ANDROID = ROOT / "ionosphere-live-3d-android"
ACTIVE = ROOT / "HANDOFF_ACTIVE.md"
LOG = ROOT / "HANDOFF_LOG.md"
STATUS = ROOT / "STATUS.json"
APK = ANDROID / "app" / "build" / "outputs" / "apk" / "debug" / "app-debug.apk"
PYTHON = sys.executable

SKIP_DIRS = {
    ".git",
    ".gradle",
    ".idea",
    ".venv",
    "venv",
    "__pycache__",
    "build",
    "node_modules",
    "download",
    "download-clean",
    "upload",
}
SKIP_SUFFIXES = {".class", ".dex", ".apk", ".aar", ".jar", ".zip", ".png", ".jpg", ".jpeg", ".webp"}
SKIP_FILES = {".handoff_state.json", "HANDOFF_LOG.md"}

LOG_HEADER = """# HANDOFF LOG — ionosphere-live-3d

Registro append-only de cambios hechos alternando **OpenCode** y **Freebuff**.
No editar entradas antiguas. Añadir una entrada al terminar cada turno con:

```
python scripts/handoff.py log --tool <opencode|freebuff> --summary "..." \\
  --files "..." --verified "..." --next "..."
```

El estado resumido y las instrucciones están en `HANDOFF_ACTIVE.md` y `AGENTS.md`.
"""


def configure_stdout() -> None:
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass


def run(cmd: list[str], cwd: Path | None = None, timeout: int = 20) -> str:
    try:
        p = subprocess.run(
            cmd,
            cwd=str(cwd) if cwd else None,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
        )
        return (p.stdout or "") + (p.stderr or "")
    except Exception as exc:  # noqa: BLE001 - diagnostico, no recuperacion
        return f"<error ejecutando {' '.join(cmd)}: {exc}>"


def section(text: str, keyword: str) -> str:
    lines = text.splitlines()
    if not any(line.startswith("## ") and keyword.lower() in line.lower() for line in lines):
        for line in lines:
            if line.lower().startswith(keyword.lower()):
                return line.strip()
    out: list[str] = []
    active = False
    for line in lines:
        if line.startswith("## "):
            if active:
                break
            active = keyword.lower() in line.lower()
        if active:
            out.append(line)
    return "\n".join(out).strip() or f"<sin seccion '{keyword}'>"


def last_log_timestamp() -> datetime | None:
    if not LOG.exists():
        return None
    for line in reversed(LOG.read_text(encoding="utf-8", errors="replace").splitlines()):
        if line.startswith("## ") and " — " in line:
            raw = line[3:].split(" — ", 1)[0].strip()
            try:
                dt = datetime.fromisoformat(raw.replace("Z", "+00:00"))
                if dt.tzinfo is None:
                    dt = dt.astimezone()
                return dt
            except ValueError:
                continue
    return None


def log_entries(limit: int) -> str:
    if not LOG.exists():
        return "<no existe HANDOFF_LOG.md>"
    text = LOG.read_text(encoding="utf-8", errors="replace")
    blocks: list[str] = []
    current: list[str] = []
    for line in text.splitlines():
        if line.startswith("## "):
            if current:
                blocks.append("\n".join(current).strip())
            current = [line]
        elif current:
            current.append(line)
    if current:
        blocks.append("\n".join(current).strip())
    return "\n\n".join(blocks[-limit:]) if blocks else "<log vacio>"


def changed_since(ts: datetime | None) -> list[tuple[float, str]]:
    cutoff = ts.timestamp() if ts else 0.0
    found: list[tuple[float, str]] = []
    for repo in (ROOT, ANDROID):
        if not repo.exists():
            continue
        for path in repo.rglob("*"):
            try:
                if not path.is_file():
                    continue
                rel_parts = path.relative_to(repo).parts
                if any(part in SKIP_DIRS for part in rel_parts):
                    continue
                if repo is ROOT and rel_parts and rel_parts[0] == ANDROID.name:
                    continue
                if path.name in SKIP_FILES or path.suffix.lower() in SKIP_SUFFIXES:
                    continue
                mtime = path.stat().st_mtime
            except OSError:
                continue
            if mtime > cutoff + 1.0:
                found.append((mtime, str(path.relative_to(ROOT))))
    found.sort(reverse=True)
    return found


def adb_path() -> str | None:
    for env in ("ANDROID_HOME", "ANDROID_SDK_ROOT"):
        base = os.environ.get(env)
        if base:
            candidate = Path(base) / "platform-tools" / "adb.exe"
            if candidate.exists():
                return str(candidate)
    found = shutil.which("adb")
    if found:
        return found
    known = Path.home() / "AppData" / "Local" / "Android" / "Sdk" / "platform-tools" / "adb.exe"
    return str(known) if known.exists() else None


STATUS_STATES = {"prereg", "planned", "open", "merged", "blocked", "noop", "deferred"}


def load_status() -> tuple[dict | None, list[str]]:
    """Lee STATUS.json y valida: ids unicos, estados conocidos, merged con PR,
    blocked con motivo y evidencias existentes. Devuelve (datos, errores)."""
    errors: list[str] = []
    if not STATUS.exists():
        return None, errors
    try:
        data = json.loads(STATUS.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return None, [f"STATUS.json ilegible: {exc}"]
    if not isinstance(data, dict) or not isinstance(data.get("slices"), list):
        return None, ["STATUS.json: falta la lista 'slices'"]
    seen: set[str] = set()
    for i, item in enumerate(data["slices"]):
        where = f"slices[{i}]"
        if not isinstance(item, dict):
            errors.append(f"{where}: no es un objeto")
            continue
        sid = item.get("id")
        if not isinstance(sid, str) or not sid:
            errors.append(f"{where}: id ausente")
            continue
        if sid in seen:
            errors.append(f"{where}: id duplicado {sid}")
        seen.add(sid)
        state = item.get("state")
        if state not in STATUS_STATES:
            errors.append(f"{sid}: state invalido {state!r} (validos: {sorted(STATUS_STATES)})")
        if state == "merged" and not isinstance(item.get("pr"), int):
            errors.append(f"{sid}: merged sin 'pr' numerico")
        if state == "blocked" and not item.get("blocked_by"):
            errors.append(f"{sid}: blocked sin 'blocked_by'")
        for ev in item.get("evidence", []) or []:
            if not (ROOT / ev).exists():
                errors.append(f"{sid}: evidencia no existe: {ev}")
    return data, errors


def status_summary(data: dict) -> str:
    slices = data.get("slices", [])
    counts: dict[str, int] = {}
    for item in slices:
        key = str(item.get("state", "?"))
        counts[key] = counts.get(key, 0) + 1
    parts = ", ".join(f"{k}={v}" for k, v in sorted(counts.items()))
    lines = [f"STATUS.json ({data.get('updated', '?')}): {len(slices)} slices | {parts}"]
    for item in slices:
        if item.get("state") == "blocked":
            lines.append(f"  BLOQUEADO {item.get('id')}: {item.get('blocked_by', '')}")
    return "\n".join(lines)


def cmd_status(args: argparse.Namespace) -> int:
    now = datetime.now().astimezone().isoformat(timespec="seconds")
    print(f"# HANDOFF STATUS — {now}")
    print(f"ROOT:    {ROOT}")
    print(f"ANDROID: {ANDROID}")
    print()

    if ACTIVE.exists():
        active_text = ACTIVE.read_text(encoding="utf-8", errors="replace")
        print(section(active_text, "Estado:"))
        print()
        print(section(active_text, "Objetivo actual"))
        print()
        print(section(active_text, "Pendiente"))
        print()
        print(section(active_text, "Bloqueo"))
    else:
        print("<no existe HANDOFF_ACTIVE.md>")
    print()

    data, errors = load_status()
    if data is not None:
        print("## STATUS.json")
        print(status_summary(data))
        for err in errors:
            print(f"  ERROR: {err}")
        print()

    for label, repo in (("ROOT", ROOT), ("ANDROID", ANDROID)):
        print(f"## git {label}")
        if not (repo / ".git").exists():
            print("<no es un repo git>")
            continue
        print(run(["git", "status", "--short", "--branch"], cwd=repo).strip() or "<sin cambios>")
        print(run(["git", "log", "--oneline", "-3"], cwd=repo).strip())
        print()

    print("## APK / emulador")
    if APK.exists():
        st = APK.stat()
        when = datetime.fromtimestamp(st.st_mtime).astimezone().isoformat(timespec="seconds")
        print(f"APK: {APK} ({st.st_size} bytes, {when})")
    else:
        print(f"APK: <no existe {APK}>")
    adb = adb_path()
    print(f"ADB: {adb or '<no encontrado>'}")
    if adb:
        print(run([adb, "devices", "-l"]).strip())
    print()

    ts = last_log_timestamp()
    print(f"## Ultimo registro del log: {ts.isoformat() if ts else '<ninguno>'}")
    print(log_entries(args.lines))
    print()

    changed = changed_since(ts)
    print(f"## Archivos modificados despues del ultimo registro ({len(changed)})")
    if changed:
        for mtime, rel in changed[:40]:
            when = datetime.fromtimestamp(mtime).astimezone().isoformat(timespec="seconds")
            print(f"  {when}  {rel}")
        if len(changed) > 40:
            print(f"  ... y {len(changed) - 40} mas")
        print("\nADVERTENCIA: hay cambios sin registrar. Revisa `git diff` antes de continuar.")
    else:
        print("<ninguno: el estado del repo coincide con el ultimo registro>")
    return 0


def cmd_check(_: argparse.Namespace) -> int:
    _, status_errors = load_status()
    if status_errors:
        print(f"STATUS.json invalido ({len(status_errors)} error(es)):")
        for err in status_errors[:20]:
            print(f"  {err}")
        return 1
    ts = last_log_timestamp()
    changed = changed_since(ts)
    if not changed:
        print("OK: no hay archivos modificados despues del ultimo registro.")
        return 0
    print(f"ATENCION: {len(changed)} archivo(s) modificados despues del ultimo registro:")
    for mtime, rel in changed[:60]:
        when = datetime.fromtimestamp(mtime).astimezone().isoformat(timespec="seconds")
        print(f"  {when}  {rel}")
    if len(changed) > 60:
        print(f"  ... y {len(changed) - 60} mas")
    return 1


def cmd_log(args: argparse.Namespace) -> int:
    if args.timestamp:
        try:
            ts = datetime.fromisoformat(args.timestamp.replace("Z", "+00:00"))
        except ValueError:
            print(f"timestamp invalido: {args.timestamp}", file=sys.stderr)
            return 2
        if ts.tzinfo is None:
            ts = ts.astimezone()
    else:
        ts = datetime.now().astimezone()
    ts = ts.replace(microsecond=0)

    if not LOG.exists():
        LOG.write_text(LOG_HEADER + "\n", encoding="utf-8")

    lines = [f"## {ts.isoformat()} — {args.tool}"]
    if args.session:
        lines.append(f"- Sesion: {args.session}")
    lines.append(f"- Resumen: {args.summary}")
    if args.files:
        lines.append(f"- Archivos: {args.files}")
    if args.verified:
        lines.append(f"- Verificado: {args.verified}")
    if args.next:
        lines.append(f"- Pendiente: {args.next}")
    if args.blocked:
        lines.append(f"- Bloqueo: {args.blocked}")
    entry = "\n".join(lines) + "\n\n"

    with LOG.open("a", encoding="utf-8") as fh:
        fh.write(entry)
    print(entry.strip())
    return 0


def cmd_show(_: argparse.Namespace) -> int:
    if ACTIVE.exists():
        print(ACTIVE.read_text(encoding="utf-8", errors="replace"))
    else:
        print("<no existe HANDOFF_ACTIVE.md>")
    return 0


def build_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(description="Handoff OpenCode <-> Freebuff")
    sub = p.add_subparsers(dest="command", required=True)

    s = sub.add_parser("status", help="estado completo + cambios sin registrar")
    s.add_argument("--lines", type=int, default=4, help="entradas del log a mostrar (default 4)")
    s.set_defaults(func=cmd_status)

    c = sub.add_parser("check", help="exit 1 si hay cambios sin registrar")
    c.set_defaults(func=cmd_check)

    l = sub.add_parser("log", help="anadir una entrada al log")
    l.add_argument("--tool", required=True, choices=["opencode", "freebuff", "other"])
    l.add_argument("--summary", required=True)
    l.add_argument("--files", default="")
    l.add_argument("--verified", default="")
    l.add_argument("--next", default="")
    l.add_argument("--blocked", default="")
    l.add_argument("--session", default="")
    l.add_argument("--timestamp", default="")
    l.set_defaults(func=cmd_log)

    sh = sub.add_parser("show", help="imprime HANDOFF_ACTIVE.md")
    sh.set_defaults(func=cmd_show)
    return p


def main() -> int:
    configure_stdout()
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == "__main__":
    raise SystemExit(main())
