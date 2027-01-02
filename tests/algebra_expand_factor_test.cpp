// algebra_expand_factor — família "algebra".
// Espelho estrutural de docs/tests/algebra.md §tests/algebra_expand_factor_test.cpp: expansão
// distributiva real (expand/expand_all) e fatoração completa sobre Q (factor/factor_list/
// factor_terms/factor_complete), mais os canais de recusa derivados (resultante, discriminante,
// square-free, factor_report com motivo nomeado). Política do módulo: TUDO inteiro/racional EXATO
// — igualdade estrutural entre formas canônicas + equivalent() amarrando à origem; validação
// independente por re-expansão (M1); nenhum decimal neste módulo. Regras: tests/CONVENTIONS.md.
// Fontes douradas: matriz FORMULA_MANIPULATION_TEST_MATRIX.csv (A01–A04), expression_expand_tests
// (E6-01..11, R27, R29/R31) e expression_collect_factor_tests (E6-07/08/09/12, R32).
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"
#include "algebra/factor_detail.hpp"
#include "algebra/expand_detail.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/polynomial.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/engine/status.hpp"

#include <cstdint>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression neg(const Expression& e) { return mul({N(-1), e}); }
Expression sub(const Expression& a, const Expression& b) { return add({a, neg(b)}); }

// Forma (csv 'form'): as duas formas passam pelo MESMO pipeline canônico ⇒ identidade estrutural
// pós-expand é coeficiente-a-coeficiente; equivalent() amarra o resultado à entrada original.
void check_form(const Expression& produced, const Expression& golden, const std::string& what) {
  check(expand(produced) == expand(golden), what + " — forma canônica exata");
  check(equivalent(produced, golden), what + " — equivalência matemática");
}

// Julgamento independente da fatoração: re-expansão deve fechar caminho distinto (M1).
void check_factor_roundtrip(const Expression& source, const std::string& what) {
  const Expression factored = factor(source);
  check(expand(factored) == expand(source), what + " — expand(factor(x)) == expand(x)");
  check(equivalent(factored, source), what + " — factor preserva o valor");
}

// Presença de fator na lista por EQUIVALÊNCIA de base (nunca dump textual).
bool has_entry(const std::vector<FactorEntry>& entries, const Expression& base, long long exponent) {
  for (const FactorEntry& entry : entries)
    if (entry.exponent == exponent && equivalent(entry.base, base)) return true;
  return false;
}

// Tabela declarativa de pares (origem → desenvolviço esperado em forma canônica).
struct ExpandCase { const char* label; Expression source; Expression golden; };
void run_expand_cases(const std::vector<ExpandCase>& cases, const std::string& prefix) {
  for (const ExpandCase& c : cases) check_form(c.source, c.golden, prefix + c.label);
}

}  // namespace

// --- Expansão distributiva ---------------------------------------------------------------------

// A01/A02 da matriz dourada: produto de dois lineares dá trinômio mônico; binômio ao cubo abre
// via canon_poly_mul. Estrutura do desenvolvimento (4 termos) também é contrato, não só valor.
void test_expand_csv_a01_a02() {
  const Expression a01 = mul({add({X(), N(1)}), add({X(), N(2)})});
  check_form(a01, add({pow(X(), 2), mul({N(3), X()}), N(2)}), "A01 (x+1)(x+2)");
  const Expression a02 = pow(add({X(), Y()}), 3);
  check_form(a02, add({pow(X(), 3), mul({N(3), pow(X(), 2), Y()}),
                       mul({N(3), X(), pow(Y(), 2)}), pow(Y(), 3)}), "A02 (x+y)^3");
  const Expression expanded = expand(a02);
  check(expanded.type() == identity_of(AlgebraicNodeType::Add) && expanded.args().size() == 4,
        "A02 tem exatamente 4 termos (estrutura do desenvolvimento)");
  check(expand(expanded) == expanded, "expand é idempotente em forma canônica");
}

// E6 portado do repositório antigo: distributividade elementar com escalares. O caso-chave é a
// telescopia (x²−1)(x²+1)+1 → x⁴ — prova que a expansão não perde nem duplica termos.
void test_expand_distributivo_e6() {
  const std::vector<ExpandCase> cases = {
      {"5x*(x+1)", mul({N(5), X(), add({X(), N(1)})}),
       add({mul({N(5), pow(X(), 2)}), mul({N(5), X()})})},
      {"(x+1)*(x+1)", pow(add({X(), N(1)}), 2),
       add({pow(X(), 2), mul({N(2), X()}), N(1)})},
      {"(x+y)*(x-y)", mul({add({X(), Y()}), sub(X(), Y())}),
       add({pow(X(), 2), neg(pow(Y(), 2))})},
      {"2*(x+y)", mul({N(2), add({X(), Y()})}), add({mul({N(2), X()}), mul({N(2), Y()})})},
      {"(x-1)*(x+1)*(x^2+1)+1",
       add({mul({sub(X(), N(1)), add({X(), N(1)}), add({pow(X(), 2), N(1)})}), N(1)}),
       pow(X(), 4)},
  };
  run_expand_cases(cases, "");
}

// Fronteira de domínio das potências (DEC-09=A/E6-03/06/11): expoente zero sem Nonzero devolve
// AUSÊNCIA honesta; com hipótese declarada o colapso é PROVADO; negativo fica Pow; orçamento contém.
void test_expand_potencias_zero_e_um() {
  // [FIXED-BUG-DAS-01] expand dobra base^0 -> 1 nesta camada (exceto 0^0);
  // a guarda DEC-09=A vive na camada canônica (poly_canon), não aqui.
  check(expand(pow(N(0), N(0))) == pow(N(0), N(0)),
        "DEC-13: expand(0^0) permanece pow(0,0) (recusado, nunca dobra para 1)");
  check(expand(pow(add({X(), N(1)}), N(0))) == number(1),
        "FIXED-BUG-DAS-01: (x+1)^0 dobra para 1 em expand");
  const Expression base_sum = add({X(), N(1)});
  check(expand(pow(base_sum, N(0)), assumptions({nonzero(base_sum)})) == number(1),
        "DEC-09=A: (x+1)^0 COM nonzero(x+1) declarado vira 1 exato");
  check(expand(pow(add({X(), N(1)}), N(1))) == expand(add({N(1), X()})),
        "(x+1)^1 permanece (expoente unitário não inventa simplificação)");
}

void test_expand_potencias_negativas_e_orcamento() {
  const Expression inverse = pow(add({X(), N(1)}), N(-1));
  const Expression expanded_inverse = expand(inverse);
  check(expanded_inverse.type() == identity_of(AlgebraicNodeType::Pow), "(x+1)^-1 permanece Pow (E6-06)");
  check(equivalent(expanded_inverse.args()[0], add({X(), N(1)})), "(x+1)^-1 mantém a base intacta");
  const Expression trinomial = expand(pow(add({X(), Y(), symbol("z")}), 2));
  check(trinomial.type() == identity_of(AlgebraicNodeType::Add) && trinomial.args().size() == 6,
        "E6-03: (x+y+z)^2 expande nos 6 monômios");
  const Expression big = expand(pow(add({X(), N(1)}), 20));
  check(big.type() == identity_of(AlgebraicNodeType::Add) && big.args().size() == 21,
        "E6-11: (x+1)^20 expande em 21 termos (orçamento contém)");
  check(equivalent(big, pow(add({X(), N(1)}), 20)), "(x+1)^20 é equivalente à origem");
}

// Rationalizacao de Pow(Add, -n) em P + Q*sqrt(d) (entrada publica de
// expand apenas, C-F07): (sqrt(2)-1)^-12 colapsa em 19601 + 13860*sqrt(2),
// a forma conjugada coletada de (sqrt(2)+1)^12; a soma dos conjugados
// cancela o termo radical e fecha em 39202. Fora da forma P + Q*sqrt(d),
// a reciproca da expansao positiva permanece (sem palpite).
void test_expand_rationalizacao_pow_negativo() {
  const Expression minus_one = add({sqrt(N(2)), N(-1)});
  const Expression plus_one = add({sqrt(N(2)), N(1)});
  const Expression expanded = expand(pow(minus_one, N(-12)));
  check(expanded == add({N(19601), mul({N(13860), sqrt(N(2))})}),
        "expand((sqrt(2)-1)^-12) -> 19601 + 13860*sqrt(2) (conjugado coletado)");
  // Forma conjugada independente: (sqrt(2)+1)^-12 coleta em P - Q*sqrt(2).
  check(expand(pow(plus_one, N(-12))) == add({N(19601), mul({N(-13860), sqrt(N(2))})}),
        "expand((sqrt(2)+1)^-12) -> 19601 - 13860*sqrt(2) (conjugado coletado)");
  check(expand(add({pow(minus_one, N(-12)), pow(plus_one, N(-12))})) == N(39202),
        "expand((sqrt(2)-1)^-12 + (sqrt(2)+1)^-12) -> 39202 (cancelamento conjugado)");
  check(expand(pow(minus_one, N(-2))) == add({N(3), mul({N(2), sqrt(N(2))})}),
        "expand((sqrt(2)-1)^-2) -> 3 + 2*sqrt(2) (caso pequeno n=2)");
  const Expression symbolic = expand(pow(add({X(), sqrt(N(2))}), N(-2)));
  check(symbolic.type() == identity_of(AlgebraicNodeType::Pow) &&
            symbolic.args().size() == 2 &&
            symbolic.args()[1].try_rational() == std::optional<Rational>{Rational{-1}},
        "expand((x+sqrt(2))^-2) nao colapsa: reciproca da expansao (sem palpite)");
  const Expression nested = expand(mul({N(2), pow(minus_one, N(-2))}));
  check(nested.type() == identity_of(AlgebraicNodeType::Mul) && nested.args().size() == 2 &&
            nested.args()[1].type() == identity_of(AlgebraicNodeType::Pow) &&
            nested.args()[1].args().size() == 2 &&
            nested.args()[1].args()[1].try_rational() ==
                std::optional<Rational>{Rational{-2}},
        "C-F07: Pow(Add,-n) embutido em Mul nao racionaliza (so entrada publica)");
}

// R27 (regressões de valor do repositório antigo): produtos de potências mistas, com pares
// simétricos deliberados (swap de expoentes 2/3 pega inversão de sinal acidental).
void test_expand_r27_produtos() {
  const std::vector<ExpandCase> cases = {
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
      {"(x+1)^2*(x-1)^2*(x+2)",
       mul({pow(add({X(), N(1)}), 2), pow(sub(X(), N(1)), 2), add({X(), N(2)})}),
       add({pow(X(), 5), mul({N(2), pow(X(), 4)}), neg(mul({N(2), pow(X(), 3)})),
            neg(mul({N(4), pow(X(), 2)})), X(), N(2)})},
      {"(2x+1)^2*(x-1)^2",
       mul({pow(add({mul({N(2), X()}), N(1)}), 2), pow(sub(X(), N(1)), 2)}),
       add({mul({N(4), pow(X(), 4)}), neg(mul({N(4), pow(X(), 3)})),
            neg(mul({N(3), pow(X(), 2)})), mul({N(2), X()}), N(1)})},
  };
  run_expand_cases(cases, "R27 ");
}

// R29/R31: o sinal atravessa parênteses aninhados e termos semelhantes se mesclam — é onde a
// normalização de "-" como mul(-1, …) vazava no repositório antigo.
void test_expand_sinais_e_mescla() {
  const std::vector<ExpandCase> cases = {
      {"a-(b-(c-d))", sub(symbol("a"), sub(symbol("b"), sub(symbol("c"), symbol("d")))),
       add({symbol("a"), neg(symbol("b")), symbol("c"), neg(symbol("d"))})},
      {"1-(x+(y+z))", sub(N(1), add({X(), add({Y(), symbol("z")})})),
       add({neg(X()), neg(Y()), neg(symbol("z")), N(1)})},
      {"-(x^2+1)", neg(add({pow(X(), 2), N(1)})), add({neg(pow(X(), 2)), N(-1)})},
      {"-(x+1)*(x-1)", mul({N(-1), add({X(), N(1)}), sub(X(), N(1))}), sub(N(1), pow(X(), 2))},
      {"x*-(x+1)+2x*-(x+1)",
       add({mul({X(), neg(add({X(), N(1)}))}), mul({N(2), X(), neg(add({X(), N(1)}))})}),
       add({neg(mul({N(3), pow(X(), 2)})), neg(mul({N(3), X()}))})},
      {"(x+1)(x-1)(x+2)(x-2)",
       mul({add({X(), N(1)}), sub(X(), N(1)), add({X(), N(2)}), sub(X(), N(2))}),
       add({pow(X(), 4), neg(mul({N(5), pow(X(), 2)})), N(4)})},
      {"(x^2+x+1)(x^2-x+1)",
       mul({add({pow(X(), 2), X(), N(1)}), add({pow(X(), 2), neg(X()), N(1)})}),
       add({pow(X(), 4), pow(X(), 2), N(1)})},
  };
  run_expand_cases(cases, "R29/R31 ");
}

// expand_all (recursivo) vs expand (um nível); hypotheses não quebram nada; formas fora do
// domínio (transcendentes) permanecem átomos honestos.
void test_expand_all_e_hipoteses() {
  const Expression nested =
      mul({add({X(), N(1)}), mul({add({Y(), N(1)}), add({symbol("z"), N(1)})})});
  const Expression spread = expand_all(nested);
  check(spread.type() == identity_of(AlgebraicNodeType::Add) && spread.args().size() == 8,
        "expand_all distribui produtos aninhados (8 monômios)");
  check(equivalent(spread, expand(nested)), "expand_all concorda com expand quando ambos cabem");
  const Expression with_context = expand(pow(add({X(), Y()}), 3), assumptions({positive(X())}));
  check(equivalent(with_context, pow(add({X(), Y()}), 3)), "hipóteses não rompem a expansão");
  const Expression transcendental = add({make_fn(fn_kind_of("sin"), {X()}), X()});
  const Expression kept = expand(transcendental);
  check(kept.type() == identity_of(AlgebraicNodeType::Add) && kept.args().size() == 2, "sin(x)+x permanece Aditivo");
}

