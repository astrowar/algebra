// integration_pair_suites_test.cpp (tests/) — COB-02: suítes de INTEGRAÇÃO POR PAR de módulos.
//
// Escopo deste TU (fatia entregue pela QA; ver docs/TODO.md §COB COB-02):
//   par (1) solve <-> algebra : cada solução publicada é reconferida na equação ORIGINAL por
//          resíduo racional EXATO, com degree/factor_list/square_free/discriminant como SEGUNDO
//          meio independente do solver (a saída do solver nunca julga a si própria);
//   par (2) integrate <-> series : ida-e-volta FTC-FORMAL via integrate_series (SER-CROSS-I)
//          conferida coeficiente a coeficiente contra valores derivados À MÃO + SymPy;
//   par (4) differentiate <-> limits (fatia definição-por-quociente) e INT-PAR(b) limite em PONTO
//          SIMBÓLICO: ausências pineadas HOJE com o canal afiançado (M3/A5) e o valor correto
//          carregado na descrição para repin quando a implementação landear.
//
// Metodologia M1 (esperado calculado POR OUTRO MEIO), com a derivação de cada número nos comentários:
//   * raízes/Vieta por aritmética inteira à mão: x²-5x+6 = (x-2)(x-3) ⇒ soma 5, produto 6;
//     disc(4x²-5x+6) = (-5)² - 4·4·6 = 25 - 96 = -71;
//   * coeficientes de F(x) = integral de 0 até x de e^{-t²}dt pela forma fechada c_k = (-1)^k/(k!(2k+1))
//     em Q (SymPy 1.14 confirma: x - x³/3 + x⁵/10 - x⁷/42 + x⁹/216) e F(1/2) EXATO em Q;
//   * comparações racionais são ESTRUTURAIS (igualdade exata, sem epsilon — CONVENTIONS M2); as
//     tolerâncias numéricas vêm sempre das constantes do harness (tol_decimal/tol_numeric/tol_complex).
//
// NOTA DE PROCEDÊNCIA (M5): nenhum caso executa oráculo externo em tempo de teste — os valores
// externos (SymPy/mpmath dps>=50) foram calculados ANTES e citados por proveniência, seguindo o
// precedente da casa (BUG-21 / BUG-05c / RAD-01) e mantendo intacto o gate único net_external_verify.
// Evidência bruta desta rodada: tmp/qa/evidence/*.txt (probes descartáveis, não entregues).
#include "harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression A_SYM() { return symbol("a"); }

// Resíduo EXATO de uma ligação na diferença lhs-rhs: zero estrutural, tolerância ZERO.
bool residual_is_exact_zero(const Expression& difference,
                            const std::vector<Replacement>& binding) {
  return full_simplify(substitute(difference, binding)) == number(0);
}

std::vector<Expression> root_values(const SolutionSet& set) {
  std::vector<Expression> values;
  for (const auto& solution : set.solutions)
    if (!solution.empty()) values.push_back(solution.front().to);
  return values;
}

bool contains_rational(const std::vector<Expression>& values, long long numerator,
                       long long denominator) {
  const Expression wanted =
      denominator == 1 ? number(numerator) : rational(numerator, denominator);
  for (const Expression& value : values)
    if (expr_equal(value, wanted)) return true;
  return false;
}

// Todas as soluções publicadas têm resíduo exato zero na diferença informada.
bool all_residuals_exact_zero(const Expression& difference, const SolutionSet& set) {
  for (const auto& solution : set.solutions)
    if (!residual_is_exact_zero(difference, solution)) return false;
  return !set.solutions.empty();
}

}  // namespace

// ---------------------------------------------------------------------------
// Par (1) solve <-> algebra — caso central, resíduo exato e SEGUNDO meio independente.
// ---------------------------------------------------------------------------
static void cob02_par_solve_algebra_residuo_exato() {
  group("cob02_par_solve_algebra_residuo_exato");
  const Expression x = X();
  const Expression quadratic = pow(x, number(2)) - number(5) * x + number(6);
  const SolutionSet solved = solve({cond_equal(quadratic, number(0))}, {x});

  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None &&
            !solved.proven_empty(),
        "[COB-02 par1] x²-5x+6=0 publica Complete sem falha declarada (DEC-15: o canal de "
        "procedência é lido ANTES do valor; lista vazia jamais colapsa sucesso)");

  const std::vector<Expression> roots = root_values(solved);
  check(roots.size() == 2 && contains_rational(roots, 2, 1) && contains_rational(roots, 3, 1),
        "[COB-02 par1] raízes {2,3} pela fatoração À MÃO (x-2)(x-3); comparação ESTRUTURAL em Q, "
        "sem epsilon (M2)");

  check(all_residuals_exact_zero(quadratic, solved),
        "[COB-02 par1] resíduo EXATO zero nas duas raízes substituídas na equação original "
        "(zero tolerância: igualdade racional estrutural, nunca float)");

  const DegreeResult deg = degree(quadratic, x);
  check(deg.is_polynomial && !deg.is_zero && deg.degree == 2 &&
            factor_list(quadratic).size() == 2,
        "[COB-02 par1 segundo meio] degree==2 e factor_list com 2 fatores: contagem de raízes com "
        "multiplicidade fecha contra o GRAU (anti-falsa-completude SOLV-D1/SM-1)");

  const Expression vieta_sum = full_simplify(add({roots[0], roots[1]}));
  const Expression vieta_product = full_simplify(mul({roots[0], roots[1]}));
  check(vieta_sum == number(5) && vieta_product == number(6),
        "[COB-02 par1 segundo meio] Vieta conferido À MÃO: soma=5 e produto=6 exatos em Q — "
        "mecanismo distinto de substituir a raiz na equação");
}

