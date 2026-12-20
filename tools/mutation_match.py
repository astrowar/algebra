#!/usr/bin/env python3
"""Driver de mutação do matcher/unificador (internal/pattern_match).

Compila tools/mutation_match_harness.cpp contra build/libsymmath.a e roda
várias rodadas com seeds determinísticas. Invariantes de soundness (não
oráculos de valor): unify simétrico e ⇒ equivalente após instanciação,
occurs-check, re-casar instanciado, rewrite-identity preserva equivalência,
unify_canonical ⇒ equivalente. Gerações incluem funções customizadas (f/g
com identidade própria) e Lambda.

Uso: python tools/mutation_match.py [--seed 1337] [--rounds 5] [--cases 2000]
     [--build-dir build] [--cxx C:/dev/mingw64/bin/g++.exe]
Exit 0 só se todas as rodadas passarem; a seed que falhar é impressa para
reprodução exata.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=int, default=1337)
    ap.add_argument("--rounds", type=int, default=5)
    ap.add_argument("--cases", type=int, default=2000)
    ap.add_argument("--build-dir", default="build")
    ap.add_argument("--cxx", default="C:/dev/mingw64/bin/g++.exe")
    args = ap.parse_args()

    harness = os.path.join(HERE, "mutation_match_harness.cpp")
    lib = os.path.join(ROOT, args.build_dir, "libsymmath.a")
    exe = os.path.join(ROOT, args.build_dir, "mutation_match_harness.exe")
    if not os.path.exists(lib):
        print(f"erro: {lib} não encontrado — rode cmake --build --preset host-dev antes",
              file=sys.stderr)
        return 2

    cmd = [args.cxx, "-std=c++23", "-I" + os.path.join(ROOT, "include"),
           "-I" + os.path.join(ROOT, "src"), harness, lib, "-o", exe]
    print("+", " ".join(cmd))
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout, r.stderr, file=sys.stderr)
        return 2

    failures = 0
    for round_no in range(args.rounds):
        seed = args.seed + round_no * 7919
        r = subprocess.run([exe, str(seed), str(args.cases)],
                           capture_output=True, text=True)
        print(r.stdout.strip())
        if r.returncode != 0:
            failures += 1
            print(r.stderr, file=sys.stderr)
            print(f"  ^ FALHA na seed {seed} — reproduza com --seed {seed} --rounds 1")
    if failures:
        print(f"mutation_match: {failures}/{args.rounds} rodadas com FALHA")
        return 1
    print(f"mutation_match: {args.rounds} rodadas OK ({args.cases} casos/rodada, seed-base {args.seed})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