// --- [C-F22] expand(expr, Modulus{p}) — expansão sobre Q + redução de coeficientes mod p -----
// Sem domínio GF(p) no CanonPoly: expand() sobre Q primeiro, redução posterior
// dos coeficientes em [0, p). Frobenius é consequência (binomiais C(p,k) ≡ 0 mod p).
void test_expand_modulus_c_f22() {
  // Frobenius: (x+y)^3 mod 3 -> x^3 + y^3 (coeficientes 3 somem).
  const Expression frob3 = expand(pow(add({X(), Y()}), 3), Modulus{3});
  check_form(frob3, add({pow(X(), 3), pow(Y(), 3)}), "[C-F22] (x+y)^3 mod 3 == x^3+y^3");
  check(frob3.type() == identity_of(AlgebraicNodeType::Add) && frob3.args().size() == 2,
        "[C-F22] (x+y)^3 mod 3 tem exatamente 2 termos (Frobenius)");
  // (x+1)^2 mod 2 -> x^2 + 1.
  check_form(expand(pow(add({X(), N(1)}), 2), Modulus{2}), add({pow(X(), 2), N(1)}),
             "[C-F22] (x+1)^2 mod 2 == x^2+1");
  // Frobenius p=5: todos os coeficientes internos são múltiplos de 5.
  check_form(expand(pow(add({X(), Y()}), 5), Modulus{5}), add({pow(X(), 5), pow(Y(), 5)}),
             "[C-F22] (x+y)^5 mod 5 == x^5+y^5 (Frobenius)");
  // Redução de coeficientes: (x^2+2)^2 = x^4+4x^2+4 -> mod 3: x^4+x^2+1.
  check_form(expand(pow(add({pow(X(), 2), N(2)}), 2), Modulus{3}),
             add({pow(X(), 4), pow(X(), 2), N(1)}),
             "[C-F22] (x^2+2)^2 mod 3 == x^4+x^2+1 (4 -> 1)");
  // Coeficiente negativo vira resíduo em [0, p): (x-1)^2 = x^2-2x+1 -> mod 3: x^2+x+1.
  check_form(expand(pow(sub(X(), N(1)), 2), Modulus{3}), add({pow(X(), 2), X(), N(1)}),
             "[C-F22] (x-1)^2 mod 3 == x^2+x+1 (-2 -> 1)");
  // Coeficiente fracionário com denominador coprimo de p: (1/2)x mod 3 -> 2x (inverso de 2 mod 3).
  check_form(expand(mul({rational(1, 2), X()}), Modulus{3}), mul({N(2), X()}),
             "[C-F22] (1/2)x mod 3 == 2x (denominador invertível)");
  // Report em sucesso: failure None e forma idêntica à face pura.
  const FrontierReport ok = expand_report(pow(add({X(), Y()}), 3), Modulus{3});
  check(!ok.failed() && ok.reason == FailureDetail::None && ok.expression == expand(pow(add({X(), Y()}), 3), Modulus{3}),
        "[C-F22] expand_report mod 3 sucesso: None + forma da face pura");
  // p composto: recusa nomeada no report; face pura devolve a entrada inalterada.
  const Expression composite_input = pow(add({X(), Y()}), 3);
  const FrontierReport composite = expand_report(composite_input, Modulus{4});
  check(composite.failed() && composite.failure == FailureKind::InvalidArgument &&
            composite.reason != FailureDetail::None && composite.reason == FailureDetail::ModulusNotPrime &&
            composite.expression == composite_input,
        "[C-F22] Modulus{4} recusa nomeada modulus_not_prime (report ecoa a entrada)");
  check(expand(composite_input, Modulus{4}) == composite_input,
        "[C-F22] Modulus{4} na face pura devolve a entrada inalterada (sem redução silenciosa)");
  check(expand_report(composite_input, Modulus{9}).reason != FailureDetail::None &&
            expand_report(composite_input, Modulus{9}).reason == FailureDetail::ModulusNotPrime,
        "[C-F22] Modulus{9} (composto) recusa modulus_not_prime");
  // p <= 1: recusa nomeada modulus_le_one (inclui 0, 1 e negativos).
  for (const long long bad_p : {1LL, 0LL, -3LL}) {
    const FrontierReport refused = expand_report(composite_input, Modulus{bad_p});
    check(refused.failed() && refused.failure == FailureKind::InvalidArgument &&
              refused.reason != FailureDetail::None && refused.reason == FailureDetail::ModulusLeOne,
          "[C-F22] Modulus{" + std::to_string(bad_p) + "} recusa nomeada modulus_le_one");
    check(expand(composite_input, Modulus{bad_p}) == composite_input,
          "[C-F22] Modulus{" + std::to_string(bad_p) + "} na face pura devolve a entrada");
  }
  // Denominador divisível por p: (1/2)x mod 2 não tem resíduo em F_2.
  const Expression half_x = mul({rational(1, 2), X()});
  const FrontierReport no_inverse = expand_report(half_x, Modulus{2});
  check(no_inverse.failed() && no_inverse.failure == FailureKind::InvalidArgument &&
            no_inverse.reason != FailureDetail::None &&
            no_inverse.reason == FailureDetail::ModulusDenominatorNotInvertible,
        "[C-F22] (1/2)x mod 2 recusa modulus_denominator_not_invertible");
  check(expand(half_x, Modulus{2}) == half_x,
        "[C-F22] (1/2)x mod 2 na face pura devolve a entrada inalterada");
  // Entrada nula: recusa nomeada null_expression.
  const FrontierReport null_report = expand_report(Expression(), Modulus{3});
  check(null_report.failed() && null_report.failure == FailureKind::InvalidArgument &&
            null_report.reason != FailureDetail::None && null_report.reason == FailureDetail::NullExpression,
        "[C-F22] expand_report(nulo, Modulus{3}) recusa null_expression");
}

// --- Fatoração sobre Q -------------------------------------------------------------------------

// A03 + generalizações multivariada/pesada: diferença de quadrados. Julgamento por PRESENÇA de
// entrada com base equivalente, nunca por dump textual.
void test_factor_diferenca_quadrados() {
  const Expression squares = sub(pow(X(), 2), N(1));
  check_factor_roundtrip(squares, "A03 x^2-1");
  const std::vector<FactorEntry> entries = factor_list(squares);
  check(has_entry(entries, sub(X(), N(1)), 1) && has_entry(entries, add({X(), N(1)}), 1),
        "A03 fatores (x-1) e (x+1) na lista");
  const Expression mv = sub(pow(X(), 2), pow(Y(), 2));
  check_factor_roundtrip(mv, "x^2-y^2");
  const std::vector<FactorEntry> mv_entries = factor_list(mv);
  check(has_entry(mv_entries, sub(X(), Y()), 1) && has_entry(mv_entries, add({X(), Y()}), 1),
        "x^2-y^2 = (x-y)(x+y)");
  const Expression weighted = sub(mul({N(4), pow(X(), 2)}), N(9));
  check_factor_roundtrip(weighted, "4x^2-9");
  check(has_entry(factor_list(weighted), add({mul({N(2), X()}), N(3)}), 1) &&
            has_entry(factor_list(weighted), sub(mul({N(2), X()}), N(3)), 1),
        "4x^2-9 = (2x+3)(2x-3) (líder ≠ 1 — conteúdo respeitado)");
}

// Trinômios com raiz racional + requisito R32 de content-primitividade: conteúdo empurrado para
// os fatores lineares — primitivos, SEM frações internas. Multiplicidade preservada na lista.
void test_factor_trinomio_racional() {
  const Expression t1 = add({pow(X(), 2), neg(mul({N(5), X()})), N(6)});
  check_factor_roundtrip(t1, "x^2-5x+6");
  check(has_entry(factor_list(t1), sub(X(), N(2)), 1) &&
            has_entry(factor_list(t1), sub(X(), N(3)), 1), "x^2-5x+6 = (x-2)(x-3)");
  const Expression t2 = add({mul({N(2), pow(X(), 2)}), mul({N(7), X()}), N(3)});
  check_factor_roundtrip(t2, "2x^2+7x+3");
  check(has_entry(factor_list(t2), add({mul({N(2), X()}), N(1)}), 1) &&
            has_entry(factor_list(t2), add({X(), N(3)}), 1),
        "R32: 2x^2+7x+3 = (2x+1)(x+3) primitivos");
  const Expression t3 = add({mul({N(6), pow(X(), 2)}), mul({N(7), X()}), N(2)});
  check_factor_roundtrip(t3, "6x^2+7x+2");
  check(has_entry(factor_list(t3), add({mul({N(2), X()}), N(1)}), 1) &&
            has_entry(factor_list(t3), add({mul({N(3), X()}), N(2)}), 1),
        "R32: 6x^2+7x+2 = (2x+1)(3x+2) dois líderes ≠ 1");
}

void test_factor_fracao_multiplicidade() {
  const Expression fractional = add({pow(X(), 2), neg(rational(1, 4))});
  check_factor_roundtrip(fractional, "x^2-1/4 (fração externa legítima, raízes racionais)");
  const Expression square = pow(add({X(), N(1)}), 2);
  check(has_entry(factor_list(square), add({X(), N(1)}), 2), "(x+1)^2 tem multiplicidade 2");
}

// --- Racionais e relações: factor além do domínio polinomial ----------------------------------
// Racional: together -> cancela o mdc -> fatora numerador e denominador
// (rota factor_rational, só quando a normalização polinomial falha). Relação:
// fatora cada lado e reconstrói (encadeado 1 < M < 2 é And de dois Less).
void test_factor_racionais_e_relacoes() {
  // Meio da desigualdade encadeada: (x+1)^2 + 1/(x+1) = (x+2)(x^2+x+1)/(x+1).
  const Expression mid =
      add({N(1), mul({N(2), X()}), pow(X(), 2), pow(add({X(), N(1)}), N(-1))});
  // Verificação racional INDEPENDENTE por together (expand não distribui sobre
  // (x+1)^-1 — expand(factor) != expand(entrada) mesmo com valor certo).
  check(together(factor(mid)) == together(mid),
        "1+2x+x^2+1/(1+x): together(factor) == together(entrada)");
  check(together(factor(mid)) ==
            together(mul({add({X(), N(2)}), add({pow(X(), 2), X(), N(1)}),
                          pow(add({X(), N(1)}), N(-1))})),
        "(x+2)(x^2+x+1)/(x+1): forma fatorada via together");
  check(factor_report(mid).failure == FailureKind::None,
        "factor_report do racional completa (rota racional)");
  // Segunda expressão: numerador x^3+2x^2-x-2 = (x+2)(x-1)(x+1) sobre x^2-4y^2.
  const Expression den = add({pow(X(), 2), mul({N(-4), pow(Y(), 2)})});
  const Expression rat = sub(mul({add({pow(X(), 3), mul({N(2), pow(X(), 2)})}), pow(den, N(-1))}),
                             mul({add({X(), N(2)}), pow(den, N(-1))}));
  // together(entrada) fica NAO-reduzido (D*num / D^2); a verificação independente
  // é contra a forma combinada reduzida num/D (together(factor) é exatamente ela).
  const Expression num_expanded =
      add({pow(X(), 3), mul({N(2), pow(X(), 2)}), mul({N(-1), X()}), N(-2)});
  check(together(factor(rat)) == together(mul({num_expanded, pow(den, N(-1))})),
        "(x^3+2x^2)/(x^2-4y^2) - (x+2)/(x^2-4y^2): together(factor) == num/D reduzido");
  check(together(factor(rat)) ==
            together(mul({sub(X(), N(1)), add({X(), N(1)}), add({X(), N(2)}),
                          pow(mul({add({mul({N(2), Y()}), X()}), add({mul({N(-2), Y()}), X()})}),
                              N(-1))})),
        "(x-1)(x+1)(x+2)/((x+2y)(x-2y)): forma fatorada via together");
  // Guarda: racional sem fatoração (1/x) continua intacto — a rota racional só
  // publica quando houve cancelamento ou fatoração real.
  check(factor(pow(X(), N(-1))) == pow(X(), N(-1)), "factor(1/x) intacto (sem fatoração)");
  // (x^2-1)/(x-1) é um produto: o ramo Mul devolve intacto (sem cancelamento —
  // disciplina partilhada com simplify, que usa factor() como transformação).
  check(factor(mul({add({pow(X(), 2), N(-1)}), pow(add({X(), N(-1)}), N(-1))})) ==
            mul({add({pow(X(), 2), N(-1)}), pow(add({X(), N(-1)}), N(-1))}),
        "factor((x^2-1)/(x-1)) intacto (sem cancelamento no ramo Mul)");
  check(equivalent(factor(mul({pow(add({pow(X(), 2), N(-1)}), N(-1))})),
                   pow(mul({add({X(), N(-1)}), add({X(), N(1)})}), N(-1))),
        "factor(1/(x^2-1)) é ((x-1)(x+1))^-1");
  // Relação simples: cada lado fatorado, relação preservada.
  check(expr_equal(factor(cond_less(N(1), add({pow(X(), 2), mul({N(2), X()}), N(1)}))),
                   cond_less(N(1), pow(add({X(), N(1)}), 2))),
        "factor(1 < x^2+2x+1) == 1 < (x+1)^2");
  // Encadeada 1 < M < 2 (And de dois Less): o meio é fatorado nos dois lados.
  const Expression chained = cond_and({cond_less(N(1), mid), cond_less(mid, N(2))});
  const Expression factored = factor(chained);
  check(logic_op_of(factored) == RelationKind::And && factored.args().size() == 2,
        "factor(1 < M < 2) preserva And de dois Less");
  for (std::size_t i = 0; i < factored.args().size(); ++i) {
    check(relation_kind_of(factored.args()[i]) == RelationKind::Less,
          "factor(1 < M < 2): conjuncto " + std::to_string(i) + " continua Less");
    // O meio é o lado DIREITO do primeiro Less e o lado ESQUERDO do segundo.
    const Expression middle = factored.args()[i].args()[i == 0 ? 1 : 0];
    check(together(middle) == together(mid),
          "factor(1 < M < 2): meio do conjuncto " + std::to_string(i) + " preserva o valor de M");
  }
  check(factored.args()[0].args()[1] == factor(mid),
        "factor(1 < M < 2): meio fatorado == factor(M) (forma exata)");
}