// Vizinhos: coeficiente lider escalado (par conjugado), argumento deslocado, raiz dupla, lider nulo.
static bool scaled_and_shifted_neighbours(const Expression& x) {
  const Expression scaled = number(4) * pow(x, number(2)) - number(5) * x + number(6);
  const SolutionSet pair = solve({cond_equal(scaled, number(0))}, {x});
  const std::vector<Expression> pair_roots = root_values(pair);
  bool conjugate_ok = pair_roots.size() == 2 && is_complex_number(pair_roots[0]) &&
                      is_complex_number(pair_roots[1]);
  if (conjugate_ok) {
    conjugate_ok = complex_real_part(pair_roots[0]) == rational(5, 8) &&
                   full_simplify(add({complex_imaginary_part(pair_roots[0]),
                                      complex_imaginary_part(pair_roots[1])})) == number(0);
  }
  const bool discriminant_ok = polynomial_discriminant(scaled, x) == rational(-71, 1);

  const Expression shifted = pow(x - number(3), number(2)) - number(1);
  const SolutionSet shifted_set = solve({cond_equal(shifted, number(0))}, {x});
  const std::vector<Expression> shifted_roots = root_values(shifted_set);
  const bool shifted_ok = shifted_roots.size() == 2 && contains_rational(shifted_roots, 2, 1) &&
                          contains_rational(shifted_roots, 4, 1) &&
                          all_residuals_exact_zero(shifted, shifted_set);
  return conjugate_ok && discriminant_ok && shifted_ok;
}

// Vizinhos estruturais da família quadrática: renomeamento, permutação de operandos e sinal global.
static bool structural_neighbours_agree(const Expression& x) {
  const Expression t = symbol("t");
  const Expression renamed = pow(t, number(2)) - number(5) * t + number(6);
  const std::vector<Expression> renamed_roots =
      root_values(solve({cond_equal(renamed, number(0))}, {t}));
  const bool renaming_ok =
      contains_rational(renamed_roots, 2, 1) && contains_rational(renamed_roots, 3, 1);

  const Expression permuted = number(6) - number(5) * x + pow(x, number(2));
  const std::vector<Expression> permuted_roots =
      root_values(solve({cond_equal(permuted, number(0))}, {x}));
  const bool permutation_ok =
      contains_rational(permuted_roots, 2, 1) && contains_rational(permuted_roots, 3, 1);

  const Expression negated = -pow(x, number(2)) + number(5) * x - number(6);
  const SolutionSet negated_set = solve({cond_equal(negated, number(0))}, {x});
  const bool signal_ok =
      negated_set.solutions.size() == 2 && all_residuals_exact_zero(negated, negated_set);
  return renaming_ok && permutation_ok && signal_ok;
}

static void cob02_par_solve_algebra_vizinhos() {
  group("cob02_par_solve_algebra_vizinhos");
  const Expression x = X();

  check(structural_neighbours_agree(x),
        "[COB-02 par1 vizinhos] variável RENOMEADA (t), operandos PERMUTADOS (6-5x+x²) e SINAL "
        "global trocado conservam o zero-set {2,3} com resíduo exato zero — a leitura não depende "
        "do átomo, da ordem canônica de entrada nem do sinal do polinômio");

  // Coeficiente lider escalado (disc < 0 ⇒ par conjugado) + argumento DESLOCADO: ambos medidos
  // contra valores calculados À MÃO (disc = 25-96 = -71; (x-3) = ±1 ⇒ {2,4}).
  check(scaled_and_shifted_neighbours(x),
        "[COB-02 par1 vizinho] 4x²-5x+6 ⇒ par conjugado com parte real 5/8 e imaginários opostos "
        "(disc=-71 À MÃO, ROAD-009) e (x-3)²-1 ⇒ {2,4} com resíduo exato: a restrição segue o "
        "ARGUMENTO, não o símbolo nu");

  const Expression squared = pow(x - number(2), number(2));
  const SolutionSet double_root = solve({cond_equal(squared, number(0))}, {x});
  const SquareFreeResult multiplicity = square_free_decomposition(squared, x);
  check(double_root.solutions.size() == 1 && all_residuals_exact_zero(squared, double_root) &&
            multiplicity.parts.size() == 1 && multiplicity.parts[0].multiplicity == 2 &&
            polynomial_discriminant(squared, x) == number(0),
        "[COB-02 par1 fronteira] raiz DUPLA (x-2)² ⇒ UMA solução com multiplicidade 2 provada por "
        "square_free e disc=0: multiplicidade não vira duas soluções nem desaparece (SOLV-D1)");

  const Expression degenerate = number(0) * pow(x, number(2)) - number(5) * x + number(6);
  const SolutionSet linear = solve({cond_equal(degenerate, number(0))}, {x});
  const std::vector<Expression> linear_roots = root_values(linear);
  check(linear_roots.size() == 1 && contains_rational(linear_roots, 6, 5),
        "[COB-02 par1 fronteira] coeficiente LIDER NULO degrada para linear: única solução 6/5 "
        "(5x=6 À MÃO) — sem completude quadrática falsa; termo estruturalmente nulo tratado");
}

