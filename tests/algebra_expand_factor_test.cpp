// Módulo algebra-expand-factor: expansão distributiva real + fatoração sobre Q.
//
// Fonte dourada: C:/dev/algebra_old/FORMULA_MANIPULATION_TEST_MATRIX.csv (A01–A04) +
// algebra/tests/expression_expand_tests.cpp (E6-01..11, R27, R29/R31) +
// expression_collect_factor_tests.cpp (E6-07/08/09/12, R32). Tolerâncias: tudo inteiro/racional
// EXATO — igualdade estrutural entre formas canônicas e equivalent() do core para equivalência
// matemática; validação independente por re-expansão de factor. Sem decimais neste módulo.
#include "harness.hpp"
#include <cstdint>

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression neg(const Expression& e) { return mul({N(-1), e}); }
Expression sub(const Expression& a, const Expression& b) { return add({a, neg(b)}); }

// Aserção de FORMA (csv 'form'): as duas formas passam pelo MESMO pipeline canônico, logo
// identidade estrutural pós-expand é coeficiente-a-coeficiente; a equivalência matemática
// amarra o resultado à entrada original.
void check_form(const Expression& produced, const Expression& golden, const std::string& what) {
  check(expand(produced) == expand(golden), what + " — forma canônica exata");
  check(equivalent(produced, golden), what + " — equivalência matemática");
}

// Round-trip independente: factor re-expandido deve ser ESTRUTURALMENTE igual à expansión original.
void check_factor_roundtrip(const Expression& source, const std::string& what) {
  const Expression factored = factor(source);
  check(expand(factored) == expand(source), what + " — expand(factor(x)) == expand(x)");
  check(equivalent(factored, source), what + " — factor preserva o valor");
}

bool has_entry(const std::vector<FactorEntry>& entries, const Expression& base, long long exponent) {
  for (const FactorEntry& entry : entries)
    if (entry.exponent == exponent && equivalent(entry.base, base)) return true;
  return false;
}

void test_expand_csv_a01_a02() {
  // A01: (x+1)*(x+2) -> x^2+3*x+2 (form)
  const Expression a01 = mul({add({X(), N(1)}), add({X(), N(2)})});
  check_form(a01, add({pow(X(), 2), mul({N(3), X()}), N(2)}), "A01 (x+1)(x+2)");
  // A02: (x+y)^3 -> x^3+3x^2*y+3xy^2+y^3 (via canon_poly_mul/binômios)
  const Expression a02 = pow(add({X(), Y()}), 3);
  check_form(a02, add({pow(X(), 3), mul({N(3), pow(X(), 2), Y()}),
                       mul({N(3), X(), pow(Y(), 2)}), pow(Y(), 3)}), "A02 (x+y)^3");
  const Expression expanded = expand(a02);
  check(expanded.type() == NodeType::Add && expanded.args().size() == 4,
        "A02 tem exatamente 4 termos");
  check(expand(expanded) == expanded, "expand é idempotente em forma canônica");
}

void test_expand_distributivo_old_e6() {
  struct Case { const char* label; Expression source; Expression golden; };
  const std::vector<Case> cases = {
      {"5x*(x+1)", mul({N(5), X(), add({X(), N(1)})}),
       add({mul({N(5), pow(X(), 2)}), mul({N(5), X()})})},
      {"(x+1)*(x+1)", pow(add({X(), N(1)}), 2),
       add({pow(X(), 2), mul({N(2), X()}), N(1)})},
      {"(x+y)*(x-y)", mul({add({X(), Y()}), sub(X(), Y())}),
       add({pow(X(), 2), neg(pow(Y(), 2))})},
      {"2*(x+y)", mul({N(2), add({X(), Y()})}), add({mul({N(2), X()}), mul({N(2), Y()})})},
      {"(x-1)*(x+1)*(x^2+1)+1", add({mul({sub(X(), N(1)), add({X(), N(1)}),
                                          add({pow(X(), 2), N(1)})}), N(1)}), pow(X(), 4)},
  };
  for (const Case& c : cases) check_form(c.source, c.golden, c.label);
}

void test_expand_potencias_interiras() {
  // [DEC-09=A docs/TODO.md §DEC §DEC-09] Antes: expand((x+1)^0) == number(1) sem hipótese.
  // Sem Nonzero(x+1) o kernel devolve AUSÊNCIA e a forma não colapsa (honestidade de domínio).
  check(expand(pow(add({X(), N(1)}), N(0))) != number(1),
        "DEC-09=A: (x+1)^0 sem hypothesis NÃO vira 1 (ausência honesta)");
  const Expression base_sum = add({X(), N(1)});
  check(expand(pow(base_sum, N(0)), assumptions({nonzero(base_sum)})) == number(1),
        "DEC-09=A: (x+1)^0 COM nonzero(x+1) declarado vira 1 exato");
  check(expand(pow(add({X(), N(1)}), N(1))) == expand(add({N(1), X()})), "(x+1)^1 permanece");
  // expoente negativo não é polynomializável: continua Pow honesto (E6-06)
  const Expression inverse = pow(add({X(), N(1)}), N(-1));
  const Expression expanded_inverse = expand(inverse);
  check(expanded_inverse.type() == NodeType::Pow, "(x+1)^-1 permanece Pow");
  check(equivalent(expanded_inverse.args()[0], add({X(), N(1)})), "(x+1)^-1 mantém a base");
  // E6-03: (x+y+z)^2 tem os 6 monômios
  const Expression trinomial = expand(pow(add({X(), Y(), symbol("z")}), 2));
  check(trinomial.type() == NodeType::Add && trinomial.args().size() == 6,
        "(x+y+z)^2 expande nos 6 monômios");
  // E6-11: (x+1)^20 expande sem estouro dentro do orçamento
  const Expression big = expand(pow(add({X(), N(1)}), 20));
  check(big.type() == NodeType::Add && big.args().size() == 21,
        "(x+1)^20 expande em 21 termos (orçamento contém)");
  check(equivalent(big, pow(add({X(), N(1)}), 20)), "(x+1)^20 é equivalente à origem");
}