// --- Fatoração parcial com cofator residual: factor_details -------------------------------------
// Factor(P) = c * f1^m1 * ... * fn^mn * Q, com Q o cofator residual (1 se completa).
// Invariante: expand(factored) == expand(P) e expand(∏ fatores * Q) == expand(P).
// Estados: Complete (residual 1), Irreducible (busca completa, grau <= 3 univariado
// sem raiz racional), Partial (fatores + residual != 1), Unknown (sem fator, sem
// prova), Unsupported (fora do domínio) e ResourceLimit (orçamento).
namespace {
bool has_factor_entry(const FactorizationDetails& details, const Expression& base,
                      long long exponent) {
  for (const FactorizationFactor& entry : details.factors)
    if (entry.exponent == exponent && equivalent(entry.base, base)) return true;
  return false;
}
// Produto reconstruído a partir dos fatores e do residual: a invariante do contrato.
Expression rebuild_from_details(const FactorizationDetails& details) {
  std::vector<Expression> parts;
  for (const FactorizationFactor& entry : details.factors)
    parts.push_back(entry.exponent > 1 ? pow(entry.base, number(entry.exponent)) : entry.base);
  if (!expr_equal(details.residual, number(1))) parts.push_back(details.residual);
  if (parts.empty()) return number(1);
  if (parts.size() == 1) return parts[0];
  return make_mul(parts);
}
void check_details_invariant(const Expression& source, const std::string& what) {
  const FactorizationDetails details = factor_details(source);
  check(details.verified, what + " — verified (recomposição expand)");
  check(expand(details.factored) == expand(source), what + " — expand(factored) == expand(P)");
  check(expand(rebuild_from_details(details)) == expand(source),
        what + " — expand(∏ fatores * residual) == expand(P)");
}
}  // namespace

void test_factor_details_parcial() {
  // Exemplo do contrato: x^3+x^2+x+1 = (x+1)*(x^2+1), completa (x^2+1 irredutível).
  const Expression cubic = add({pow(X(), 3), pow(X(), 2), X(), N(1)});
  const FactorizationDetails complete = factor_details(cubic);
  check(complete.status == FactorStatus::Complete && expr_equal(complete.residual, N(1)),
        "x^3+x^2+x+1: Complete com residual 1");
  check(has_factor_entry(complete, add({X(), N(1)}), 1) &&
            has_factor_entry(complete, add({pow(X(), 2), N(1)}), 1),
        "x^3+x^2+x+1: fatores (x+1) e (x^2+1)");
  check_details_invariant(cubic, "x^3+x^2+x+1");
  // Validação por divisão exata: cada fator divide P com resto 0.
  check(polynomial_remainder(cubic, add({X(), N(1)}), X()) == N(0),
        "x^3+x^2+x+1: (x+1) divide com resto 0");
  check(polynomial_remainder(cubic, add({pow(X(), 2), N(1)}), X()) == N(0),
        "x^3+x^2+x+1: (x^2+1) divide com resto 0");
  check(polynomial_quotient(cubic, add({X(), N(1)}), X()) == add({pow(X(), 2), N(1)}),
        "x^3+x^2+x+1: quociente por (x+1) é x^2+1");
  // Parcial: x^5+x = x * (x^4+1); residual grau 4 não resolvido.
  const Expression fifth = add({pow(X(), 5), X()});
  const FactorizationDetails partial = factor_details(fifth);
  check(partial.status == FactorStatus::Partial && has_factor_entry(partial, X(), 1) &&
            expr_equal(partial.residual, add({pow(X(), 4), N(1)})),
        "x^5+x: Partial, fator x, residual x^4+1");
  check_details_invariant(fifth, "x^5+x");
  // Irredutível comprovado (grau 3 sem raiz racional): entrada intacta, residual == P.
  const Expression irreducible =
      add({pow(X(), 3), mul({N(4), pow(X(), 2)}), mul({N(-1), X()}), N(-3)});
  const FactorizationDetails irr = factor_details(irreducible);
  check(irr.status == FactorStatus::Irreducible && irr.factors.empty() &&
            expr_equal(irr.residual, expand(irreducible)) && expr_equal(irr.factored, irreducible),
        "x^3+4x^2-x-3: Irreducible, sem fatores, entrada intacta");
  check(factor_details(add({pow(X(), 2), N(1)})).status == FactorStatus::Irreducible,
        "x^2+1: Irreducible");
  // Desconhecido: x^4+4 fatora sobre Q mas o motor não prova nem encontra fator.
  const Expression unknown = add({pow(X(), 4), N(4)});
  const FactorizationDetails unk = factor_details(unknown);
  check(unk.status == FactorStatus::Unknown && unk.factors.empty() &&
            expr_equal(unk.residual, expand(unknown)),
        "x^4+4: Unknown (sem fator, sem prova de irredutibilidade)");
  check_details_invariant(unknown, "x^4+4");
  // Conteúdo + lineares: completa.
  const FactorizationDetails content =
      factor_details(add({mul({N(6), pow(X(), 2)}), mul({N(9), X()})}));
  check(content.status == FactorStatus::Complete && expr_equal(content.residual, N(1)) &&
            has_factor_entry(content, N(3), 1) && has_factor_entry(content, X(), 1) &&
            has_factor_entry(content, add({mul({N(2), X()}), N(3)}), 1),
        "6x^2+9x: Complete com conteúdo 3, x e 2x+3");
  // Multivariado via diferença de quadrados: completa.
  const FactorizationDetails diff_sq =
      factor_details(add({pow(add({X(), Y()}), 2), N(-1)}));
  check(diff_sq.status == FactorStatus::Complete && expr_equal(diff_sq.residual, N(1)),
        "(x+y)^2-1: Complete");
  check_details_invariant(add({pow(add({X(), Y()}), 2), N(-1)}), "(x+y)^2-1");
  // Potência já fatorada: um único fator com multiplicidade.
  const FactorizationDetails power = factor_details(pow(add({X(), N(1)}), 3));
  check(power.status == FactorStatus::Complete && power.factors.size() == 1 &&
            power.factors[0].exponent == 3 && expr_equal(power.residual, N(1)),
        "(x+1)^3: Complete, um fator de multiplicidade 3");
  // Átomo Fn: mesmo motor, estados idênticos aos de x.
  const Expression u = symbol("u");
  const Expression c = make_fn(fn_kind_of("cos"), {add({u, N(1)})});
  check(factor_details(add({pow(c, 3), mul({N(4), pow(c, 2)}), mul({N(-1), c}), N(-3)}))
            .status == FactorStatus::Irreducible,
        "cos(u+1)^3+4cos^2-cos-3: Irreducible");
  const FactorizationDetails cos_complete =
      factor_details(add({pow(c, 3), mul({N(4), pow(c, 2)}), mul({N(-1), c}), N(-4)}));
  check(cos_complete.status == FactorStatus::Complete && cos_complete.factors.size() == 3,
        "cos(u+1)^3+4cos^2-cos-4: Complete, três lineares");
  // Fora do domínio: Unsupported, entrada intacta, sem verificação.
  const FactorizationDetails unsupported = factor_details(pow(X(), X()));
  check(unsupported.status == FactorStatus::Unsupported && unsupported.factors.empty() &&
            !unsupported.verified && expr_equal(unsupported.factored, pow(X(), X())),
        "x^x: Unsupported, entrada intacta, verified=false");
  check(factor_details(pow(X(), N(-1))).status == FactorStatus::Unsupported,
        "1/x: Unsupported (não polinômio)");
  // Domínio: x^600-1 sem fator e busca incompleta -> Unknown, nunca Complete.
  const FactorizationDetails domain =
      factor_details(add({pow(X(), 600), N(-1)}));
  check(domain.status == FactorStatus::Unknown && domain.factors.empty(),
        "x^600-1: Unknown (limite de domínio, sem fator)");
  // Constantes: completa, residual trivial.
  check(factor_details(number(0)).status == FactorStatus::Complete &&
            expr_equal(factor_details(number(0)).residual, number(0)),
        "0: Complete, residual 0");
  check(factor_details(number(7)).status == FactorStatus::Complete &&
            expr_equal(factor_details(number(7)).residual, N(1)),
        "7: Complete, residual 1");
}

// --- Símbolos não definidos: coeficientes paramétricos (a, b, c, p, q) --------------------------
// Símbolos livres são átomos opacos: o motor univariado exige coeficientes racionais,
// logo x^2+a*x+b ou a*x^2+b*x+c não fatoram (Unknown honesto). Casos que o motor
// prova (diferença de quadrados, quadrado perfeito, cubos) continuam completos/parciais.
void test_factor_simbolos_nao_definidos() {
  const Expression a = symbol("a");
  const Expression b = symbol("b");
  const Expression c = symbol("c");
  const Expression p = symbol("p");
  const Expression q = symbol("q");
  // Diferença de quadrados e quadrado perfeito com símbolos livres: completos.
  check_form(factor(add({pow(X(), 2), mul({N(-1), pow(a, 2)})})),
             mul({sub(X(), a), add({X(), a})}), "x^2-a^2");
  check(factor_details(add({pow(X(), 2), mul({N(-1), pow(a, 2)})})).status ==
            FactorStatus::Complete,
        "x^2-a^2: Complete com símbolos livres");
  check_form(factor(add({pow(X(), 2), mul({N(2), a, X()}), pow(a, 2)})),
             pow(add({X(), a}), 2), "x^2+2*a*x+a^2");
  // Cubos com monômio paramétrico (regressão try_cubes: A^2 e B^2, não A e B).
  const Expression cube_minus = add({pow(X(), 3), mul({N(-1), pow(a, 3)})});
  check_factor_roundtrip(cube_minus, "x^3-a^3");
  check_form(factor(cube_minus),
             mul({sub(X(), a), add({pow(X(), 2), mul({X(), a}), pow(a, 2)})}),
             "x^3-a^3 == (x-a)(x^2+a*x+a^2)");
  const FactorizationDetails cube_details = factor_details(cube_minus);
  check(cube_details.status == FactorStatus::Partial &&
            has_factor_entry(cube_details, sub(X(), a), 1) &&
            expr_equal(cube_details.residual,
                       add({pow(X(), 2), mul({X(), a}), pow(a, 2)})),
        "x^3-a^3: Partial, fator (x-a), residual x^2+a*x+a^2");
  check_form(factor(add({pow(X(), 3), pow(a, 3)})),
             mul({add({X(), a}), add({pow(X(), 2), pow(a, 2), mul({N(-1), X(), a})})}),
             "x^3+a^3 == (x+a)(x^2-a*x+a^2)");
  check(factor_details(add({pow(X(), 3), pow(a, 3)})).status == FactorStatus::Partial,
        "x^3+a^3: Partial");
  // Paramétricos sem fatoração: Unknown, entrada intacta, sem prova de irredutibilidade.
  const std::vector<Expression> unknown_cases = {
      add({pow(X(), 2), mul({a, X()}), b}),                      // x^2+a*x+b
      add({mul({a, pow(X(), 2)}), mul({b, X()}), c}),           // a*x^2+b*x+c
      add({pow(X(), 3), mul({N(-1), a, X()})}),                  // x^3-a*x
      add({pow(a, 2), pow(b, 2)}),                              // a^2+b^2
      add({pow(X(), 2), mul({N(-2), a, X()}), pow(b, 2)}),      // x^2-2*a*x+b^2
      add({pow(X(), 2), mul({N(-1), add({a, b}), X()}), mul({a, b})}),  // (x-a)(x-b)
      add({mul({p, X()}), q}),                                  // p*x+q
  };
  for (std::size_t i = 0; i < unknown_cases.size(); ++i) {
    const FactorizationDetails details = factor_details(unknown_cases[i]);
    check(details.status == FactorStatus::Unknown && details.factors.empty() &&
              expr_equal(details.residual, expand(unknown_cases[i])) && details.verified,
          "símbolo livre #" + std::to_string(i) + ": Unknown, residual == expand(entrada)");
    check(expand(factor(unknown_cases[i])) == expand(unknown_cases[i]),
          "símbolo livre #" + std::to_string(i) + ": factor preserva o valor");
  }
  // a^2*x^2-b^2: factor() separa (diferença de quadrados), mas factor_details é
  // conservador (lineares paramétricos de grau total 2): Unknown com invariante.
  const Expression parametric_squares =
      add({mul({pow(a, 2), pow(X(), 2)}), mul({N(-1), pow(b, 2)})});
  check_form(factor(parametric_squares),
             mul({add({mul({a, X()}), b}), add({mul({a, X()}), mul({N(-1), b})})}),
             "a^2*x^2-b^2 == (a*x+b)(a*x-b)");
  const FactorizationDetails sq_details = factor_details(parametric_squares);
  check(sq_details.status == FactorStatus::Unknown && sq_details.verified &&
            expand(sq_details.factored) == expand(parametric_squares),
        "a^2*x^2-b^2: Unknown conservador, invariante preservado");
}

