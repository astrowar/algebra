#!/usr/bin/env python3
"""Mutation testing de expand/simplify (src/algebra/expand.cpp + simplify.cpp).

Espelha tools/mutation_patterns.py: aplica mutantes semanticos isolados,
reconstrui e executa a suite que o mutante deveria matar
(`math_algebra_piecewise_expand` para expand.cpp, `math_algebra_refine_literal`
para simplify.cpp). Mutante morto = suite falha; sobrevivente = tudo passa;
build quebrado = INVALID (nao conta). Restore garantido em finally + rebuild
limpo ao sair. Nunca deixa o mutante na arvore.

Cobertura honesta: muta a LIB. A fiação REPL (dispatch/session) e coberta
por comportamento no corpus 421-423, nao por mutante aqui — mutar o adaptador
exigiria rebuild do ui/build-adapter por mutante e nao esta nesta campanha.

Uso: python tools/mutation_expand_simplify.py [--build-dir build] [--only E04]
Exit 0 so se nenhum mutante valido sobreviver.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
EXPAND = os.path.join(ROOT, "src/algebra/expand.cpp")
SIMPLIFY = os.path.join(ROOT, "src/algebra/simplify.cpp")
SUITE_PW = "^math_algebra_piecewise_expand$"
SUITE_REF = "^math_algebra_refine_literal$"

# (arquivo, id, descricao, ancora, mutante, suite)
MUTANTS = [
    (EXPAND, "E01_add_ignora_others",
     "distribute_add ignora os outros termos (Piecewise + 1 perde o 1)",
     "    out.push_back(PwCase{c.has_condition, c.condition, apply_others(others, c.value, false)});",
     "    out.push_back(PwCase{c.has_condition, c.condition, apply_others({}, c.value, false)});  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E02_mul_ignora_others",
     "distribute_mul ignora os outros fatores (2*Piecewise perde o 2)",
     "    out.push_back(PwCase{c.has_condition, c.condition, apply_others(others, c.value, true)});",
     "    out.push_back(PwCase{c.has_condition, c.condition, apply_others({}, c.value, true)});  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E03_pow_aceita_fracionario",
     "Pow distribui com expoente fracionario (guarda is_integer removida)",
     "          exp_value->is_integer() && exp_value->numerator().to_long_long() >= 0) {",
     "          true && exp_value->numerator().to_long_long() >= 0) {  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E04_pow_sem_colapso_interno",
     "(v^m)^n nao colapsa para v^(m*n) (pow(pow(x,2),2) fica aninhado)",
     "          if (inner.has_value() && inner->is_integer()) {",
     "          if (false) {  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E05_combine_cond_or",
     "produto de Piecewise combina condicoes com cond_or em vez de cond_and",
     "                             ? cond_and({a.condition, b.condition})",
     "                             ? cond_or({a.condition, b.condition})  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E06_combine_ignora_direita",
     "produto de Piecewise usa so o valor esquerdo (descarta o direito)",
     "      merged.value = mul({a.value, b.value});",
     "      merged.value = a.value;  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E07_sem_dobra_coeficiente",
     "coeficiente racional do Mul nao dobra (2*mul(-1,x) fica aninhado)",
     "  if (coefficient != Rational(1)) {",
     "  if (false) {  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E08_sem_splice",
     "splice de mesma cabeca removido (mul(2, mul(-1,x)) nao achata)",
     "    if ((mul && term.type() == NodeType::Mul) || (!mul && term.type() == NodeType::Add)) {",
     "    if (false) {  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E09_sem_filtro_zeros",
     "termos zero nao sao filtrados no Add (otherwise 0+1 fica 0+1)",
     "      if (!rat.has_value() || !rat->is_zero()) nonzero_terms.push_back(term);",
     "      if (true) nonzero_terms.push_back(term);  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E10_split_descarta_otherwise",
     "split_piecewise descarta o otherwise (caso padrao some)",
     "  if (args.size() % 2u == 1u) cases->push_back(PwCase{false, Expression(), args.back()});",
     "  (void)args;  // MUTANTE: otherwise descartado",
     SUITE_PW),
    (EXPAND, "E11_add_sem_distribuir",
     "Add nunca distribui sobre Piecewise",
     "          if (is_piecewise(children[i])) { hit = i; break; }",
     "          if (false) { hit = i; break; }  // MUTANTE",
     SUITE_PW),
    (EXPAND, "E12_mul_sem_cartesiano",
     "Mul usa so o ultimo Piecewise (sem produto cartesiano)",
     "          acc = have_piecewise ? combine_piecewise(acc, cases) : cases;",
     "          acc = cases;  // MUTANTE: ultimo vence",
     SUITE_PW),
    (EXPAND, "E13_generico_sem_recursao",
     "nos genericos (Fn/List) nao descem: aritmetica dentro de sin fica intacta",
     "        Expression next = piecewise_expand_node(arg);",
     "        Expression next = arg;  // MUTANTE",
     SUITE_PW),
    (SIMPLIFY, "R01_literal_rational_sinal_invertido",
     "literal_rational inverte o sinal de potencia negativa (2^(-1) vira 2)",
     "  const Rational step = power < 0 ? Rational(base->denominator(), base->numerator())",
     "  const Rational step = power < 0 ? *base  // MUTANTE",
     SUITE_REF),
    (SIMPLIFY, "R02_literal_rational_sem_mul",
     "literal_rational nao avalia produtos de literais (mul(1, 2^(-1)) cego)",
     "  if (expr.type() == NodeType::Mul) {",
     "  if (false) {  // MUTANTE",
     SUITE_REF),
    (SIMPLIFY, "R03_sem_guarda_produto_unitario",
     "power_radical_rule colapsa sem checar produto unitario ((x^3)^(1/2) -> x)",
     "  if (!unit_product(*inner_exp, *outer_exp)) return std::nullopt;",
     "  (void)inner_exp; (void)outer_exp;  // MUTANTE",
     SUITE_REF),
    (SIMPLIFY, "R04_sem_guarda_positive",
     "power_radical_rule colapsa sem positive(x) (sqrt(x^2) -> x sem hipotese)",
     "  if (!assumptions.has_positive(inner[0])) return std::nullopt;\n  return inner[0];",
     "  (void)inner[0];  // MUTANTE\n  return inner[0];",
     SUITE_REF),
    (SIMPLIFY, "R05_product_square_sem_expoente",
     "product_square_rule colapsa sem checar expoente 1/2 ((x*x)^2 -> x)",
     "  if (!outer_exp.has_value() || *outer_exp != Rational(1, 2)) return std::nullopt;",
     "  (void)outer_exp;  // MUTANTE",
     SUITE_REF),
]


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", default="build")
    ap.add_argument("--only", default="", help="subconjunto por prefixo do id")
    args = ap.parse_args()

    originals = {}
    for target, *_ in MUTANTS:
        with open(target, encoding="utf-8", newline="") as fh:
            originals[target] = fh.read()

    def restore():
        for target, content in originals.items():
            with open(target, "w", encoding="utf-8", newline="") as fh:
                fh.write(content)

    results = []
    try:
        for target, mid, desc, old, new, suite in MUTANTS:
            if args.only and not mid.startswith(args.only):
                continue
            original = originals[target]
            if original.count(old) != 1:
                print(f"{mid}: INVALID (âncora encontrada {original.count(old)}x)")
                results.append((mid, "INVALID"))
                continue
            with open(target, "w", encoding="utf-8", newline="") as fh:
                fh.write(original.replace(old, new, 1))
            build = run(["cmake", "--build", "--preset", "host-dev", "--target",
                         "symmath_math_algebra", "-j"])
            if build.returncode != 0:
                print(f"{mid}: INVALID (build quebrou)")
                results.append((mid, "INVALID"))
                continue
            check = run(["ctest", "--test-dir", os.path.join(ROOT, args.build_dir),
                         "-R", suite, "--output-on-failure"])
            if check.returncode != 0:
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
    print(f"mutation_expand_simplify: {killed}/{valid} mortos "
          f"(válidos={valid}, inválidos={len(results) - valid})")
    return 0 if all(v != "SURVIVED" for _, v in results) else 1


if __name__ == "__main__":
    sys.exit(main())
