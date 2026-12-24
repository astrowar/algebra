#!/usr/bin/env python3
"""Unified mutation-testing framework (Phase 2, mutation.md §4/§5).

Generalizes the per-module runners (tools/mutation_expand_simplify.py,
tools/mutation_patterns.py) into one engine:

  * Hand-authored semantic mutants (CATALOG below): exact-text anchors with a
    unique-occurrence check, a targeted build target, and a targeted ctest
    suite. Includes the 17 expand/simplify mutants ported from
    mutation_expand_simplify.py and hand-authored rat_detail mutants.
  * Generated conventional mutants (--generate FILE): arithmetic/relational/
    boolean/constant token swaps applied per unique source line.

Classification: KILLED (targeted suite fails), SURVIVED (suite passes),
INVALID (anchor not unique or build breaks — never counted as killed).
Restore is guaranteed in `finally` + a clean rebuild at the end; a mutant is
never left in the tree. Results are written as JSON and printed as a summary.

Usage:
  python tools/mutation/mutate.py [--build-dir build] [--only E04]
      [--results tools/mutation/results.json]
  python tools/mutation/mutate.py --generate src/internal/rat_detail.cpp \
      --max 20 --build-target symmath_math_linalg \
      --suite '^(math_linalg|math_solver)$' [--only G01]

Exit 0 iff no valid mutant survived.
"""
import argparse
import json
import os
import re
import subprocess
import sys
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EXPAND = os.path.join(ROOT, "src/algebra/expand.cpp")
SIMPLIFY = os.path.join(ROOT, "src/algebra/simplify.cpp")
RAT_DETAIL = os.path.join(ROOT, "src/internal/rat_detail.cpp")
SUITE_PW = "^math_algebra_piecewise_expand$"
SUITE_REF = "^math_algebra_refine_literal$"
SUITE_LIN = "^math_algebra_consolidation_characterization$"