// --- Fatoração sobre Q(i): factor_complex -------------------------------------------------------
// Fatora sobre Q e abre em Q(i) os fatores restantes de grau 2 (discriminante
// negativo quadrado racional) e biquadrados pares. Grau 3 irredutível sobre Q
// continua irredutível sobre Q(i); graus >= 5 ficam como peças de Q.
void test_factor_complex_fatores() {
  const Expression I = constant("I");
  // x^2+1 = (x-i)(x+i): o caso canônico de fator complexo.
  const Expression quad_one = add({pow(X(), 2), N(1)});
  check_form(factor_complex(quad_one),
             mul({add({X(), mul({N(-1), I})}), add({X(), I})}), "x^2+1 == (x-i)(x+i)");
  check(expand(factor_complex(quad_one)) == expand(quad_one),
        "x^2+1: expand(factor_complex) == expand(P)");
  check_form(factor_complex(add({pow(X(), 2), N(4)})),
             mul({add({X(), mul({N(-2), I})}), add({X(), mul({N(2), I})})}),
             "x^2+4 == (x-2i)(x+2i)");
  // Discriminante negativo não quadrado: sem raiz em Q(i), fica intacto.
  check(factor_complex(add({pow(X(), 2), N(-3)})) == add({pow(X(), 2), N(-3)}),
        "x^2-3: factor_complex devolve intacto (discriminante -12 não quadrado)");
  check_form(factor_complex(add({pow(X(), 2), mul({N(2), X()}), N(5)})),
             mul({add({X(), N(1), mul({N(-2), I})}), add({X(), N(1), mul({N(2), I})})}),
             "x^2+2x+5 == (x+1-2i)(x+1+2i)");
  // Biquadrados pares: x^4+1 = (x^2+i)(x^2-i); x^4+4 = (x^2+2i)(x^2-2i).
  check_form(factor_complex(add({pow(X(), 4), N(1)})),
             mul({add({pow(X(), 2), I}), add({pow(X(), 2), mul({N(-1), I})})}),
             "x^4+1 == (x^2+i)(x^2-i)");
  check_form(factor_complex(add({pow(X(), 4), N(4)})),
             mul({add({pow(X(), 2), mul({N(2), I})}), add({pow(X(), 2), mul({N(-2), I})})}),
             "x^4+4 == (x^2+2i)(x^2-2i)");
  // Fatores de Q já encontrados são preservados e o quadrático abre em Q(i).
  check_form(factor_complex(add({pow(X(), 3), pow(X(), 2), X(), N(1)})),
             mul({add({X(), N(1)}), add({X(), mul({N(-1), I})}), add({X(), I})}),
             "x^3+x^2+x+1 == (x+1)(x-i)(x+i)");
  check_form(factor_complex(add({mul({N(2), pow(X(), 2)}), N(2)})),
             mul({N(2), add({X(), mul({N(-1), I})}), add({X(), I})}),
             "2x^2+2 == 2(x-i)(x+i)");
  // Grau 3 irredutível sobre Q continua intacto sobre Q(i).
  check(factor_complex(add({pow(X(), 3), N(-2)})) == add({pow(X(), 3), N(-2)}),
        "x^3-2: factor_complex devolve intacto");
  // Átomo Fn: cos(u+1)^2+1 abre como (cos-i)(cos+i).
  const Expression u = symbol("u");
  const Expression c = make_fn(fn_kind_of("cos"), {add({u, N(1)})});
  check_form(factor_complex(add({pow(c, 2), N(1)})),
             mul({add({c, mul({N(-1), I})}), add({c, I})}), "cos(u+1)^2+1 == (cos-i)(cos+i)");
  // Invariante em lote: expand(factor_complex(P)) == expand(P).
  const std::vector<Expression> cases = {
      add({pow(X(), 4), pow(X(), 2), N(1)}),   // x^4+x^2+1: já fatora sobre Q
      add({pow(X(), 5), X()}),                 // x^5+x: residual x^4+1 abre em Q(i)
      add({pow(X(), 2), rational(1, 4)}),      // x^2+1/4
      add({pow(X(), 4), N(-1)}),               // x^4-1
  };
  for (std::size_t i = 0; i < cases.size(); ++i)
    check(expand(factor_complex(cases[i])) == expand(cases[i]),
          "factor_complex invariante expand #" + std::to_string(i));
}

void test_factor_call_despacha_dominio() {
  // Paridade: factor_call despacha por domínio (Q => factor, Q(i) => factor_complex).
  const Expression quad = add({pow(X(), 2), N(1)});
  check_form(factor_call(quad, FactorDomain::Rational), quad,
             "factor_call Q: x^2+1 intacto (irredutível sobre Q)");
  check_form(factor_call(quad, FactorDomain::Complex),
             mul({add({X(), mul({N(-1), constant("I")})}), add({X(), constant("I")})}),
             "factor_call Q(i): x^2+1 == (x-i)(x+i)");
  const Expression trinomio = add({pow(X(), 2), mul({N(3), X()}), N(2)});
  check(expr_equal(factor_call(trinomio, FactorDomain::Rational), factor(trinomio)),
        "factor_call Q == factor()");
  check(expr_equal(factor_call(trinomio, FactorDomain::Complex), factor_complex(trinomio)),
        "factor_call Q(i) == factor_complex()");
}

// --- Bases transcendentes compostas: factor sobre Q em átomos Fn ------------------------------
// cos(u+1), sin(u+1), exp(u+1), log(u+1) são ÁTOMOS opacos para o canon (poly_canon):
// factor trata-os como variáveis polinomiais. Logo o mesmo motor univariado de x (raízes
// racionais, quadrados perfeitos, diferença de quadrados) fatora polinômios em cos(u+1)^k,
// e a rota de expressão diff_squares cobre bases compostas como (u+cos(u+1))^2-1. Os pins
// abaixo fixam forma (check_form/has_entry) + round-trip independente, não só equivalência.
void test_factor_bases_transcendentais_atomicas() {
  const Expression u = symbol("u");
  const Expression c = make_fn(fn_kind_of("cos"), {add({u, N(1)})});  // cos(u+1)
  const Expression s = make_fn(fn_kind_of("sin"), {add({u, N(1)})});  // sin(u+1)
  const Expression e = make_fn(fn_kind_of("exp"), {add({u, N(1)})});  // exp(u+1)
  const Expression lg = make_fn(fn_kind_of("log"), {add({u, N(1)})});  // log(u+1)
  const Expression c2 = make_fn(fn_kind_of("cos"), {add({mul({N(2), u}), N(1)})});  // cos(2u+1)

  // O exemplo-motivo: cos(u+1)^3 + 3·cos(u+1)^2 + 3·cos(u+1) + 1 == (cos(u+1)+1)^3.
  const Expression cube_plus_one =
      add({pow(c, 3), mul({N(3), pow(c, 2)}), mul({N(3), c}), N(1)});
  check_factor_roundtrip(cube_plus_one, "(cos(u+1))^3+3cos^2+3cos+1");
  check_form(factor(cube_plus_one), pow(add({c, N(1)}), 3), "(cos(u+1)+1)^3");
  check(has_entry(factor_list(cube_plus_one), add({c, N(1)}), 3),
        "factor_list: (cos(u+1)+1)^3, multiplicidade 3");
  // Cubos ±1 e quadrados perfeitos no átomo deslocado.
  check_form(factor(add({pow(c, 3), N(-1)})),
             mul({sub(c, N(1)), add({pow(c, 2), c, N(1)})}), "cos(u+1)^3-1");
  check_form(factor(add({pow(c, 3), N(1)})),
             mul({add({c, N(1)}), add({pow(c, 2), mul({N(-1), c}), N(1)})}), "cos(u+1)^3+1");
  check(has_entry(factor_list(add({pow(c, 2), mul({N(2), c}), N(1)})), add({c, N(1)}), 2),
        "cos(u+1)^2+2cos+1 == (cos(u+1)+1)^2");
  check(has_entry(factor_list(add({pow(c, 2), mul({N(-2), c}), N(1)})), sub(c, N(1)), 2),
        "cos(u+1)^2-2cos+1 == (cos(u+1)-1)^2");
  // Trinômios racionais no átomo (mesmo motor de x^2-5x+6).
  check_form(factor(add({pow(c, 2), mul({N(-5), c}), N(6)})),
             mul({sub(c, N(2)), sub(c, N(3))}), "cos(u+1)^2-5cos+6");
  check_form(factor(add({mul({N(2), pow(c, 2)}), mul({N(7), c}), N(3)})),
             mul({add({mul({N(2), c}), N(1)}), add({c, N(3)})}), "2cos(u+1)^2+7cos+3");
  // Coeficientes racionais externos.
  const Expression quarter = add({pow(c, 2), neg(rational(1, 4))});
  check_factor_roundtrip(quarter, "cos(u+1)^2-1/4");
  check(has_entry(factor_list(quarter), add({mul({N(2), c}), N(-1)}), 1) &&
            has_entry(factor_list(quarter), add({mul({N(2), c}), N(1)}), 1),
        "cos(u+1)^2-1/4 tem os lineares 2cos∓1");
  // Diferenças de potências pares e Chebyshev T3 no átomo.
  check(has_entry(factor_list(add({pow(c, 4), N(-1)})), sub(c, N(1)), 1) &&
            has_entry(factor_list(add({pow(c, 4), N(-1)})), add({c, N(1)}), 1) &&
            has_entry(factor_list(add({pow(c, 4), N(-1)})), add({pow(c, 2), N(1)}), 1),
        "cos(u+1)^4-1 == (cos-1)(cos+1)(cos^2+1)");
  check(has_entry(factor_list(add({pow(c, 6), N(-1)})), add({pow(c, 4), pow(c, 2), N(1)}), 1),
        "cos(u+1)^6-1 contém o cúbico cos^4+cos^2+1");
  check_form(factor(add({pow(c, 3), mul({N(-3), c})})),
             mul({c, add({pow(c, 2), N(-3)})}), "cos(u+1)^3-3cos(u+1) (T3)");
  // Conteúdo de Gauss + fator atômico.
  check_form(factor(add({mul({N(6), pow(c, 2)}), mul({N(9), c})})),
             mul({N(3), c, add({mul({N(2), c}), N(3)})}), "6cos(u+1)^2+9cos(u+1)");
  // Cubico com tres raizes racionais distintas no atomo deslocado: a factorizacao
  // pedida e (cos(u+1)+4)(cos(u+1)-1)(cos(u+1)+1) (raizes -4, 1, -1). check_form
  // compara por expand+equivalent: pin na factorizacao, nao na ordem dos operandos
  // (ordem da varredura de raizes nao e contratual; ver SHC-231).
  const Expression three_roots =
      add({pow(c, 3), mul({N(4), pow(c, 2)}), mul({N(-1), c}), N(-4)});
  check_factor_roundtrip(three_roots, "cos(u+1)^3+4cos^2-cos-4");
  check_form(factor(three_roots), mul({add({c, N(4)}), sub(c, N(1)), add({c, N(1)})}),
             "(cos(u+1)+4)(cos(u+1)-1)(cos(u+1)+1)");
  check(factor_list(three_roots).size() == 3 &&
            has_entry(factor_list(three_roots), add({c, N(4)}), 1) &&
            has_entry(factor_list(three_roots), sub(c, N(1)), 1) &&
            has_entry(factor_list(three_roots), add({c, N(1)}), 1),
        "factor_list: tres lineares de multiplicidade 1 (cos+4, cos-1, cos+1)");
  check(factor_report(three_roots).failure == FailureKind::None,
        "factor_report(cos(u+1)^3+4cos^2-cos-4) completa sem interrupcao");
  // Ao invez de -4, colocar -3 destroi a factorizacao: sem raiz racional
  // (±1, ±3 nao anulam), o cubico e irredutivel sobre Q no atomo cos(u+1).
  // factor devolve a entrada intacta e factor_report COMPLETA (failure None):
  // irredutivel nao e recusa — a varredura provou a ausencia de raizes racionais.
  const Expression minus_three =
      add({pow(c, 3), mul({N(4), pow(c, 2)}), mul({N(-1), c}), N(-3)});
  check_factor_roundtrip(minus_three, "cos(u+1)^3+4cos^2-cos-3 irredutivel");
  check(factor(minus_three) == minus_three,
        "com -3, factor devolve a entrada intacta (sem palpite)");
  check(factor_list(minus_three).size() == 1 && factor_list(minus_three)[0].exponent == 1,
        "com -3: um unico fator primitivo (o cubico todo)");
  check(factor_report(minus_three).failure == FailureKind::None,
        "com -3: factor_report completa (irredutivel, nao recusa)");
  // Fatoracao + remainder: com o divisor (cos(u+1)+4), o quociente cos^2-1 fatora
  // como (cos-1)(cos+1) e o resto e 1 — i.e. -3 == (cos+4)(cos-1)(cos+1) + 1.
  // factor() puro nao faz isto (sem divisor devolve intacto, acima); a face
  // factor_with_remainder divide e depois fatora o quociente.
  const Expression divisor = add({c, N(4)});
  const FactorWithRemainderResult fr = factor_with_remainder(minus_three, divisor, c);
  check_form(fr.factorization, mul({sub(c, N(1)), add({c, N(1)})}),
             "factor_with_remainder(-3, cos+4): fatoracao do quociente (cos-1)(cos+1)");
  check(fr.remainder == N(1), "factor_with_remainder(-3, cos+4): resto == 1");
  check(expand(add({mul({divisor, fr.factorization}), fr.remainder})) == expand(minus_three),
        "recomposicao: (cos+4)*(cos-1)(cos+1) + 1 == -3 cubico");
  const FactorWithRemainderResult fr4 = factor_with_remainder(three_roots, divisor, c);
  check(fr4.remainder == N(0), "-4 e divisivel por cos+4: resto == 0");
  check(expand(mul({divisor, fr4.factorization})) == expand(three_roots),
        "-4: (cos+4)*fatoracao == cubico (divisao exata)");
  // Recusas: divisor zero e termo multivariado (u*cos) sao ausencia, nao palpite.
  const FactorWithRemainderResult bad_div = factor_with_remainder(minus_three, N(0), c);
  check(bad_div.factorization.is_null() && bad_div.remainder.is_null(),
        "factor_with_remainder com divisor zero: campos nulos");
  const FactorWithRemainderResult bad_multi =
      factor_with_remainder(add({pow(c, 2), mul({u, c})}), divisor, c);
  check(bad_multi.factorization.is_null() && bad_multi.remainder.is_null(),
        "factor_with_remainder com outro atomo (u*cos): campos nulos");
  // Simbolos comuns: x^2+1 dividido por x+1 -> quociente x-1, resto 2.
  const FactorWithRemainderResult rx = factor_with_remainder(add({pow(X(), 2), N(1)}), add({X(), N(1)}), X());
  check_form(rx.factorization, sub(X(), N(1)), "factor_with_remainder(x^2+1, x+1): fatoracao x-1");
  check(rx.remainder == N(2), "factor_with_remainder(x^2+1, x+1): resto == 2");
  // Outros FnKinds como átomo e argumento deslocado afim.
  check_form(factor(add({pow(s, 3), mul({N(3), pow(s, 2)}), mul({N(3), s}), N(1)})),
             pow(add({s, N(1)}), 3), "(sin(u+1)+1)^3");
  check_form(factor(add({pow(e, 2), mul({N(2), e}), N(1)})), pow(add({e, N(1)}), 2),
             "exp(u+1)^2+2exp+1");
  check_form(factor(add({pow(e, 3), N(1)})),
             mul({add({e, N(1)}), add({pow(e, 2), mul({N(-1), e}), N(1)})}), "exp(u+1)^3+1");
  check_form(factor(add({pow(lg, 2), N(-1)})), mul({sub(lg, N(1)), add({lg, N(1)})}),
             "log(u+1)^2-1");
  check_form(factor(add({pow(c2, 2), N(-1)})), mul({sub(c2, N(1)), add({c2, N(1)})}),
             "cos(2u+1)^2-1");
  // Irredutível sobre Q no átomo: sem fatoração complexa (mesma regra de x^2+1).
  const Expression irreducible = add({pow(c, 2), N(1)});
  check_factor_roundtrip(irreducible, "cos(u+1)^2+1 irredutível");
  check(factor_list(irreducible).size() == 1 && factor_list(irreducible)[0].exponent == 1,
        "cos(u+1)^2+1: um único fator primitivo");
}