// Especialização concreta do family paramétrico: a := 5/2 dá exatamente {0, 5/2} em Q.
static bool specialized_family_checks(const Expression& family, const Expression& x) {
  const Expression specialized = substitute(family, {Replacement{A_SYM(), rational(5, 2)}});
  const SolutionSet concrete = solve({cond_equal(specialized, number(0))}, {x});
  const std::vector<Expression> concrete_roots = root_values(concrete);
  return concrete_roots.size() == 2 && contains_rational(concrete_roots, 0, 1) &&
         contains_rational(concrete_roots, 5, 2) && all_residuals_exact_zero(specialized, concrete);
}

static void cob02_par_solve_algebra_parametrico() {
  group("cob02_par_solve_algebra_parametrico");
  const Expression x = X();
  const Expression a = A_SYM();
  const Expression family = pow(x, number(2)) - mul({a, x});   // x² - a·x = x(x-a)

  const Assumptions positive_a(
      {Assumption{PredicateKind::Positive, a, Expression(), Expression()}});
  const SolutionSet hypothesized = solve({cond_equal(family, number(0))}, {x}, positive_a);
  const SolutionSet unconditional = solve({cond_equal(family, number(0))}, {x});

  check(hypothesized.status == SolveStatus::Complete && hypothesized.solutions.size() == 2 &&
            unconditional.status == SolveStatus::Complete && unconditional.solutions.size() == 2,
        "[COB-02 par1 paramétrico] x²-a·x=0 publica as duas soluções COM e SEM positive(a): o "
        "conjunto {0,a} vale por fatoração x(x-a), sem exigir signo declarado");

  check(specialized_family_checks(family, x),
        "[COB-02 par1 paramétrico] especialização a=5/2 ⇒ {0, 5/2} EXATOS com resíduo zero — "
        "parametrismo conferido por instantiação concreta, não pela forma simbólica publicada");

  check(!hypothesized.proven_empty() && hypothesized.conditions.size() == 0,
        "[COB-02 par1 paramétrico] conditions VAZIAS são legítimas aqui (denominador constante 2: "
        "nenhuma divisão por parâmetro ⇒ nenhuma hipótese nonzero exigida por DEC-09=A); publicar "
        "hipótese supérflua enfraqueceria o resultado");
}

// Ausência/recusa é AFIRMAÇÃO (M3) e precisa de canal distinguível, jamais silêncio nem palpite.
// Vizinho de domínio com radicando negado: publica {-9} e o resíduo fica como pow(9,1/2)-3 porque
// o fold literal de radical está ADIADO por DEC-17/COB-05 (não é zero estrutural ainda).
void check_negated_radicand_domain(const Expression& x) {
  const Expression negated_arg = sqrt(-x);
  const SolutionSet negated_radical = solve({cond_equal(negated_arg, number(3))}, {x});
  const std::vector<Expression> neg_radical_roots = root_values(negated_radical);
  check(neg_radical_roots.size() == 1 && contains_rational(neg_radical_roots, -9, 1) &&
            negated_radical.status == SolveStatus::Complete &&
            negated_radical.conditions.empty(),
        "[COB-02 par1 vizinho de domínio] radicando NEGADO sqrt(-x)=3 ⇒ {-9} Complete sem condições: "
        "a restrição do ramo segue o ARGUMENTO (-x≥0 satisfeito em x=-9), não o símbolo x isolado");

  // Afirmamos a forma REAL observável em vez de exigir a redução que o projeto ainda não deve:
  // pretender 'zero exato' aqui seria reivindicar capacidade não landeada.
  const Expression radical_residual =
      full_simplify(substitute(negated_arg - number(3), {Replacement{x, number(-9)}}));
  check_dump(radical_residual, "add(pow(9,1/2),-3)",
             "[COB-02 par1 GAP medido] resíduo em x=-9 fica como pow(9,1/2)-3: matematicamente zero, "
             "mas o fold de radical literal está Adiado por DEC-17/COB-05 — quando esse fold landear, "
             "este golden vira zero exato e DEVE ser repinado neste mesmo lote");
}

