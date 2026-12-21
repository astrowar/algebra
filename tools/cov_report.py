"""Parse gcov JSON reports (build-cov) and summarize coverage of src/.

Usage: python tools/cov_report.py [root]   (default C:/dev/algebra)
Prints files < 95% line coverage and functions never executed.
"""
import gzip, json, glob, sys

root = sys.argv[1] if len(sys.argv) > 1 else "C:/dev/algebra"

files = {}
for path in glob.glob(root + "/**/*.gcov.json.gz", recursive=True):
    try:
        with gzip.open(path, "rt") as fh:
            data = json.load(fh)
    except Exception:
        continue
    for f in data.get("files", []):
        fp = f["file"].replace(chr(92), "/")
        if "dev/algebra/" not in fp:
            continue
        rel = fp.split("dev/algebra/")[1]
        entry = files.setdefault(rel, {"lines": {}, "funcs": {}})
        for ln in f.get("lines", []):
            entry["lines"][ln["line_number"]] = entry["lines"].get(ln["line_number"], 0) + ln["count"]
        for fn in f.get("functions", []):
            e = entry["funcs"].setdefault(fn["name"], {"exec": 0})
            e["exec"] += fn.get("execution_count", 0)

print("=== ARQUIVOS src/ com < 95% de linhas ===")
tot_exec = tot_all = 0
for rel, d in sorted(files.items()):
    if not rel.startswith("src/") or not d["lines"]:
        continue
    all_l = len(d["lines"])
    ex = sum(1 for c in d["lines"].values() if c > 0)
    tot_exec += ex
    tot_all += all_l
    pct = 100 * ex / all_l
    if pct < 95:
        print(f"{pct:6.1f}%  {ex:5d}/{all_l:<5d} {rel}")
print(f"TOTAL src/: {100 * tot_exec / tot_all:.1f}%  {tot_exec}/{tot_all}")

print("\n=== FUNCOES NUNCA EXECUTADAS (src/) ===")
never = []
for rel, d in sorted(files.items()):
    if not rel.startswith("src/"):
        continue
    for name, e in sorted(d["funcs"].items()):
        if e["exec"] == 0:
            never.append((rel, name))
for rel, name in never:
    print(f"{rel}: {name}")
print(f"({len(never)} funcoes)")
