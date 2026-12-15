// solver_quartic_factor_test.cpp — GAP-AJ/SHC-065: quarticas REDUTÍVEIS sobre Q sem raízes
// racionais passam a fechar por fatoração-Q explícita (Gauss) + duas Bhaskara nos fatores.
// Esperados INDEPENDENTES (M1): fatorações e raízes calculadas à mão fora do motor, com
// verificação de expansão em Fraction e residuais mpmath dps=50 documentados em
// tmp/exec-gap-aj/independent_expected.txt (espelho desta sessão). Recusas mantidas são
// AFIRMAÇÕES de canal (M3): failure NotSupported ou proven_empty tipado, nunca vazio mudo.
#include "harness.hpp"
// Acessoor interno do dono único sob teste diretamente (DEC-63 ii/iii: o TU exercita
// rational_quartic_q_factors na unidade privada, caminho que a pública de solve cobre só
// indiretamente — justificativa A3 da casa).
#include "solver/cardano_detail.hpp"

#include <complex>
#include <cmath>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

// pol({...}) monta o polinômio em grau CRESCENTE (mesma convenção do DensePoly da casa).
Expression poly(std::vector<Expression> coeffs) {
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < coeffs.size(); ++k) {
    if (coeffs[k].is_null()) continue;
    const Expression power = k == 0
        ? coeffs[k]
        : make_mul({coeffs[k], pow(X(), number(static_cast<long long>(k)))});
    terms.push_back(power);
  }
  return terms.size() == 1 ? terms.front() : make_add(std::move(terms));
}

SolutionSet solve_quartic(const Expression& polynomial, SolveDomain domain) {
  SolveOptions settings;
  settings.domain = domain;
  settings.closed_form = ClosedFormPolicy::Radicals;   // Radicals: recusa tipada sem RootOf
  return solve({cond_equal(polynomial, number(0))}, {X()}, Assumptions{}, settings);
}

std::vector<Expression> published_roots(const SolutionSet& solved) {
  std::vector<Expression> roots;
  for (const std::vector<Replacement>& bindings : solved.solutions)
    if (!bindings.empty()) roots.push_back(bindings.front().to);
  return roots;
}

// --- Avaliador PRIVADO do teste (padrão M-HOST de solver_solve_test.cpp): conhece só as
// fábricas que este lote emite (Rational/Add/Mul/Pow de expoente racional/Complex). ---

double rational_to_double(const Rational& value) {
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

bool eval_real(const Expression& node, double& out) {   // somente formas reais deste lote
  out = 0.0;
  switch (node.type()) {
    case NodeType::Rational: out = rational_to_double(node.rational_value()); return true;
    case NodeType::Add:
    case NodeType::Mul: {
      double acc = node.type() == NodeType::Add ? 0.0 : 1.0;
      for (const Expression& child : node.args()) {
        double part = 0.0;
        if (!eval_real(child, part)) return false;
        acc = node.type() == NodeType::Add ? acc + part : acc * part;
      }
      out = acc;
      return true;
    }
    default: break;
  }
  if (node.type() != NodeType::Pow || node.args().size() != 2) return false;
  const auto exponent = node.args()[1].try_rational();
  double base = 0.0;
  if (!exponent || !eval_real(node.args()[0], base)) return false;
  out = std::pow(base, static_cast<double>(exponent->numerator().to_long_long()) /
                           static_cast<double>(exponent->denominator().to_long_long()));
  return true;
}

bool eval_root(const Expression& root, std::complex<double>& out) {
  out = 0.0;
  if (is_complex_number(root)) {
    double re = 0.0;
    double im = 0.0;
    if (!eval_real(complex_real_part(root), re) ||
        !eval_real(complex_imaginary_part(root), im)) return false;
    out = std::complex<double>(re, im);
    return true;
  }
  double real = 0.0;
  return eval_real(root, real) && (out = std::complex<double>(real, 0.0), true);
}

// Resíduo EXATO-em-double de p(z) via Horner sobre coeficientes À MÃO (grau crescente).
double residual_at(const std::vector<double>& ascending_coeffs, const std::complex<double>& z) {
  std::complex<double> acc{0.0, 0.0};
  for (auto it = ascending_coeffs.rbegin(); it != ascending_coeffs.rend(); ++it)
    acc = acc * z + std::complex<double>(*it, 0.0);
  return std::abs(acc);
}

bool matches_expected(const std::vector<std::complex<double>>& got,
                      const std::vector<std::complex<double>>& expected) {
  if (got.size() != expected.size()) return false;
  for (const std::complex<double>& want : expected) {
    bool found = false;
    for (const std::complex<double>& have : got)
      if (std::abs(have - want) <= tol_complex) { found = true; break; }
    if (!found) return false;
  }
  return true;
}

void gaj01_fatoravel_complex() {
  group("gaj01_redutivel_x4_x2_1_complex");
  // x⁴+x²+1 = (x²+x+1)(x²−x+1) [à mão]; raizes (±1±i√3)/2 por Bhaskara à mao.
  const SolutionSet solved = solve_quartic(poly({number(1), number(0), number(1), number(0),
                                                 number(1)}),
                                          SolveDomain::Complex);
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None,
        "GAP-AJ/SHC-065: x⁴+x²+1 fecha COMPLETE sob Complex (recusa-honesta virou publicação)");
  std::vector<std::complex<double>> got;
  for (const Expression& root : published_roots(solved)) {
    std::complex<double> z{0.0, 0.0};
    check(eval_root(root, z), "raiz publicada é avaliável pelas fábricas deste lote");
    got.push_back(z);
  }
  const double s3 = std::sqrt(3.0);
  check(matches_expected(got, {{-0.5, s3 / 2}, {-0.5, -s3 / 2}, {0.5, s3 / 2}, {0.5, -s3 / 2}}),
        "as 4 raízes batem com Bhaskara À MAO ((±1±i√3)/2) em tol_complex");
  double worst = 0.0;
  for (const std::complex<double>& z : got)
    worst = std::max(worst, residual_at({1, 0, 1, 0, 1}, z));
  check(worst <= tol_complex, "resíduo |p(z)| ≤ tol_complex na equação ORIGINAL (substituição-de-volta)");
}

