#!/usr/bin/env python3
"""Mutation testing do motor de padrões público (src/engine/patterns.cpp).

Espelha tools/mutation_runner.py (que muta src/internal/pattern_match.cpp):
aplica mutantes semânticos isolados, reconstrói e executa a suíte
`math_algebra_engine_patterns`. Mutante morto = suíte falha; sobrevivente =
tudo passa; build quebrado = INVALID (não conta). Restore garantido em
finally + rebuild limpo ao sair. Nunca deixa o mutante na árvore.

Uso: python tools/mutation_patterns.py [--build-dir build] [--only P04]
Exit 0 só se nenhum mutante válido sobreviver.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TARGET = os.path.join(ROOT, "src/engine/patterns.cpp")

MUTANTS = [
    ("P01_rebind_inconsistente",
     "bind_consistent ignora rebinding (f[x_,x_] casa f[a,b])",
     "    if (entry.first == name) return expr_equal(entry.second, value);",
     "    if (entry.first == name) return true;  // MUTANTE"),
    ("P02_except_ignora_excecao",
     "Except devolve o match do inner sem testar a exceção",
     "      if (match_node(expression, pattern.parts[0], exception_trial)) return false;",
     "      (void)exception_trial;  // MUTANTE: exceção não testada"),
    ("P03_named_nao_liga",
     "Named casa o inner mas não liga o nome",
     "    case PatternKind::Named:\n      return !pattern.parts.empty() && match_node(expression, pattern.parts[0], bindings) &&\n             bind_consistent(bindings, pattern.name, expression);",
     "    case PatternKind::Named:\n      return !pattern.parts.empty() && match_node(expression, pattern.parts[0], bindings);  // MUTANTE"),
    ("P04_sequence_min_ignorado",
     "min_count de Sequence vira 0 (x__ casa 0 elementos)",
     "  const long long lo = pattern.kind == PatternKind::Sequence ? pattern.min_count : 0;",
     "  const long long lo = 0;  // MUTANTE"),
    ("P05_longest_ignorado",
     "ordem de tentativa sempre ascendente (Longest vira Shortest)",
     "    const long long count = pattern.longest ? hi - step : lo + step;",
     "    const long long count = lo + step;  // MUTANTE"),
    ("P06_headed_ignora_cabeca",
     "Headed casa qualquer cabeça com os mesmos argumentos",
     "      return !pattern.name.empty() && head_identifier(expression) == pattern.name &&",
     "      return true &&  // MUTANTE"),
    ("P07_literal_sempre_casa",
     "Literal casa qualquer expressão",
     "      return !pattern.fallback.is_null() && expr_equal(expression, pattern.fallback);",
     "      return true;  // MUTANTE"),
    ("P08_conditional_ignora_predicado",
     "Conditional casa o inner sem invocar o predicado",
     "      return !pattern.parts.empty() && match_node(expression, pattern.parts[0], bindings) &&\n             predicate_holds(pattern, expression);",
     "      return !pattern.parts.empty() && match_node(expression, pattern.parts[0], bindings);  // MUTANTE"),
    ("P09_sequence_max_ignorado",
     "max_count de Sequence vira ilimitado (Repeated {2,3} aceita 4)",
     "  long long hi = pattern.kind == PatternKind::Sequence ? pattern.max_count : -1;",
     "  long long hi = -1;  // MUTANTE"),
    ("P10_sequence_elemento_ignorado",
     "elemento da sequência não é casado (f(1,a) casa f(__Rational))",
     "      if (!match_node(args[ai + static_cast<std::size_t>(k)], element, trial)) {",
     "      if (false) {  // MUTANTE"),
    ("P11_satisfying_sempre_casa",
     "Satisfying (?teste) devolve true sem predicado",
     "    case PatternKind::Satisfying:\n      return predicate_holds(pattern, expression);",
     "    case PatternKind::Satisfying:\n      return true;  // MUTANTE"),
]


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def main():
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
            build = run(["cmake", "--build", "--preset", "host-dev", "--target",
                         "symmath_math_algebra", "-j"])
            if build.returncode != 0:
                print(f"{mid}: INVALID (build quebrou)")
                results.append((mid, "INVALID"))
                continue
            suite = run(["ctest", "--test-dir", os.path.join(ROOT, args.build_dir),
                         "-R", "^math_algebra_engine_patterns$", "--output-on-failure"])
            if suite.returncode != 0:
                print(f"{mid}: KILLED — {desc}")
                results.append((mid, "KILLED"))
            else:
                print(f"{mid}: SURVIVED — {desc}")
                results.append((mid, "SURVIVED"))
    finally:
        restore()
        run(["cmake", "--build", "--preset", "host-dev", "--target",
             "symmath_math_algebra", "-j"])

    killed = sum(1 for _, v in results if v == "KILLED")
    valid = sum(1 for _, v in results if v in ("KILLED", "SURVIVED"))
    print(f"mutation_patterns: {killed}/{valid} mortos "
          f"(válidos={valid}, inválidos={len(results) - valid})")
    return 0 if all(v != "SURVIVED" for _, v in results) else 1


if __name__ == "__main__":
    sys.exit(main())