# (file, id, description, anchor, mutant, build_target, suite_regex)
CATALOG = [
    # --- ported from tools/mutation_expand_simplify.py (verbatim anchors) ---
    (EXPAND, "E01_add_ignora_others",
     "distribute_add ignora os outros termos (Piecewise + 1 perde o 1)",
     "    out.push_back(PwCase{c.has_condition, c.condition, apply_others(others, c.value, false)});",
     "    out.push_back(PwCase{c.has_condition, c.condition, apply_others({}, c.value, false)});  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E02_mul_ignora_others",
     "distribute_mul ignora os outros fatores (2*Piecewise perde o 2)",
     "    out.push_back(PwCase{c.has_condition, c.condition, apply_others(others, c.value, true)});",
     "    out.push_back(PwCase{c.has_condition, c.condition, apply_others({}, c.value, true)});  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E03_pow_aceita_fracionario",
     "Pow distribui com expoente fracionario (guarda is_integer removida)",
     "          exp_value->is_integer() && exp_value->numerator().to_long_long() >= 0) {",
     "          true && exp_value->numerator().to_long_long() >= 0) {  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E04_pow_sem_colapso_interno",
     "(v^m)^n nao colapsa para v^(m*n) (pow(pow(x,2),2) fica aninhado)",
     "          if (inner.has_value() && inner->is_integer()) {",
     "          if (false) {  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E05_combine_cond_or",
     "produto de Piecewise combina condicoes com cond_or em vez de cond_and",
     "                             ? cond_and({a.condition, b.condition})",
     "                             ? cond_or({a.condition, b.condition})  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E06_combine_ignora_direita",
     "produto de Piecewise usa so o valor esquerdo (descarta o direito)",
     "      merged.value = mul({a.value, b.value});",
     "      merged.value = a.value;  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E07_sem_dobra_coeficiente",
     "coeficiente racional do Mul nao dobra (2*mul(-1,x) fica aninhado)",
     "  if (coefficient != Rational(1)) {",
     "  if (false) {  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E08_sem_splice",
     "splice de mesma cabeca removido (mul(2, mul(-1,x)) nao achata)",
     "    if ((mul && term.type() == NodeType::Mul) || (!mul && term.type() == NodeType::Add)) {",
     "    if (false) {  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E09_sem_filtro_zeros",
     "termos zero nao sao filtrados no Add (otherwise 0+1 fica 0+1)",
     "      if (!rat.has_value() || !rat->is_zero()) nonzero_terms.push_back(term);",
     "      if (true) nonzero_terms.push_back(term);  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E10_split_descarta_otherwise",
     "split_piecewise descarta o otherwise (caso padrao some)",
     "  if (arg_count % 2u == 1u)\n    cases->push_back(PwCase{false, Expression(), ast_arg_at(expression, arg_count - 1)});",
     "  (void)arg_count;  // MUTANTE: otherwise descartado",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E11_add_sem_distribuir",
     "Add nunca distribui sobre Piecewise",
     "          if (is_piecewise(children[i])) { hit = i; break; }",
     "          if (false) { hit = i; break; }  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E12_mul_sem_cartesiano",
     "Mul usa so o ultimo Piecewise (sem produto cartesiano)",
     "          acc = have_piecewise ? combine_piecewise(acc, cases) : cases;",
     "          acc = cases;  // MUTANTE: ultimo vence",
     "symmath_math_algebra", SUITE_PW),
    (EXPAND, "E13_generico_sem_recursao",
     "nos genericos (Fn/List) nao descem: aritmetica dentro de sin fica intacta",
     "        Expression next = piecewise_expand_node(arg);",
     "        Expression next = arg;  // MUTANTE",
     "symmath_math_algebra", SUITE_PW),
    (SIMPLIFY, "R01_literal_rational_sinal_invertido",
     "literal_rational inverte o sinal de potencia negativa (2^(-1) vira 2)",
     "  const Rational step = power < 0 ? Rational(base->denominator(), base->numerator())",
     "  const Rational step = power < 0 ? *base  // MUTANTE",
     "symmath_math_algebra", SUITE_REF),
    (SIMPLIFY, "R02_literal_rational_sem_mul",
     "literal_rational nao avalia produtos de literais (mul(1, 2^(-1)) cego)",
     "  if (expr.type() == NodeType::Mul) {",
     "  if (false) {  // MUTANTE",
     "symmath_math_algebra", SUITE_REF),
    (SIMPLIFY, "R03_sem_guarda_produto_unitario",
     "power_radical_rule colapsa sem checar produto unitario ((x^3)^(1/2) -> x)",
     "  if (!unit_product(*inner_exp, *outer_exp)) return std::nullopt;",
     "  (void)inner_exp; (void)outer_exp;  // MUTANTE",
     "symmath_math_algebra", SUITE_REF),
    (SIMPLIFY, "R04_sem_guarda_positive",
     "power_radical_rule colapsa sem positive(x) (sqrt(x^2) -> x sem hipotese)",
     "  if (!assumptions.has_positive(ast_arg_at(inner, 0))) return std::nullopt;",
     "  (void)inner;  // MUTANTE: sem guarda positive",
     "symmath_math_algebra", SUITE_REF),
    (SIMPLIFY, "R05_product_square_sem_expoente",
     "product_square_rule colapsa sem checar expoente 1/2 ((x*x)^2 -> x)",
     "  if (!outer_exp.has_value() || *outer_exp != Rational(1, 2)) return std::nullopt;",
     "  (void)outer_exp;  // MUTANTE",
     "symmath_math_algebra", SUITE_REF),
    # --- hand-authored semantic mutants: rat_detail (Phase 4) ---
    (RAT_DETAIL, "RD01_eliminate_add_instead_of_subtract",
     "eliminate_column adiciona em vez de subtrair (Gauss-Jordan quebra)",
     "      matrix[row][column] = rat_sub(matrix[row][column], canon_rat_mul(factor, matrix[source][column]));",
     "      matrix[row][column] = canon_rat_add(matrix[row][column], canon_rat_mul(factor, matrix[source][column]));  // MUTANTE",
     "symmath_math_algebra", SUITE_LIN),
    (RAT_DETAIL, "RD02_normalize_multiplies_by_pivot",
     "normalize_pivot_row multiplica pelo pivo em vez de dividir",
     "  const auto inverse = canon_rat_div(Rational{1}, row[pivot_column]);",
     "  const auto inverse = canon_rat_div(row[pivot_column], Rational{1});  // MUTANTE",
     "symmath_math_algebra", SUITE_LIN),
    (RAT_DETAIL, "RD03_find_pivot_picks_zero",
     "find_pivot_row escolhe linha com pivo zero",
     "    if (!matrix[row][column].is_zero()) return static_cast<long long>(row);",
     "    if (matrix[row][column].is_zero()) return static_cast<long long>(row);  // MUTANTE",
     "symmath_math_algebra", SUITE_LIN),
    (RAT_DETAIL, "RD04_nullspace_sign_flip",
     "base do nucleo perde o sinal negativo do coeficiente",
     "      basis[static_cast<std::size_t>(coeff_pivots[r])] =\n          canon_rat_neg(reduced.reduced[r][column]);",
     "      basis[static_cast<std::size_t>(coeff_pivots[r])] =\n          reduced.reduced[r][column];  // MUTANTE",
     "symmath_math_algebra", SUITE_LIN),
    (RAT_DETAIL, "RD05_half_divides_by_one",
     "rat_half divide por 1 em vez de 2 (identidade)",
     "  return canon_rat_div(value, Rational(2)).value_or(value);",
     "  return canon_rat_div(value, Rational(1)).value_or(value);  // MUTANTE",
     "symmath_math_algebra", SUITE_LIN),
    (RAT_DETAIL, "RD06_lcm_without_gcd",
     "integer_lcm sem reducao por gcd (produto em vez de mmc) — candidato a equivalente",
     "    result = (result / igcd(result, value)) * value;   // denominadores sao positivos por normalizacao",
     "    result = result * value;  // MUTANTE",
     "symmath_math_algebra", SUITE_LIN),
    (RAT_DETAIL, "RD08_rat_sub_becomes_add",
     "rat_sub vira adicao",
     "Rational rat_sub(const Rational& a, const Rational& b) { return canon_rat_sub(a, b); }",
     "Rational rat_sub(const Rational& a, const Rational& b) { return canon_rat_add(a, b); }  // MUTANTE",
     "symmath_math_algebra", SUITE_LIN),
]