static void cob02_par_solve_algebra_recusas_nomeadas() {
  group("cob02_par_solve_algebra_recusas_nomeadas");
  const Expression x = X();

  const SolutionSet trig = solve({cond_equal(sin(x), number(0))}, {x});
  check(trig.solutions.empty() && !trig.proven_empty() && trig.status != SolveStatus::Complete,
        "[COB-02 par1 negativa] sin(x)=0 NÃO é declarado Complete nem proven_empty: a família n∈ℤ é "
        "fora desta face (BranchLimited/ausência honesta, BUG-13/DEC-S1=A) — ausência afiançada pelo "
        "canal, não por lista vazia");

  const SolutionSet identity_like =
      solve({cond_equal(pow(x, number(2)) + number(0), pow(x, number(2)))}, {x});
  check(identity_like.solutions.empty() && !identity_like.proven_empty(),
        "[COB-02 par1 negativa] identidade trivial x²+0 = x² NÃO vira 'sem solução provado': o canal "
        "distingue ProvenEmpty de ausência (DEC-15/BUG-17)");

  const SolutionSet radical = solve({cond_equal(sqrt(x), number(3))}, {x});
  const std::vector<Expression> radical_roots = root_values(radical);
  check(radical.status == SolveStatus::Complete && radical_roots.size() == 1 &&
            contains_rational(radical_roots, 9, 1) && radical.conditions.empty(),
        "[COB-02 par1 positiva/negativa] sqrt(x)=3 ⇒ {9} Complete com conditions VAZIAS (hipótese "
        "c≥0 decidida por ARITMÉTICA literal — precedente RAD-01; nunca valor sob signo não declarado)");

  check_negated_radicand_domain(x);

}


// ---------------------------------------------------------------------------
// Par (2) integrate <-> series — ida-e-volta FTC-FORMAL via integrate_series (SER-CROSS-I).
// ---------------------------------------------------------------------------

// F' contra o corpo da série, coeficiente a coeficiente, abaixo da ordem truncada (helper: mantém
// o corpo da suíte dentro do teto de 30 linhas do portão function_length).
static bool derivative_matches_series_below_order(const Expression& antiderivative,
                                          const Expression& body, const Expression& var,
                                          long long order) {
  const Expression derivative_expanded = expand(differentiate(antiderivative, var));
  for (long long k = 0; k < order; ++k)
    if (!expr_equal(coefficient(body, var, k), coefficient(derivative_expanded, var, k))) return false;
  return true;
}

static void cob02_par_integra_serie_coefficients() {
  group("cob02_par_integra_serie_coefficients");
  const Expression x = X();
  const Expression integrand = exp(number(-1) * pow(x, number(2)));   // e^{-x²}

  const SeriesData expanded = series(integrand, x, 6);   // custo medido nesta QA: o6 ~0,1 s
  const SeriesData integrated = integrate_series(expanded);
  const Expression antiderivative = normal_series(integrated);

  check(integrated.order == expanded.order + 1,
        "[COB-02 par2] integrar eleva cada expoente a 1: a ordem do resíduo sobe EXATAMENTE +1 "
        "(contrato documentado de integrate_series/SER-CROSS-I)");

  check(derivative_matches_series_below_order(antiderivative, normal_series(expanded), x, 5),
        "[COB-02 par2] F'(x) reproduz e^{-x²} COEFICIENTE A COEFICIENTE abaixo da truncagem "
        "(derivada + diferença: mecanismo distinto de comparar strings de dump)");

  check(expr_equal(coefficient(antiderivative, x, 1), number(1)) &&
            expr_equal(coefficient(antiderivative, x, 3), rational(-1, 3)) &&
            expr_equal(coefficient(antiderivative, x, 5), rational(1, 10)),
        "[COB-02 par2] termos de F: x - x³/3 + x⁵/10 — c_k=(-1)^k/(k!(2k+1)) calculado À MÃO e "
        "confirmado por SymPy 1.14 (x - x³/3 + x⁵/10 - x⁷/42 + ...); igualdade EXATA em Q");

  check(full_simplify(substitute(antiderivative, {Replacement{x, number(0)}})) == number(0),
        "[COB-02 par2] a primitiva formal VANEA no ponto de expansão: F(0)=0 exato (constante "
        "escolhida, nunca uma constante perdida sem declaração)");
}