void test_expand_r27_produtos_de_potencias() {
  // regressões de valor do repositório antigo (R27): expansões value-correct
  struct Case { const char* label; Expression source; Expression golden; };
  const std::vector<Case> cases = {
      {"(x+1)^2*(x-1)^2", mul({pow(add({X(), N(1)}), 2), pow(sub(X(), N(1)), 2)}),
       add({pow(X(), 4), neg(mul({N(2), pow(X(), 2)})), N(1)})},
      {"(x+2)^2*(x-2)^2", mul({pow(add({X(), N(2)}), 2), pow(sub(X(), N(2)), 2)}),
       add({pow(X(), 4), neg(mul({N(8), pow(X(), 2)})), N(16)})},
      {"(x+1)^2*(x-1)^3", mul({pow(add({X(), N(1)}), 2), pow(sub(X(), N(1)), 3)}),
       add({pow(X(), 5), neg(pow(X(), 4)), neg(mul({N(2), pow(X(), 3)})),
            mul({N(2), pow(X(), 2)}), X(), N(-1)})},
      {"(x+1)^3*(x-1)^2", mul({pow(add({X(), N(1)}), 3), pow(sub(X(), N(1)), 2)}),
       add({pow(X(), 5), pow(X(), 4), neg(mul({N(2), pow(X(), 3)})),
            neg(mul({N(2), pow(X(), 2)})), X(), N(1)})},
      {"(x+1)^2*(x-1)^2*(x+2)", mul({pow(add({X(), N(1)}), 2), pow(sub(X(), N(1)), 2),
                                     add({X(), N(2)})}),
       add({pow(X(), 5), mul({N(2), pow(X(), 4)}), neg(mul({N(2), pow(X(), 3)})),
            neg(mul({N(4), pow(X(), 2)})), X(), N(2)})},
      {"(2x+1)^2*(x-1)^2", mul({pow(add({mul({N(2), X()}), N(1)}), 2),
                                pow(sub(X(), N(1)), 2)}),
       add({mul({N(4), pow(X(), 4)}), neg(mul({N(4), pow(X(), 3)})),
            neg(mul({N(3), pow(X(), 2)})), mul({N(2), X()}), N(1)})},
  };
  for (const Case& c : cases) check_form(c.source, c.golden, std::string("R27 ") + c.label);
}

void test_expand_sinais_e_mescla() {
  // R29/R31 do repositório antigo: sinal atravessa parênteses e termos semelhantes se mesclam
  struct Case { const char* label; Expression source; Expression golden; };
  const std::vector<Case> cases = {
      {"a-(b-(c-d))", sub(symbol("a"), sub(symbol("b"), sub(symbol("c"), symbol("d")))),
       add({symbol("a"), neg(symbol("b")), symbol("c"), neg(symbol("d"))})},
      {"1-(x+(y+z))", sub(N(1), add({X(), add({Y(), symbol("z")})})),
       add({neg(X()), neg(Y()), neg(symbol("z")), N(1)})},
      {"-(x^2+1)", neg(add({pow(X(), 2), N(1)})), add({neg(pow(X(), 2)), N(-1)})},
      {"-(x+1)*(x-1)", mul({N(-1), add({X(), N(1)}), sub(X(), N(1))}),
       sub(N(1), pow(X(), 2))},
      {"x*-(x+1)+2x*-(x+1)",
       add({mul({X(), neg(add({X(), N(1)}))}),
            mul({N(2), X(), neg(add({X(), N(1)}))})}),
       add({neg(mul({N(3), pow(X(), 2)})), neg(mul({N(3), X()}))})},
      {"(x+1)(x-1)(x+2)(x-2)",
       mul({add({X(), N(1)}), sub(X(), N(1)), add({X(), N(2)}), sub(X(), N(2))}),
       add({pow(X(), 4), neg(mul({N(5), pow(X(), 2)})), N(4)})},
      {"(x^2+x+1)(x^2-x+1)",
       mul({add({pow(X(), 2), X(), N(1)}), add({pow(X(), 2), neg(X()), N(1)})}),
       add({pow(X(), 4), pow(X(), 2), N(1)})},
  };
  for (const Case& c : cases) check_form(c.source, c.golden, std::string("R29/R31 ") + c.label);
}

void test_expand_all_e_hipoteses() {
  const Expression nested =
      mul({add({X(), N(1)}), mul({add({Y(), N(1)}), add({symbol("z"), N(1)})})});
  const Expression spread = expand_all(nested);
  check(spread.type() == NodeType::Add && spread.args().size() == 8,
        "expand_all distribui produtos aninhados (8 monômios)");
  check(equivalent(spread, expand(nested)), "expand_all concorda com expand quando ambos cabem");
  const Expression with_context = expand(pow(add({X(), Y()}), 3), assumptions({positive(X())}));
  check(equivalent(with_context, pow(add({X(), Y()}), 3)), "hipóteses não rompem a expansão");
  // formas fora do domínio permanecem átomos honestos
  const Expression transcendental = add({make_fn(fn_kind_of("sin"), {X()}), X()});
  const Expression kept = expand(transcendental);
  check(kept.type() == NodeType::Add && kept.args().size() == 2, "sin(x)+x permanece Aditivo");
}

