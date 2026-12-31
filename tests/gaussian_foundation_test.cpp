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
#include <cmath>

#include "harness.hpp"

#include "symmath/core/failure_matrix.hpp"
#include "symmath/core/gaussian_value.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/numeric_value.hpp"
#include "symmath/numeric/integrate.hpp"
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
    check(result.reason != FailureDetail::None, "find_root start complexo: canal reason preenchido");
    check(result.reason == FailureDetail::FindRootStartNotRational,
          "motivo é o enum canônico da failure_matrix (append-only)");
    check(result.point.empty(), "recusa publica ZERO testemunhas (ausencia != palpite)");
    check(result.status == NumericStatus::GoalNotReached || result.status == NumericStatus::NotConverged,
          "status não alega convergência");
    // Controle: start RACIONAL permanece no caminho antigo (regressão do contrato pinado).
    StartPoint real_start{X(), number(2)};
    // REVIEW(contract)[LIKELY]: the rational-start control only checks reason == None; probe for x^2+1 (no real root) gives failure NotSupported and an empty point, so the control pins no search behaviour, expected a status/failure pin for a solvable real case.
    const FindRootResult real_ok = find_root({quadratic}, {real_start});
    check(real_ok.reason == FailureDetail::None, "start racional: SEM motivo de recusa de entrada");
  }

  group("lote1_failure_matrix_literal_antes_de_src");
  {
    const FailureMatrixEntry* hit = failure_matrix_lookup(FailureDetail::FindRootStartNotRational);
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
    // [D-04] Face assinada: negativos por recíproca; 0^negativo é ausência.
    const auto i_pow_neg1 = gaussian_pow_signed(i, -1);
    check(i_pow_neg1.has_value() && *i_pow_neg1 == gaussian_value(Rational{}, Rational(-1)),
          "i^(-1) = -i (expoente assinado)");
    const auto three_pow_neg1 = gaussian_pow_signed(gaussian_value(Rational(3), Rational{}), -1);
    check(three_pow_neg1.has_value() && gaussian_collapsed_rational(*three_pow_neg1) == Rational(1, 3),
          "3^(-1) = 1/3 (expoente assinado)");
    const auto two_plus_i_neg2 = gaussian_pow_signed(gaussian_value(Rational(2), Rational(1)), -2);
    check(two_plus_i_neg2.has_value() && *two_plus_i_neg2 == gaussian_value(Rational(3, 25), Rational(-4, 25)),
          "(2+i)^(-2) = (3-4i)/25 (expoente assinado)");
    check(gaussian_pow_signed(i, 4) == i_pow4, "gaussian_pow_signed(i,4) == gaussian_pow(i,4)");
    check(!gaussian_pow_signed(gaussian_value(Rational{}, Rational{}), -1).has_value(),
          "0^(-1): nullopt (expoente negativo de base zero)");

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
    const ComplexApproximation vi = value_of(n_value_complex(constant("I"), 6));
    check(vi.re.bound == BoundKind::Rigorous && vi.re.error.is_zero(),
          "N[i]: re Rigorous erro 0 (trajetória gaussiana fechada)");
    check(vi.re.value.is_zero() && vi.im.value == Rational(1),
          "N[i] = 0 + 1i exatos");
    check(vi.im.bound == BoundKind::Rigorous && vi.im.error.is_zero(),
          "N[i]: im também Provada (rastramento re/im independentes)");

    const ComplexApproximation v34i = value_of(n_value_complex(complex_number(number(3), number(4)), 6));
    check(v34i.re.value == Rational(3) && v34i.im.value == Rational(4) &&
              v34i.re.trustworthy() && v34i.im.trustworthy(),
          "N[3+4i] = 3+4i exatos (probe R5 media unknown/not-trustworthy antes desta linha)");

    // Controle real: trajetória racional continua idêntica à do n_value (bit-a-bit).
    const ComplexApproximation vr = value_of(n_value_complex(rational(1, 2), 6));
    check(vr.re.value == Rational(1, 2) && vr.re.exact() && vr.im.value.is_zero() &&
              vr.im.bound == BoundKind::Rigorous,
          "N[1/2] permanece Rational exato com im==0 PROVADA (goldens intactos)");

    // Ausências honestas: ramos de pow(-1,1/2) ficam FORA (sem política de ramos declarada);
    // transcendentes e ilha double também — ausência != palpite.
    check(!ok(n_value_complex(make_pow(number(-1), rational(1, 2)), 6)),
          "((-1)^(1/2)): SEM publicação (branch semantics fora deste lote)");
    check(!ok(n_value_complex(pi(), 6)), "N[pi]: ausência honesta (transcendente fora da trajetória exata)");
    check(!ok(n_value_complex(approximate(Numeric{0.5}), 6)), "N[ilha double]: ausência honesta (D29: approx não entra na prova)");

    // n_value REAL segue intocado: digits<=0 recusa; trajetória racional Rigorous erro 0.
    const Approximation classic = value_of(n_value(number(3), 6));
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
    check(cubic_roots.reason == FailureDetail::NonGaussianRootPair,
          "x^3+x+1: causa tipada NonGaussianRootPair (enum da matriz normativa)");
    const FailureMatrixEntry* hit = failure_matrix_lookup(FailureDetail::NonGaussianRootPair);
    check(hit != nullptr && hit->family == FailureFamily::Numeric,
          "causa vive na MATRIZ normativa (append-only, norma [B1])");

    // Regressão do contrato pinado: raízes RACIONAIS de quadrática seguem idênticas (grade real).
    const RootsResult realo = n_roots(make_add(std::vector<Expression>{make_pow(X(), number(2)), number(-1)}), X());
    check(realo.complete && realo.roots.size() == 2 && realo.reason == FailureDetail::None,
          "x^2-1: caminho antigo intacto (sem reason, completude como antes)");
  }

  group("quadratica_gaussiana_bhaskara_qi");
  {
    // x^2+x+9I: discriminante 1-36I NÃO é quadrado em Q(i) (sqrt(1297) irracional),
    // mas Bhaskara com raiz quadrada por intervalos publica as DUAS raízes com
    // cota RIGOROSA (erro <= 1e-9, valores numéricamente iguais às de
    // solve -> 1/2*(-1 ± (1-36I)^(1/2)): 1.6509848...-2.0920649...I e simétrica).
    const Expression gauss_quad =
        make_add(std::vector<Expression>{make_pow(X(), number(2)), X(),
                                         make_mul(std::vector<Expression>{number(9), constant("I")})});
    const RootsResult gr = n_roots(gauss_quad, X());
    check(gr.complete && gr.failure == FailureKind::None && gr.roots.size() == 2,
          "x^2+x+9I: duas raízes gaussianas publicadas, completude por soma de multiplicidades");
    bool rig = gr.roots.size() == 2;
    for (const auto& raiz : gr.roots) {
      rig = rig && raiz.re.bound == BoundKind::Rigorous && raiz.im.bound == BoundKind::Rigorous &&
            raiz.re.error < Rational(1, 1000000000LL) && raiz.im.error < Rational(1, 1000000000LL);
    }
    check(rig, "x^2+x+9I: testemunhas Rigorous com cota < 1e-9 (intervalos em Q(i)));");
    auto close_to = [](const Rational& value, double expected) {
      return std::fabs(static_cast<double>(value.numerator().to_long_long()) /
                       static_cast<double>(value.denominator().to_long_long()) - expected) < 1e-9;
    };
    bool numeric_ok = false;
    if (gr.roots.size() == 2) {
      numeric_ok = close_to(gr.roots[0].re.value, 1.650984838705814) &&
                   close_to(gr.roots[0].im.value, -2.092064955096346) &&
                   close_to(gr.roots[1].re.value, -2.650984838705814) &&
                   close_to(gr.roots[1].im.value, 2.092064955096346);
    }
    check(numeric_ok, "x^2+x+9I: raízes numericamente iguais às de solve (1/2*(-1±sqrt(1-36I)))");

    // Discriminante quadrado em Q(i): (x-(2+I))(x-(3+2I)) = x^2-(5+3I)x+(4+7I),
    // disc = 2I = (1+I)^2 -> raízes EXATAS erro zero.
    const Expression square_quad = make_add(std::vector<Expression>{
        make_pow(X(), number(2)),
        make_mul(std::vector<Expression>{number(-1), make_add(std::vector<Expression>{number(5), make_mul(std::vector<Expression>{number(3), constant("I")})}), X()}),
        make_add(std::vector<Expression>{number(4), make_mul(std::vector<Expression>{number(7), constant("I")})})});
    const RootsResult sr = n_roots(square_quad, X());
    bool exact_ok = sr.complete && sr.roots.size() == 2;
    for (const auto& raiz : sr.roots)
      exact_ok = exact_ok && raiz.re.error.is_zero() && raiz.im.error.is_zero() &&
                 raiz.re.bound == BoundKind::Rigorous && raiz.im.bound == BoundKind::Rigorous;
    check(exact_ok, "disc quadrado em Q(i): raízes EXATAS (erro zero, Rigorous)");
    bool values_ok = false;
    if (sr.roots.size() == 2) {
      values_ok = ((sr.roots[0].re.value == Rational(3) && sr.roots[0].im.value == Rational(2) &&
                    sr.roots[1].re.value == Rational(2) && sr.roots[1].im.value == Rational(1)) ||
                   (sr.roots[0].re.value == Rational(2) && sr.roots[0].im.value == Rational(1) &&
                    sr.roots[1].re.value == Rational(3) && sr.roots[1].im.value == Rational(2)));
    }
    check(values_ok, "disc quadrado: raízes 2+I e 3+2I exatas");
  }

  group("r6b_n_integrate_contour_residues");
  {
    // [R6b] Residue theorem, exact in Q(i): square [-2,2]^2, CCW. Helpers local:
    // approx value of a Rational via double (tolerance 1e-6, Estimated bound).
    const std::vector<Expression> square{
        complex_number(number(-2), number(-2)), complex_number(number(2), number(-2)),
        complex_number(number(2), number(2)), complex_number(number(-2), number(2)),
        complex_number(number(-2), number(-2))};
    const std::vector<Expression> square_cw{
        complex_number(number(-2), number(-2)), complex_number(number(-2), number(2)),
        complex_number(number(2), number(2)), complex_number(number(2), number(-2)),
        complex_number(number(-2), number(-2))};
    const double two_pi = 2.0 * std::acos(-1.0);
    const auto near = [](const Rational& v, double expected) {
      if (!v.numerator().fits_long_long() || !v.denominator().fits_long_long()) return false;
      const double got = static_cast<double>(v.numerator().to_long_long()) /
                         static_cast<double>(v.denominator().to_long_long());
      return std::fabs(got - expected) < 1e-6;
    };
    // ∮ dz/z = 2πi (Res at 0 = 1). re ~ 0, im ~ 2π, Estimated.
    const ComplexApproximation unit = n_integrate_contour(number(1) / X(), X(), square);
    check(unit.re.trustworthy() && unit.im.trustworthy() && unit.im.bound == BoundKind::Estimated &&
              near(unit.im.value, two_pi) && near(unit.re.value, 0.0),
          "[R6b] ∮ dz/z sobre quadrado CCW = 2πi (Estimated)");
    // Orientation reverses the sign.
    const ComplexApproximation reversed = n_integrate_contour(number(1) / X(), X(), square_cw);
    check(near(reversed.im.value, -two_pi) && near(reversed.re.value, 0.0),
          "[R6b] quadrado CW inverte o sinal: -2πi");
    // Gaussian pole: ∮ dz/(z-i) = 2πi (Res at i = 1); ∮ z/(z^2+1) dz = 2πi (Res i + Res -i = 1/2+1/2).
    const ComplexApproximation gauss_pole =
        n_integrate_contour(number(1) / make_add({X(), make_mul({number(-1), constant("I")})}), X(), square);
    // REVIEW(contract)[LIKELY]: ∮ dz/(z-i) is only checked on im; expected re == 0 within tolerance too, otherwise a wrong real part passes.
    check(near(gauss_pole.im.value, two_pi), "[R6b] ∮ dz/(z-i) = 2πi (polo gaussiano)");
    const ComplexApproximation quad = n_integrate_contour(X() / make_add({make_pow(X(), number(2)), number(1)}), X(), square);
    check(near(quad.im.value, two_pi) && near(quad.re.value, 0.0), "[R6b] ∮ z/(z^2+1) dz = 2πi");
    // Double pole with zero residue: ∮ dz/z^2 = 0 EXACTLY (Rigorous, error 0).
    const ComplexApproximation double_pole = n_integrate_contour(number(1) / make_pow(X(), number(2)), X(), square);
    check(double_pole.re.exact() && double_pole.im.exact() && double_pole.im.value.is_zero(),
          "[R6b] ∮ dz/z^2 = 0 Rigorous (resíduo de polo duplo é 0)");
    // Pole outside the contour: exact zero.
    const ComplexApproximation outside = n_integrate_contour(number(1) / make_add({X(), number(-3)}), X(), square);
    check(outside.im.exact() && outside.im.value.is_zero(), "[R6b] polo fora do contorno: integral 0 Rigorous");
    // Pole ON the contour (z=2 is a vertex): absence, never a guessed value.
    const ComplexApproximation on_edge = n_integrate_contour(number(1) / make_add({X(), number(-2)}), X(), square);
    check(!on_edge.re.trustworthy() && !on_edge.im.trustworthy(),
          "[R6b] polo na borda do contorno: ausência (vazio), não palpite");
    // Denominator with an irrational (non-Gaussian) root: z^2-2 has poles ±√2 in Q, not Q(i)
    // as Gaussian rationals? ±√2 are real irrational: factorization over Q(i) fails => absence.
    const ComplexApproximation irrational =
        n_integrate_contour(number(1) / make_add({make_pow(X(), number(2)), number(-2)}), X(), square);
    // REVIEW(contract)[LIKELY]: the irrational-denominator case only checks !im.trustworthy(); expected !re.trustworthy() as well, otherwise a trustworthy wrong real part passes.
    check(!irrational.im.trustworthy(), "[R6b] denominador com raiz irracional fora de Q(i): ausência");
    // Repeated traversal: square listed twice has winding 2, so ∮ dz/z = 4πi
    // (parity would wrongly return 0). Regression for winding-number handling.
    std::vector<Expression> square_twice = square;
    square_twice.insert(square_twice.end(), square.begin() + 1, square.end());
    const ComplexApproximation twice = n_integrate_contour(number(1) / X(), X(), square_twice);
    check(twice.re.trustworthy() && twice.im.trustworthy() && near(twice.im.value, 2.0 * two_pi) &&
              near(twice.re.value, 0.0),
          "[R6b] quadrado repetido: enrolamento 2 => ∮ dz/z = 4πi (não paridade 0)");
    // Non-rational integrand (sin) is outside the slice: absence.
    const ComplexApproximation trig = n_integrate_contour(make_fn(FnKind::Sin, {X()}), X(), square);
    check(!trig.im.trustworthy(), "[R6b] integrando trigonométrico fora da fatia racional: ausência");
  }

  group("simplify_gaussiano_literal_qi");
  {
    // Literal gaussiano como Add/Mul de termos racionais e I (forma do REPL).
    auto gauss = [](long long re, long long im) {
      if (im == 0) return number(re);
      if (im == 1) return make_add({number(re), imaginary_unit()});
      return make_add({number(re), make_mul({number(im), imaginary_unit()})});
    };
    // Pow de literal gaussiano (conjugado p/ expoente -1; binario p/ demais).
    check(simplify(make_pow(gauss(3, 4), number(-1))) ==
              complex_number(rational(3, 25), rational(-4, 25)),
          "simplify((3+4i)^(-1)) = (3-4i)/25 por conjugado");
    check(simplify(make_pow(gauss(3, 4), number(2))) ==
              complex_number(number(-7), number(24)),
          "simplify((3+4i)^2) = -7+24i");
    check(simplify(make_pow(complex_number(number(3), number(4)), number(-1))) ==
              complex_number(rational(3, 25), rational(-4, 25)),
          "simplify(Complex(3,4)^(-1)) = (3-4i)/25");
    check(simplify(make_pow(gauss(3, 4), number(0))) == number(1),
          "simplify((3+4i)^0) = 1 (base nao-nula)");
    // Ciclo de i, inclusive expoente negativo.
    check(simplify(make_pow(imaginary_unit(), number(4))) == number(1), "simplify(i^4) = 1");
    check(simplify(make_pow(imaginary_unit(), number(5))) == imaginary_unit(), "simplify(i^5) = i");
    check(simplify(make_pow(imaginary_unit(), number(3))) ==
              make_mul({number(-1), imaginary_unit()}), "simplify(i^3) = -i");
    check(simplify(make_pow(imaginary_unit(), number(-1))) ==
              make_mul({number(-1), imaginary_unit()}), "simplify(i^(-1)) = -i");
    check(simplify(make_pow(imaginary_unit(), number(7))) ==
              make_mul({number(-1), imaginary_unit()}), "simplify(i^7) = -i");
    // Mul de literais gaussianos e divisao como Mul(a, Pow(b,-1)).
    check(simplify(make_mul({gauss(3, 4), gauss(3, -4)})) == number(25),
          "simplify((3+4i)*(3-4i)) = 25");
    check(simplify(make_mul({gauss(1, 1), gauss(1, -1)})) == number(2),
          "simplify((1+i)*(1-i)) = 2");
    check(simplify(make_mul({gauss(3, 4), make_pow(gauss(1, -2), number(-1))})) ==
              complex_number(number(-1), number(2)),
          "simplify((3+4i)/(1-2i)) = -1+2i (racionalizacao)");
    check(simplify(make_pow(make_mul({gauss(3, 4), make_pow(gauss(1, -2), number(-1))}),
                            number(-2))) ==
              complex_number(rational(-3, 25), rational(4, 25)),
          "simplify(((3+4i)/(1-2i))^(-2)) = (-3+4i)/25");
    // Composicao de recíprocas: cada Pow(-2) dobra antes do Add.
    check(simplify(make_pow(gauss(1, 1), number(-2))) ==
              complex_number(number(0), rational(-1, 2)),
          "simplify((1+i)^(-2)) = -i/2");
    check(simplify(make_add({make_pow(gauss(1, 1), number(-2)),
                             make_mul({number(-1), make_pow(gauss(1, -1), number(-2))})})) ==
              make_mul({number(-1), imaginary_unit()}),
          "simplify((1+i)^(-2)-(1-i)^(-2)) = -i");
    // Partes racionais (nao so inteiras).
    check(simplify(make_pow(make_add({rational(1, 2),
                                      make_mul({rational(1, 3), imaginary_unit()})}),
                            number(2))) ==
              complex_number(rational(5, 36), rational(1, 3)),
          "simplify((1/2+1/3 i)^2) = 5/36+1/3 i");
    // Traps 2^64 / 2^53 / 2^63: (1+i)^128 = 2^64; expoente de i reduzido mod 4
    // sobre o Integer bruto, sem long long/double/interacao.
    const Integer two64 = Integer::from_decimal("18446744073709551616");
    check(simplify(make_mul({make_pow(gauss(1, 1), number(-127)), number(two64)})) ==
              complex_number(number(1), number(1)),
          "simplify((1+i)^(-127)*2^64) = 1+i");
    const Integer huge53 = Integer::from_decimal("9007199254740993");  // 2^53+1
    check(simplify(make_pow(imaginary_unit(), number(huge53))) == imaginary_unit(),
          "simplify(i^(2^53+1)) = i (mod 4 sem double)");
    check(simplify(make_pow(imaginary_unit(), number(-huge53))) ==
              make_mul({number(-1), imaginary_unit()}),
          "simplify(i^-(2^53+1)) = -i");
    const Integer huge63 = Integer::from_decimal("9223372036854775809");  // 2^63+1
    check(simplify(make_pow(imaginary_unit(), number(huge63))) == imaginary_unit(),
          "simplify(i^(2^63+1)) = i (Integer mod 4, alem de long long)");
    check(simplify(make_pow(imaginary_unit(), number(-huge63))) ==
              make_mul({number(-1), imaginary_unit()}),
          "simplify(i^-(2^63+1)) = -i");
    // DEC-13 / divisao por zero gaussiano: intacto, sem inf/NaN.
    check(simplify(make_pow(number(0), number(0))) == make_pow(number(0), number(0)),
          "simplify(0^0) intacto (DEC-13)");
    check(simplify(make_pow(complex_number(number(0), number(0)), number(-1))) ==
              make_pow(number(0), number(-1)),
          "simplify((0+0i)^(-1)) intacto como 0^(-1)");
    const std::string div_zero =
        format(simplify(make_mul({gauss(3, 4), make_pow(complex_number(number(0), number(0)), number(-1))})));
    check(div_zero.find("pow(0,-1)") != std::string::npos,
          "simplify((3+4i)/(0+0i)) mantem pow(0,-1), sem inf/NaN");
    // Expoente simbolico: nao dobra (base vira Complex, expoente preservado).
    check_dump(simplify(make_pow(gauss(3, 4), symbol("x"))), "pow(3+4I,x)",
               "simplify((3+4i)^x) intacto (expoente simbolico)");
  }

  group("raiz_principal_gaussiana_e_potencia_unitaria");
  {
    auto gauss = [](long long re, long long im) {
      if (im == 0) return number(re);
      if (im == 1) return make_add({number(re), imaginary_unit()});
      return make_add({number(re), make_mul({number(im), imaginary_unit()})});
    };
    auto sqrt_expr = [](const Expression& e) { return make_pow(e, rational(1, 2)); };
    // (a) sqrt(-3-4I) = 1-2I (norma 5 racional, u^2=1, v^2=4).
    check(simplify(sqrt_expr(gauss(-3, -4))) == complex_number(number(1), number(-2)),
          "simplify(sqrt(-3-4I)) = 1-2I");
    check(simplify(sqrt_expr(gauss(3, 4))) == complex_number(number(2), number(1)),
          "simplify(sqrt(3+4I)) = 2+I");
    check(simplify(sqrt_expr(number(-4))) == complex_number(number(0), number(2)),
          "simplify(sqrt(-4)) = 2I (ramo principal, post-pass sem empate de custo)");
    check(simplify(sqrt_expr(number(4))) == number(2), "simplify(sqrt(4)) = 2");
    // (a) sqrt(-1+2I): norma sqrt(5); u=sqrt((sqrt(5)-1)/2), v=sqrt((sqrt(5)+1)/2).
    const Expression sqrt5 = make_pow(number(5), rational(1, 2));
    const Expression u_minus1_2i = make_pow(
        make_mul({make_add({sqrt5, number(-1)}), rational(1, 2)}), rational(1, 2));
    const Expression v_minus1_2i = make_pow(
        make_mul({make_add({sqrt5, number(1)}), rational(1, 2)}), rational(1, 2));
    check(simplify(sqrt_expr(gauss(-1, 2))) == complex_number(u_minus1_2i, v_minus1_2i),
          "simplify(sqrt(-1+2I)) = sqrt((sqrt(5)-1)/2) + I*sqrt((sqrt(5)+1)/2)");
    // Composto: (sqrt(-1+2I))^2 - sqrt((-1+2I)^2) = (-1+2I) - (1-2I) = -2+4I.
    const Expression compound = make_add({
        make_pow(sqrt_expr(gauss(-1, 2)), number(2)),
        make_mul({number(-1), sqrt_expr(make_pow(gauss(-1, 2), number(2)))})});
    check(simplify(compound) == complex_number(number(-2), number(4)),
          "simplify(sqrt(-1+2I)^2 - sqrt((-1+2I)^2)) = -2+4I");
    const Expression compound_mul = make_add({
        make_mul({sqrt_expr(gauss(-1, 2)), sqrt_expr(gauss(-1, 2))}),
        make_mul({number(-1), sqrt_expr(make_pow(gauss(-1, 2), number(2)))})});
    check(simplify(compound_mul) == complex_number(number(-2), number(4)),
          "simplify(sqrt(-1+2I)*sqrt(-1+2I) - sqrt((-1+2I)^2)) = -2+4I");
    // (c) I^I = exp(I * I*pi/2) = exp(-pi/2) (Log principal C-F14).
    // sqrt(2+3I): |z| = sqrt(13) e um unico radical quadrado-livre, logo o
    // mesmo criterio (a) fecha: u=sqrt((sqrt(13)+2)/2), v=sqrt((sqrt(13)-2)/2).
    // O exemplo nao-exato sugerido no enunciado nao se aplica aqui.
    const Expression sqrt13 = make_pow(number(13), rational(1, 2));
    const Expression u_2_3i = make_pow(
        make_mul({make_add({sqrt13, number(2)}), rational(1, 2)}), rational(1, 2));
    const Expression v_2_3i = make_pow(
        make_mul({make_add({sqrt13, number(-2)}), rational(1, 2)}), rational(1, 2));
    check(simplify(sqrt_expr(gauss(2, 3))) == complex_number(u_2_3i, v_2_3i),
          "simplify(sqrt(2+3I)) = sqrt((sqrt(13)+2)/2) + I*sqrt((sqrt(13)-2)/2)");
    check(simplify(sqrt_expr(complex_number(number(-1), number(2)))) ==
              complex_number(u_minus1_2i, v_minus1_2i),
          "simplify(Complex(-1,2)^(1/2)) = mesma forma aninhada de sqrt(-1+2I)");
    check(simplify(make_pow(imaginary_unit(), imaginary_unit())) ==
              make_fn(FnKind::Exp, {make_mul({rational(-1, 2), constant("pi")})}),
          "simplify(I^I) = exp(-pi/2)");
    check(simplify(make_pow(imaginary_unit(), make_mul({number(-1), imaginary_unit()}))) ==
              make_fn(FnKind::Exp, {make_mul({rational(1, 2), constant("pi")})}),
          "simplify(I^(-I)) = exp(pi/2)");
    check(simplify(make_pow(number(-1), imaginary_unit())) ==
              make_fn(FnKind::Exp, {make_mul({number(-1), constant("pi")})}),
          "simplify((-1)^I) = exp(-pi)");
    check(simplify(make_pow(make_mul({number(-1), imaginary_unit()}), imaginary_unit())) ==
              make_fn(FnKind::Exp, {make_mul({rational(1, 2), constant("pi")})}),
          "simplify((-I)^I) = exp(pi/2) (Log(-I) = -I*pi/2)");
    check(simplify(make_pow(number(-1), make_mul({number(-1), imaginary_unit()}))) ==
              make_fn(FnKind::Exp, {constant("pi")}),
          "simplify((-1)^(-I)) = exp(pi)");
    check_dump(simplify(make_pow(imaginary_unit(), gauss(1, 1))), "pow(I,add(1,I))",
               "simplify(I^(1+I)) intacto (expoente de modulo sqrt(2), fora da restricao (c))");
    const Expression half_sqrt2 = make_mul({rational(1, 2), make_pow(number(2), rational(1, 2))});
    check(simplify(sqrt_expr(imaginary_unit())) == complex_number(half_sqrt2, half_sqrt2),
          "simplify(sqrt(I)) = sqrt(2)/2 + I*sqrt(2)/2");
    // Recusas: expoente de modulo 1 sem argumento multiplo racional de pi fica intacto;
    // expoente fora de modulo 1 tambem (restricao (c)); raiz simbolica intacta.
    const Expression unit_arg = make_add({rational(3, 5),
                                          make_mul({rational(4, 5), imaginary_unit()})});
    check_dump(simplify(make_pow(imaginary_unit(), unit_arg)), "pow(I,3/5+4/5I)",
               "simplify(I^(3/5+4/5*I)) intacto (modulo 1, argumento nao racional em pi)");
    check(simplify(sqrt_expr(make_add({number(2), make_mul({number(3), symbol("x")})}))) ==
              sqrt_expr(make_add({number(2), make_mul({number(3), symbol("x")})})),
          "simplify(sqrt(2+3x)) intacto (base nao gaussiana literal)");
    // DEC-02: cubo de base real negativa mantem a convencao real (nao principal complexo).
    check(simplify(make_pow(number(-8), rational(1, 3))) == number(-2),
          "simplify((-8)^(1/3)) = -2 (DEC-02, raiz real)");
  }

  group("gaussian_conjugado_simbolico_qi");
  {
    // Residual simbolico: 1/(u + I*v) -> (u - I*v)/(u^2 + v^2) por conjugado
    // (gaussian_conjugate_candidate, despachado por ultimo em
    // gaussian_literal_candidate -- literais em Q(i) seguem a dobra anterior).
    const Expression folded_xy = make_mul(
        {make_add({X(), make_mul({number(-1), imaginary_unit(), Y()})}),
         make_pow(make_add({make_pow(X(), number(2)), make_pow(Y(), number(2))}), number(-1))});
    check(simplify(make_pow(make_add({X(), make_mul({imaginary_unit(), Y()})}), number(-1))) == folded_xy,
          "simplify(1/(x+I*y)) = (x-I*y)/(x^2+y^2)");
    // Ordem do fator I dentro do Mul e normalizada pela extracao de v.
    check(simplify(make_pow(make_add({X(), make_mul({Y(), imaginary_unit()})}), number(-1))) == folded_xy,
          "simplify(1/(x+y*I)) = (x-I*y)/(x^2+y^2) (fator I em segunda posicao)");
    // Coeficiente no termo imaginario: v = Mul(2, y); v=1 sem Pow(1,2) no denominador.
    check(simplify(make_pow(make_add({X(), make_mul({number(2), imaginary_unit(), Y()})}), number(-1))) ==
              make_mul({make_add({X(), make_mul({number(-1), imaginary_unit(), number(2), Y()})}),
                       make_pow(make_add({make_pow(X(), number(2)), make_pow(make_mul({number(2), Y()}), number(2))}), number(-1))}),
          "simplify(1/(x+2*I*y)) = (x-2*I*y)/(x^2+(2*y)^2)");
    check(simplify(make_pow(make_add({X(), imaginary_unit()}), number(-1))) ==
              make_mul({make_add({X(), make_mul({number(-1), imaginary_unit()})}),
                       make_pow(make_add({make_pow(X(), number(2)), number(1)}), number(-1))}),
          "simplify(1/(x+I)) = (x-I)/(x^2+1) (v=1)");
    // Regressoes do caminho literal (dobra antes do residual simbolico):
    check(simplify(make_pow(make_add({number(2), make_mul({number(3), imaginary_unit()})}), number(-1))) ==
              complex_number(rational(2, 13), rational(-3, 13)),
          "simplify(1/(2+3*I)) = 2/13 - 3/13*I (literal, caminho gaussiano)");
    check(simplify(make_pow(imaginary_unit(), number(-1))) == make_mul({number(-1), imaginary_unit()}),
          "simplify(1/I) = -I (regressao)");
    // u = v = x: a dobra produz (x-I*x)/(x^2+x^2) sem colapsar x^2+x^2 para 2*x^2
    // (post-pass nao re-simplifica o resultado); pin da forma exata produzida.
    const Expression folded_xx = make_mul(
        {make_add({X(), make_mul({number(-1), imaginary_unit(), X()})}),
         make_pow(make_add({make_pow(X(), number(2)), make_pow(X(), number(2))}), number(-1))});
    check(simplify(make_pow(make_add({X(), make_mul({imaginary_unit(), X()})}), number(-1))) == folded_xx,
          "simplify(1/(x+I*x)) = (x-I*x)/(x^2+x^2) (forma exata da dobra, sem cancelamento)");
    // Mul(Pow(u+I*v, -1), w): cai por composicao -- o Pow filho dobra via post-pass
    // e o Mul pai recebe a forma racionalizada; pin da forma resultante.
    check(simplify(make_mul({make_pow(make_add({X(), make_mul({imaginary_unit(), Y()})}), number(-1)), symbol("w")})) ==
              make_mul({folded_xy, symbol("w")}),
          "simplify(w/(x+I*y)) = w * ((x-I*y)/(x^2+y^2)) (Pow filho dobra por composicao)");
    // Verificacao por multiplicacao cruzada: (u+I*v)*(u-I*v) = u^2+v^2 exato;
    // o produto cruzado com a dobra prova 1 via rational_equivalent (canal com
    // condicoes Nonzero proprias -- simplify sozinho nao colapsa a*(a^-1) sem
    // guarda, lacuna pre-existente fora deste recorte).
    check(simplify(make_mul({make_add({X(), make_mul({imaginary_unit(), Y()})}),
                             make_add({X(), make_mul({number(-1), imaginary_unit(), Y()})})})) ==
              make_add({make_pow(Y(), number(2)), make_pow(X(), number(2))}),
          "(x+I*y)*(x-I*y) = x^2+y^2 (passo da multiplicacao cruzada)");
    check(rational_equivalent(
              make_mul({make_add({X(), make_mul({imaginary_unit(), Y()})}), folded_xy}), number(1), Assumptions{})
              .has_value(),
          "(x+I*y) * ((x-I*y)/(x^2+y^2)) = 1 por rational_equivalent (multiplicacao cruzada)");
    check(rational_equivalent(
              make_mul({make_add({X(), make_mul({imaginary_unit(), X()})}), folded_xx}), number(1), Assumptions{})
              .has_value(),
          "(x+I*x) * ((x-I*x)/(x^2+x^2)) = 1 por rational_equivalent (multiplicacao cruzada)");
    // Recusas: Conj em u (parte nao pura) e u=v=0 (denominador provadamente zero,
    // DEC-13 adjacente: intacto como 0^(-1), sem inf/NaN).
    check_dump(simplify(make_pow(make_add({conj(Y()), make_mul({imaginary_unit(), X()})}), number(-1))),
               "pow(add(conj(y),mul(I,x)),-1)",
               "simplify(1/(conj(y)+I*x)) intacto (Conj em u)");
    check(simplify(make_pow(make_add({number(0), make_mul({imaginary_unit(), number(0)})}), number(-1))) ==
              make_pow(number(0), number(-1)),
          "simplify(1/(0+0*I)) intacto como 0^(-1) (u=v=0, sem inf)");
  }

  group("confirmed_regressions_roots");
  {
    // Raiz múltipla exata no start: fx == 0 vale mesmo com derivada nula
    // (antes dx == 0 era checado primeiro e (x-1)² em start=1 parava).
    const Expression square = make_pow(make_add({X(), number(-1)}), number(2));
    const FindRootResult exact_multiple = find_root({square}, {StartPoint{X(), number(1)}});
    check(exact_multiple.converged() && exact_multiple.point.size() == 1 &&
              exact_multiple.point[0].re.value == Rational(1) &&
              exact_multiple.point[0].re.error.is_zero() &&
              exact_multiple.point[0].re.bound == BoundKind::Rigorous,
          "find_root((x-1)^2, start=1): zero exato Rigorous, não Stalled");
    // Orçamento 0: o laço nunca entra — nenhuma testemunha com erro 0
    // fabricado a partir do start (antes publicava start ± 0 Unknown).
    NumericOptions no_budget;
    no_budget.limits.max_evaluations = 0;
    const Expression quad = make_add({make_pow(X(), number(2)), number(-2)});
    const FindRootResult starved = find_root({quad}, {StartPoint{X(), number(3)}}, no_budget);
    check(starved.point.empty() && !starved.converged() &&
              starved.status == NumericStatus::EvaluationLimit &&
              starved.failure == FailureKind::ResourceLimit && starved.evaluations == 0,
          "find_root com max_evaluations=0: ausência ResourceLimit, sem testemunha");
    // Varredura completa sem raízes (x²+2 e constante 5): GoalNotReached,
    // não Converged/None com reason NonGaussianRootPair.
    const RootsResult no_roots = n_roots(make_add({make_pow(X(), number(2)), number(2)}), X());
    check(!no_roots.complete && no_roots.roots.empty() && !no_roots.converged() &&
              no_roots.status == NumericStatus::GoalNotReached &&
              no_roots.failure == FailureKind::None && no_roots.reason == FailureDetail::None,
          "n_roots(x^2+2): scan completo sem raízes distingue-se de witness");
    const RootsResult constant = n_roots(number(5), X());
    check(!constant.complete && constant.roots.empty() &&
              constant.status == NumericStatus::GoalNotReached &&
              constant.reason == FailureDetail::None,
          "n_roots(5): constante sem raízes também GoalNotReached, sem reason");
  }

  return report("gaussian_foundation");
}

}  // namespace

SYM_MATH_REGISTER("gaussian_foundation", "gaussian", symmath_suite_gaussian_foundation)