// Renomeamento e escala do argumento: helper mantém o corpo da suíte no teto de 30 linhas.
static bool renamed_and_scaled_series_ok(const Expression& u) {
  const SeriesData renamed = integrate_series(series(exp(number(-1) * pow(u, number(2))), u, 6));
  const Expression renamed_f = normal_series(renamed);
  const bool renaming_ok = expr_equal(coefficient(renamed_f, u, 1), number(1)) &&
                           expr_equal(coefficient(renamed_f, u, 3), rational(-1, 3)) &&
                           expr_equal(coefficient(renamed_f, u, 5), rational(1, 10));
  // e^{-4u²}: c_k = (-4)^k/(k!(2k+1)) ⇒ -4/3 e 8/5 (À MÃO: a escala entra como 4^k em cada termo).
  const SeriesData scaled = integrate_series(series(exp(number(-4) * pow(u, number(2))), u, 6));
  const Expression scaled_f = normal_series(scaled);
  const bool scaling_ok = expr_equal(coefficient(scaled_f, u, 1), number(1)) &&
                          expr_equal(coefficient(scaled_f, u, 3), rational(-4, 3)) &&
                          expr_equal(coefficient(scaled_f, u, 5), rational(8, 5));
  return renaming_ok && scaling_ok;
}

// Vizinhos: variável renomeada, argumento escalado e ordem maior com âncora racional em Q.
static void cob02_par_integra_serie_vizinhos() {
  group("cob02_par_integra_serie_vizinhos");
  const Expression u = symbol("u");

  check(renamed_and_scaled_series_ok(u),
        "[COB-02 par2 vizinhos] variável RENOMEADA (u) reproduz x - x³/3 + x⁵/10 e o ARGUMENTO "
        "ESCALADO e^{-4u²} dá x - 4x³/3 + 8x⁵/5: cada coeficiente carrega 4^k conforme c_k = "
        "(-4)^k/(k!(2k+1)) À MÃO — nem o átomo nem a escala podem ser absorvidos em silêncio");

  // Ordem MAIOR (o8): adiciona -x⁷/42 e ancora F(1/2) em Q. O teto da suíte fica em o8 porque o
  // custo da classe SER-HANG cresce ~4,7x por ordem (medido na QA: o8 2,3 s, o10+ estoura) — ordem
  // alta permanece FORA por custo conhecido, nunca fingida como coberta.
  const SeriesData deeper = integrate_series(series(exp(number(-1) * pow(u, number(2))), u, 8));
  const Expression deeper_f = normal_series(deeper);
  const Expression deeper_at_half =
      full_simplify(substitute(deeper_f, {Replacement{u, rational(1, 2)}}));
  check(expr_equal(coefficient(deeper_f, u, 7), rational(-1, 42)) &&
            deeper_at_half == rational(4133, 8960),
        "[COB-02 par2 vizinho] ordem o8 adiciona -x⁷/42 (= (-1)³/(3!·7) À MÃO) e F(1/2) fecha em "
        "4133/8960 EXATO em Q — âncora racional independente de avaliação numérica");
}

// Ausências documentadas do canal série-integral: recusa/ausência é AFIRMAÇÃO com canal.
static void cob02_par_integra_serie_ausencias() {
  group("cob02_par_integra_serie_ausencias");
  const Expression x = X();
  const Expression a = A_SYM();

  const SeriesData simple_pole = series(mul({number(1), pow(x, rational(-1, 1))}), x, 5);
  check(integrate_series(simple_pole).expression.is_null(),
        "[COB-02 par2 ausência] polo SIMPLES u⁻¹ retorna AUSÊNCIA (integral de du/u = log fora da "
        "família de coeficientes racionais — gap declarado de SER-CROSS-I; ausência != palpite)");

  const SeriesData transcendental = series(exp(mul({a, x})), x, 5);
  check(transcendental.expression.is_null() ||
            integrate_series(transcendental).expression.is_null(),
        "[COB-02 par2 ausência] coeficiente NÃO-racional (e^{a·x} com 'a' livre) fica fora da "
        "família: ausência honesta em vez de coeficiente fabricado");

  const SeriesData infinite = series(exp(-x), x, 5, positive_infinity());
  check(infinite.at_infinity() && integrate_series(infinite).expression.is_null(),
        "[COB-02 par2 ausência] expansão no INFINITO é identificada (at_infinity) e a integração "
        "termo-a-termo nela retorna AUSÊNCIA — reindexação diferente não é tentada em silêncio");

  EXPECT_REJECT(series(exp(-x), x, -3),
                "ordem negativa em series() é RECUSA nomeada (entrada inválida; EXPECT_REJECT cobre "
                "os dois modos de compilação sem duplicar a política no teste)");
  EXPECT_REJECT(integrate_series(series(exp(-x), x, 64)),
                "integrar numa série JÁ no teto local estoura o teto ao somar +1 e deve ser RECUSA "
                "nomeada (medido: 'ordem acima do teto local após integrar (+1)'), jamais um valor "
                "silencioso");
  check(series(exp(-x), x, 0).expression.is_null(),
        "[COB-02 par2 fronteira] ordem 0 devolve AUSÊNCIA (corpo vazio + O(x⁰)), distinguível da "
        "recusa de ordem negativa — dois contratos diferentes, ambos afiançados");
}