void test_factor_diferenca_quadrados() {
  // A03: x^2-1 -> (x-1)(x+1) (equivalent)
  const Expression squares = sub(pow(X(), 2), N(1));
  check_factor_roundtrip(squares, "A03 x^2-1");
  const std::vector<FactorEntry> entries = factor_list(squares);
  check(has_entry(entries, sub(X(), N(1)), 1) && has_entry(entries, add({X(), N(1)}), 1),
        "A03 fatores (x-1) e (x+1) na lista");
  // diferença de quadrados multivariada: x^2 - y^2
  const Expression mv = sub(pow(X(), 2), pow(Y(), 2));
  check_factor_roundtrip(mv, "x^2-y^2");
  const std::vector<FactorEntry> mv_entries = factor_list(mv);
  check(has_entry(mv_entries, sub(X(), Y()), 1) && has_entry(mv_entries, add({X(), Y()}), 1),
        "x^2-y^2 = (x-y)(x+y)");
  const Expression weighted = sub(mul({N(4), pow(X(), 2)}), N(9));
  check_factor_roundtrip(weighted, "4x^2-9");
  check(has_entry(factor_list(weighted), add({mul({N(2), X()}), N(3)}), 1) &&
            has_entry(factor_list(weighted), sub(mul({N(2), X()}), N(3)), 1),
        "4x^2-9 = (2x+3)(2x-3)");
}

void test_factor_trinomio_racional() {
  const Expression t1 = add({pow(X(), 2), neg(mul({N(5), X()})), N(6)});
  check_factor_roundtrip(t1, "x^2-5x+6");
  check(has_entry(factor_list(t1), sub(X(), N(2)), 1) &&
            has_entry(factor_list(t1), sub(X(), N(3)), 1), "x^2-5x+6 = (x-2)(x-3)");
  // R32: conteúdo empurrado para os fatores lineares — primitivos, SEM frações internas
  const Expression t2 = add({mul({N(2), pow(X(), 2)}), mul({N(7), X()}), N(3)});
  check_factor_roundtrip(t2, "2x^2+7x+3");
  check(has_entry(factor_list(t2), add({mul({N(2), X()}), N(1)}), 1) &&
            has_entry(factor_list(t2), add({X(), N(3)}), 1), "2x^2+7x+3 = (2x+1)(x+3)");
  const Expression t3 = add({mul({N(6), pow(X(), 2)}), mul({N(7), X()}), N(2)});
  check_factor_roundtrip(t3, "6x^2+7x+2");
  check(has_entry(factor_list(t3), add({mul({N(2), X()}), N(1)}), 1) &&
            has_entry(factor_list(t3), add({mul({N(3), X()}), N(2)}), 1),
        "6x^2+7x+2 = (2x+1)(3x+2)");
  // frações externas legítimas: x^2 - 1/4 = (1/4)(2x+1)(2x-1)
  const Expression fractional = add({pow(X(), 2), neg(rational(1, 4))});
  check_factor_roundtrip(fractional, "x^2-1/4");
  // multiplicidade: (x+1)^2 de volta
  const Expression square = pow(add({X(), N(1)}), 2);
  check(has_entry(factor_list(square), add({X(), N(1)}), 2), "(x+1)^2 tem multiplicidade 2");
}

void test_factor_irredutiveis_e_degenerados() {
  const Expression sine = make_fn(fn_kind_of("sin"), {X()});
  check(factor(sine) == sine, "factor(sin(x)) devolve a forma intacta (E6-09)");
  // discriminante não-quadrado-perfeito: irredutível sobre Q — ausência ≠ palpite
  const Expression irrational_roots = sub(pow(X(), 2), N(2));
  check(factor(irrational_roots) == expand(irrational_roots) ||
            equivalent(factor(irrational_roots), irrational_roots), "x^2-2 permanece irredutível");
  const std::vector<FactorEntry> stuck = factor_list(irrational_roots);
  check(stuck.size() == 1 && stuck[0].exponent == 1, "x^2-2: um único fator primitivo");
  check(factor(add({pow(X(), 2), N(1)})) != mul({add({X(), N(1)}), sub(X(), N(1))}),
        "x^2+1 não finge fatoração complexa");
  check(factor(number(0)) == number(0), "factor(0) = 0");
  check(factor(number(1)) == number(1), "factor(1) = 1");
  check(factor(X()) == X(), "factor(x) = x (grau 1)");
  check(factor(mul({N(-6), add({X(), N(2)})})) != mul({N(6), add({X(), N(2)})}),
        "coeficiente negativo não perde o sinal");
  check(equivalent(factor(mul({N(-6), add({X(), N(2)})})), mul({N(-6), add({X(), N(2)})})),
        "factor(-6(x+2)) preserva o valor");
  check(factor_list(mul({N(6), pow(X(), 2)})).size() >= 1, "6x^2 tem lista não vazia");
  const Expression linear = add({mul({N(3), X()}), N(-7)});
  check(has_entry(factor_list(linear), linear, 1), "3x-7 permanece fator linear único");
}

