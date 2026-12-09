from pathlib import Path
src = Path(r"C:\Users\unknown\Desktop\ionosphere-live-3d\download\beam-delivery-v2\pr-textos.txt")
lines = src.read_text(encoding="utf-8").splitlines()

def find(i, pat):
    while i < len(lines) and pat not in lines[i]:
        i += 1
    return i

iB = find(0, "PR de B")
iA = find(0, "PR de A")
iC = find(0, "PR de C")
print(iB, iA, iC, len(lines))

# bodies end at the next section or ==== rule line; the span is lines[iB..iA-1], etc.
bB = lines[iB:iA]
bA = lines[iA:iC]
bC = lines[iC:]
# trim leading/trailing blank/==== lines
def clean(sec):
    # drop leading title matching "PR de ..."
    # strip lines consisting only of =
    while sec and (sec[0].strip()=="" or set(sec[0])=={"="}):
        sec.pop(0)
    while sec and (sec[-1].strip()=="" or set(sec[-1])=={"="}):
        sec.pop()
    return sec

B = clean(list(bB)); A = clean(list(bA)); C = clean(list(bC))
for n, body in zip("BAC", [B,A,C]):
    out = Path(fr"C:\Users\unknown\Desktop\ionosphere-live-3d\.github-pr-{n.lower()}.body.md")
    out.write_text("\n".join(body)+"\n", encoding="utf-8", newline="\n")
    print(n, "->", out, len(body), "lines")

# titles per GLM addendum
for x,y in [("B","ci: job ThreadSanitizer + UTF-8 strict + cero fallidos (skips OK)"),
            ("A","ebro c4: adapter + parse SAO4 + T1/T2/T4 (base ci-tsan-utf8)"),
            ("C","credits: CREDITS/README/msis licenses + Blue Marble NG provenance")]:
    print(x, ":", y)
PY