# Conventional generated operators: (pattern, replacement, label).
# Applied once per unique source line; first matching operator wins per line.
GENERATED_OPS = [
    (r"== 0\b", r"!= 0", "eq0_to_ne0"),
    (r"!= 0\b", r"== 0", "ne0_to_eq0"),
    (r"== 1\b", r"!= 1", "eq1_to_ne1"),
    (r"!= 1\b", r"== 1", "ne1_to_eq1"),
    (r"<= 0\b", r"< 0", "le0_to_lt0"),
    (r">= 0\b", r"> 0", "ge0_to_gt0"),
    (r"< 0\b", r"<= 0", "lt0_to_le0"),
    (r"> 0\b", r">= 0", "gt0_to_ge0"),
    (r"\|\|", r"&&", "or_to_and"),
    (r"&&", r"\|\|", "and_to_or"),
    (r"return true;", r"return false;", "true_to_false"),
    (r"return false;", r"return true;", "false_to_true"),
    (r"Rational\{1\}", r"Rational{0}", "rat1_to_rat0"),
    (r"Rational\(1\)", r"Rational(0)", "rat_paren1_to_0"),
    (r"Rational\{0\}", r"Rational{1}", "rat0_to_rat1"),
    (r"\+ 1\b", r"+ 2", "plus1_to_plus2"),
    (r"- 1\b", r"- 2", "minus1_to_minus2"),
]


def run(cmd, **kw):
    return subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, **kw)