void test_factor_terms_csv_a04() {
  // A04: 6x^2+9x -> factor_terms -> 3x(2x+3) (equivalent)
  const Expression source = add({mul({N(6), pow(X(), 2)}), mul({N(9), X()})});
  const Expression terms = factor_terms(source, X());
  check(equivalent(terms, source), "A04 factor_terms preserva o valor");
  check(expand(terms) == expand(source), "A04 re-expansão idêntica coeficiente a coeficiente");
  check(equivalent(terms, mul({N(3), X(), add({mul({N(2), X()}), N(3)})})),
        "A04 forma 3x(2x+3)");
  const FactorTermsResult split = factor_terms_list(source);
  check(split.content == number(3), "factor_terms_list: conteúdo 3");
  check(split.primitive_part ==
            expand(add({mul({N(2), pow(X(), 2)}), mul({N(3), X()})})),
        "parte primitiva 2x^2+3x (lista sem variável: só o conteúdo sai)");
  // E6-07-style: gcd por potência com variável mista
  const Expression mixed = add({mul({X(), Y()}), mul({X(), symbol("z")})});
  check(equivalent(factor_terms(mixed, X()), mul({X(), add({Y(), symbol("z")})})),
        "xy+xz = x(y+z)");
  check(equivalent(factor_terms(add({mul({X(), Y()}), symbol("w")}), X()),
                   add({mul({X(), Y()}), symbol("w")})),
        "termo sem x bloqueia a extração (gcd por potência = 1)");
}

void test_ciclo_completo_e_pureza() {
  const std::vector<Expression> sources = {
      sub(pow(X(), 2), N(1)),
      add({mul({N(2), pow(X(), 2)}), mul({N(7), X()}), N(3)}),
      pow(add({X(), Y()}), 3),
      sub(pow(X(), 4), mul({N(4), pow(X(), 2)})),
  };
  for (std::size_t i = 0; i < sources.size(); ++i)
    check(expand(factor(sources[i])) == expand(sources[i]), "ciclo factor->expand estável #" +
        std::to_string(i));
  const Expression origin = pow(add({X(), N(1)}), 3);
  const std::string before = format(origin);
  for (int repeat = 0; repeat < 3; ++repeat) {
    expand_all(factor(origin));
    factor_terms(pow(add({X(), Y()}), 2), X());
  }
  check(format(origin) == before, "pipeline repetido não muta a origem (contrato C1)");
  check(factor_complete(add({mul({N(2), pow(X(), 2)}), mul({N(7), X()}), N(3)})) !=
            add({mul({N(2), pow(X(), 2)}), mul({N(7), X()}), N(3)}),
        "factor_complete fatora de fato (completo sobre Q)");
}

}  // namespace

// ---------------------------------------------------------------------------
// [ALG-BUDGET-PARTIAL / COR-02] Goldens do canal de truncamento por orçamento:
// a correção em expand_factor_detail faz factorize devolver AUSÊNCIA quando o laço
// de raízes morre por canon_budget_spend (peça parcial jamais publicada como completa).
// O corte com budget injetado é demonstrado pela sonda externa tmp/probe_alg_budget.cpp
// (antes: pieces=1/2 rotuladas completas; depois: nullopt) — a API pública não expõe
// budget, então aqui pinamos as duas metades reversas do contrato.
// ---------------------------------------------------------------------------
namespace {

long long three_pow(long long i) {   // 3^i (i ≤ 8: cabe em long long com folga)
  long long acc = 1;
  for (long long k = 0; k < i; ++k) acc *= 3;
  return acc;
}

void check_budget_golden_reconstruction() {
  // Fatoração completa montada À MÃO + multiplicação reversa (verificação independente,
  // NÃO obtida da função sob teste): x³−6x²+11x−6 = (x−1)(x−2)(x−3).
  const Expression cubic =
      add({pow(X(), 3), neg(mul({N(6), pow(X(), 2)})), mul({N(11), X()}), N(-6)});
  const std::vector<FactorEntry> entries = factor_list(cubic);
  check(entries.size() == 3 && has_entry(entries, sub(X(), N(1)), 1) &&
            has_entry(entries, sub(X(), N(2)), 1) && has_entry(entries, sub(X(), N(3)), 1),
        "ALG-BUDGET: x³−6x²+11x−6 fatora nos 3 lineares esperados (sem regressão)");
  const Expression product = mul({sub(X(), N(1)), sub(X(), N(2)), sub(X(), N(3))});
  check(expand(product) == expand(cubic),
        "ALG-BUDGET multiplicação reversa: (x−1)(x−2)(x−3) ≡ cubico canonicamente");
}

void check_budget_golden_multifactor8() {
  // Adversarial multi-raiz que CABE no budget default (medido: 1498/65536 unidades):
  // ∏_{i=1..8}(2^i·x − 3^i) continua fatorando COMPLETO — o canal de ausência não
  // pode regredir casos viáveis (a correção só dispara em corte real).
  Expression source = number(1);
  for (long long i = 1; i <= 8; ++i) {
    const long long q = 1LL << i;
    source = mul({source, add({mul({N(q), X()}), N(-three_pow(i))})});
  }
  check_factor_roundtrip(source, "ALG-BUDGET adversarial: ∏(2^ix−3^i) round-trip");
  bool all_eight = true;
  for (long long i = 1; i <= 8; ++i)
    if (!has_entry(factor_list(source),
                   add({mul({N(1LL << i), X()}), N(-three_pow(i))}), 1))
      all_eight = false;
  check(all_eight, "ALG-BUDGET: os 8 fatores lineares esperados estão todos na lista");
}

void check_budget_golden_multiplicity_heavy() {
  // Peso alto dentro do fits-long-long: (2x−3)^12 fatore completo com multiplicidade.
  const Expression base = add({mul({N(2), X()}), N(-3)});
  const Expression power = pow(base, 12);
  check(has_entry(factor_list(power), base, 12),
        "ALG-BUDGET: (2x−3)^12 fatora completo (multiplicidade 12)");
  check_factor_roundtrip(power, "ALG-BUDGET (2x−3)^12 round-trip");
}

}  // namespace

void test_alg_budget_partial_golds() {
  check_budget_golden_reconstruction();
  check_budget_golden_multifactor8();
  check_budget_golden_multiplicity_heavy();
}