void gaj02_fatoravel_real_proven_empty() {
  group("gaj02_redutivel_x4_x2_1_real");
  // Os 4 pares... nenhum par real: cada fator tem disc<0 exato ⇒ AUSÊNCIA PROVADA, não silêncio.
  const SolutionSet solved = solve_quartic(poly({number(1), number(0), number(1), number(0),
                                                 number(1)}),
                                          SolveDomain::Real);
  check(solved.proven_empty(),
        "GAP-AJ: sob Real, x⁴+x²+1 é proven_empty TIPADO (disc<0 em ambos os fatores = prova)");
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None,
        "canal de procedência: Complete+None, ausência vira fato (M3)");
}

void gaj03_fator_repetido() {
  group("gaj03_fator_quadratico_repetido");
  // (x²+x+1)² = x⁴+2x³+3x²+2x+1 [expansão à mão]; raIZES duplas (−1±i√3)/2, dedup canônico.
  const SolutionSet solved = solve_quartic(poly({number(1), number(2), number(3), number(2),
                                                 number(1)}),
                                          SolveDomain::Complex);
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None,
        "fator repetido fecha Complete");
  const std::vector<Expression> roots = published_roots(solved);
  check(roots.size() == 2, "raizes duplicadas deduplicam (conjunto-solução, precedentes even/Ferrari)");
  double worst = 0.0;
  for (const Expression& root : roots) {
    std::complex<double> z{0.0, 0.0};
    if (eval_root(root, z)) worst = std::max(worst, residual_at({1, 2, 3, 2, 1}, z));
  }
  check(worst <= tol_complex, "residuais das raízes duplas ≤ tol_complex");
}

void gaj04_lider_nao_monico() {
  group("gaj04_lider_nao_monico_4x4_mais_1");
  // 4x⁴+1 = (2x²+2x+1)(2x²−2x+1) [(2x²+1)²−(2x)² à mão]; raizes (±1±i)/2.
  const SolutionSet solved = solve_quartic(poly({number(1), number(0), number(0), number(0),
                                                 number(4)}),
                                          SolveDomain::Complex);
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None,
        "lider 4 (não mônico) fecha Complete");
  std::vector<std::complex<double>> got;
  for (const Expression& root : published_roots(solved)) {
    std::complex<double> z{0.0, 0.0};
    check(eval_root(root, z), "raiz avaliável");
    got.push_back(z);
  }
  check(matches_expected(got, {{-0.5, 0.5}, {-0.5, -0.5}, {0.5, 0.5}, {0.5, -0.5}}),
        "raízes batem com (±1±i)/2 à mao em tol_complex");
}

