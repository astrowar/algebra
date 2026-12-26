#!/usr/bin/env python3
"""Fecha switches abertos: insere os enumeradores faltantes como casos
fallthrough antes do `default:` (ou antes do `}` final quando nao ha
default), preservando o comportamento atual (valores nao tratados iam
para o default/fim do switch).

Fonte da verdade: warnings `-Wswitch-enum` do compilador.
Uso:
  cmake --build build --target symmath -j8 > /tmp/switch_warnings.log 2>&1
  python3 tools/fix_switch_enum.py /tmp/switch_warnings.log [--dry-run]
"""
from __future__ import annotations

import argparse
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def parse_warnings(log: str) -> dict[tuple[str, int], list[str]]:
    groups: dict[tuple[str, int], list[str]] = defaultdict(list)
    for m in re.finditer(
            r"^([\w/.-]+\.(?:cpp|hpp)):(\d+):\d+: warning: enumeration value "
            r"['\u2018\"](\w+)['\u2019\"] not handled in switch", log, re.M):
        path = Path(m.group(1))
        if not path.is_absolute():
            path = ROOT / path
        groups[(str(path), int(m.group(2)))].append(m.group(3))
    return dict(groups)


def strip_comments(text: str) -> str:
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return text


def find_switch_body(lines: list[str], start: int) -> tuple[int, int] | None:
    """Devolve (linha do '{', linha do '}') do switch que comeca em `start`."""
    depth = 0
    opened = False
    for i in range(start, len(lines)):
        for ch in lines[i]:
            if ch == "{":
                depth += 1; opened = True
            elif ch == "}":
                depth -= 1
                if opened and depth == 0:
                    return (i if False else start, i)
    return None


def enum_defs() -> dict[str, dict]:
    """Nome do enum -> {scoped, values} varrendo include/ e src/."""
    defs: dict[str, dict] = {}
    for base in (ROOT / "include", ROOT / "src"):
        for path in sorted(base.rglob("*.hpp")) + sorted(base.rglob("*.cpp")):
            try:
                text = strip_comments(path.read_text(errors="replace"))
            except OSError:
                continue
            for m in re.finditer(
                    r"enum\s+(class\s+)?(\w+)(?::\s*[^ {]+)?\s*\{([^}]*)\}",
                    text, re.S):
                values = []
                for part in m.group(3).replace("\n", " ").split(","):
                    name = part.strip().split("=")[0].strip().split()[0] if part.strip() else ""
                    if name and re.fullmatch(r"[A-Za-z_]\w*", name):
                        values.append(name)
                defs[m.group(2)] = {"scoped": bool(m.group(1)), "values": values}
    return defs


def pick_enum(missing: list[str], defs: dict) -> dict | None:
    """Enum cujos valores contem TODOS os enumeradores faltantes."""
    cands = [d for d in defs.values() if set(missing) <= set(d["values"])]
    if len(cands) == 1:
        return cands[0]
    if len(cands) > 1:
        # Prefere o de menor cardinalidade (mais especifico).
        return min(cands, key=lambda d: len(d["values"]))
    return None


def fix_file(path: Path, switch_lines: dict[int, list[str]], defs: dict,
             dry_run: bool) -> int:
    lines = path.read_text().splitlines(keepends=True)
    # Processa de tras para frente para nao invalidar indices.
    fixed = 0
    for line_no in sorted(switch_lines, reverse=True):
        start = line_no - 1
        if start >= len(lines) or "switch" not in lines[start]:
            print(f"  SKIP {path}:{line_no} (sem switch na linha)", file=sys.stderr)
            continue
        end = find_switch_body(lines, start)
        if end is None:
            print(f"  SKIP {path}:{line_no} (chaves nao fecham)", file=sys.stderr)
            continue
        _, close_idx = end
        body = "\n".join(lines[start:close_idx + 1])
        existing = set()
        for m in re.finditer(r"^\s*case\s+([^\s:]+)\s*:", body, re.M):
            existing.add(m.group(1).split("::")[-1])
        missing = [v for v in switch_lines[line_no] if v not in existing]
        if not missing:
            continue
        chosen = pick_enum(missing, defs)
        if chosen is None:
            print(f"  SKIP {path}:{line_no}: nenhum enum contem {missing}", file=sys.stderr)
            continue
        # Indentacao e formato dos cases existentes.
        indent = "    "
        cm = re.search(r"^(\s*)case\s+", body, re.M)
        if cm:
            indent = cm.group(1)
        prefix = ""
        if chosen["scoped"]:
            # Descobre o nome do enum a partir dos cases existentes.
            scoped_name = None
            for m in re.finditer(r"^\s*case\s+(\w+)::", body, re.M):
                scoped_name = m.group(1); break
            if scoped_name is None:
                # Tenta a partir da declaracao da variavel do switch.
                var = re.search(r"switch\s*\(\s*(\w+)", lines[start])
                if var:
                    for decl in re.finditer(r"\b(\w+(?:::\w+)*)\s+&?\s*\*?\s*" + re.escape(var.group(1)) + r"\b",
                                            "\n".join(lines[:start])):
                        scoped_name = decl.group(1).split("::")[-1]
            prefix = f"{scoped_name}::" if scoped_name else ""
            if not scoped_name:
                print(f"  SKIP {path}:{line_no}: enum scoped sem nome detectavel", file=sys.stderr)
                continue
        new_cases = [f"{indent}case {prefix}{v}:\n" for v in missing]
        # Insere antes do default: (fallthrough para o corpo do default).
        insert_at = None
        for i in range(start, close_idx + 1):
            if re.match(r"^\s*default\s*:", lines[i]):
                insert_at = i; break
        if insert_at is None:
            insert_at = close_idx  # antes do '}' final
        if dry_run:
            print(f"  DRY {path}:{line_no}: {len(missing)} casos -> {missing} (enum prefixo={prefix!r})")
        else:
            lines[insert_at:insert_at] = new_cases
        fixed += 1
    if not dry_run and fixed:
        path.write_text("".join(lines))
    return fixed


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Fecha switches abertos (-Wswitch-enum).")
    ap.add_argument("log", help="log de build com os warnings")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args(argv)
    groups = parse_warnings(Path(args.log).read_text(errors="replace"))
    by_file: dict[str, dict[int, list[str]]] = defaultdict(dict)
    for (path, line_no), values in groups.items():
        by_file[path][line_no] = values
    defs = enum_defs()
    total = 0
    for path, switch_lines in sorted(by_file.items()):
        print(f"{path}: {len(switch_lines)} switches")
        total += fix_file(Path(path), switch_lines, defs, args.dry_run)
    print(f"total: {total} switches fechados")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