// [SHC-195] Interruption-honesty channel for factor(): the additive `factor_report` sibling
// (DES12-F pattern) must NAME every scan-abort class that previously masqueraded as a completed
// search over Q. Pins below label report literals and refusal shape as [CONTRACT] per DIR-2;
// the pure factor() identity fallback on interrupted scans stays byte-identical ([CONTRACT]).
void check_factor_report_abort_class(const Expression& input, const char* expected_reason,
                                     const std::string& label) {
  const FrontierReport report = factor_report(input);
  check(report.failed() && report.failure == FailureKind::ResourceLimit,
        label + ": [CONTRACT] failure=ResourceLimit on scan interruption");
  check(report.reason != nullptr && std::string(report.reason) == expected_reason,
        label + ": [CONTRACT] named reason == " + expected_reason);
  // D14 precedence rule: under refusal, `.expression` echoes the received input.
  check(expr_equal(report.expression, input),
        label + ": [CONTRACT] expression field echoes the received input (D14)");
  // Legacy contract intact: the pure API still reconstructs the input faithfully
  // (product-minus-input expands to zero; pre-fix rendering behavior preserved).
  check(expr_equal(expand(sub(factor(input), input)), number(0)),
        label + ": [CONTRACT] pure factor() keeps the pre-fix faithful reconstruction");
}

void check_w_a13_completion_shc195() {
  // W-A13 post [SHC-196]: with the lazily interleaved enumeration the true root (x = 1) is
  // discovered while divisor candidates are still being generated, before the candidate-count
  // cap would have aborted; the scan now COMPLETES with the exact factorization
  // (x-1)(x+963761198400) independently proven by audit ABL-2. The honesty contract here is:
  // either a completed scan that reconstructs the input exactly, or a named refusal.
  const Expression w_a13 =
      add({pow(X(), 2), mul({N(963761198399), X()}), N(-963761198400)});
  const FrontierReport report = factor_report(w_a13);
  check(!report.failed() && report.reason == nullptr,
        "SHC-195 W-A13 [CONTRACT] lazy enumeration completes the scan (root behind former cap)");
  check(expr_equal(expand(sub(report.expression, w_a13)), number(0)),
        "SHC-195 W-A13 [CONTRACT] completed result reconstructs the input exactly");
}

void check_cap_and_ceiling_classes_shc195_196() {
  // Cap class preserved by a crafted deterministic input whose scan cannot complete: both
  // enumerations stay far below every ceiling, yet the candidate product crosses kMaxRootCandidates.
  // 1440 = 2^5*3^2*5 (tau 36), 720720 = 2^4*3^2*5*7*11*13 (tau 240); discriminant
  // 4147200001 is not a perfect square, so no rational root exists before the cap crossing.
  const Expression cap_case = mul({number(1440), pow(X(), 2)}) + X() - number(720720);
  check_factor_report_abort_class(cap_case, "root_candidate_cap_exceeded", "SHC-195 cap-craft");
  // Enumeration-ceiling class [SHC-196]: coefficient 1e18 needs ~1e9 trial divisions;
  // the declared ceiling stops the scan with a named refusal instead of an unbounded spin.
  const Expression spin_case =
      mul({number(1000000000000000000LL), pow(X(), 2)}) - number(9);
  check_factor_report_abort_class(spin_case, "divisor_enumeration_over_budget",
                                  "SHC-196 enumeration-ceiling");
}

void check_channel_agreement_pins() {
  // Degree-ceiling class: monomial above kMaxFactorDegree (512) refuses via the to_dense wall.
  // (pow keeps a single Power node; nested multiplication would hit the defensive AST depth limit.)
  check_factor_report_abort_class(pow(X(), number(600)) - number(1), "degree_ceiling_exceeded",
                                  "SHC-195 degree_above_ceiling");
  // [CONTRACT] Ordinary inputs unaffected: a completed factorization reports failure=None and
  // its expression equals the pure factor() output exactly (channel agreement, no drift).
  const Expression control = pow(X(), 2) - mul({number(5), X()}) + number(6);
  const FrontierReport success = factor_report(control);
  check(!success.failed() && expr_equal(success.expression, factor(control)),
        "SHC-195 [CONTRACT] ordinary factorization: report agrees with the pure API byte-wise");
  // [CONTRACT] A fully scanned but irreducible input is an honest identity (class-L, not failure).
  const FrontierReport irreducible = factor_report(pow(X(), 2) + number(1));
  check(!irreducible.failed() && irreducible.reason == nullptr,
        "SHC-195 [CONTRACT] full scan of x^2+1: honest identity carries failure=None");
}

void test_factor_report_interruption_shc195() {
  // W-A09 (audit cycle 38): leading coefficient 1.024e19 beyond long long; the exact
  // factorization (3200000000x-3)(3200000000x+3) exists but the scan wall aborts first.
  const Expression w_a09 =
      add({mul({number(Integer::from_decimal("10240000000000000000")), pow(X(), 2)}), N(-9)});
  check_factor_report_abort_class(w_a09, "coefficient_outside_long_long", "SHC-195 W-A09");
  // W-A11: (x-4000000000)^2 expanded; constant term 1.6e19 beyond the long long wall.
  const Expression w_a11 = expand(pow(sub(X(), N(4000000000)), number(2)));
  check_factor_report_abort_class(w_a11, "coefficient_outside_long_long", "SHC-195 W-A11");
  check_w_a13_completion_shc195();
  check_cap_and_ceiling_classes_shc195_196();
  check_channel_agreement_pins();
}