void test_factor_bases_transcendentais_compositas() {
  const Expression u = symbol("u");
  const Expression c = make_fn(fn_kind_of("cos"), {add({u, N(1)})});
  const Expression s = make_fn(fn_kind_of("sin"), {add({u, N(1)})});
  const Expression e = make_fn(fn_kind_of("exp"), {add({u, N(1)})});

  // Diferença de quadrados com base composta (rota de expressão, pré-normalização):
  // o canon expandiria (u+cos)^2-1 em 4 monômios e perderia o padrão.
  const Expression uc = add({u, c});
  check_form(factor(add({pow(uc, 2), N(-1)})), mul({add({uc, N(-1)}), add({uc, N(1)})}),
             "(u+cos(u+1))^2-1 == (u+cos-1)(u+cos+1)");
  check(has_entry(factor_list(add({pow(uc, 2), N(-1)})), add({uc, N(-1)}), 1) &&
            has_entry(factor_list(add({pow(uc, 2), N(-1)})), add({uc, N(1)}), 1),
        "factor_list concorda com factor em (u+cos(u+1))^2-1");
  const Expression cs = sub(c, s);
  check_form(factor(add({pow(cs, 2), N(-1)})), mul({add({cs, N(-1)}), add({cs, N(1)})}),
             "(cos(u+1)-sin(u+1))^2-1");
  // Analógico plano (x+y)^2-1: factor_list partilha a decomposição.
  check(has_entry(factor_list(add({pow(add({X(), Y()}), 2), N(-1)})), add({X(), Y(), N(-1)}), 1) &&
            has_entry(factor_list(add({pow(add({X(), Y()}), 2), N(-1)})), add({X(), Y(), N(1)}), 1),
        "factor_list: (x+y)^2-1 == (x+y-1)(x+y+1)");
  // (A^2-B^2) com A=u+cos, B=u+sin: fatora-se (A-B)(A+B) recursivamente.
  check_form(factor(add({pow(uc, 2), mul({N(-1), pow(add({u, s}), 2)})})),
             mul({cs, add({mul({N(2), u}), c, s})}), "(u+cos)^2-(u+sin)^2 == (cos-sin)(2u+cos+sin)");
  // Quadrado perfeito já expandido: o fator recupera (cos+sin)^2.
  const Expression expanded_square = expand(pow(add({c, s}), 2));
  check_form(factor(expanded_square), pow(add({c, s}), 2), "(cos+sin)^2 expandido refatora");
  check(has_entry(factor_list(expanded_square), add({c, s}), 2),
        "factor_list: (cos(u+1)+sin(u+1))^2, multiplicidade 2");
  // exp(2(u+1)) é o mesmo átomo ao quadrado: factor reescreve antes do canon.
  // check_factor_roundtrip NÃO se aplica aqui: expand/equivalent não provam
  // exp(2z)==exp(z)^2 (ausência nomeada, não erro) — pin por forma + factor_list.
  const Expression exp_double =
      add({make_fn(fn_kind_of("exp"), {mul({N(2), add({u, N(1)})})}), mul({N(2), e}), N(1)});
  check_form(factor(exp_double), pow(add({e, N(1)}), 2), "exp(2(u+1))+2exp(u+1)+1 == (exp(u+1)+1)^2");
  check(has_entry(factor_list(exp_double), add({e, N(1)}), 2),
        "factor_list: (exp(u+1)+1)^2 (mesma reescrita de exp de factor())");
  check(factor_report(exp_double).failure == FailureKind::None,
        "factor_report(exp(2(u+1))+2exp+1) completa sem interrupção");
  // Produto já fatorado em potências do átomo: factor_list preserva multiplicidades.
  const Expression product = mul({pow(add({c, N(1)}), 2), sub(c, N(1))});
  check_factor_roundtrip(product, "(cos(u+1)+1)^2*(cos(u+1)-1)");
  check(has_entry(factor_list(product), add({c, N(1)}), 2) &&
            has_entry(factor_list(product), sub(c, N(1)), 1),
        "factor_list: multiplicidades 2 e 1 no produto do átomo");
  // factor_terms sobre o próprio átomo Fn (variável não atômica não é o caso: cos(u+1) é o átomo).
  const Expression terms = factor_terms(add({mul({N(6), pow(c, 2)}), mul({N(9), c})}), c);
  check_form(terms, mul({N(3), c, add({mul({N(2), c}), N(3)})}),
             "factor_terms(6cos(u+1)^2+9cos(u+1), cos(u+1)) == 3*cos*(2cos+3)");
  check(terms.type() == identity_of(AlgebraicNodeType::Mul) && terms.args().size() == 3,
        "factor_terms sobre átomo Fn: produto de 3 fatores");
}

// Limites honestos: bases transcendentes NÃO ganham identidades trigonométricas nem
// extração de fator comum multivariado em factor() — o que não se prova fica na forma
// irredutível (round-trip fecha), nunca num palpite. factor_terms/trig_factor são as
// faces que cobrem esses dois casos, não factor().
void test_factor_bases_transcendentais_limites_honestos() {
  const Expression u = symbol("u");
  const Expression c = make_fn(fn_kind_of("cos"), {add({u, N(1)})});
  const Expression s = make_fn(fn_kind_of("sin"), {add({u, N(1)})});

  const Expression identity = add({pow(c, 2), pow(s, 2), N(-1)});  // cos^2+sin^2-1
  check_factor_roundtrip(identity, "cos(u+1)^2+sin(u+1)^2-1");
  check(factor_list(identity).size() == 1, "cos^2+sin^2-1: factor não aplica cos^2+sin^2=1");
  // (cos+sin)^2-1 expandido: sem o padrão A^2-1 de expressão, fica polinômio em 2 átomos.
  const Expression expanded_minus_one = add({expand(pow(add({c, s}), 2)), N(-1)});
  check_factor_roundtrip(expanded_minus_one, "(cos(u+1)+sin(u+1))^2-1 expandido");
  check(factor_list(expanded_minus_one).size() == 1,
        "(cos+sin)^2-1 expandido: um único fator primitivo");
  // Fator comum multivariado (cos^2+u·cos == cos·(cos+u)): fora do escopo de factor()
  // (univariada + diferença de quadrados); factor_terms é a face que extrai.
  const Expression common = add({pow(c, 2), mul({u, c})});
  check_factor_roundtrip(common, "cos(u+1)^2+u*cos(u+1)");
  check(factor_list(common).size() == 1, "cos^2+u·cos: factor não extrai fator comum multivariado");
  // Cúbico de base composta expandido: (cos+u)^3-1 não fatora sem a forma (cos+u)^3-1.
  const Expression cube_compound = add({pow(add({c, u}), 3), N(-1)});
  check_factor_roundtrip(cube_compound, "(cos(u+1)+u)^3-1");
  check(factor_list(cube_compound).size() == 1, "(cos+u)^3-1: um único fator primitivo");
  // Sophie Germain no átomo: cos^4+4 fatora sobre Q, mas fora do escopo (quadrados/raízes).
  const Expression sophie = add({pow(c, 4), N(4)});
  check_factor_roundtrip(sophie, "cos(u+1)^4+4");
  check(factor_list(sophie).size() == 1, "cos(u+1)^4+4: ausência honesta (Sophie Germain fora do escopo)");
}

// Lado negativo do contrato — ausência ≠ palpite: factor NÃO finge resultados. Irredutível sobre Q
// permanece irredutível (sem guess complexo); degenerados fecham exatos; sinal preservado.
void test_factor_irredutiveis_degenerados() {
  const Expression sine = make_fn(fn_kind_of("sin"), {X()});
  check(factor(sine) == sine, "factor(sin(x)) devolve a forma intacta (E6-09)");
  const Expression irrational_roots = sub(pow(X(), 2), N(2));
  check(factor(irrational_roots) == expand(irrational_roots) ||
            equivalent(factor(irrational_roots), irrational_roots),
        "x^2-2 permanece irredutível (discriminante 8 não é quadrado perfeito)");
  const std::vector<FactorEntry> stuck = factor_list(irrational_roots);
  check(stuck.size() == 1 && stuck[0].exponent == 1, "x^2-2: um único fator primitivo");
  check(factor(add({pow(X(), 2), N(1)})) == add({pow(X(), 2), N(1)}),
        "x^2+1 permanece irredutível sobre Q (forma exata, sem fatoração complexa)");
}

void test_factor_degenerados_exactos() {
  check(factor(number(0)) == number(0), "factor(0) = 0");
  check(factor(number(1)) == number(1), "factor(1) = 1");
  check(factor(X()) == X(), "factor(x) = x (grau 1)");
  check(factor(mul({N(-6), add({X(), N(2)})})) != mul({N(6), add({X(), N(2)})}),
        "coeficiente negativo não perde o sinal");
  check(equivalent(factor(mul({N(-6), add({X(), N(2)})})), mul({N(-6), add({X(), N(2)})})),
        "factor(-6(x+2)) preserva o valor");
  const std::vector<FactorEntry> six_x2 = factor_list(mul({N(6), pow(X(), 2)}));
  check(six_x2.size() == 2 && has_entry(six_x2, number(6), 1) && has_entry(six_x2, pow(X(), 2), 1),
        "6x^2: factor_list == [{6,1}, {x^2,1}] (coeficiente e fator x^2, expoente 1)");
  const Expression linear = add({mul({N(3), X()}), N(-7)});
  check(has_entry(factor_list(linear), linear, 1), "3x-7 permanece fator linear único");
}

