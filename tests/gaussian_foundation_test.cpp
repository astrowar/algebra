// gaussian_foundation_test — família "gaussian".
// PINS RED-first dos Lotes 0+1 do plano §5.0 (lotes 0–2 autorizados na sessão; "ℂ/Q(i) cidadão de
// docs/analise_complex_como_valor.md §5.0):
//   Lote 0: find_root com start NÃO-racional RECUSA NOMEADA (hoje a im era descartada em silêncio —
//           probe evidence/cplx_route_probe.cpp R4 mediu point=0/failure=none como se start fosse 0).
//   Lote 1: fachada GAUSSIANA exata Q(i) (core/gaussian_value.hpp) — porta IRMÃ de NumericValue
//           (medição: um terceiro mundo dentro do variant cobraria sizeof(Node) > 88 B e derrubaria
//           o pin node_budget_union [F6]; precedente interno: ComplexApproximation é irmão rastreado
//           de Approximation). Fechamento sem segunda verdade aritmética, ausências nomeadas,
//           colapso REP01, sem ordenação (ℂ não tem ordem total).
#include "harness.hpp"

#include "symmath/core/failure_matrix.hpp"
#include "symmath/core/gaussian_value.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/numeric_value.hpp"
#include "symmath/numeric/roots.hpp"
#include "symmath/numeric/value.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