void gaj05_coeficientes_racionais_nao_inteiros() {
  group("gaj05_fatores_racionais_nao_inteiros");
  // x⁴+(11/4)x²+(1/2)x+2 = (x²+x/2+1)(x²−x/2+2) [c+e+bd=11/4; be+cd=1/2; ce=2 à mão].
  const SolutionSet solved = solve_quartic(poly({rational(2, 1), rational(1, 2), rational(11, 4),
                                                 number(0), number(1)}),
                                          SolveDomain::Complex);
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None,
        "coeficientes racionais non-inteiros fecham Complete (Gauss via escala L)");
  double worst = 0.0;
  std::size_t count = 0;
  for (const Expression& root : published_roots(solved)) {
    std::complex<double> z{0.0, 0.0};
    if (eval_root(root, z)) {
      worst = std::max(worst, residual_at({2, 0.5, 2.75, 0, 1}, z));
      ++count;
    }
  }
  check(count == 4 && worst <= tol_complex,
        "4 raízes −1/4±i√15/4 e 1/4±i√31/4 com resíduo ≤ tol_complex (Bhaskara à mao)");
}

void gaj06_lider_negativo_proporcional() {
  group("gaj06_lider_negativo_proporcional");
  // −2x⁴−2x²−2 = −2·(x⁴+x²+1): mesmas raízes complexas ⇒ sob Real permanece ausência provada.
  const SolutionSet solved = solve_quartic(poly({number(-2), number(0), number(-2), number(0),
                                                 number(-2)}),
                                          SolveDomain::Real);
  check(solved.proven_empty(), "lider negativo proporcional: proven_empty sob Real (sem flip de sinal)");
}

void gaj07_irredutiveis_permanecem_recusando() {
  group("gaj07_irredutiveis_permanecem_recusando");
  // GAP-AI/GAP-AK CONTINUAM FECHADOS: sem witness de fatoração exhausta, a recusa é AFIRMADA.
  const std::pair<const char*, std::vector<Expression>> cases[] = {
      {"x⁴−x−1", {number(-1), number(-1), number(0), number(0), number(1)}},
      {"x⁴+x+1", {number(1), number(1), number(0), number(0), number(1)}},
      {"Φ₅", {number(1), number(1), number(1), number(1), number(1)}},
      {"x⁴+x²+2 (perturbação)", {number(2), number(0), number(1), number(0), number(1)}},
  };
  for (const auto& item : cases) {
    const SolutionSet solved = solve_quartic(poly(item.second), SolveDomain::Complex);
    check(solved.status != SolveStatus::Complete &&
              solved.failure == FailureKind::NotSupported && solved.solutions.empty(),
          std::string("irredutível ") + item.first +
          " PERMANECE recusando not-supported tipado (GAP-AI não aberto)");
  }
}

void gaj08_fora_do_escopo() {
  group("gaj08_grau5_grau6_simbolo_seguem_recusando");
  const SolutionSet quintic = solve_quartic(poly({number(-1), number(0), number(0), number(0),
                                                  number(0), number(1)}),
                                           SolveDomain::Complex);
  check(quintic.failure == FailureKind::NotSupported && quintic.solutions.empty(),
        "grau 5 segue Abel-Ruffini: recusa tipada intacta");
  const SolutionSet sextic = solve_quartic(poly({number(-1), number(-1), number(0), number(0),
                                                 number(0), number(0), number(1)}),
                                          SolveDomain::Complex);
  check(sextic.failure == FailureKind::NotSupported && sextic.solutions.empty(),
        "grau 6 irredutível sem raiz racional (x⁶−x−1) fora do escopo: recusa tipada intacta");
  const SolutionSet symbolic = solve_quartic(make_add({make_mul({symbol("a"), pow(X(), number(4))}),
                                                       pow(X(), number(2)), number(1)}),
                                             SolveDomain::Complex);
  check(symbolic.failure == FailureKind::NotSupported && symbolic.solutions.empty(),
        "coeficiente SIMBÓLICO sem hypothesis segue recusando (nenhuma fabricação paramétrica)");
}

// --- [GAP-AO/SHC-080 fatia-ii / DEC-63] acessoor de FATORES racionais mônicos do dono único ----
// Esperados À MAO [exact]: p(x)=F(Lx)/L⁴ com witness inteiro (b,c,d,e) ⇒ fatores x²+(b/L)x+c/L².
// Conferência independente: expansão do produto em Fraction está em
// tmp/exec-gap-ao/independent_expected.txt (partes 1–2, MATCH nas quatro famílias).
solver_detail::DensePoly dense_of(const std::initializer_list<long long> numerators,
                                  const std::initializer_list<long long> denominators) {
  solver_detail::DensePoly poly;
  auto num_it = numerators.begin();
  auto den_it = denominators.begin();
  for (; num_it != numerators.end(); ++num_it, ++den_it)
    poly.push_back(Rational(*num_it, *den_it));
  return poly;
}