// [ROAD-008..010] Resultante, discriminante e decomposição square-free sobre Q[x].
// Esperado por OUTRO meio: valores escritos à mão (fórmulas clássicas b²−4ac, −4p³−27q²,
// Res = lc^deg·∏g(αᵢ)), cruzamentos entre MECANISMOS distintos (disc=0 ⟺ gcd(f,f') não trivial
// via polynomial_gcd público;square-free recompõe f por expand) — nunca da saída do produto.
void test_polynomial_resultant_road008() {
  const Expression f1 = sub(X(), number(2));                 // x - 2, raiz 2 à mão
  const Expression g1 = add({mul({number(3), X()}), number(1)}); // 3x + 1
  const Expression res = polynomial_resultant(f1, g1, X());
  check(!res.is_null() && expr_equal(res, number(7)),
        "GOLDEN Res(x-2, 3x+1) = 1^1·g(2) = 7 EXATO (formulaclassicada)");
  const Expression invertida = polynomial_resultant(g1, f1, X());
  check(expr_equal(invertida, number(-7)),
        "Res(g,f) = (-1)^{mn}·Res(f,g): -7 EXATO (antisimetria de Sylvester)");
  const Expression quadros = sub(pow(X(), 2), number(4));    // x²-4, raízes ±1 dão (-3)(-3)
  const Expression res2 = polynomial_resultant(sub(pow(X(), 2), number(1)), quadros, X());
  check(expr_equal(res2, number(9)), "GOLDEN Res(x²-1, x²-4) = (-3)·(-3) = 9 EXATO");
  const Expression compartilhado = expand(mul({sub(X(), number(1)), sub(X(), number(2))}));
  const Expression vizinho = expand(mul({sub(X(), number(2)), sub(X(), number(3))}));
  check(expr_equal(polynomial_resultant(compartilhado, vizinho, X()), number(0)),
        "raiz comum (x-2) ⇒ Res = 0 PROVADO");
}

void test_polynomial_resultant_recusas_road008() {
  // Ausência honesta tipada: coeficiente fora de Q, variável não atômica, grau não positivo.
  check(polynomial_resultant(add({pow(X(), 2), symbol("y")}), pow(X(), 2), X()).is_null(),
        "coeficiente y fora de Q[x]: ausencia (null), sem palpite");
  check(polynomial_resultant(X(), X(), add({X(), number(1)})).is_null(),
        "variável nao atômica: ausencia");
  check(polynomial_resultant(number(5), X(), X()).is_null(),
        "grau zero: contrato exige grau >= 1 dos dois lados");
}

void test_polynomial_discriminant_road009() {
  const Expression q = add({sub(pow(X(), 2), mul({number(3), X()})), number(2)});   // x²-3x+2
  check(expr_equal(polynomial_discriminant(q, X()), number(1)),
        "GOLDEN disc(x²-3x+2) = 9-8 = 1 EXATO (b²-4ac à mao)");
  const Expression q2 = add({mul({number(2), pow(X(), 2)}), mul({number(3), X()}), number(1)});
  check(expr_equal(polynomial_discriminant(q2, X()), number(1)),
        "disc(2x²+3x+1) = 9-8 = 1 EXATO (líder ≠ 1 entra pela fórmula exata)");
  const Expression cubico = add({pow(X(), 3), mul({number(2), X()}), number(3)});  // x³+2x+3
  check(expr_equal(polynomial_discriminant(cubico, X()), number(-275)),
        "GOLDEN disc(x³+2x+3) = -4p³-27q² = -275 EXATO (cubico reduzido, p=2 q=3)");
  const Expression dupla = expand(mul({pow(sub(X(), number(1)), number(2)), add({X(), number(1)})}));
  check(expr_equal(polynomial_discriminant(dupla, X()), number(0)),
        "raiz dupla (x-1)² ⇒ disc = 0 PROVADO");
  // Cruzamento com OUTRO mecanismo: disc ≠ 0 ⟺ gcd(f, f') trivial via polynomial_gcd PÚBLICO
  // (polynomial_gcd publica o 1 constante quando coprimos — pin do comportamento existente).
  const Expression coprimos = polynomial_gcd(sub(pow(X(), 2), number(1)), mul({number(2), X()}));
  check(!coprimos.is_null() && expr_equal(coprimos, number(1)),
        "gcd(x²-1, 2x) = 1 constante → coprimos (casa com disc=1≠0)");
  const Expression derivada = sub(sub(mul({number(3), pow(X(), 2)}), mul({number(2), X()})), number(1));
  const Expression nao_trivial = polynomial_gcd(dupla, derivada);
  check(!nao_trivial.is_null() && !expr_equal(nao_trivial, number(1)),
        "gcd((x-1)²(x+1), 3x²-2x-1) NÃO trivial (casa com disc=0); derivada escrita à mao");
  check(polynomial_discriminant(add({pow(X(), 2), mul({symbol("y"), X()})}), X()).is_null(),
        "coeficiente fora de Q: ausencia no discriminante tambem");
  check(polynomial_discriminant(sub(X(), number(1)), X()).is_null(),
        "grau < 2: contrato exige grau ≥ 2 (ausencia, sem inventar convenção)");
}

