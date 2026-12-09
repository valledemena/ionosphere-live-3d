#!/usr/bin/env python3
"""Restaura las lineas acentuadas del baseline (561d1d9) destruidas en f099100."""
import subprocess
import sys

BASE = "561d1d9"

# (fichero, [(linea_actual, linea_baseline, patron_daniado_esperado)])
FIXES = {
    "app/src/main/java/com/valledemena/ionosphere/gl/GlobeRenderer.kt": [
        (29, 24, "dueo"),
        (30, 25, "est viva"),
        (68, 56, "cre la superficie"),
        (71, 59, "Tamao"),
        (99, 80, "creacin n"),
        (118, 99, "inclinacin"),
    ],
    "app/src/main/java/com/valledemena/ionosphere/gl/GlobeSurfaceView.kt": [
        (19, 19, "est"),
        (20, 20, "bater a"),
        (75, 75, "expl citamente"),
    ],
}

def main(repo):
    for path, pairs in FIXES.items():
        baseline = subprocess.run(
            ["git", "-C", repo, "show", f"{BASE}:{path}"],
            capture_output=True, check=True,
        ).stdout.decode("utf-8").splitlines(keepends=True)
        with open(f"{repo}/{path}", encoding="utf-8") as f:
            cur = f.readlines()
        print(f"== {path}")
        changed = 0
        for cur_ln, base_ln, bad in pairs:
            now, old = cur[cur_ln - 1], baseline[base_ln - 1]
            assert bad in now, f"cur L{cur_ln} no contiene '{bad}': {now!r}"
            assert any(ord(c) > 127 for c in old), f"base L{base_ln} sin acentos: {old!r}"
            if now != old:
                print(f"  L{cur_ln}: {now.rstrip()!r}")
                print(f"    -> {old.rstrip()!r}")
                cur[cur_ln - 1] = old
                changed += 1
            else:
                print(f"  L{cur_ln}: ya correcta")
        with open(f"{repo}/{path}", "w", encoding="utf-8", newline="") as f:
            f.writelines(cur)
        print(f"  ({changed} lineas restauradas)")
    print("OK")

if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")