def generate_mutants(path, max_n):
    """Conventional mutants from unique source lines of `path`."""
    with open(path, encoding="utf-8") as fh:
        text = fh.read()
    out = []
    for lineno, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if not stripped or stripped.startswith("//") or stripped.startswith("*"):
            continue
        for pattern, repl, label in GENERATED_OPS:
            m = re.search(pattern, line)
            if not m:
                continue
            mutated_line = line[: m.start()] + repl + line[m.end():]
            if mutated_line == line:
                break
            anchor = line
            if text.count(anchor) != 1:
                break
            out.append((path, f"G{len(out) + 1:02d}_{label}_L{lineno}",
                        f"{label} em linha {lineno}: {stripped[:80]}",
                        anchor, mutated_line + "  // MUTANTE", None, None))
            break
        if len(out) >= max_n:
            break
    return out


def run_campaign(mutants, build_dir, build_target_default, suite_default, only, results_path):
    originals = {}
    for target, *_ in mutants:
        if target not in originals:
            with open(target, encoding="utf-8", newline="") as fh:
                originals[target] = fh.read()

    def restore():
        for target, content in originals.items():
            with open(target, "w", encoding="utf-8", newline="") as fh:
                fh.write(content)

    results = []
    try:
        for target, mid, desc, old, new, build_target, suite in mutants:
            if only and not mid.startswith(only):
                continue
            original = originals[target]
            if original.count(old) != 1:
                print(f"{mid}: INVALID (âncora encontrada {original.count(old)}x)")
                results.append({"id": mid, "verdict": "INVALID", "reason": f"anchor count {original.count(old)}"})
                continue
            with open(target, "w", encoding="utf-8", newline="") as fh:
                fh.write(original.replace(old, new, 1))
            build = run(["cmake", "--build", os.path.join(ROOT, build_dir), "--target",
                         build_target or build_target_default, "-j12"])
            if build.returncode != 0:
                print(f"{mid}: INVALID (build quebrou)")
                results.append({"id": mid, "verdict": "INVALID", "reason": "build failure"})
                continue
            check = run(["ctest", "--test-dir", os.path.join(ROOT, build_dir),
                         "-R", suite or suite_default, "--output-on-failure"])
            verdict = "KILLED" if check.returncode != 0 else "SURVIVED"
            print(f"{mid}: {verdict} — {desc}")
            results.append({"id": mid, "file": os.path.relpath(target, ROOT),
                            "description": desc, "verdict": verdict,
                            "suite": suite or suite_default})
            restore()
    finally:
        restore()
        run(["cmake", "--build", os.path.join(ROOT, build_dir), "--target",
             build_target_default, "-j12"])
    valid = [r for r in results if r["verdict"] != "INVALID"]
    killed = sum(1 for r in valid if r["verdict"] == "KILLED")
    print(f"mutation score: {killed}/{len(valid)} mortos "
          f"(válidos={len(valid)}, inválidos={len(results) - len(valid)})")
    if results_path:
        with open(results_path, "w", encoding="utf-8") as fh:
            json.dump({"generated_at": datetime.now(timezone.utc).isoformat(),
                       "build_dir": build_dir, "results": results}, fh, indent=2)
    return 0 if all(r["verdict"] == "KILLED" for r in valid) else 1


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", default="build")
    ap.add_argument("--only", default="", help="subconjunto por prefixo do id")
    ap.add_argument("--results", default="")
    ap.add_argument("--generate", default="", help="arquivo para mutantes convencionais gerados")
    ap.add_argument("--max", type=int, default=20)
    ap.add_argument("--build-target", default="symmath_math_linalg")
    ap.add_argument("--suite", default="^(math_linalg|math_solver)$")
    args = ap.parse_args()
    if args.generate:
        mutants = generate_mutants(os.path.join(ROOT, args.generate), args.max)
        # Generated mutants carry no per-mutant target/suite: use the CLI defaults.
        return run_campaign(mutants, args.build_dir, args.build_target, args.suite,
                            args.only, args.results or
                            os.path.join(ROOT, "tools/mutation/generated_results.json"))
    return run_campaign(CATALOG, args.build_dir, "symmath_math_algebra", SUITE_PW,
                        args.only, args.results or os.path.join(ROOT, "tools/mutation/catalog_results.json"))


if __name__ == "__main__":
    sys.exit(main())