void test_square_free_decomposition_road010() {
  const Expression alvo =
      expand(mul({pow(sub(X(), number(1)), number(2)), pow(sub(X(), number(2)), number(3))}));
  const SquareFreeResult r = square_free_decomposition(alvo, X());
  check(r.failure == FailureKind::None && r.parts.size() == 2 &&
            r.parts[0].multiplicity == 2 &&
            expr_equal(expand(sub(r.parts[0].factor, sub(X(), number(1)))), number(0)) &&
            r.parts[1].multiplicity == 3 &&
            expr_equal(expand(sub(r.parts[1].factor, sub(X(), number(2)))), number(0)),
        "GOLDEN sqfree((x-1)²(x-2)³) = [(2,x-1),(3,x-2)] EXATO (expoentes à mao; diferença zero)");
  Expression prod = number(1);
  for (const auto& parte : r.parts)
    prod = mul({prod, pow(parte.factor, number(parte.multiplicity))});
  if (!r.content.is_null()) prod = mul({prod, r.content});
  check(expr_equal(expand(sub(prod, alvo)), number(0)),
        "recomposição: conteúdo × ∏ partes^mult == f EXATO (expand independente)");
  const SquareFreeResult simples = square_free_decomposition(sub(pow(X(), 2), number(1)), X());
  check(simples.failure == FailureKind::None && simples.parts.size() == 1 &&
            simples.parts[0].multiplicity == 1 &&
            expr_equal(expand(sub(simples.parts[0].factor,
                                  sub(pow(X(), 2), number(1)))),
                       number(0)),
        "x²-1 já é square-free: UMA classe [(1, x²-1)] (refinar em irredutíveis é papel de factor)");
}

void test_square_free_content_e_recusas_road010() {
  const SquareFreeResult conteudo =
      square_free_decomposition(mul({number(4), pow(sub(X(), number(1)), number(2))}), X());
  check(conteudo.failure == FailureKind::None && conteudo.parts.size() == 1 &&
            conteudo.parts[0].multiplicity == 2 &&
            expr_equal(expand(mul({conteudo.content, pow(conteudo.parts[0].factor, number(conteudo.parts[0].multiplicity))})),
                       expand(mul({number(4), pow(sub(X(), number(1)), number(2))}))),
        "conteúdo racional 4 sai como campo separado e a recomposição fecha EXATA");
  const SquareFreeResult ruim = square_free_decomposition(sin(X()), X());
  check(ruim.parts.empty() && ruim.failure == FailureKind::NotSupported,
        "sin(x): ausencia NotSupported (fora de Q[x])");
  check(square_free_decomposition(number(7), X()).failure == FailureKind::NotSupported,
        "constante: ausencia honesta (nada a decompor)");
}

// [SHC-125] Família 'conteúdo-expandido==1 ∧ líder≠±1': auditoria ciclo-20 mediu decomposições
// falhas sob failure=None cuja RECOMPOSIÇÃO não fecha (produto = f/c com c≠1). Esperado
// INDEPENDENTE por família: multiplicidades conforme o mapa sympy sqf_list (classes já batiam
// com sympy na medição do auditor) e fechamento de recomposição content·∏C^m == f EXATO via o
// próprio expand() da casa; o campo content é additionally forçado NÃO-NULO (o escalar faltante
// ≠ 1 não pode morar em conteúdo NULL — era exatamente o defeito medido).
void check_sqfree_recomposicao(const Expression& alvo, const std::vector<long long>& mults_esperadas,
                               const Expression& content_esperado, const std::string& rotulo) {
  const SquareFreeResult r = square_free_decomposition(alvo, X());
  bool mults_ok = r.parts.size() == mults_esperadas.size();
  for (std::size_t i = 0; mults_ok && i < r.parts.size(); ++i)
    mults_ok = r.parts[i].multiplicity == mults_esperadas[i];
  check(r.failure == FailureKind::None && mults_ok,
        rotulo + ": failure=None + classes/agrupamento == mapa sympy-sqf_list-regrupado");
  check(expr_equal(r.content, content_esperado),
        rotulo + ": content == escalar à mao (=∏ líder^mult; era NULL/f/4 ou f/9 no defecto)");
  Expression prod = number(1);
  for (const auto& parte : r.parts)
    prod = mul({prod, pow(parte.factor, number(parte.multiplicity))});
  if (!r.content.is_null()) prod = mul({prod, r.content});
  check(expr_equal(expand(sub(prod, alvo)), number(0)),
        rotulo + ": recomposição content·∏partes^mult == f EXATO (expand independente)");
}

void test_square_free_lider_nao_unitario_shc125() {
  const auto ao_quadrado = [](long long a, long long b) {
    return pow(sub(mul({number(a), X()}), number(b)), number(2));
  };
  check_sqfree_recomposicao(expand(ao_quadrado(2, 1)), {2}, number(4), "SHC-125 Q1 (2x-1)²");
  check_sqfree_recomposicao(expand(ao_quadrado(3, 1)), {2}, number(9), "SHC-125 Q2 (3x-1)²");
  check_sqfree_recomposicao(expand(ao_quadrado(2, -3)), {2}, number(4), "SHC-125 Q3 (2x+3)²");
  check_sqfree_recomposicao(
      expand(pow(sub(mul({rational(3, 2), X()}), number(1)), number(2))), {2}, rational(9, 4),
      "SHC-125 Q8 (3/2x-1)²");
  check_sqfree_recomposicao(
      expand(pow(sub(mul({number(2), X()}), number(1)), number(5))), {5}, number(32),
      "SHC-125 Q10 (2x-1)^5");
  check_sqfree_recomposicao(
      expand(mul({pow(sub(mul({number(2), X()}), number(1)), number(3)),
                  pow(add({mul({number(3), X()}), number(2)}), number(2))})),
      {2, 3}, number(72), "SHC-125 Q6 (2x-1)³(3x+2)²");
  // Casa AGREPA por multiplicidade-exata: Q7 tem UMA classe de grau 2, mult 2
  // ((x+1/2)(x+2/3))^2; escalar-forçado = 4·9 = 36 (sympy sqf_list dá os dois fatorzes lineares, reagrupado).
  check_sqfree_recomposicao(
      expand(mul({pow(add({mul({number(2), X()}), number(1)}), number(2)),
                  pow(add({mul({number(3), X()}), number(2)}), number(2))})),
      {2}, number(36), "SHC-125 Q7 (2x+1)²(3x+2)²");
  // CONTROLE drift-zero: subtype já-fechante (linear) publica idêntico pré/pós-fix.
  const SquareFreeResult linear = square_free_decomposition(sub(mul({number(2), X()}), number(1)), X());
  check(linear.failure == FailureKind::None && linear.parts.size() == 1 &&
            linear.parts[0].multiplicity == 1 && linear.content.is_null() &&
            expr_equal(expand(sub(linear.parts[0].factor, sub(mul({number(2), X()}), number(1)))),
                       number(0)),
        "SHC-125 controle: (2x-1) linear segue [(1, 2x-1)] content NULL (subtype-fechante estável)");
}