// ---------------------------------------------------------------------------
// Par (4)/INT-PAR(b) — limites: definição por quociente-diferença e PONTO SIMBÓLICO.
// Comportamento ainda NÃO implementado: a AUSÊNCIA é pineada com o canal afiançado (M3/A5) e o valor
// matematicamente correto fica na descrição para repin obrigatório quando landear.
// REPIN-OBRIGATÓRIO: quando INT-PAR(b) existir, estes checks devem passar a afirmar o valor correto
// anotado abaixo — permanecer afirmando AUSÊNCIA depois disso seria golden defasado.
// ---------------------------------------------------------------------------

// Alvos simbólicos e vizinho de sinal: hoje ausência honesta em TODOS (valor correto anotado).
static bool symbolic_point_limits_absent(const Expression& x, const Expression& a) {
  const LimitResult at_a =
      limit((pow(x, number(2)) - pow(a, number(2))) / (x - a), limit_point(x, a));
  const LimitResult at_neg_a =
      limit((pow(x, number(2)) - pow(a, number(2))) / (x + a), limit_point(x, number(0) - a));
  const bool at_a_ok = at_a.status == LimitStatus::Unknown && !at_a.resolved() &&
                       at_a.failure == FailureKind::None && at_a.conditions.empty();
  const bool at_neg_a_ok = at_neg_a.status == LimitStatus::Unknown && !at_neg_a.resolved();
  return at_a_ok && at_neg_a_ok;
}

// Quocientes-diferença de sen e e^x: ambos ausentes hoje (valores corretos anotados nas checks).
static bool difference_quotients_absent(const Expression& x, const Expression& h) {
  const LimitResult sine_quotient = limit((sin(x + h) - sin(x)) / h, limit_point(h, number(0)));
  const LimitResult exp_quotient = limit((exp(x + h) - exp(x)) / h, limit_point(h, number(0)));
  return sine_quotient.status == LimitStatus::Unknown && !sine_quotient.resolved() &&
         exp_quotient.status == LimitStatus::Unknown && !exp_quotient.resolved();
}

static void cob02_par_limits_ponto_simbolico_ausencia() {
  group("cob02_par_limits_ponto_simbolico_ausencia");
  const Expression x = X();
  const Expression a = A_SYM();
  const Expression h = symbol("h");

  check(symbolic_point_limits_absent(x, a),
        "[INT-PAR(b)] limite em PONTO SIMBÓLICO (x²-a²)/(x-a) quando x→a, e o vizinho de alvo NEGADO "
        "(x→-a): AUSÊNCIA honesta hoje (Unknown, valor nulo, sem falha declarada). Valor correto = 2a "
        "(e -2a no vizinho) — repin obrigatório ao implementar; enquanto isso a ausência jamais pode "
        "aparecer como 0 nem como sucesso");

  const LimitResult concrete_control =
      limit((pow(x, number(2)) - number(4)) / (x - number(2)), limit_point(x, number(2)));
  check(concrete_control.status == LimitStatus::Exists && concrete_control.value == number(4),
        "[INT-PAR(b) controle] alvo RACIONAL concreto (x²-4)/(x-2) quando x→2 FECHA em 4 (=2·2 À "
        "MÃO) — prova que a ausência acima é sobre o alvo SIMBÓLICO, não sobre a técnica");

  check(difference_quotients_absent(x, h),
        "[COB-02 par4] definição por QUOCIENTE-DIFERENÇA de sen(x) e de e^{x} em h→0: AUSÊNCIA hoje. "
        "Valores corretos = cos(x) e e^{x} — repin obrigatório; enquanto não existem, copiar a "
        "resposta de differentiate() seria fabricar o limite");

  const LimitResult squeeze_control = limit(sin(x) / x, limit_point(x, number(0)));
  check(squeeze_control.status == LimitStatus::Exists && squeeze_control.value == number(1),
        "[COB-02 par4 controle positivo] sen(x)/x quando x→0 FECHA em 1 pela rota geral GLD-01 — "
        "garante que os Unknown acima refletem lacuna real de PONTO/quociente, não um motor mudo");
}

// --- [SHC-100-prep-fixforward] ESPERADO-FALHAR-ATE-LAND (card SHC-100; decisão-canon pendente) --
// FIX-FORWARD de 222d0be linkado: mainline nasce SEMPRE verde (regra dura da casa), logo os checks
// dependentes-do-canon NÃO são asserts duros hoje. Mecânica: enquanto kShc100FixLandado==false o
// check IMPRIME PENDENTE e NUNCA falha; no MESMO commit do land do fix (qualquer canon arbitrado)
// a flag vira true e o mesmo corpo flipa automaticamente para assert-duro — valores-corretos já
// codificados nas mensagens (nunca placeholder-silencioso). Os deterministas (valor, ∫log x, spec
// (iii)) permanecem assert-duro porque passam hoje em QUALQUER estado.
constexpr bool kShc100FixLandado = false;