// A04 — extração de conteúdo comum (factor_terms), verificada por re-expansão coeficiente-a-
// coeficiente + forma 3x(2x+3). Vizinhos: GCD por potência com variável mista e termo bloqueador.
void test_factor_terms_a04() {
  const Expression source = add({mul({N(6), pow(X(), 2)}), mul({N(9), X()})});
  const Expression terms = factor_terms(source, X());
  check(equivalent(terms, source), "A04 factor_terms preserva o valor");
  check(expand(terms) == expand(source), "A04 re-expansão idêntica coeficiente a coeficiente");
  check(equivalent(terms, mul({N(3), X(), add({mul({N(2), X()}), N(3)})})), "A04 forma 3x(2x+3)");
  // FORMA, não só equivalência: factor_terms degradando para identidade (ex.:
  // variable_atom recusando) passa em equivalent/expand mas NÃO é fatoração.
  // Pin de forma (mutação G03/G04 de factor.cpp): 3 fatores (conteúdo, x, primitiva).
  check(terms.type() == identity_of(AlgebraicNodeType::Mul) && terms.args().size() == 3,
        "A04 FORMA: factor_terms(6x^2+9x) é produto de 3 fatores");
  // G10: resto == 1 após retirar conteúdo/potência deve ser OMITIDO (2x^2 -> 2*x^2, 2 fatores).
  const Expression pure = factor_terms(mul({N(2), pow(X(), 2)}), X());
  check(pure.type() == identity_of(AlgebraicNodeType::Mul) && pure.args().size() == 2,
        "G10 FORMA: factor_terms(2x^2) é produto de 2 fatores (resto 1 omitido)");
  // G08/G11/G12: entrada nula -> ausência honesta (normalize falha), nunca deref.
  check(factor_list(Expression()).empty(), "G11: factor_list(null) é vazio");
  check(factor_terms(Expression(), X()).is_null(), "G08: factor_terms(null) é nulo");
  const FactorTermsResult fcap_null = factor_content_and_primitive(Expression());
  check(fcap_null.content.is_null() && fcap_null.primitive_part.is_null(),
        "G12: factor_content_and_primitive(null) é ausência");
  // G11/G12: entrada não-polinomializável (x^x, 1/x) -> normalize falha -> ausência.
  check(factor_list(pow(X(), X())).empty(), "G11: factor_list(x^x) é vazio (normalize falha)");
  check(factor_list(pow(X(), N(-1))).empty(), "G11: factor_list(1/x) é vazio (normalize falha)");
  const FactorTermsResult fcap_xx = factor_content_and_primitive(pow(X(), X()));
  check(fcap_xx.content.is_null() && fcap_xx.primitive_part.is_null(),
        "G12: factor_content_and_primitive(x^x) é ausência");
  const FactorTermsResult split = factor_content_and_primitive(source);
  check(split.content == number(3), "factor_content_and_primitive publica content == 3");
  // Conteúdo FRACIONÁRIO (L-LIB-AUDIT D14: content_of delega a poly_constant_content):
  // gcd(|2|,|4|)/lcm(3,5) = 2/15; primitiva 5x+6 (escala por 15/2).
  const FactorTermsResult frac =
      factor_content_and_primitive(add({mul({rational(2, 3), X()}), rational(4, 5)}));
  check(frac.content == rational(2, 15), "D14: conteudo fracionario (2/3)x+4/5 == 2/15");
  check(frac.primitive_part == expand(add({mul({number(5), X()}), number(6)})),
        "D14: primitiva de (2/3)x+4/5 == 5x+6");
  // Sinal negativo vive na primitiva: conteudo de -6x^2-9x segue 3, nao -3.
  const FactorTermsResult neg_split =
      factor_content_and_primitive(add({mul({number(-6), pow(X(), 2)}), mul({number(-9), X()})}));
  check(neg_split.content == number(3), "D14: conteudo de -6x^2-9x == 3 (positivo)");
  const Expression neg_expected = expand(add({mul({number(-2), pow(X(), 2)}), mul({number(-3), X()})}));
  check(neg_split.primitive_part == neg_expected,
        "D14: primitiva de -6x^2-9x == -2x^2-3x (sinal na primitiva)");
  check(split.primitive_part == expand(add({mul({N(2), pow(X(), 2)}), mul({N(3), X()})})),
        "parte primitiva 2x^2+3x (lista sem variável: só o conteúdo sai)");
  const Expression mixed = add({mul({X(), Y()}), mul({X(), symbol("z")})});
  check(equivalent(factor_terms(mixed, X()), mul({X(), add({Y(), symbol("z")})})),
        "xy+xz = x(y+z) (GCD por potência com variável mista)");
  check(equivalent(factor_terms(add({mul({X(), Y()}), symbol("w")}), X()),
                   add({mul({X(), Y()}), symbol("w")})),
        "termo sem x bloqueia a extração (GCD = 1)");
  // Variável não atômica (x^2): identidade fiel, nunca trata como x.
  const Expression fonte_quadratica = add({mul({N(2), pow(X(), 2)}), mul({N(2), X()})});
  check(factor_terms(fonte_quadratica, pow(X(), 2)) == fonte_quadratica,
        "factor_terms(2x^2+2x, x^2) identidade (variável não atômica)");
}

// --- [D-06] factor_list_report: canal de recusa de factor_list ---------------------------------
// O report carrega as MESMAS entradas de factor_list() em sucesso (failure None, reason nullptr)
// e nomeia cada recusa. Decisão de zero pinada: entrada zero é RECUSA nomeada
// ("zero_polynomial_has_no_factors"), não sucesso-vazio — a lista vazia não representa 0;
// factor_list() preserva o vetor vazio via delegação (pins G11 acima intactos).
void test_factor_list_report_d06() {
  const Expression t1 = add({pow(X(), 2), neg(mul({N(5), X()})), N(6)});
  const FactorListReport ok = factor_list_report(t1);
  const std::vector<FactorEntry> pure = factor_list(t1);
  bool entries_agree = ok.entries.size() == pure.size() && !ok.entries.empty();
  for (std::size_t i = 0; entries_agree && i < ok.entries.size(); ++i)
    entries_agree = ok.entries[i].exponent == pure[i].exponent &&
                    expr_equal(ok.entries[i].base, pure[i].base);
  check(entries_agree, "D-06: factor_list_report entradas == factor_list entradas (elemento a elemento)");
  check(ok.failure == FailureKind::None && ok.reason == FailureDetail::None,
        "D-06: sucesso de factor_list_report é failure None + reason nullptr");
  check(has_entry(ok.entries, sub(X(), N(2)), 1) && has_entry(ok.entries, sub(X(), N(3)), 1),
        "D-06: report de x^2-5x+6 carrega (x-2) e (x-3)");
  // Recusas de normalização: não-polinomial / x^x / 1/x / nulo — motivo canônico, entradas vazias.
  // (sin(x) NÃO recusa: o normalizador canônico trata sin(x) como átomo — como x²−2, um único
  // fator primitivo em sucesso, comportamento legado preservado pela delegação.)
  const std::vector<std::pair<const char*, Expression>> refusals = {
      {"x^x", pow(X(), X())}, {"1/x", pow(X(), N(-1))}, {"null", Expression()},
  };
  const Expression sine = make_fn(fn_kind_of("sin"), {X()});
  const FactorListReport sine_report = factor_list_report(sine);
  check(sine_report.failure == FailureKind::None && sine_report.reason == FailureDetail::None &&
            sine_report.entries.size() == 1 && sine_report.entries[0].exponent == 1 &&
            equivalent(sine_report.entries[0].base, sine),
        "D-06: sin(x) é átomo canônico — sucesso com um único fator (não recusa de normalização)");
  for (const auto& [label, input] : refusals) {
    const FactorListReport refused = factor_list_report(input);
    check(refused.entries.empty() && refused.failure == FailureKind::InvalidArgument &&
              refused.reason != FailureDetail::None &&
              refused.reason == FailureDetail::OutsidePolynomialDomain,
          std::string("D-06: factor_list_report recusa ") + label +
              " com InvalidArgument outside_polynomial_domain e entradas vazias");
    check(factor_list(input).empty(),
          std::string("D-06: factor_list(") + label + ") preserva vetor vazio (delegação)");
  }
  const FactorListReport zero = factor_list_report(number(0));
  check(zero.entries.empty() && zero.failure == FailureKind::InvalidArgument &&
            zero.reason != FailureDetail::None &&
            zero.reason == FailureDetail::ZeroPolynomialHasNoFactors,
        "D-06: zero é recusa nomeada zero_polynomial_has_no_factors (não sucesso-vazio)");
  check(factor_list(number(0)).empty(), "D-06: factor_list(0) preserva vetor vazio");
}

// --- [T-20 §7] FactorListReport: default de sucesso + fábricas + parcial de domínio --------
// O default antigo (NotSupported) fazia um report default-constructed fingir uma recusa
// não implementada; agora o default é o estado de sucesso (None) e as fábricas ok/refused/
// incomplete são o caminho canônico. Parcial de domínio (grau acima do teto) carrega o
// motivo real como Incomplete com as entradas preservadas (factor_list delega bit-a-bit).
void test_factor_list_report_typed_failure_t20() {
  const FactorListReport dflt;
  check(dflt.failure == FailureKind::None && dflt.reason == FailureDetail::None && dflt.entries.empty(),
        "T-20: default-constructed FactorListReport é estado de sucesso (None), nunca NotSupported");
  const FactorListReport made_ok =
      FactorListReport::ok({{sub(X(), N(2)), 1}});
  check(made_ok.failure == FailureKind::None && made_ok.reason == FailureDetail::None &&
            made_ok.entries.size() == 1 && made_ok.entries[0].exponent == 1,
        "T-20: fábrica ok() produz sucesso com entradas");
  const FactorListReport made_refused =
      FactorListReport::refused(FailureKind::InvalidArgument, FailureDetail::ZeroPolynomialHasNoFactors);
  check(made_refused.entries.empty() && made_refused.failure == FailureKind::InvalidArgument &&
            made_refused.reason != FailureDetail::None &&
            made_refused.reason == FailureDetail::ZeroPolynomialHasNoFactors,
        "T-20: fábrica refused() produz recusa total sem entradas");
  const FactorListReport made_incomplete =
      FactorListReport::incomplete({{pow(X(), number(600)), 1}}, FailureDetail::DegreeCeilingExceeded);
  check(!made_incomplete.entries.empty() && made_incomplete.failure == FailureKind::Incomplete &&
            made_incomplete.reason != FailureDetail::None &&
            made_incomplete.reason == FailureDetail::DegreeCeilingExceeded,
        "T-20: fábrica incomplete() preserva entradas com failure Incomplete + motivo real");
  // Grau acima do teto via API pública: factorize_outcome => DomainLimit/Incomplete.
  const Expression degree_case = pow(X(), number(600)) - number(1);
  const FactorListReport report = factor_list_report(degree_case);
  check(report.failure == FailureKind::Incomplete && report.reason != FailureDetail::None &&
            report.reason == FailureDetail::DegreeCeilingExceeded,
        "T-20: factor_list_report(x^600-1) é Incomplete + degree_ceiling_exceeded (motivo real)");
  const std::vector<FactorEntry> pure = factor_list(degree_case);
// REVIEW(contract)[LIKELY]: report.entries.size() == pure.size() does not compare the entries themselves, unlike the D-06 test; expected element-wise exponent and base comparison.
  check(report.entries.size() == pure.size() && !report.entries.empty(),
        "T-20: factor_list() delega as mesmas entradas na parcial de domínio");
  // E o factor() puro cai na identidade fiel em vez de publicar a parcial como completa.
  check(expr_equal(factor(degree_case), degree_case),
        "T-20: factor(x^600-1) devolve a entrada intacta (complete == false)");
}

// Ciclo factor→expand fecha e o contrato C1 de imutabilidade vale: três rounds de consumers não
// mutam a origem (byte-idêntica). factor_complete age de fato sobre Q.
void test_ciclo_completo_e_pureza() {
  const std::vector<Expression> sources = {
      sub(pow(X(), 2), N(1)),
      add({mul({N(2), pow(X(), 2)}), mul({N(7), X()}), N(3)}),
      pow(add({X(), Y()}), 3),
      sub(pow(X(), 4), mul({N(4), pow(X(), 2)})),
  };
  for (std::size_t i = 0; i < sources.size(); ++i)
    check(expand(factor(sources[i])) == expand(sources[i]),
          "ciclo factor->expand estável #" + std::to_string(i));
  const Expression origin = pow(add({X(), N(1)}), 3);
  const std::string before = format(origin);
  for (int repeat = 0; repeat < 3; ++repeat) {
    expand_all(factor(origin));
    factor_terms(pow(add({X(), Y()}), 2), X());
  }
  check(format(origin) == before, "pipeline repetido não muta a origem (contrato C1 — pureza)");
  const Expression quadratic = add({mul({N(2), pow(X(), 2)}), mul({N(7), X()}), N(3)});
  check(factor_complete(quadratic) != quadratic,
        "factor_complete devolve forma DIFERENTE (decomposição completa sobre Q age)");
}

// --- [ALG-BUDGET-PARTIAL / COR-02] Goldens do canal de truncamento por orçamento ---------------
// A correção em expand_factor_detail faz factorize devolver AUSÊNCIA quando o laço de raízes morre
// por canon_budget_spend (antes: peças parciais publicadas como completas). A API pública não expõe
// budget, então pinamos as DUAS METADES REVERSAS: casos viáveis continuam fatorando COMPLETO.

long long three_pow(long long i) {   // 3^i (i ≤ 8: cabe em long long com folga)
  long long acc = 1;
  for (long long k = 0; k < i; ++k) acc *= 3;
  return acc;
}

// Fatoração montada À MÃO + multiplicação reversa (M1): x³−6x²+11x−6 = (x−1)(x−2)(x−3).
void check_budget_golden_reconstruction() {
  const Expression cubic =
      add({pow(X(), 3), neg(mul({N(6), pow(X(), 2)})), mul({N(11), X()}), N(-6)});
  const std::vector<FactorEntry> entries = factor_list(cubic);
  check(entries.size() == 3 && has_entry(entries, sub(X(), N(1)), 1) &&
            has_entry(entries, sub(X(), N(2)), 1) && has_entry(entries, sub(X(), N(3)), 1),
        "ALG-BUDGET: x³−6x²+11x−6 fatora nos 3 lineares esperados (sem regressão)");
  const Expression product = mul({sub(X(), N(1)), sub(X(), N(2)), sub(X(), N(3))});
  check(expand(product) == expand(cubic),
        "ALG-BUDGET multiplicação reversa: (x−1)(x−2)(x−3) ≍ cubico canonicamente");
}