int symmath_suite_gaussian_foundation() {
  group("lote0_find_root_start_complex_recusa_nomeada");
  {
    // O contrato antigo era silencioso: try_rational().value_or(Rational()) descartava a parte
    // imaginária. Agora: recusa tipada + literal da matriz normativa ANTES de qualquer iteração.
    const Expression quadratic =
        make_add(std::vector<Expression>{make_pow(X(), number(2)), number(1)});
    StartPoint complex_start{X(), complex_number(number(1), number(1))};
    const FindRootResult result = find_root({quadratic}, {complex_start});
    check(result.failure == FailureKind::InvalidArgument,
          "find_root start complexo: failure == InvalidArgument (era: comportamento silencioso)");
    check(result.reason != nullptr, "find_root start complexo: canal reason preenchido");
    // Comparação segura: string_view(nullptr) é UB — no estado RED o motivo pode ser nulo.
    const std::string reason_text = result.reason ? result.reason : "";
    check(reason_text == "find_root_start_not_rational",
          "motivo é o literal canônico da failure_matrix (append-only)");
    check(result.point.empty(), "recusa publica ZERO testemunhas (ausencia != palpite)");
    check(result.status == NumericStatus::GoalNotReached || result.status == NumericStatus::NotConverged,
          "status não alega convergência");
    // Controle: start RACIONAL permanece no caminho antigo (regressão do contrato pinado).
    StartPoint real_start{X(), number(2)};
    const FindRootResult real_ok = find_root({quadratic}, {real_start});
    check(real_ok.reason == nullptr, "start racional: SEM motivo de recusa de entrada");
  }

  group("lote1_failure_matrix_literal_antes_de_src");
  {
    const FailureMatrixEntry* hit = failure_matrix_lookup("find_root_start_not_rational");
    check(hit != nullptr, "literal vive na MATRIZ normativa (regra [B1]: passa por la primeiro)");
    if (hit) {
      check(hit->family == FailureFamily::Numeric && hit->kind == FailureKind::InvalidArgument,
            "matriz declara Numeric/InvalidArgument para o motivo");
    }
  }

  group("lote1_fachada_mundo_gaussiano");
  {
    const GaussianValue z = gaussian_value(Rational(1), Rational(1));   // 1+i
    check(z.real_part() == Rational(1) && z.imaginary_part() == Rational(1),
          "par canônico (1,1) acessível pelos seletores nomeados");
    check(!z.is_zero(), "1+i não é zero");
    check(gaussian_value(Rational{}, Rational{}).is_zero(),
          "zero gaussiano existe como valor (não como ausência mágica)");
    // Colapso REP01: PRESENTE só quando im==0; nunca re disfarçado quando im!=0.
    const auto collapsed = gaussian_collapsed_rational(gaussian_value(Rational(3), Rational{}));
    check(collapsed.has_value() && *collapsed == Rational(3),
          "(3,0) COLAPSA para Rational 3 (REP01): mesmo mundo canônico da facade rational");
    check(!gaussian_collapsed_rational(z).has_value(),
          "im!=0 ⇒ colapso é AUSÊNCIA nomeada (nullopt), jamais o real solto");
  }

  group("lote1_tabela_promocao_fechada_em_qi");
  {
    const GaussianValue one_plus_i = gaussian_value(Rational(1), Rational(1));
    const GaussianValue one_minus_i = gaussian_value(Rational(1), Rational(-1));

    // (1+i)(1−i) = 2 e colapsa a Rational — probe R8 exigia complex_expand manual para isso;
    // agora é aritmética de fachada sem segunda verdade aritmetica.
    const GaussianValue product = gaussian_mul(one_plus_i, one_minus_i);
    const auto collapsed_product = gaussian_collapsed_rational(product);
    check(collapsed_product.has_value() && *collapsed_product == Rational(2),
          "(1+i)(1−i) = 2 exato, colapsável a Rational");

    // (1+i)² = 2i: permanece genuinamente gaussiano (colapso RecUSA honestamente).
    const GaussianValue squared = gaussian_mul(one_plus_i, one_plus_i);
    check(squared == gaussian_value(Rational{}, Rational(2)), "(1+i)² = 2i fechado em Q(i)");
    check(!gaussian_collapsed_rational(squared).has_value(), "2i NÃO colapsa (im!=0)");

    // Subtração/adição fechadas.
    check(gaussian_add(one_plus_i, one_minus_i) == gaussian_value(Rational(2), Rational{}),
          "(1+i)+(1−i) = 2");
    check(gaussian_sub(one_plus_i, one_minus_i) == gaussian_value(Rational{}, Rational(2)),
          "(1+i)−(1−i) = 2i");
    check(gaussian_neg(gaussian_value(Rational(3), Rational(4))) ==
              gaussian_value(Rational(-3), Rational(-4)),
          "-(3+4i) = -3-4i fechado");

    // Divisão exata por racionalização: (1+i)/(1+i) = 1; zero gaussiano ⇒ AUSÊNCIA tipada.
    const auto unit = gaussian_div(one_plus_i, one_plus_i);
    check(unit.has_value() && gaussian_collapsed_rational(*unit) == Rational(1),
          "(1+i)/(1+i) = 1 exato");
    check(!gaussian_div(one_plus_i, gaussian_value(Rational{}, Rational{})).has_value(),
          "divisão por 0 gaussiano: nullopt (jamais inf/NaN disfarçado)");
    const auto one_over_i = gaussian_div(gaussian_value(Rational(1), Rational{}), one_plus_i);
    check(one_over_i.has_value() && *one_over_i == gaussian_value(Rational(1, 2), Rational(-1, 2)),
          "1/(1+i) = 1/2 − 1/2·i (racionalização clássica CA09)");

    // Potência inteira: i⁴ = 1 (colapsa); i³ = −i; expoente negativo de base zero ⇒ ausência.
    const auto i = gaussian_value(Rational{}, Rational(1));
    const auto i_pow4 = gaussian_pow(i, 4);
    check(i_pow4.has_value() && gaussian_collapsed_rational(*i_pow4) == Rational(1), "i⁴ = 1 exato");
    const auto i_pow3 = gaussian_pow(i, 3);
    check(i_pow3.has_value() && *i_pow3 == gaussian_value(Rational{}, Rational(-1)), "i³ = −i");
    const auto zero_base_pow0 = gaussian_pow(gaussian_value(Rational{}, Rational{}), 0);
    check(zero_base_pow0.has_value() && gaussian_collapsed_rational(*zero_base_pow0) == Rational(1),
          "0⁰ = 1 por convenção do algoritmo binário (pinado para congelar a semântica)");
    const auto zero_base_pow2 = gaussian_pow(gaussian_value(Rational{}, Rational{}), 2);
    check(zero_base_pow2.has_value() && zero_base_pow2->is_zero(), "0² = 0 (sem crash, sem ausência)");

    // Borda double: só quando im==0 E par cabe em double; im!=0 é AUSÊNCIA (não se descarta a im).
    const auto d = gaussian_to_double(gaussian_value(Rational(1, 2), Rational{}));
    check(d.has_value() && *d == 0.5, "(1/2, 0) → 0.5 pela borda declarationada");
    check(!gaussian_to_double(one_plus_i).has_value(),
          "1+i NÃO vira double (im descartada em silêncio é proibida)");

    // Sem ordenação: o tipo NÃO oferece operator</> (compile-time); aqui pinamos apenas que a
    // igualdade é estrutural campo-a-campo.
    check(!(gaussian_value(Rational(1), Rational(1)) == gaussian_value(Rational(1), Rational(-1))),
          "igualdade exige AMBOS os campos (não compara só a parte real)");
  }

  group("lote2_n_value_trajetoria_gaussiana");
  {
    // P1-a (R5 da analise §2): n_value_complex fecha trajetórias que dobram em Q(i) com cota
    // RIGOROSA erro zero; fora da aritmética exata segue AUSÊNCIA honesta (Unknown).
    const ComplexApproximation vi = n_value_complex(constant("i"), 6);
    check(vi.re.bound == BoundKind::Rigorous && vi.re.error.is_zero(),
          "N[i]: re Rigorous erro 0 (trajetória gaussiana fechada)");
    check(vi.re.value.is_zero() && vi.im.value == Rational(1),
          "N[i] = 0 + 1i exatos");
    check(vi.im.bound == BoundKind::Rigorous && vi.im.error.is_zero(),
          "N[i]: im também Provada (rastramento re/im independentes)");

    const ComplexApproximation v34i = n_value_complex(complex_number(number(3), number(4)), 6);
    check(v34i.re.value == Rational(3) && v34i.im.value == Rational(4) &&
              v34i.re.trustworthy() && v34i.im.trustworthy(),
          "N[3+4i] = 3+4i exatos (probe R5 media unknown/not-trustworthy antes desta linha)");

    // Controle real: trajetória racional continua idêntica à do n_value (bit-a-bit).
    const ComplexApproximation vr = n_value_complex(rational(1, 2), 6);
    check(vr.re.value == Rational(1, 2) && vr.re.exact() && vr.im.value.is_zero() &&
              vr.im.bound == BoundKind::Rigorous,
          "N[1/2] permanece Rational exato com im==0 PROVADA (goldens intactos)");

    // Ausências honestas: ramos de pow(-1,1/2) ficam FORA (sem política de ramos declarada);
    // transcendentes e ilha double também — ausência != palpite.
    const ComplexApproximation vp = n_value_complex(make_pow(number(-1), rational(1, 2)), 6);
    check(!vp.re.trustworthy() || !vp.im.trustworthy(),
          "((-1)^(1/2)): SEM publicação (branch semantics fora deste lote)");
    const ComplexApproximation vpi = n_value_complex(pi(), 6);
    check(!vpi.re.trustworthy(), "N[pi]: ausência honesta (transcendente fora da trajetória exata)");
    const ComplexApproximation vd = n_value_complex(approximate(Numeric{0.5}), 6);
    check(!vd.re.trustworthy(), "N[ilha double]: ausência honesta (D29: approx não entra na prova)");

    // n_value REAL segue intocado: digits<=0 recusa; trajetória racional Rigorous erro 0.
    const Approximation classic = n_value(number(3), 6);
    check(classic.exact(), "n_value(3) permanece Rigorous/exato (contrato antigo inalterado)");
  }

  group("lote2b_n_roots_reticulado_qi");
  {
    // P1-b (R3 fase-a da analise §2): a grade REAL hoje cega para pares complexos sem motivo
    // declarado; o reticulado Q(i) captura raízes GAUSSIANAS-RACIONAIS com resíduo zero-exato.
    // Pin RED: hoje n_roots((x^2+1)^2) devolve ZERO raízes e complete=false SEM causa nomeada.
    const Expression quartic =   // x^4 + 2x^2 + 1 = (x^2+1)^2 — raízes ±i duplas (gaussianas)
        make_add(std::vector<Expression>{make_pow(X(), number(4)),
                                         make_mul({number(2), make_pow(X(), number(2))}),
                                         number(1)});
    const RootsResult quartic_roots = n_roots(quartic, X());
    check(quartic_roots.complete,
          "(x^2+1)^2: COMPLETE apos reticulado Q(i) (Sigma multiplicidades == grau 4 provado)");
    check(quartic_roots.failure == FailureKind::None &&
              quartic_roots.status == NumericStatus::Converged,
          "(x^2+1)^2: sem falha e Converged (varredura completou dentro do orcamento)");
    long long soma_multiplicidades = 0;
    bool vi_par_im = false;
    for (std::size_t k = 0; k < quartic_roots.roots.size(); ++k) {
      const ComplexApproximation& raiz = quartic_roots.roots[k];
      const long long mult = k < quartic_roots.multiplicities.size() ? quartic_roots.multiplicities[k] : 1;
      soma_multiplicidades += mult;
      if (raiz.re.value.is_zero() && raiz.im.bound == BoundKind::Rigorous &&
          raiz.im.error.is_zero()) {
        if ((raiz.im.value == Rational(1) && mult == 2) ||
            (raiz.im.value == Rational(-1) && mult == 2))
          vi_par_im = true;
      }
    }
    check(vi_par_im && soma_multiplicidades == 4,
          "(x^2+1)^2: par +-i com multiplicidade 2 CADA (contabilidade visivel; soma == grau)");

    // Causa TIPADA: x^3+x+1 tem um par conjugado NAO-gaussiano — a ausência deixa de ser muda.
    const Expression cubic =
        make_add(std::vector<Expression>{make_pow(X(), number(3)), X(), number(1)});
    const RootsResult cubic_roots = n_roots(cubic, X());
    check(!cubic_roots.complete,
          "x^3+x+1: completude NÃO alegada (par fora do alcance do metodo)");
    const std::string causa = cubic_roots.reason ? cubic_roots.reason : "";
    check(causa == "non_gaussian_root_pair",
          "x^3+x+1: causa tipada 'non_gaussian_root_pair' (literal da matriz normativa)");
    const FailureMatrixEntry* hit = failure_matrix_lookup("non_gaussian_root_pair");
    check(hit != nullptr && hit->family == FailureFamily::Numeric,
          "causa vive na MATRIZ normativa (append-only, norma [B1])");

    // Regressão do contrato pinado: raízes RACIONAIS de quadrática seguem idênticas (grade real).
    const RootsResult realo = n_roots(make_add(std::vector<Expression>{make_pow(X(), number(2)), number(-1)}), X());
    check(realo.complete && realo.roots.size() == 2 && realo.reason == nullptr,
          "x^2-1: caminho antigo intacto (sem reason, completude como antes)");
  }

  return report("gaussian_foundation");
}

}  // namespace

SYM_MATH_REGISTER("gaussian_foundation", "gaussian", symmath_suite_gaussian_foundation)