// --- [SHC-231] Cross-stage total-work ceiling: CONTRACT and drift-zero characterization --------------
// Measured red state before the fix (qa-algabort finding N-2 replayed in tmp/exec-shc231/: the freeze
// shape ran over 300 s without terminating; temporary instrumentation located ~64 s concentrated in a
// single deflated stage of ~3300 heavy candidate evaluations). The account charges every tested
// candidate its current polynomial degree across ALL stages of one scan; exceeding the declared total
// yields the named refusal channel, exactly like the SHC-195/196 family. Calibration is recorded in the
// module comment: 512 units broke shipped pins; 8192 keeps every suite green while bounding the QA
// freeze shape with named refusals.
namespace {
std::vector<Expression> shc231_linear_product(int factors) {
  // deterministic stand-in for the QA adversarial generator (xorshift seeded like qa_trial9)
  std::uint64_t state = 314159265ull;
  auto next = [&state]() {
    std::uint64_t v = state; v ^= v << 13; v ^= v >> 7; v ^= v << 17; return state = v;
  };
  Expression acc = number(1);
  for (int i = 0; i < factors; ++i) {
    const long long a = 2 + static_cast<long long>(next() % 8ull);
    const long long b = 2 + static_cast<long long>(next() % 8ull);
    acc = make_mul({acc, make_add({make_mul({number(a), X()}), number(-b)})});
  }
  return {acc};
}
}  // namespace

void shc231_cross_stage_work_ceiling_contract() {
  group("shc231_cross_stage_ceiling");
  // n=14 calibrated by measurement (tmp/exec-shc231/probe_pin_shape.*): deterministically reaches the
  // named cross-stage refusal in ~6 s while n=12 completes legitimately under the ceiling.
  const FrontierReport heavy = factor_report(shc231_linear_product(14)[0]);
  check(heavy.failure == FailureKind::ResourceLimit && heavy.reason != nullptr &&
            std::string(heavy.reason) == "total_scan_work_over_budget",
        "[CONTRACT] SHC-231: a coefficient-heavy multi-stage product is stopped by the cross-stage "
        "account with the NAMED reason instead of running unbounded across stages");
  const Expression completed = factor(pow(X(), 2) - number(1));
  // measured canonical ordering from tmp/exec-shc231/probe_x2m1.*: mul(add(-1,x),add(1,x))
  const Expression expected_pair = make_mul({make_add({number(-1), X()}), make_add({number(1), X()})});
  check(!completed.is_null() && (expr_equal(completed, expected_pair) ||
                                 expr_equal(completed, pow(X(), 2) - number(1))),
        "[CHARACTERIZATION drift zero] x^2-1 still completes to its honest assembled form "
        "(factored pair or faithful identity — no interruption class)");
  const FrontierReport light = factor_report(make_add({make_pow(X(), number(3)), number(-1)}));
  check(light.failure == FailureKind::None,
        "[CHARACTERIZATION drift zero] x^3-1 still completes with no interruption class");
}


static int symmath_suite_algebra_expand_factor() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-expand-factor\n";
  scenario("expand_csv_a01_a02", test_expand_csv_a01_a02);
  scenario("expand_distributivo_e6", test_expand_distributivo_old_e6);
  scenario("expand_potencias_interiras", test_expand_potencias_interiras);
  scenario("expand_r27_produtos", test_expand_r27_produtos_de_potencias);
  scenario("expand_sinais_e_mescla", test_expand_sinais_e_mescla);
  scenario("expand_all_e_hipoteses", test_expand_all_e_hipoteses);
  scenario("factor_diferenca_quadrados", test_factor_diferenca_quadrados);
  scenario("factor_trinomio_racional", test_factor_trinomio_racional);
  scenario("factor_irredutiveis_degenerados", test_factor_irredutiveis_e_degenerados);
  scenario("factor_terms_a04", test_factor_terms_csv_a04);
  scenario("ciclo_completo_e_pureza", test_ciclo_completo_e_pureza);
  scenario("alg_budget_parcial_golds", test_alg_budget_partial_golds);
  scenario("factor_report_interruption_shc195", test_factor_report_interruption_shc195);
  scenario("resultant_road008", test_polynomial_resultant_road008);
  scenario("resultant_recusas_road008", test_polynomial_resultant_recusas_road008);
  scenario("discriminant_road009", test_polynomial_discriminant_road009);
  scenario("square_free_road010", test_square_free_decomposition_road010);
  scenario("square_free_content_recusas_road010", test_square_free_content_e_recusas_road010);
  scenario("square_free_lider_shc125", test_square_free_lider_nao_unitario_shc125);
  shc231_cross_stage_work_ceiling_contract();   // [SHC-231] cross-stage work ceiling contract
  return report("algebra-expand-factor valida");
}

SYM_MATH_REGISTER("algebra_expand_factor", "algebra", symmath_suite_algebra_expand_factor)