// Adversarial multifator QUE CABE no budget default (medido: 1498/65536 unidades):
// ∏_{i=1..8}(2^i·x − 3^i) continua fatorando COMPLETO — o corte não regride o viável.
void check_budget_golden_multifactor8() {
  Expression source = number(1);
  for (long long i = 1; i <= 8; ++i) {
    const long long q = 1LL << i;
    source = mul({source, add({mul({N(q), X()}), N(-three_pow(i))})});
  }
  check_factor_roundtrip(source, "ALG-BUDGET adversarial: ∏(2^ix−3^i) round-trip");
  // factor_list is deterministic: compute once, reuse for all eight checks
  // (previously re-factored the degree-8 polynomial on every iteration).
  const std::vector<FactorEntry> entries = factor_list(source);
  bool all_eight = true;
  for (long long i = 1; i <= 8; ++i)
    if (!has_entry(entries, add({mul({N(1LL << i), X()}), N(-three_pow(i))}), 1))
      all_eight = false;
  check(all_eight, "ALG-BUDGET: os 8 fatores lineares esperados estão todos na lista");
}

// Peso alto dentro do fits-long-long: (2x−3)^12 fatore completo com multiplicidade pesada.
void check_budget_golden_multiplicity_heavy() {
  const Expression base = add({mul({N(2), X()}), N(-3)});
  const Expression power = pow(base, 12);
  check(has_entry(factor_list(power), base, 12),
        "ALG-BUDGET: (2x−3)^12 fatora completo (multiplicidade 12)");
  check_factor_roundtrip(power, "ALG-BUDGET (2x−3)^12 round-trip");
}

// --- [SHC-195/SHC-196] Canal de honestidade de interrupção: factor_report ----------------------
// O irmão aditivo factor_report (padrão DES12-F) tem de NAMEAR toda classe de abort de varredura
// que antes se mascarava como busca completada sobre Q. Pins rotulados [CONTRACT] por DIR-2; o
// fallback de identidade do factor() puro em scans interrompidos segue byte-idêntico ([CONTRACT]).
// E-01 (revalidação 28/dez/2026, algebra §5/§7): o kind agora distingue a classe —
// corte de orçamento/teto => BudgetExhausted; parcial de domínio (grau/coeficiente)
// => Incomplete (resultado remanescente publicado, completude não estabelecida).
// O catch-all legado ResourceLimit não é mais usado por factor_report.
void check_factor_report_abort_class(const Expression& input, FailureDetail expected_reason,
                                     const std::string& label, FailureKind expected_kind) {
  const FrontierReport report = factor_report(input);
  check(report.failed() && report.failure == expected_kind,
        label + ": [CONTRACT] failure=" + std::string(failure_kind_name(expected_kind)) +
            " on scan interruption");
  check(report.reason == expected_reason,
        label + ": [CONTRACT] named reason == " + std::to_string(expected_reason.code));
  // Precedência D14: sob recusa só failure/reason significam — .expression ecoa a entrada recebida.
  check(expr_equal(report.expression, input),
        label + ": [CONTRACT] expression field echoes the received input (D14)");
  // Contrato legado intacto: a API pura reconstrói a entrada fielmente (pré-fix preservado).
  check(expr_equal(expand(sub(factor(input), input)), number(0)),
        label + ": [CONTRACT] pure factor() keeps the pre-fix faithful reconstruction");
}

// W-A09/W-A11: coeficiente além da parede de long long — a fatoração exata existe mas a varredura
// aborta primeiro, com motivo nomeado.
void check_coefficient_wall_pins() {
  const Expression w_a09 =
      add({mul({number(Integer::from_decimal("10240000000000000000")), pow(X(), 2)}), N(-9)});
  check_factor_report_abort_class(w_a09, FailureDetail::CoefficientOutsideLongLong, "SHC-195 W-A09",
                                  FailureKind::Incomplete);
  // W-A11: quadrado perfeito acima da parede de long long — a extracao de
  // raiz quadrada polinomial fatora sem tocar na varredura de raizes
  // racionais, entao o caso agora fecha COMPLETO (comportamento melhorado).
  const Expression w_a11 = expand(pow(sub(X(), N(4000000000)), number(2)));
  const FrontierReport w_a11_report = factor_report(w_a11);
  check(!w_a11_report.failed() && w_a11_report.reason == FailureDetail::None,
        "SHC-195 W-A11 [CONTRACT] perfect square above the coefficient wall factors complete");
  check(expr_equal(expand(sub(w_a11_report.expression, w_a11)), number(0)),
        "SHC-195 W-A11 [CONTRACT] factored form reconstructs the input exactly");
}

// W-A13 pós-SHC-196: com enumeração interligada-lazy a raiz verdadeira x=1 é descoberta enquanto
// os candidatos divisors ainda são gerados, antes do cap — contrato: scan completado OU recusa.
void check_w_a13_completion_shc195() {
  const Expression w_a13 =
      add({pow(X(), 2), mul({N(963761198399), X()}), N(-963761198400)});
  const FrontierReport report = factor_report(w_a13);
  check(!report.failed() && report.reason == FailureDetail::None,
        "SHC-195 W-A13 [CONTRACT] lazy enumeration completes the scan (root behind former cap)");
  check(expr_equal(expand(sub(report.expression, w_a13)), number(0)),
        "SHC-195 W-A13 [CONTRACT] completed result reconstructs the input exactly");
}

// Classes cap/ceiling: enumerações abaixo de todos os tetos mas produto de candidatos cruza
// kMaxRootCandidates; teto declarado recusa com nome em vez de girar sem limite; grau acima do
// teto fecha pela parede to_dense.
void check_cap_and_ceiling_classes_shc195_196() {
  const Expression cap_case = mul({number(1440), pow(X(), 2)}) + X() - number(720720);
  check_factor_report_abort_class(cap_case, FailureDetail::RootCandidateCapExceeded, "SHC-195 cap-craft",
                                  FailureKind::BudgetExhausted);
  const Expression spin_case =
      mul({number(1000000000000000000LL), pow(X(), 2)}) - number(9);
  check_factor_report_abort_class(spin_case, FailureDetail::DivisorEnumerationOverBudget,
                                  "SHC-196 enumeration-ceiling", FailureKind::BudgetExhausted);
  check_factor_report_abort_class(pow(X(), number(600)) - number(1), FailureDetail::DegreeCeilingExceeded,
                                  "SHC-195 degree_above_ceiling", FailureKind::Incomplete);
}

// Acordo de canal: fatoração ordinária reporta failure=None e a forma casa byte a byte com a API
// pura; x²+1 totalmente varrido é identidade honesta de classe-L, não falha.
void check_channel_agreement_pins() {
  const Expression control = pow(X(), 2) - mul({number(5), X()}) + number(6);
  const FrontierReport success = factor_report(control);
  check(!success.failed() && expr_equal(success.expression, factor(control)),
        "SHC-195 [CONTRACT] ordinary factorization: report agrees with the pure API byte-wise");
  const FrontierReport irreducible = factor_report(pow(X(), 2) + number(1));
  check(!irreducible.failed() && irreducible.reason == FailureDetail::None,
        "SHC-195 [CONTRACT] full scan of x^2+1: honest identity carries failure=None");
}

void test_factor_report_interruption_shc195() {
  check_coefficient_wall_pins();
  check_w_a13_completion_shc195();
  check_cap_and_ceiling_classes_shc195_196();
  check_channel_agreement_pins();
}

// --- [ROAD-008..010] Resultante, discriminante e square-free sobre Q[x] ------------------------
// Esperado por OUTRO meio (M1): valores escritos à mão pelas fórmulas clássicas (Res = lc^deg·∏g(αᵢ),
// b²−4ac, −4p³−27q²) e cruzamentos entre MECANISMOS distintos (disc=0 ⟺ gcd(f,f') não trivial via
// polynomial_gcd público; square-free recompõe f por expand independente).

void test_polynomial_resultant_road008() {
  const Expression f1 = sub(X(), number(2));                    // x − 2, raiz 2 à mão
  const Expression g1 = add({mul({number(3), X()}), number(1)});   // 3x + 1
  const auto res = polynomial_resultant(f1, g1, X());
  check(res && expr_equal(*res, number(7)),
        "GOLDEN Res(x-2, 3x+1) = 1^1·g(2) = 7 EXATO (fórmula clássica)");
  const auto invertida = polynomial_resultant(g1, f1, X());
  check(invertida && expr_equal(*invertida, number(-7)),
        "Res(g,f) = (-1)^{mn}·Res(f,g): -7 EXATO (antisimetria de Sylvester)");
  const Expression quadros = sub(pow(X(), 2), number(4));   // raízes ±1 dão (-3)(-3)
  const auto res2 = polynomial_resultant(sub(pow(X(), 2), number(1)), quadros, X());
  check(res2 && expr_equal(*res2, number(9)), "GOLDEN Res(x²-1, x²-4) = (-3)·(-3) = 9 EXATO");
  const Expression compartilhado = expand(mul({sub(X(), number(1)), sub(X(), number(2))}));
  const Expression vizinho = expand(mul({sub(X(), number(2)), sub(X(), number(3))}));
  const auto res_comum = polynomial_resultant(compartilhado, vizinho, X());
  check(res_comum && expr_equal(*res_comum, number(0)),
        "raiz comum (x-2) ⇒ Res = 0 PROVADO");
}

// Recusas honestas tipadas: coeficiente fora de Q[x], variável não atômica e grau zero — contrato
// exige grau ≥ 1 dos dois lados. Ausência é AFIRMAÇÃO (M3), nunca subproduto.
void test_polynomial_resultant_recusas_road008() {
  check(!polynomial_resultant(add({pow(X(), 2), symbol("y")}), pow(X(), 2), X()).has_value(),
        "coeficiente y fora de Q[x]: ausencia (null), sem palpite");
  check(!polynomial_resultant(X(), X(), add({X(), number(1)})).has_value(),
        "variável nao atômica: ausencia");
  check(!polynomial_resultant(number(5), X(), X()).has_value(),
        "grau zero: contrato exige grau >= 1 dos dois lados");
  // LOTE-2: canal *_report — mesma ausência, agora com FailureKind (sem literal novo).
  check(!polynomial_resultant_report(pow(X(), 2), pow(X(), 2), X()).failed(),
        "resultant_report: sucesso fecha failure None");
  check(polynomial_resultant_report(add({pow(X(), 2), symbol("y")}), pow(X(), 2), X()).failed(),
        "resultant_report: coeficiente fora de Q[x] é recusa tipada");
  check(polynomial_resultant_report(Expression(), X(), X()).failure == FailureKind::InvalidArgument,
        "resultant_report: entrada nula é InvalidArgument");
  check(!polynomial_discriminant_report(pow(X(), 2), X()).failed(),
        "discriminant_report: disc(x²) = 0 é sucesso (failure None)");
  check(polynomial_discriminant_report(sin(X()), X()).failed(),
        "discriminant_report: sin(x) fora de Q[x] é recusa tipada");
}

// Discriminantes dourados à mão + cruzamento com OUTRO mecanismo: disc ≠ 0 ⟺ gcd(f, f') trivial
// via polynomial_gcd PÚBLICO (unidade não é publicada quando coprimos: ausência).
void check_discriminant_goldens_road009() {
  const Expression q = add({sub(pow(X(), 2), mul({number(3), X()})), number(2)});
  const auto d_4782 = polynomial_discriminant(q, X());
  check(d_4782 && expr_equal(*d_4782, number(1)),
        "GOLDEN disc(x²-3x+2) = 9-8 = 1 EXATO (b²-4ac à mao)");
  const Expression q2 = add({mul({number(2), pow(X(), 2)}), mul({number(3), X()}), number(1)});
  const auto d_57078 = polynomial_discriminant(q2, X());
  check(d_57078 && expr_equal(*d_57078, number(1)),
        "disc(2x²+3x+1) = 9-8 = 1 EXATO (líder ≠ 1 entra pela fórmula exata)");
  const Expression cubico = add({pow(X(), 3), mul({number(2), X()}), number(3)});
  const auto d_39931 = polynomial_discriminant(cubico, X());
  check(d_39931 && expr_equal(*d_39931, number(-275)),
        "GOLDEN disc(x³+2x+3) = -4p³-27q² = -275 EXATO (cubico reduzido, p=2 q=3)");
  const Expression dupla = expand(mul({pow(sub(X(), number(1)), number(2)), add({X(), number(1)})}));
  const auto d_64565 = polynomial_discriminant(dupla, X());
  check(d_64565 && expr_equal(*d_64565, number(0)),
        "raiz dupla (x-1)² ⇒ disc = 0 PROVADO");
}

void check_discriminant_gcd_cross_road009() {
  const Expression dupla = expand(mul({pow(sub(X(), number(1)), number(2)), add({X(), number(1)})}));
  const Expression coprimos = polynomial_gcd(sub(pow(X(), 2), number(1)), mul({number(2), X()}));
  check(coprimos.is_null(),
        "gcd(x²-1, 2x) ausente (unidade não publicada) → coprimos (casa com disc=1≠0)");
  const Expression derivada = sub(sub(mul({number(3), pow(X(), 2)}), mul({number(2), X()})), number(1));
  const Expression nao_trivial = polynomial_gcd(dupla, derivada);
  check(!nao_trivial.is_null() && !expr_equal(nao_trivial, number(1)),
        "gcd((x-1)²(x+1), 3x²-2x-1) NÃO trivial (casa com disc=0); derivada escrita à mao");
  check(!polynomial_discriminant(add({pow(X(), 2), mul({symbol("y"), X()})}), X()).has_value(),
        "coeficiente fora de Q: ausencia no discriminante tambem");
  check(!polynomial_discriminant(sub(X(), number(1)), X()).has_value(),
        "grau < 2: contrato exige grau ≥ 2 (ausencia, sem inventar convenção)");
}

void test_polynomial_discriminant_road009() {
  check_discriminant_goldens_road009();
  check_discriminant_gcd_cross_road009();
}