bool factors_match(std::optional<solver_detail::RationalQuarticFactorization> got,
                   const solver_detail::DensePoly& expect_a,
                   const solver_detail::DensePoly& expect_b) {
  if (!got) return false;
  const bool direct = got->first == expect_a && got->second == expect_b;
  const bool swapped = got->first == expect_b && got->second == expect_a;
  return direct || swapped;   // ordem dos fatores é detalhe interno; o PAR é o contrato
}

void gao01_acessor_fatores_racionais() {
  group("gao01_acessor_fatores_racionais_monicos");
  using solver_detail::rational_quartic_q_factors;
  // x⁴+x²+1 monico ⇒ L=1: (x²+x+1)(x²−x+1) [expansão verificada à mao]
  check(factors_match(rational_quartic_q_factors(dense_of({1, 0, 1, 0, 1}, {1, 1, 1, 1, 1}), 64),
                      dense_of({1, 1, 1}, {1, 1, 1}), dense_of({1, -1, 1}, {1, 1, 1})),
        "DEC-63: x⁴+x²+1 devolve o par mônico {(x²+x+1),(x²−x+1)} [exact à mao]");
  // x⁴+4 ⇒ (x²+2x+2)(x²−2x+2) (Sophie Germain) [expansão à mao, MATCH no espelho]
  check(factors_match(rational_quartic_q_factors(dense_of({4, 0, 0, 0, 1}, {1, 1, 1, 1, 1}), 64),
                      dense_of({2, 2, 1}, {1, 1, 1}), dense_of({2, -2, 1}, {1, 1, 1})),
        "DEC-63: x⁴+4 devolve o par mônico {(x²+2x+2),(x²−2x+2)} [exact à mao]");
  // 4x⁴+1: L=4, F=s⁴+64=(s²−4s+8)(s²+4s+8) ⇒ p=(x²−x+½)(x²+x+½) [à mao]
  check(factors_match(rational_quartic_q_factors(dense_of({1, 0, 0, 0, 4}, {1, 1, 1, 1, 1}), 64),
                      dense_of({1, 1, 1}, {2, 1, 1}), dense_of({1, -1, 1}, {2, 1, 1})),
        "DEC-63: 4x⁴+1 escala por L=4 e devolve {(x²+x+1/2),(x²−x+1/2)} [exact à mao]");
}

void gao02_acessor_recusas_tipadas() {
  group("gao02_acessor_irredutiveis_e_fora_do_escopo");
  using solver_detail::rational_quartic_q_factors;
  // x⁴+4x²+2 IRREDUTÍVEL sobre Q (Eisenstein p=2) ⇒ nullopt; GAP-AI/AK permanecem fechados.
  check(!rational_quartic_q_factors(dense_of({2, 0, 4, 0, 1}, {1, 1, 1, 1, 1}), 64).has_value(),
        "DEC-63: irredutível Eisenstein-p=2 segue nullopt (ausência honesta, GAP-AI/AK fechados)");
  // grau fora de 4: nullopt por construção do contrato (size!=5)
  check(!rational_quartic_q_factors(dense_of({-1, 0, 0, 0, 0, 1}, {1, 1, 1, 1, 1, 1}), 64)
             .has_value(),
        "DEC-63: grau 5 fora do escopo da fatoração quártica: nullopt tipado");
  check(!rational_quartic_q_factors(dense_of({1, 0, 1, 0, 0}, {1, 1, 1, 1}), 64).has_value(),
        "DEC-63: lider zero (não-quártico) devolve nullopt, jamais palpite");
}

}  // namespace

static int symmath_suite_solver_quartic_factor() {
  gaj01_fatoravel_complex();
  gaj02_fatoravel_real_proven_empty();
  gaj03_fator_repetido();
  gaj04_lider_nao_monico();
  gaj05_coeficientes_racionais_nao_inteiros();
  gaj06_lider_negativo_proporcional();
  gaj07_irredutiveis_permanecem_recusando();
  gaj08_fora_do_escopo();
  gao01_acessor_fatores_racionais();
  gao02_acessor_recusas_tipadas();
  return report("GAP-AJ quarticas redutiveis sobre Q");
}

SYM_MATH_REGISTER("solver_quartic_factor", "solver", symmath_suite_solver_quartic_factor)
