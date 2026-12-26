#!/usr/bin/env python3
"""APOSENTADO — o alvo deste harness foi removido.

src/internal/pattern_match.cpp foi deletado no commit 3e4724d5 (consolidação
T0-T11): o matcher foi reescrito em src/engine/patterns.cpp sem a função
`unify`/occurs-check que os mutantes X01/X03/X05/X20/X18 atacavam. As
âncoras não existem mais; rodar este script dava FileNotFoundError.

Substitutos vivos: ctest -R math_algebra_engine_patterns (suíte de
padrões) e tools/expr_mutation_test.py (mutação black-box via REPL).
Se um harness de mutação de matcher for recriado, ele deve nascer sobre
as âncoras de src/engine/patterns.cpp — não sobre pattern_match.cpp.
"""
import argparse
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TARGET = os.path.join(ROOT, "src/internal/pattern_match.cpp")

MUTANTS = [
    ("X01_unify_always_true",
     "unify devolve true sempre (falso positivo total)",
     "bool unify(const Term& a, const Term& b, Unifier& unifier, bool subset_root,\n           std::vector<bool>* consumed) {\n  const Term& da = unifier.deref(a);",
     "bool unify(const Term& a, const Term& b, Unifier& unifier, bool subset_root,\n           std::vector<bool>* consumed) {\n  (void)a; (void)b; (void)unifier; (void)subset_root; (void)consumed;\n  return true;\n  const Term& da = unifier.deref(a);"),
    ("X03_unify_always_false",
     "unify devolve false sempre (falso negativo total)",
     "bool unify(const Term& a, const Term& b, Unifier& unifier, bool subset_root,\n           std::vector<bool>* consumed) {\n  const Term& da = unifier.deref(a);",
     "bool unify(const Term& a, const Term& b, Unifier& unifier, bool subset_root,\n           std::vector<bool>* consumed) {\n  (void)a; (void)b; (void)unifier; (void)subset_root; (void)consumed;\n  return false;\n  const Term& da = unifier.deref(a);"),
    ("X05_ignore_fn_kind",
     "Fn ignora diferença de kind (sin casa cos)",
     "    case Term::Kind::Fn:\n      if (da.fn_kind != db.fn_kind) return false;",
     "    case Term::Kind::Fn:\n      (void)da; (void)db;"),
    # X18 (lookup último / rebind) é EQUIVALENTE por defesa em profundidade:
    # bind já recusa rebinding inconsistente e lookup retorna o primeiro —
    # nenhum mutante de ponto único produz falso positivo. Guardado pelo
    # teste test_var_consistency_across_functions (g(u)+f(u) vs g(4)+f(b)).
    ("X20_no_occurs_check",
     "occurs-check removido (u -> f(u))",
     "  if (occurs(name, term, *this)) return false;   // occurs-check: u -> f(u) é proibido",
     "  (void)name; (void)term; (void)this;"),
    ("X19_no_rollback",
     "sem rollback após tentativa AC falha (bindings vazam)",
     "      if (unify(a_flat[ai], b_flat[bi], unifier) &&\n          unify_ac(a_flat, b_flat, unifier, used, ai + 1))\n        return true;\n      unifier.rollback(snapshot);\n      used[bi] = false;",
     "      if (unify(a_flat[ai], b_flat[bi], unifier) &&\n          unify_ac(a_flat, b_flat, unifier, used, ai + 1))\n        return true;\n      used[bi] = false;  // MUTANTE: rollback omitido"),
    ("X15_no_flatten",
     "sem achatamento AC (add(x,add(y,z)) não casa add(x,y,z))",
     "      const std::vector<Term> a_flat = flatten(da);\n      const std::vector<Term> b_flat = flatten(db);",
     "      const std::vector<Term> a_flat = da.children;\n      const std::vector<Term> b_flat = db.children;"),
    ("X06_custom_by_kind_only",
     "Custom casa por kind None (f(x) casa g(x))",
     "    case Term::Kind::Custom:\n      if (da.custom_name != db.custom_name) return false;",
     "    case Term::Kind::Custom:\n      (void)da; (void)db;"),
]


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def main() -> int:
    print("mutation_runner.py: harness aposentado — src/internal/pattern_match.cpp "
          "foi removido em 3e4724d5 e o matcher foi reescrito em "
          "src/engine/patterns.cpp. Use ctest -R math_algebra_engine_patterns "
          "e tools/expr_mutation_test.py.")
    return 2


def _main_retired() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", default="build")
    ap.add_argument("--only", default="", help="subconjunto por prefixo do id")
    args = ap.parse_args()

    with open(TARGET, encoding="utf-8") as fh:
        original = fh.read()

    def restore():
        with open(TARGET, "w", encoding="utf-8") as fh:
            fh.write(original)

    results = []
    try:
        for mid, desc, old, new in MUTANTS:
            if args.only and not mid.startswith(args.only):
                continue
            if original.count(old) != 1:
                print(f"{mid}: INVALID (âncora encontrada {original.count(old)}x)")
                results.append((mid, "INVALID"))
                continue
            with open(TARGET, "w", encoding="utf-8") as fh:
                fh.write(original.replace(old, new, 1))
            build = run(["cmake", "--build", "--preset", "host-dev", "-j"])
            if build.returncode != 0:
                print(f"{mid}: INVALID (build quebrou)")
                results.append((mid, "INVALID"))
                continue
            suite = run(["ctest", "--preset", "host-dev", "-R", "pattern_match",
                         "--output-on-failure"])
            if suite.returncode != 0:
                print(f"{mid}: KILLED pela suíte determinística — {desc}")
                results.append((mid, "KILLED"))
                continue
            # Só a suíte determinística (rápida): mutantes que sobrevivem
            # aqui são triados manualmente contra o fuzz, sem custo de build.
            print(f"{mid}: SURVIVED — {desc}")
            results.append((mid, "SURVIVED"))
    finally:
        restore()
        # Deixa a árvore limpa: rebuild sem mutante antes de sair.
        run(["cmake", "--build", "--preset", "host-dev", "-j"])

    killed = sum(1 for _, v in results if v == "KILLED")
    valid = sum(1 for _, v in results if v in ("KILLED", "SURVIVED"))
    print(f"mutation score: {killed}/{valid} mortos "
          f"(válidos={valid}, inválidos={len(results) - valid})")
    return 0 if all(v != "SURVIVED" for _, v in results) else 1


if __name__ == "__main__":
    sys.exit(main())