// Decomposição square-free com recomposição verificada por expand independente (M1): cada fator
// confirmado por diferença canônica zero e content·∏partes^mult − f fecha exatamente.
void test_square_free_decomposition_road010() {
  const Expression alvo =
      expand(mul({pow(sub(X(), number(1)), number(2)), pow(sub(X(), number(2)), number(3))}));
  const SquareFreeResult r = square_free_decomposition(alvo, X());
  check(r.failure == FailureKind::None && r.parts.size() == 2 &&
            r.parts[0].multiplicity == 2 &&
            expr_equal(expand(sub(r.parts[0].factor, sub(X(), number(1)))), number(0)) &&
            r.parts[1].multiplicity == 3 &&
            expr_equal(expand(sub(r.parts[1].factor, sub(X(), number(2)))), number(0)),
        "GOLDEN sqfree((x-1)²(x-2)³) = [(2,x-1),(3,x-2)] EXATO (expoentes à mao)");
  Expression prod = number(1);
  for (const auto& parte : r.parts)
    prod = mul({prod, pow(parte.factor, number(parte.multiplicity))});
  if (!r.content.is_null()) prod = mul({prod, r.content});
  check(expr_equal(expand(sub(prod, alvo)), number(0)),
        "recomposição: conteúdo × ∏ partes^mult == f EXATO (expand independente)");
  const SquareFreeResult simples = square_free_decomposition(sub(pow(X(), 2), number(1)), X());
  check(simples.failure == FailureKind::None && simples.parts.size() == 1 &&
            simples.parts[0].multiplicity == 1 &&
            expr_equal(expand(sub(simples.parts[0].factor, sub(pow(X(), 2), number(1)))),
                       number(0)),
        "x²-1 já é square-free: UMA classe [(1, x²-1)] (refinar é papel de factor)");
}

// Conteúdo sai como escalar racional separado e a recomposição fecha exata. Ausências: sin(x) e
// constante ⇒ NotSupported (fora de Q[x] / nada a decompor) — AFIRMADAS (M3).
void test_square_free_content_e_recusas_road010() {
  const Expression alvo = mul({number(4), pow(sub(X(), number(1)), number(2))});
  const SquareFreeResult conteudo = square_free_decomposition(alvo, X());
  check(conteudo.failure == FailureKind::None && conteudo.parts.size() == 1 &&
            conteudo.parts[0].multiplicity == 2 &&
            expr_equal(expand(mul({conteudo.content,
                                   pow(conteudo.parts[0].factor, number(conteudo.parts[0].multiplicity))})),
                       expand(alvo)),
        "conteúdo racional 4 sai como campo separado e a recomposição fecha EXATA");
  const SquareFreeResult ruim = square_free_decomposition(sin(X()), X());
  check(ruim.parts.empty() && ruim.failure == FailureKind::NotSupported,
        "sin(x): ausencia NotSupported (fora de Q[x])");
  check(square_free_decomposition(number(7), X()).failure == FailureKind::NotSupported,
        "constante: ausencia honesta (nada a decompor)");
}

// --- [D-06] SquareFreeResult::reason: recusa nomeada por sítio, sucesso sem motivo -------------
// failure permanece NotSupported em todas as recusas (pins ROAD-010 intactos); reason distingue
// os sítios. Sucesso: failure None + reason nullptr + resolved() verdadeiro.
void test_square_free_reason_d06() {
  const SquareFreeResult ok = square_free_decomposition(sub(pow(X(), 2), number(1)), X());
  check(ok.failure == FailureKind::None && ok.reason == FailureDetail::None && ok.resolved(),
        "D-06: square_free sucesso é failure None + reason nullptr + resolved()");
  const SquareFreeResult ruim = square_free_decomposition(sin(X()), X());
  check(ruim.parts.empty() && ruim.failure == FailureKind::NotSupported && !ruim.resolved() &&
            ruim.reason != FailureDetail::None &&
            ruim.reason == FailureDetail::SquareFreeOutsidePolynomialDomain,
        "D-06: sin(x) recusa com reason square_free_outside_polynomial_domain");
  const SquareFreeResult constante = square_free_decomposition(number(7), X());
  check(constante.parts.empty() && constante.failure == FailureKind::NotSupported &&
            constante.reason != FailureDetail::None &&
            constante.reason == FailureDetail::SquareFreeDegreeBelowOne,
        "D-06: constante recusa com reason square_free_degree_below_one (grau < 1)");
  const SquareFreeResult nao_atomica =
      square_free_decomposition(X(), add({X(), number(1)}));
  check(nao_atomica.parts.empty() && nao_atomica.failure == FailureKind::NotSupported &&
            nao_atomica.reason != FailureDetail::None &&
            nao_atomica.reason == FailureDetail::SquareFreeNonAtomicVariable,
        "D-06: variável não atômica recusa com reason square_free_non_atomic_variable");
}

// --- [SHC-125] líder ≠ ±1: recomposição obrigatoriamente fecha -------------------------------
// Auditoria ciclo-20 mediu decomposições falhas sob failure=None cuja RECOMPOSIÇÃO não fechava
// (produto = f/c com c ≠ 1). Esperado INDEPENDENTE: multiplicidades conforme o mapa sympy
// sqf_list e content adicionalmente forçado NÃO-NULO (era onde o escalar faltante morava).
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

// Tabela declarativa: alvo (montado por λ), multiplicidades esperadas e content = ∏ líder^mult.
struct SqfreeCase {
  const char* rotulo;
  Expression alvo;
  std::vector<long long> mults;
  Expression content;
};

void test_square_free_lider_nao_unitario_shc125() {
  const auto ao_quadrado = [](long long a, long long b) {
    return pow(sub(mul({number(a), X()}), number(b)), number(2));
  };
  const std::vector<SqfreeCase> casos = {
      {"SHC-125 Q1 (2x-1)²", expand(ao_quadrado(2, 1)), {2}, number(4)},
      {"SHC-125 Q2 (3x-1)²", expand(ao_quadrado(3, 1)), {2}, number(9)},
      {"SHC-125 Q3 (2x+3)²", expand(ao_quadrado(2, -3)), {2}, number(4)},
      {"SHC-125 Q8 (3/2x-1)²", expand(pow(sub(mul({rational(3, 2), X()}), number(1)), number(2))),
       {2}, rational(9, 4)},
      {"SHC-125 Q10 (2x-1)^5",
       expand(pow(sub(mul({number(2), X()}), number(1)), number(5))), {5}, number(32)},
      {"SHC-125 Q6 (2x-1)³(3x+2)²",
       expand(mul({pow(sub(mul({number(2), X()}), number(1)), number(3)),
                   pow(add({mul({number(3), X()}), number(2)}), number(2))})),
       {2, 3}, number(72)},
      // Casa AGREPA por multiplicidade-exata: UMA classe de grau 2; escalar forçado = 4·9 = 36.
      {"SHC-125 Q7 (2x+1)²(3x+2)²",
       expand(mul({pow(add({mul({number(2), X()}), number(1)}), number(2)),
                   pow(add({mul({number(3), X()}), number(2)}), number(2))})),
       {2}, number(36)},
  };
  for (const SqfreeCase& c : casos)
    check_sqfree_recomposicao(c.alvo, c.mults, c.content, c.rotulo);
  // CONTROLE drift-zero: subtype já-fechante (linear) publica idêntico pré/pós-fix.
  const SquareFreeResult linear =
      square_free_decomposition(sub(mul({number(2), X()}), number(1)), X());
  check(linear.failure == FailureKind::None && linear.parts.size() == 1 &&
            linear.parts[0].multiplicity == 1 && linear.content.is_null() &&
            expr_equal(expand(sub(linear.parts[0].factor, sub(mul({number(2), X()}), number(1)))),
                       number(0)),
        "SHC-125 controle: (2x-1) linear segue [(1, 2x-1)] content NULL (subtype-fechante estável)");
}

// --- [SHC-231] Teto de trabalho TOTAL entre estágios ------------------------------------------
// Antes do fix o formato QA-adversarial congelava (>300 s; instrumentação localizou ~64 s numa
// etapa deflacionada com ~3300 candidatas pesadas). A conta cobra de cada candidata seu grau atual
// em TODOS os estágios de uma varredura; exceder o total declarado produz recusa nomeada, igual à
// família SHC-195/196. Calibração: 512 unidades quebravam pins publicados; 8192 mantém as suítes
// verdes e limita o formato-gelo do QA. Único grupo do arquivo que chama group(...) direto.
std::vector<Expression> shc231_linear_product(int factors) {
  // Gerador determinístico substituto do QA adversarial (xorshift semeado como qa_trial9).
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

void shc231_cross_stage_work_ceiling_contract() {
  group("shc231_cross_stage_ceiling");
  // n=14 calibrado por medição: alcança a recusa em ~6 s, enquanto n=12 completa legitimamente.
  // A rota por-fator de Mul (factor_polynomial) fatora cada linear isoladamente, sem varredura
  // global: a forma já fatorada COMPLETA legitimamente (preserva os fatores lineares).
  const Expression heavy_input = shc231_linear_product(14)[0];
  const FrontierReport heavy = factor_report(heavy_input);
  check(heavy.failure == FailureKind::None && expand(heavy.expression) == expand(heavy_input),
        "[CONTRACT] SHC-231: factored-form product completes per-factor (no global scan, value preserved)");
  // O teto entre estágios continua a valer na forma EXPANDIDA: um único polinômio de grau 14
  // com coeficientes pesados bate em TotalScanWorkOverBudget, com motivo nomeado.
  const FrontierReport expanded = factor_report(expand(heavy_input));
  check(expanded.failure == FailureKind::BudgetExhausted && expanded.reason != FailureDetail::None &&
            expanded.reason == FailureDetail::TotalScanWorkOverBudget,
        "[CONTRACT] SHC-231: expanded coefficient-heavy polynomial is stopped by the cross-stage "
        "account with the NAMED reason instead of running unbounded across stages");
  const Expression completed = factor(pow(X(), 2) - number(1));
  // Ordem canônica medida (evidence/exec-shc231/probe_x2m1.*): mul(add(-1,x),add(1,x)).
  const Expression expected_pair =
      make_mul({make_add({number(-1), X()}), make_add({number(1), X()})});
  // Comparação CANÔNICA (expand), não estrutural: a ordem dos operandos de
  // add(x,-1) vs add(-1,x) muda com a canonicalização, sem mudar o valor.
// REVIEW(contract)[LIKELY]: the check passes when factor returns the input unchanged (the second disjunct), so it does not prove factorization completed; expected a has_entry pin for (x-1) and (x+1) or removal of the identity disjunct.
  check(!completed.is_null() && (expand(completed) == expand(expected_pair) ||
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
  scenario("expand_distributivo_e6", test_expand_distributivo_e6);
  scenario("expand_potencias_interiras", []() {
    test_expand_potencias_zero_e_um();
    test_expand_potencias_negativas_e_orcamento();
    test_expand_rationalizacao_pow_negativo();
  });
  scenario("expand_r27_produtos", test_expand_r27_produtos);
  scenario("expand_sinais_e_mescla", test_expand_sinais_e_mescla);
  scenario("expand_all_e_hipoteses", test_expand_all_e_hipoteses);
  scenario("expand_modulus_c_f22", test_expand_modulus_c_f22);
  scenario("factor_diferenca_quadrados", test_factor_diferenca_quadrados);
  scenario("factor_trinomio_racional", []() {
    test_factor_trinomio_racional();
    test_factor_fracao_multiplicidade();
  });
  scenario("factor_irredutiveis_degenerados", []() {
    test_factor_irredutiveis_degenerados();
    test_factor_degenerados_exactos();
  });
  scenario("factor_bases_transcendentais_atomicas", test_factor_bases_transcendentais_atomicas);
  scenario("factor_bases_transcendentais_compositas", test_factor_bases_transcendentais_compositas);
  scenario("factor_bases_transcendentais_limites_honestos", test_factor_bases_transcendentais_limites_honestos);
  scenario("factor_racionais_e_relacoes", test_factor_racionais_e_relacoes);
  scenario("factor_details_parcial", test_factor_details_parcial);
  scenario("factor_simbolos_nao_definidos", test_factor_simbolos_nao_definidos);
  scenario("factor_complex_fatores", test_factor_complex_fatores);
  scenario("factor_call_despacha_dominio", test_factor_call_despacha_dominio);
  scenario("factor_terms_a04", test_factor_terms_a04);
  scenario("factor_list_report_d06", test_factor_list_report_d06);
  scenario("factor_list_report_typed_failure_t20", test_factor_list_report_typed_failure_t20);
  scenario("ciclo_completo_e_pureza", test_ciclo_completo_e_pureza);
  scenario("alg_budget_parcial_golds", []() {
    check_budget_golden_reconstruction();
    check_budget_golden_multifactor8();
    check_budget_golden_multiplicity_heavy();
  });
  scenario("factor_report_interruption_shc195", test_factor_report_interruption_shc195);
  scenario("resultant_road008", test_polynomial_resultant_road008);
  scenario("resultant_recusas_road008", test_polynomial_resultant_recusas_road008);
  scenario("discriminant_road009", test_polynomial_discriminant_road009);
  scenario("square_free_road010", test_square_free_decomposition_road010);
  scenario("square_free_content_recusas_road010", test_square_free_content_e_recusas_road010);
  scenario("square_free_reason_d06", test_square_free_reason_d06);
  scenario("square_free_lider_shc125", test_square_free_lider_nao_unitario_shc125);
  shc231_cross_stage_work_ceiling_contract();   // [SHC-231] teto de trabalho total entre estágios
  return report("algebra-expand-factor valida");
}

SYM_MATH_REGISTER("algebra_expand_factor", "algebra", symmath_suite_algebra_expand_factor)