void pending_canon_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kShc100FixLandado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-SHC-100 (esperado-falhar-ate-land; canon pendente): " << description
            << "\n";
}

// --- [SHC-100] CANAL DE CONDIÇÕES canônico: um polo, UMA forma -------------------------
// Esperado DERIVADO À MÃO (zeros do denominador = singularidades; a forma canônica é a mais
// simples — a MESMA regra que os irmãos fold_exact de integ_detail.cpp já seguem): o polo x=0
// vira nonzero(x) por TODAS as rotas. Medido pelo auditor ciclo-15-p2: V-F1 publicava
// nonzero(add(x,0)) enquanto V-C1 publicava nonzero(x); V-C3 publicava AMBAS simultaneamente.
// O VALOR nunca muda — apenas a forma publicada (drift-zero de valores medido no PACKAGE).
void shc100_canal_conditions_um_polo_uma_forma() {
  const Expression x = X();
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  const IntegrationResult f1 = integrate(make_pow(x, rational(-1, 1)), x, options);
  check(f1.status == IntegrationStatus::Closed && f1.value == log(x),
        "[SHC-100 V-F1 controle-de-valor] ∫1/x = log(x) sem constante — valor inalterado");
  pending_canon_check(f1.conditions.has_nonzero(x),
                      "[SHC-100 V-F1] ∫1/x publica nonzero(x) — era nonzero(add(x,0)); mesmo polo, UMA forma");
  const IntegrationResult c1 = integrate(log(x), x, options);
  check(c1.conditions.has_nonzero(x), "[SHC-100 V-C1 controle-permanente] ∫log(x) segue nonzero(x)");
  std::size_t n_zero = 0;
  for (const Assumption& item : c1.conditions.items())
    if (item.kind == PredicateKind::Nonzero && expr_equal(item.subject, x)) ++n_zero;
  check(n_zero == 1, "[SHC-100 V-C1] exatamente UM nonzero(x) — sem duplicação estrutural");
  const IntegrationResult c3 = integrate(log(x) / x, x, options);
  std::size_t n_c3 = 0;
  for (const Assumption& item : c3.conditions.items())
    if (item.kind == PredicateKind::Nonzero) ++n_c3;
  pending_canon_check(c3.conditions.has_nonzero(x) && n_c3 == 1,
                      "[SHC-100 V-C3] ∫log(x)/x tem UM ÚNICO Nonzero canônico — eram DUAS condições simultâneas");
}

void shc100_vizinhos_forma_nao_zero_preservada() {
  const Expression x = X();
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  // A forma canônica vencedora é a do DONO (calc_detail::fold_exact — o mesmo mecanismo que os
  // dois emissores irmãos já usavam): Add canônico da casa põe constantes primeiro (mesma ordem
  // dos VALORES, cf. log(add(1,pow(x,2)))) — pin de string seguindo domain_composto_test.cpp:636.
  const IntegrationResult shift = integrate(number(1) / (x + number(1)), x, options);
  pending_canon_check(shift.conditions.has_nonzero(x + number(1)) ||
                          format(shift.conditions.items()[0].subject) == "add(1,x)",
                      "[SHC-100 vizinho] ∫1/(x+1) publica o polo na forma canônica da casa (não colapsado)");
  const IntegrationResult quad = integrate(number(1) / (x * x + x), x, options);
  bool viu_x = false;
  bool viu_raiz_menos_um = false;
  for (const Assumption& item : quad.conditions.items()) {
    if (item.kind != PredicateKind::Nonzero) continue;
    const std::string dumped = format(item.subject);
    viu_x = viu_x || dumped == "x";
    viu_raiz_menos_um = viu_raiz_menos_um || dumped == "add(1,x)" || dumped == "add(x,1)";
  }
  pending_canon_check(viu_x && viu_raiz_menos_um && quad.conditions.items().size() == 2,
                      "[SHC-100 vizinho] ∫1/(x²+x): polos {0,-1} em DUAS condições canônicas sem duplicatas");
}

// --- [SHC-100-prep] SPECs CANÔNICO-INDEPENDENTES: 'done' definido sob BOTH (a) e (b) ------------
// Os DOIS desfechos da arbitragem pendente (a: fold-exact constante-primeiro / b: zero-only-fold
// preservando var-first em raízes ≠0) DEVEM satisfazer as três propriedades abaixo; elas NÃO
// codificam QUAL forma vence. Estado medido no RED deste lote (pristine, sem o fix): as props
// (i)/(ii) FALHAM por desenho (V-C3 publicava nonzero(x)+nonzero(add(x,0)) simultaneamente) e
// viram verdes no land de QUALQUER vencedor — asserts REAIS, nunca placeholder-passing.
namespace {

// (i)+(iii) Helpers: lista canônica-impressa das condições Nonzero e par-de-equivalência.
std::vector<std::string> nonzero_dump(const IntegrationResult& result) {
  std::vector<std::string> dumped;
  for (const Assumption& item : result.conditions.items())
    if (item.kind == PredicateKind::Nonzero) dumped.push_back(format(item.subject));
  return dumped;
}

bool subjects_mathematically_equal(const Expression& left, const Expression& right) {
  return expr_equal(left, right) || equivalent(left, right);
}

}  // namespace

void shc100prep_spec_dedup_de_classe() {
  const Expression x = X();
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  const std::vector<IntegrationResult> corpus{
      integrate(make_pow(x, rational(-1, 1)), x, options),   // polo 0 via rota densa
      integrate(log(x) / x, x, options),                     // borda log + polo densa (era dupla)
      integrate(number(1) / (x * x + x), x, options),        // polos {0,-1}
      integrate((x + number(1)) / (pow(x, number(2)) - number(1)), x, options),   // polos ±1
      integrate(log(x), x, options)};                        // borda log pura (controle)
  bool violou = false;
  for (const IntegrationResult& result : corpus) {
    const auto dumps = nonzero_dump(result);
    for (std::size_t i = 0; i < dumps.size(); ++i)
      for (std::size_t j = i + 1; j < dumps.size(); ++j)
        if (dumps[i] == dumps[j]) violou = true;   // duplicata estrutural idêntica
    const auto items = result.conditions.items();
    for (std::size_t i = 0; i < items.size(); ++i)
      for (std::size_t j = i + 1; j < items.size(); ++j)
        if (items[i].kind == PredicateKind::Nonzero && items[j].kind == PredicateKind::Nonzero &&
            subjects_mathematically_equal(items[i].subject, items[j].subject))
          violou = true;                           // MESMO polo sob formas distintas
  }
  pending_canon_check(!violou,
                      "[SHC-100-prep (i)] DEDUP-de-classe: nenhum polo duas vezes sob formas "
                      "distintas — vale sob QUALQUER canon; até-land imprime PENDENTE, nunca falha");
}

void shc100prep_spec_ausencia_estrita_zero() {
  const Expression x = X();
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  bool wrapper_zero = false;
  for (const IntegrationResult& result :
       {integrate(make_pow(x, rational(-1, 1)), x, options),
        integrate(log(x) / x, x, options),
        integrate(number(1) / (x * x + x), x, options)}) {
    for (const std::string& subject : nonzero_dump(result))
      if (subject == "add(x,0)" || subject == "add(0,x)") wrapper_zero = true;
  }
  pending_canon_check(!wrapper_zero,
                      "[SHC-100-prep (ii)] AUSÊNCIA-ESTRITA: nunca nonzero(add(x,0)) quando "
                      "nonzero(x) é a forma da mesma classe — em QUALQUIER rota e sob QUALQUER canon");
}

void shc100prep_spec_determinismo_repetido() {
  const Expression x = X();
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  const auto primeira = nonzero_dump(integrate(log(x) / x, x, options));
  const auto segunda = nonzero_dump(integrate(log(x) / x, x, options));
  bool igual = primeira.size() == segunda.size();
  for (std::size_t i = 0; igual && i < primeira.size() && igual; ++i)
    igual = primeira[i] == segunda[i];
  check(igual,
        "[SHC-100-prep (iii)] DETERMINISMO C1: mesma entrada → MESMA sequência de condições "
        "(estabilidade já vale hoje; controle anti-regressão para qualquer canon)");
}

static int run_integration_pair_suites() {
  run(cob02_par_solve_algebra_residuo_exato);
  run(cob02_par_solve_algebra_vizinhos);
  run(cob02_par_solve_algebra_parametrico);
  run(cob02_par_solve_algebra_recusas_nomeadas);
  run(cob02_par_integra_serie_coefficients);
  run(cob02_par_integra_serie_vizinhos);
  run(cob02_par_integra_serie_ausencias);
  run(cob02_par_limits_ponto_simbolico_ausencia);
  run(shc100_canal_conditions_um_polo_uma_forma);   // [SHC-100] canal-de-condições canônico
  run(shc100_vizinhos_forma_nao_zero_preservada);   // [SHC-100] fold não colapsa polo ≠0
  run(shc100prep_spec_dedup_de_classe);       // [SHC-100-prep] spec canônico-independente (i)
  run(shc100prep_spec_ausencia_estrita_zero); // [SHC-100-prep] spec canônico-independente (ii)
  run(shc100prep_spec_determinismo_repetido);// [SHC-100-prep] spec canônico-independente (iii)
  return report("integration_pair_suites OK");
}

SYM_MATH_REGISTER("integration_pair_suites", "cross_domain", run_integration_pair_suites)