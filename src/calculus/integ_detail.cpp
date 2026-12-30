// integ_detail.cpp — planejamento algébrico das técnicas L7/L8/L9 de integração.
// Ver o header para o contrato. Resumo: divisão imprópria via camada canônica compartilhada
// (canon_poly_div), frações parciais sobre Q por teorema das raízes racionais + Ruffini
// (primitivas READ-ONLY de solver/solve_detail.cpp; a técnica espelha solve.cpp sem editá-lo),
// coeficientes por cover-up (G&R 2.102), quadrática por 2.103-5, classificação LIATE pura.
// Nenhuma função daqui FECHA resultado: tudo é proposta confirmada pelo oráculo em integrate.cpp.
#include "internal/ast_args.hpp"
#include <climits>
#include "internal/rat_detail.hpp"   // detail::rat_abs (dono único do |·| racional)
#include "integ_detail.hpp"

#include "calc_detail.hpp"
#include "internal/poly_canon.hpp"
#include "internal/nonzero_canon.hpp"   // [CANON-NONZERO] leitura do expoente + teto compartilhados
#include "internal/fn_catalog.hpp"
#include "internal/trace.hpp"
#include "solver/solve_detail.hpp"
#include "solver/cardano_detail.hpp"   // [DEC-63/GAP-AO] dono único da fatoração-Q de quarticas
#include "symmath/algebra/expand.hpp"
#include "symmath/calculus/integrate.hpp"   // [ABSTRACT-S2B] IteratedRange (tipo do contrato público)

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace symmath {
namespace calc_integ {
// Declaracoes locais (uso so neste TU; removidas do header de detalhe).
Expression expr_poly_render(const ExprPoly& coeffs, const Expression& var);
std::optional<ImproperSplit> param_divide(const ExprPoly& numerator, const ExprPoly& denominator, const Expression& var);
std::optional<Expression> symbolic_square_root(const Expression& radicand);


using calc_detail::scale_by;

Expression make_log_abs(const Expression& f, const Assumptions& assumptions) {
  if (prove(f, Property::Positive, assumptions) == TruthValue::True) return log(f);
  if (prove(f, Property::Negative, assumptions) == TruthValue::True) {
    // Negate term-wise for Add (sin(x)-2 -> 2-sin(x)) instead of -1*(sin(x)-2).
    if (f.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(f) > 0) {
      std::vector<Expression> negated;
      for (std::size_t i = 0; i < ast_arg_count(f); ++i)
        negated.push_back(calc_detail::fold_exact(make_mul({number(-1), ast_arg_at(f, i)})));
      return log(calc_detail::fold_exact(make_add(negated)));
    }
    return log(calc_detail::fold_exact(make_mul({number(-1), f})));
  }
  return log(make_fn(FnKind::Abs, {f}));
}

// [INT-03 docs TODO/GAP parciais] Primitiva de parcela com q na POTÊNCIA p≥2 (família G&R
// 2.173): definida abaixo de quadratic_antiderivative; declarada aqui para o dispatch.
std::optional<Expression> quad_power_primitive(const QuadraticPiece& piece, const Expression& var,
                                               const Assumptions& assumptions);

namespace {

using solver_detail::DensePoly;

constexpr std::size_t kCanonBudget = 4096;
constexpr std::size_t kMaxRootProbes = 1024;    // teto honesto de sondagens (ausência > loop)
constexpr std::size_t kMaxPoleConditions = 16;

// --- utilidades densas (grau CRESCENTE, mesma convenção de solver_detail) ------------------

/**
 * @details Multiplica cada coeficiente de um polinômio denso crescente por um racional exato.
 * @param poly polinômio denso.
 * @param factor fator racional.
 * @return Polinômio escalado, na mesma convenção crescente.
 */
DensePoly scalar_times(const DensePoly& poly, const Rational& factor) {
  DensePoly out;
  out.reserve(poly.size());
  for (const Rational& coeff : poly) out.push_back(canon_rat_mul(coeff, factor));
  return out;
}

/**
 * @details a − b com padding de zeros: base do passo "phi ← phi − A·ĥ" do cover-up.
 * @return DensePoly produzido pela operação.
 */
DensePoly poly_minus(const DensePoly& left, const DensePoly& right) {
  const std::size_t size = std::max(left.size(), right.size());
  DensePoly out(size, Rational{});
  for (std::size_t i = 0; i < size; ++i) {
    const Rational a = i < left.size() ? left[i] : Rational{};
    const Rational b = i < right.size() ? right[i] : Rational{};
    out[i] = canon_rat_add(a, canon_rat_neg(b));
  }
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}

/**
 * @details Indica se todos os coeficientes de um polinômio denso são zero.
 * @param poly polinômio denso.
 * @return True quando nenhum coeficiente é diferente de zero.
 */
bool is_zero_poly(const DensePoly& poly) {
  for (const Rational& coeff : poly)
    if (!coeff.is_zero()) return false;
  return true;
}

// --- L9: normalização par Num/Den + divisão -----------------------------------------------

struct NormalizedRational {
  CanonPoly num;
  CanonPoly den;
  CanonAtoms atoms;      // registro único compartilhado (canon_render reconstrói Expressions)
  // [POLÍTICA-STRINGS] var_key removido: campo morto (nunca lido) que materializava texto
  // transitório — a identidade da variável vive no MonoKey/AtomId já canônico.
};

/**
 * @details Ambos lados polynomializáveis E univariados em `var`; registra átomos p/ canon_render.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<NormalizedRational> normalize_pair(const Expression& numerator,
                                                 const Expression& denominator,
                                                 const Expression& var) {
  CanonBudget budget{kCanonBudget};
  const auto key = canon_atom_key(var, budget);
  if (!key) return std::nullopt;
  NormalizedRational pair;
  const AtomId var_atom = atom_intern(*key);   // [POLÍTICA-STRINGS] borda única texto→ID
  const auto num_poly = canon_polynomial(numerator, Assumptions{}, budget, &pair.atoms);
  const auto den_poly = canon_polynomial(denominator, Assumptions{}, budget, &pair.atoms);
  if (!num_poly || !den_poly) return std::nullopt;
  pair.num = *num_poly;
  pair.den = *den_poly;
  if (pair.num.empty() && pair.den.empty()) return std::nullopt;
  for (const CanonPoly* side : {&pair.num, &pair.den})
    for (const auto& entry : *side)
      // [POLÍTICA-STRINGS] univariado verificado por ID internado (semântica idêntica).
      if (entry.first.size() > 1 ||
          (entry.first.size() == 1 && entry.first[0].first != var_atom))
        return std::nullopt;   // outro átomo: paramétrico/multi-variado — ausência honesta
  return pair;
}

/**
 * @details Determina o maior grau em `var` presente em um polinômio canônico.
 * @param poly polinômio canônico.
 * @return Grau máximo, ou 0 quando não há monômio com variável.
 */
long long degree_in_var(const CanonPoly& poly) {
  long long degree = 0;
  for (const auto& entry : poly)
    if (!entry.first.empty())
      degree = std::max(degree, static_cast<long long>(entry.first[0].second));
  return degree;
}

// --- sondagem de raízes racionais (teorema das raízes racionais; técnica de solve.cpp) ------

/**
 * @details Calcula o mínimo múltiplo comum de dois inteiros, devolvendo 1 quando o mdc é zero.
 * @param a primeiro inteiro.
 * @param b segundo inteiro.
 * @return mmc(a, b).
 */
Integer lcm_two(const Integer& a, const Integer& b) {
  const Integer g = igcd(a, b);
  return g.is_zero() ? Integer{1} : a / g * b;
}

/**
 * @details Calcula o mmc dos denominadores de todos os coeficientes de um polinômio denso.
 * @param poly polinômio denso.
 * @return Escala inteira comum dos denominadores.
 */
Integer coefficient_scale(const DensePoly& poly) {
  Integer scale{1};
  for (const Rational& coeff : poly) scale = lcm_two(scale, coeff.denominator());
  return scale;
}

struct RootProbe {
  std::optional<Rational> root;
  bool probe_budget_hit = false;
};

/**
 * @details Próxima raiz racional: candidatos p/q com p | (L·a₀) e q | (L·aₙ), L = mmc dos denominadores (raízes de f são raízes de L·f).
 * @return RootProbe produzido pela operação.
 * @note Ordem determinística: q crescente, p crescente, + antes de −; teto de sondagens devolve probe_budget_hit (ausência honesta, nunca lista truncada silenciosa).
 */
RootProbe next_rational_root(const DensePoly& poly) {
  RootProbe probe;
  if (poly.size() < 2) return probe;
  if (poly[0].is_zero()) probe.root = Rational{0};
  const Integer scale = coefficient_scale(poly);
  const auto tops = solver_detail::divisor_candidates(
      canon_rat_mul(poly[0], Rational(scale)).numerator(), kMaxRootProbes);
  const auto leads = solver_detail::divisor_candidates(
      canon_rat_mul(poly.back(), Rational(scale)).numerator(), kMaxRootProbes);
  if (!tops || !leads) {
    probe.probe_budget_hit = true;
    return probe;
  }
  std::size_t probes = 0;
  for (const Rational& q : *leads)
    for (const Rational& p : *tops) {
      const auto quotient = canon_rat_div(p, q);
      if (!quotient) continue;
      for (int sign = 0; sign < 2; ++sign) {
        if (++probes > kMaxRootProbes) return RootProbe{std::nullopt, true};
        const Rational candidate = sign == 0 ? *quotient : canon_rat_neg(*quotient);
        if (solver_detail::poly_value(poly, candidate).is_zero()) return RootProbe{candidate, false};
      }
    }
  return probe;
}

struct StrippedFactor {
  DensePoly residual;
  int multiplicity = 0;
};

/**
 * @details Remove (x−root)^mult de `poly` (Ruffini repetido), devolvendo o cofator residual e a multiplicidade extraída.
 * @return Residual após a deflação e multiplicidade extraída (0 quando a primeira deflação falha).
 */
StrippedFactor strip_factor(DensePoly poly, const Rational& root) {
  int multiplicity = 0;
  while (true) {
    const auto deflated = solver_detail::deflate_by_root(poly, root);
    if (!deflated) break;
    poly = *deflated;
    ++multiplicity;
  }
  return StrippedFactor{std::move(poly), multiplicity};
}

// Fatoração em lineares (x−a)^m até residuar grau ≤ 2; supported=false quando resta grau >= 3
// sem raiz racional (território Cardano — fora do escopo L8, ausência honesta).
struct LinearFactorization {
  std::vector<std::pair<Rational, int>> groups;   // (raiz, multiplicidade) ordem determinística
  DensePoly residual;                             // constante (tudo extraído) ou quadrática
  bool supported = true;
};

/**
 * @details Fatora linearmente um denominador denso por raízes racionais repetidas, até residuar constante ou quadrática.
 * @param denominator denominador denso.
 * @return Grupos (raiz, multiplicidade), resíduo e flag de suporte quando o resíduo tem grau maior que 2 sem raiz.
 */
LinearFactorization factor_linear_part(const DensePoly& denominator) {
  LinearFactorization result;
  result.residual = denominator;
  while (result.residual.size() >= 2) {
    const RootProbe probe = next_rational_root(result.residual);
    if (!probe.root) {
      result.supported = !probe.probe_budget_hit && result.residual.size() != 2;
      break;
    }
    const StrippedFactor stripped = strip_factor(result.residual, *probe.root);
    result.residual = std::move(stripped.residual);
    result.groups.emplace_back(*probe.root, stripped.multiplicity);
  }
  return result;
}

/**
 * @details Termo elementar A/(x−a)^j pronto para recursão na tabela de integrate.cpp.
 * @return Expression produzido pela operação.
 */
Expression linear_term(const Rational& coeff, const Rational& root, int power,
                       const Expression& var) {
  const Expression base = make_add({var, canon_rat_expr(canon_rat_neg(root))});
  return make_mul({canon_rat_expr(coeff), make_pow(base, number(-power))});
}

struct CoverUpResult {
  std::vector<Expression> terms;   // frações elementares emitidas
  DensePoly tail_num;              // numerador restante
  DensePoly tail_den;              // denominador restante (constante ou quadrática)
};
struct LinearFamilyOutcome {
  DensePoly current;                  // phi após subtrair a família e deflacionar por (x−root)
  std::vector<Expression> terms;      // frações elementares emitidas, em ordem decrescente de potência
};

/**
 * @details Família A_m..A_1 de um fator na posição atual do cover-up (helper isolado para manter os corpos curtos; qualquer falha de exatidão aborta a decomposição inteira).
 * @return Estado atualizado e termos emitidos, ou nullopt quando alguma divisão exata falha.
 */
std::optional<LinearFamilyOutcome> emit_linear_family(const DensePoly& current,
                                                      const DensePoly& cofactor,
                                                      const Rational& root, int multiplicity,
                                                      const Expression& var) {
  DensePoly next = current;
  std::vector<Expression> terms;
  for (int power = multiplicity; power >= 1; --power) {
    const Rational cofactor_at_root = solver_detail::poly_value(cofactor, root);
    if (cofactor_at_root.is_zero()) return std::nullopt;
    const auto coeff = canon_rat_div(solver_detail::poly_value(next, root), cofactor_at_root);
    if (!coeff) return std::nullopt;
    if (!coeff->is_zero()) terms.push_back(linear_term(*coeff, root, power, var));
    next = poly_minus(next, scalar_times(cofactor, *coeff));
    if (next.empty()) break;
    const auto deflated = solver_detail::deflate_by_root(next, root);
    if (!deflated) return std::nullopt;
    next = *deflated;
  }
  return LinearFamilyOutcome{std::move(next), std::move(terms)};
}

/**
 * @details Método do cover-up (G&R 2.102): para cada fator (x−a)^m, da ordem máxima para a mínima, A_j = phi(a)/ĥ(a)  com ĥ = den sem (x−a)^m;  phi ← (phi − A_j·ĥ)/(x−a).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Toda aritmética é racional EXATA; qualquer desalinhamento vira nullopt (nunca palpite).
 */
std::optional<CoverUpResult> cover_up(const DensePoly& denominator, const DensePoly& numerator,
                                      const std::vector<std::pair<Rational, int>>& groups,
                                      const Expression& var) {
  CoverUpResult result;
  DensePoly rest = denominator;
  DensePoly current = numerator;
  for (const auto& [root, multiplicity] : groups) {
    DensePoly cofactor = rest;
    for (int j = 0; j < multiplicity; ++j) {
      const auto divided = solver_detail::deflate_by_root(cofactor, root);
      if (!divided) return std::nullopt;
      cofactor = *divided;
    }
    const auto family = emit_linear_family(current, cofactor, root, multiplicity, var);
    if (!family) return std::nullopt;
    current = std::move(family->current);
    result.terms.insert(result.terms.end(), family->terms.begin(), family->terms.end());
    rest = cofactor;
  }
  result.tail_num = current;
  result.tail_den = rest;
  return result;
}

/**
 * @details Parcela do caminho legado: cauda única (Ax²+Bx+C, Mx+N) vira um QuadraticPiece.
 * @return QuadraticPiece produzido pela operação.
 */
QuadraticPiece single_piece(const DensePoly& tail_den, const DensePoly& tail_num) {
  QuadraticPiece piece;
  piece.quad = tail_den;                                       // [C, B, A] crescente
  piece.n_coeff = tail_num.empty() ? Rational{} : tail_num[0];
  piece.m_coeff = tail_num.size() == 2 ? tail_num[1] : Rational{};
  return piece;
}

/**
 * @details Encerramento do plano próprio: valida o resíduo e carrega as parcelas quadráticas.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note extra_pieces não-vazio (INT-02): cauda multi-quadrática já DECOMPSTA E PROVADA pela identidade
 * em prove_multi_identity — nada resta para validar aqui.
 */
std::optional<ProperPlan> assemble_plan(const CoverUpResult& covered,
                                        const std::vector<QuadraticPiece>& extra_pieces) {
  ProperPlan plan;
  plan.terms = covered.terms;
  if (!extra_pieces.empty()) {
    plan.quadratic = true;
    plan.quad_pieces = extra_pieces;
    return plan;
  }
  const bool has_quadratic = covered.tail_den.size() == 3;
  if (covered.tail_den.size() > 3) return std::nullopt;               // resíduo estranho
  if (!has_quadratic && !is_zero_poly(covered.tail_num)) return std::nullopt;
  if (!has_quadratic) return plan;                                    // só frações lineares
  if (covered.tail_num.size() > 2) return std::nullopt;               // numerador > grau 1
  plan.quadratic = true;
  plan.quad_pieces.push_back(single_piece(covered.tail_den, covered.tail_num));
  return plan;
}

// --- INT-02: cauda multi-fator — produto de QUÂDRATIVAS irredutíveis distintas sobre Q ---------
// Técnica genérica (sem tabela de respostas): quando o resíduo R(x) da extração linear é
// puramente PAR (R(x) = G(x²)) e G(u) fatora COMPLETO em raízes racionais DISTINTAS via o
// MESMO machinery de teorema-das-raízes-racionais + Ruffini das fatorações lineares, vale a
// decomposição clássica (G&R 2.102/2.103) com cisão de paridade única phi = alpha(x²)+x·beta(x²):
//   * cada metade passa pelo cover-up de fatores LINEARES distintos em u: A_i = H(r_i)/Ghat_i(r_i);
//   * volta-se a u=x² gerando as parcelas (M_i·x+N_i)/(x²−r_i); tudo em aritmética racional EXATA.
// Toda decomposição é PROVADA coefficiente-a-coefficiente (prove_multi_identity) antes de aceita.
// Fora da fronteira documentada no header: nullopt honesto, jamais palpite.
constexpr std::size_t kMaxQuadFactors = 16;   // teto honesto de fatores (ausência > explodir)

/**
 * @details Remove zeros finais de um polinômio denso, preservando a convenção crescente.
 * @param poly polinômio denso.
 * @return Polinômio sem coeficientes finais zero.
 */
DensePoly trim_dense(DensePoly poly) {
  while (!poly.empty() && poly.back().is_zero()) poly.pop_back();
  return poly;
}

/**
 * @details Soma dois polinômios densos com preenchimento de zeros e remoção de zeros finais.
 * @param left primeiro polinômio.
 * @param right segundo polinômio.
 * @return Soma densa aparada.
 */
DensePoly dense_add(const DensePoly& left, const DensePoly& right) {
  const std::size_t size = std::max(left.size(), right.size());
  DensePoly out(size, Rational{});
  for (std::size_t i = 0; i < size; ++i) {
    const Rational a = i < left.size() ? left[i] : Rational{};
    const Rational b = i < right.size() ? right[i] : Rational{};
    out[i] = canon_rat_add(a, b);
  }
  return trim_dense(std::move(out));
}

/**
 * @details Produto densos (grau CRESCENTE), resto truncado a zero — mesma semântica do poly_mul paramétrico da camada ExprPoly, sobre Racionais puros (solver_detail::DensePoly).
 * @return DensePoly produzido pela operação.
 */
DensePoly dense_mul(const DensePoly& left, const DensePoly& right) {
  if (left.empty() || right.empty()) return {};
  DensePoly out(left.size() + right.size() - 1, Rational{});
  for (std::size_t i = 0; i < left.size(); ++i)
    for (std::size_t j = 0; j < right.size(); ++j)
      out[i + j] = canon_rat_add(out[i + j], canon_rat_mul(left[i], right[j]));
  return trim_dense(std::move(out));
}

/**
 * @details Lê G(u) de R(x): coeficientes ímpares DEVEM ser zero (fronteira do domínio — resíduos com termo ímpar exigem fatoração quártica geral/resolvente cúbica, fora do domínio racional).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<DensePoly> even_restriction(const DensePoly& residual) {
  DensePoly even_u;
  for (std::size_t i = 0; i < residual.size(); ++i) {
    if (i % 2 != 0 && !residual[i].is_zero()) return std::nullopt;
    if (i % 2 == 0) even_u.push_back(residual[i]);
  }
  even_u = trim_dense(std::move(even_u));
  return even_u.size() >= 2 ? std::optional<DensePoly>{even_u} : std::nullopt;
}

/**
 * @details Fatoração completa de G(u) em raízes racionais SIMPLES e não-nulas (ordem determinística do cover-up linear existente).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Raiz repetida ⇒ POTÊNCIA de quadrática (INT-03, onda seguinte, gap documentado); raiz 0 ⇒ x² redutível; fatoração incompleta ⇒ Cardano/galois: nullopt.
 */
std::optional<std::vector<Rational>> simple_roots_in_u(const DensePoly& poly) {
  std::vector<Rational> roots;
  DensePoly current = poly;
  while (current.size() >= 2) {
    if (roots.size() >= kMaxQuadFactors) return std::nullopt;
    const RootProbe probe = next_rational_root(current);
    if (!probe.root) return std::nullopt;
    const StrippedFactor stripped = strip_factor(current, *probe.root);
    current = std::move(stripped.residual);
    if (stripped.multiplicity != 1 || probe.root->is_zero()) return std::nullopt;
    roots.push_back(*probe.root);
  }
  return roots;
}

/**
 * @details Cisão de paridade única: phi(x) = alpha(x²) + x·beta(x²) (existente e unívoca para todo polinômio; cada metade devolve um polinômio em u com grau < grau de G).
 */
struct ParitySplit {
  DensePoly even_u;   // alpha(u) de phi(x) = alpha(x²) + x·beta(x²)
  DensePoly odd_u;    // beta(u) de phi(x) = alpha(x²) + x·beta(x²)
};

ParitySplit parity_split(const DensePoly& phi) {
  ParitySplit split;
  for (std::size_t i = 0; i < phi.size(); ++i)
    (i % 2 == 0 ? split.even_u : split.odd_u).push_back(phi[i]);
  split.even_u = trim_dense(std::move(split.even_u));
  split.odd_u = trim_dense(std::move(split.odd_u));
  return split;
}

/**
 * @details Cover-up de fatores lineares DISTINTOS em u (a técnica de G&R 2.102 em outra variável): A_i = H(r_i)/Ghat_i(r_i) com Ghat_i = G/(u−r_i).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Impróprio em u ou divisão falha ⇒ nullopt.
 */
std::optional<std::vector<Rational>> cover_up_linear_factors(
    const DensePoly& g, const DensePoly& h, const std::vector<Rational>& roots) {
  if (!h.empty() && h.size() > roots.size()) return std::nullopt;   // grau ≥ nº de fatores
  std::vector<Rational> coeffs;
  for (const Rational& root : roots) {
    const auto cofactor = solver_detail::deflate_by_root(g, root);
    if (!cofactor) return std::nullopt;
    const auto value = canon_rat_div(solver_detail::poly_value(h, root), solver_detail::poly_value(*cofactor, root));
    if (!value) return std::nullopt;
    coeffs.push_back(*value);
  }
  return coeffs;
}

/**
 * @details PROVA interna da decomposição: soma P_i·(c·Π_{j!=i}(x²−r_j)) ≡ phi coefficiente-a-coefficiente (c = lider de R; equivalência exata de DENSEs via aritmética Rational canônica — sem palpite).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool prove_multi_identity(const DensePoly& residual, const std::vector<Rational>& roots,
                          const std::vector<QuadraticPiece>& pieces, const DensePoly& phi) {
  DensePoly lhs;
  for (std::size_t i = 0; i < roots.size(); ++i) {
    DensePoly cofactor{residual.back()};
    for (std::size_t j = 0; j < roots.size(); ++j)
      if (j != i)
        cofactor = dense_mul(cofactor, {canon_rat_neg(roots[j]), Rational{}, Rational{1}});
    DensePoly numerator{pieces[i].n_coeff, pieces[i].m_coeff};
    lhs = dense_add(lhs, dense_mul(trim_dense(numerator), cofactor));
  }
  return lhs == trim_dense(DensePoly(phi));
}

/**
 * @details Núcleo INT-02: (phi, R) → parcelas (M_i·x+N_i)/(x²−r_i), PROVADAS pela identidade acima.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note nullopt em qualquer fronteira do domínio documentada no header — ausência estruturada.
 */
std::optional<std::vector<QuadraticPiece>> multi_quadratic_pieces(
    const DensePoly& numerator, const DensePoly& denominator) {
  const auto even_u = even_restriction(denominator);
  if (!even_u) return std::nullopt;                       // resíduo com termo ímpar: fora
  const auto roots = simple_roots_in_u(*even_u);
  if (!roots || roots->empty()) return std::nullopt;      // fatoração incompleta/INT-03: fora
  const DensePoly phi = trim_dense(numerator);
  if (phi.size() >= denominator.size()) return std::nullopt;   // impróprio: L9 resolve primeiro
  const ParitySplit split = parity_split(phi);
  const auto even_coeffs = cover_up_linear_factors(*even_u, split.even_u, *roots);
  const auto odd_coeffs = cover_up_linear_factors(*even_u, split.odd_u, *roots);
  if (!even_coeffs || !odd_coeffs) return std::nullopt;
  std::vector<QuadraticPiece> pieces;
  for (std::size_t i = 0; i < roots->size(); ++i) {
    QuadraticPiece piece;
    piece.quad = {canon_rat_neg((*roots)[i]), Rational{}, Rational{1}};   // x² − r_i
    piece.n_coeff = (*even_coeffs)[i];
    piece.m_coeff = (*odd_coeffs)[i];
    pieces.push_back(std::move(piece));
  }
  if (!prove_multi_identity(denominator, *roots, pieces, phi)) return std::nullopt;
  return pieces;
}

/**
 * @details Detecção POR CONSTRUÇÃO E PROVA: den = q² exige grau exatamente 4; a = √líder (signo fixado positivo — q e −q têm o mesmo quadrado), B e C seguem das relações de coeficientes (den₃=2ab, den₁=2bc; ramo par b=0 usa den₂=2ac) e o candidato só vale se dense_mul(q,q) RECONSTRÓI den.
 * @return Rational produzido pela operação.
 * @note Nada de lookup: qualquer inconsistência vira ausência estruturada (nullopt).
 */
Rational dense_coeff_at(const DensePoly& poly, std::size_t index) {
  return index < poly.size() ? poly[index] : Rational{};
}

/**
 * @details Recupera o fator quadrático q de um denominador de grau 4 quando é um quadrado perfeito, provando por reconstrução q·q.
 * @param den denominador denso de grau 4.
 * @return Fator quadrático q, ou nullopt quando o candidato não reconstrói o denominador.
 */
std::optional<DensePoly> square_quadratic_candidate(const DensePoly& den) {
  if (den.size() != 5) return std::nullopt;                      // grau tem de ser exatamente 4
  const auto lead = solver_detail::exact_sqrt(dense_coeff_at(den, 4));
  if (!lead || lead->is_zero()) return std::nullopt;
  DensePoly q(3);
  q[2] = *lead;                                                  // [C, B, A] crescente
  if (!dense_coeff_at(den, 3).is_zero()) {                       // ramo B ≠ 0: cadeia den₃→B, den₁→C
    const auto b = canon_rat_div(dense_coeff_at(den, 3), canon_rat_mul(Rational{2}, *lead));
    if (!b || b->is_zero()) return std::nullopt;
    q[1] = *b;
    const auto c = canon_rat_div(dense_coeff_at(den, 1), canon_rat_mul(Rational{2}, *b));
    if (!c) return std::nullopt;
    q[0] = *c;
  } else {                                                       // ramo par (b=0): den₂ = 2AC
    const auto c = canon_rat_div(dense_coeff_at(den, 2), canon_rat_mul(Rational{2}, *lead));
    if (!c) return std::nullopt;
    q[0] = *c;
  }
  const DensePoly trimmed = trim_dense(q);
  return dense_mul(trimmed, trimmed) == trim_dense(DensePoly(den))
             ? std::optional<DensePoly>{trimmed}
             : std::nullopt;                                     // prova por reconstrução
}

/**
 * @details Decomposição própria N/q² = (Ax+B)/q² + (Cx+D)/q resolvida triangularmente em Q exato (x³: Ca=N₃; x²: Cb+Da=N₂; x¹: A=N₁−Cc−Db; x⁰: B=N₀−Dc) e PROVADA pela identidade (Ax+B)+(Cx+D)·q ≡ N coefficiente-a-coefficiente — mesmo padrão de prova do INT-02.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<std::vector<QuadraticPiece>> quad_square_pieces(
    const DensePoly& numerator, const DensePoly& den) {
  const auto base = square_quadratic_candidate(den);
  if (!base) return std::nullopt;                                // não é quadrado perfeito: fora
  const DensePoly phi = trim_dense(numerator);
  if (phi.size() >= 5) return std::nullopt;                      // impróprio: L9 resolve primeiro
  const Rational a = (*base)[2];
  const auto c_coeff = canon_rat_div(dense_coeff_at(phi, 3), a);       // C
  if (!c_coeff) return std::nullopt;
  const Rational d_num = canon_rat_add(
      dense_coeff_at(phi, 2),
      canon_rat_neg(canon_rat_mul(*c_coeff, (*base)[1])));            // N₂ − C·B
  const auto d_coeff = canon_rat_div(d_num, a);                       // D
  if (!d_coeff) return std::nullopt;
  QuadraticPiece upper;
  upper.quad = *base;
  upper.m_coeff = canon_rat_add(dense_coeff_at(phi, 1),                    // A = N₁ − C·c − D·B
      canon_rat_neg(canon_rat_add(canon_rat_mul(*c_coeff, (*base)[0]),
                                  canon_rat_mul(*d_coeff, (*base)[1]))));
  upper.n_coeff = canon_rat_add(dense_coeff_at(phi, 0),                    // B = N₀ − D·c
                                canon_rat_neg(canon_rat_mul(*d_coeff, (*base)[0])));
  upper.power = 2;
  const DensePoly upper_num{upper.n_coeff, upper.m_coeff};
  const DensePoly lower_num{*d_coeff, *c_coeff};
  const DensePoly lhs = dense_add(trim_dense(upper_num), dense_mul(lower_num, *base));
  if (lhs != phi) return std::nullopt;                           // identidade NÃO prova: ausência
  std::vector<QuadraticPiece> pieces{upper};
  if (!(*c_coeff).is_zero() || !(*d_coeff).is_zero()) {
    QuadraticPiece lower;
    lower.quad = *base;
    lower.m_coeff = *c_coeff;
    lower.n_coeff = *d_coeff;
    lower.power = 1;
    pieces.push_back(std::move(lower));
  }
  return pieces;
}

/**
 * @details O dono único solver_detail::rational_quartic_q_factors fornece os fatores mônicos; o consumidor REVERIFICA tudo localmente antes de aceitar qualquer coisa (DEC-63 cláusula iii): (1) d1·d2 ≡ den (líder absorbido no primeiro fator — determinístico); (2) phi ≡ P1·d2 + P2·d1 resolvido em Q EXATO e PROVADO coefficiente-a-coefficiente.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Irredutível/teto/grau-fora ⇒ nullopt: a recusa permanece válida (GAP-AI/AK fechados).
 * Solução exata de sistema linear M·v=b sobre Q (dimensões miúdas); posto < colunas ⇒ nullopt
 * (sistema singular/subdeterminado: ausência estruturada; consistência final fica para a prova).
 */
std::optional<std::vector<Rational>> solve_linear_exact(std::vector<std::vector<Rational>> matrix,
                                                        std::vector<Rational> rhs) {
  const std::size_t rows = matrix.size();
  const std::size_t cols = rows == 0 ? 0 : matrix[0].size();
  std::vector<std::size_t> pivot_col(rows, cols);
  std::size_t rank = 0;
  for (std::size_t col = 0; col < cols && rank < rows; ++col) {
    std::size_t sel = rows;
    for (std::size_t r = rank; r < rows; ++r)
      if (!matrix[r][col].is_zero()) { sel = r; break; }
    if (sel == rows) continue;
    std::swap(matrix[sel], matrix[rank]);
    std::swap(rhs[sel], rhs[rank]);
    const Rational pv = matrix[rank][col];   // não-nulo por seleção ⇒ divisão sempre definida
    for (auto& value : matrix[rank]) value = canon_rat_div(value, pv).value_or(Rational{});
    rhs[rank] = canon_rat_div(rhs[rank], pv).value_or(Rational{});
    for (std::size_t r = 0; r < rows; ++r) {
      if (r == rank || matrix[r][col].is_zero()) continue;
      const Rational f = matrix[r][col];
      for (std::size_t c = col; c < cols; ++c)
        matrix[r][c] = canon_rat_add(matrix[r][c], canon_rat_neg(canon_rat_mul(f, matrix[rank][c])));
      rhs[r] = canon_rat_add(rhs[r], canon_rat_neg(canon_rat_mul(f, rhs[rank])));
    }
    pivot_col[rank] = col;
    ++rank;
  }
  if (rank < cols) return std::nullopt;
  std::vector<Rational> solution(cols);
  for (std::size_t r = 0; r < cols; ++r) solution[pivot_col[r]] = rhs[r];
  return solution;
}

/**
 * @details Decompõe um numerador sobre uma quártica fatorável em Q em parcelas quadráticas, verificando fatores e identidade localmente.
 * @param numerator numerador denso.
 * @param den denominador denso de grau 4.
 * @return Parcelas quadráticas provadas, ou nullopt quando a fatoração ou a identidade falha.
 */
std::optional<std::vector<QuadraticPiece>> generic_quartic_pieces(
    const DensePoly& numerator, const DensePoly& den) {
  if (den.size() != 5) return std::nullopt;
  const auto fact = solver_detail::rational_quartic_q_factors(den, kMaxRootProbes);
  if (!fact) return std::nullopt;                      // irredutível/teto: ausência honesta
  DensePoly first = fact->first;                       // mônico [c/L², b/L, 1]
  first = scalar_times(first, den[4]);                 // líder absorvido: den = (LC·q1)·q2
  const DensePoly second = fact->second;
  if (dense_mul(first, second) != trim_dense(DensePoly(den))) return std::nullopt;  // PROVA 1/2
  const DensePoly phi = trim_dense(numerator);
  if (phi.size() >= den.size()) return std::nullopt;  // impróprio: L9 resolve primeiro
  std::vector<std::vector<Rational>> system(5, std::vector<Rational>(4));
  for (std::size_t eq = 0; eq < 5; ++eq) {
    system[eq][0] = dense_coeff_at(second, eq);                  // b1·second
    system[eq][1] = eq >= 1 ? dense_coeff_at(second, eq - 1) : Rational{};   // a1·x·second
    system[eq][2] = dense_coeff_at(first, eq);                   // b2·first
    system[eq][3] = eq >= 1 ? dense_coeff_at(first, eq - 1) : Rational{};    // a2·x·first
  }
  std::vector<Rational> rhs(5);
  for (std::size_t eq = 0; eq < 5; ++eq)
    rhs[eq] = eq < phi.size() ? phi[eq] : Rational{};
  const auto coeffs = solve_linear_exact(system, rhs);
  if (!coeffs) return std::nullopt;                    // singular: ausência estruturada
  // Atribuição EXPLÍCITA (armadilha de aggregate-init evitada): colunas do sistema são
  // [b₁,a₁ | b₂,a₂] com b=constante(n_coeff), a=inclinação(m_coeff).
  QuadraticPiece piece_first;
  piece_first.quad = first;
  piece_first.n_coeff = (*coeffs)[0];
  piece_first.m_coeff = (*coeffs)[1];
  QuadraticPiece piece_second;
  piece_second.quad = second;
  piece_second.n_coeff = (*coeffs)[2];
  piece_second.m_coeff = (*coeffs)[3];
  const std::vector<QuadraticPiece> pieces{piece_first, piece_second};
  const DensePoly lhs = dense_add(dense_mul({pieces[0].n_coeff, pieces[0].m_coeff}, second),
                                  dense_mul({pieces[1].n_coeff, pieces[1].m_coeff}, first));
  if (lhs != phi) return std::nullopt;                 // PROVA 2/2: identidade NÃO fecha: ausência
  return pieces;
}

/**
 * @details Q(x) = A·x² + B·x + C lido de piece.quad (grau CRESCENTE).
 * @return Expression produzido pela operação.
 */
Expression quadratic_body(const QuadraticPiece& piece, const Expression& var) {
  return calc_detail::fold_exact(make_add({canon_rat_expr(piece.quad[0]),
                                           make_mul({canon_rat_expr(piece.quad[1]), var}),
                                           make_mul({canon_rat_expr(piece.quad[2]),
                                                     make_pow(var, number(2))})}));
}

/**
 * @details parcela atan de (Mx+N)/Q: R·(2/t)·arctan((2Ax+B)/t), t = sqrt(4AC−B²) > 0.
 * @return Expression produzido pela operação.
 * @note Argumento na forma inclin Intercepto EXATA f·(x+g) (dobrável sem aproximação): se f = 1,
 * vira x + g puro — a mesma forma canônica das linhas lineares existentes.
 */
Expression atan_piece(const Rational& root_t, const Rational& coeff,
                      const QuadraticPiece& piece, const Expression& var) {
  if (coeff.is_zero()) return number(0);
  const auto slope = canon_rat_div(canon_rat_mul(Rational{2}, piece.quad[2]), root_t);   // 2A/t
  const auto intercept = canon_rat_div(piece.quad[1], canon_rat_mul(Rational{2}, piece.quad[2]));  // B/2A
  if (!slope || !intercept) return number(0);   // guardas defensivas (denominadores não-nulos)
  Expression inner = calc_detail::fold_exact(make_add({var, canon_rat_expr(*intercept)}));
  if (!slope->is_one())
    inner = calc_detail::fold_exact(make_mul({canon_rat_expr(*slope), inner}));
  const auto amplitude = canon_rat_div(canon_rat_mul(coeff, Rational{2}), root_t);
  return scale_by(canon_rat_expr(amplitude.value_or(Rational{})),
                  make_fn(FnKind::ArcTan, {inner}));
}

/**
 * @details [BUG-INT/campanha grupo 5] Perna IRREMAIN rational da mesma parcela: quando T = 4AC−B² > 0 não é quadrado perfeito EXATO, √T vive como radixal simbólico pow(T,-1/2) na própria proposta — mesma fórmula de atan_piece com t := √T (slope 2A·t⁻¹, amplitude 2·coeff·t⁻¹).
 * @return Expression produzido pela operação.
 * @note Somente uma FAMÍLIA de radicais (base T) entra no oráculo; a confirmação d/dx(F)=f passa pelo provador de radicais vigente (MEDIDO antes: primitiva completa de 1/(x³+1) confirma=1 — evidence/bugint/g5_probe). Nunca aproximação: sem √ exato, T^(−1/2) é estrutura EXATA que o oráculo aceita ou rejeita.
 */
Expression atan_piece_radical(const Expression& t_inv, const Rational& coeff,
                              const QuadraticPiece& piece, const Expression& var) {
  if (coeff.is_zero()) return number(0);
  const auto intercept = canon_rat_div(piece.quad[1], canon_rat_mul(Rational{2}, piece.quad[2]));
  if (!intercept) return number(0);   // guarda defensiva (A ≠ 0 por construção do plano)
  Expression inner = calc_detail::fold_exact(
      make_mul({calc_detail::fold_exact(
                    make_mul({canon_rat_expr(canon_rat_mul(Rational{2}, piece.quad[2])), t_inv})),
                calc_detail::fold_exact(make_add({var, canon_rat_expr(*intercept)}))}));
  const Expression amplitude =
      calc_detail::fold_exact(make_mul({canon_rat_expr(canon_rat_mul(coeff, Rational{2})), t_inv}));
  return calc_detail::scale_by(amplitude, make_fn(FnKind::ArcTan, {inner}));
}

/**
 * @details Todas as raízes racionais de um polinômio (extração repetida; canal informacional F4).
 * @return Vetor produzido pela operação.
 */
std::vector<Rational> all_rational_roots(const DensePoly& poly) {
  std::vector<Rational> roots;
  DensePoly current = poly;
  while (current.size() >= 2 && roots.size() <= current.size()) {
    const RootProbe probe = next_rational_root(current);
    if (!probe.root) break;
    current = strip_factor(current, *probe.root).residual;
    roots.push_back(*probe.root);
  }
  return roots;
}

// --- camada paramétrica: aritmética polinomial em x com coeficientes Expressão -----------------
// Polinômios em `var` com coeficientes LIVRES de var (parâmetros simbólicos). Coeficiente novo
// passa por expand+fold (normalização única da camada compartilhada) para formas limpas;
// zero estrutural é sempre try_rational-zero. Ausência honesta em tudo que não dobra.

/**
 * @details Normaliza um coeficiente paramétrico por expansão e dobra exata, mantendo zero estrutural.
 * @param value coeficiente.
 * @return Coeficiente normalizado.
 */
Expression canon_coeff(Expression value) {
  return calc_detail::fold_exact(expand(value));
}

/**
 * @details Indica se um coeficiente paramétrico é o racional zero.
 * @param coeff coeficiente.
 * @return True somente para racional zero.
 */
bool coeff_is_zero(const Expression& coeff) {
  const auto value = coeff.try_rational();
  return value && value->is_zero();
}

/**
 * @details Determina o grau de um polinômio paramétrico pelo último coeficiente não-nulo.
 * @param poly polinômio com coeficientes Expressão.
 * @return Grau, ou -1 quando todos os coeficientes são zero.
 */
long long poly_degree(const ExprPoly& poly) {
  for (long long i = static_cast<long long>(poly.size()) - 1; i >= 0; --i)
    if (!coeff_is_zero(poly[static_cast<std::size_t>(i)])) return i;
  return -1;
}

/**
 * @details Remove coeficientes finais zero de um polinômio paramétrico.
 * @param poly polinômio.
 * @return Polinômio sem coeficientes finais zero.
 */
ExprPoly poly_trimmed(ExprPoly poly) {
  while (!poly.empty() && coeff_is_zero(poly.back())) poly.pop_back();
  return poly;
}

/**
 * @details Lê o coeficiente de um polinômio paramétrico em um índice, devolvendo zero fora da faixa.
 * @param poly polinômio.
 * @param index índice do coeficiente.
 * @return Coeficiente na posição, ou número zero.
 */
Expression at_coeff(const ExprPoly& poly, std::size_t index) {
  return index < poly.size() ? poly[index] : number(0);
}

/**
 * @details Soma dois polinômios paramétricos coeficiente a coeficiente, normalizando e aparando zeros.
 * @param left primeiro polinômio.
 * @param right segundo polinômio.
 * @return Soma paramétrica.
 */
ExprPoly poly_add(const ExprPoly& left, const ExprPoly& right) {
  const std::size_t size = std::max(left.size(), right.size());
  ExprPoly out(size);
  for (std::size_t i = 0; i < size; ++i)
    out[i] = canon_coeff(make_add({at_coeff(left, i), at_coeff(right, i)}));
  return poly_trimmed(std::move(out));
}

/**
 * @details Subtrai dois polinômios paramétricos coeficiente a coeficiente, normalizando e aparando zeros.
 * @param left polinômio minuendo.
 * @param right polinômio subtraendo.
 * @return Diferença paramétrica.
 */
ExprPoly poly_sub(const ExprPoly& left, const ExprPoly& right) {
  const std::size_t size = std::max(left.size(), right.size());
  ExprPoly out(size);
  for (std::size_t i = 0; i < size; ++i)
    out[i] = canon_coeff(at_coeff(left, i) - at_coeff(right, i));
  return poly_trimmed(std::move(out));
}

/**
 * @details Multiplica dois polinômios paramétricos por convolução de coeficientes, normalizando cada soma parcial.
 * @param left fator esquerdo.
 * @param right fator direito.
 * @return Produto paramétrico.
 */
ExprPoly poly_mul(const ExprPoly& left, const ExprPoly& right) {
  if (left.empty() || right.empty()) return {};
  ExprPoly out(left.size() + right.size() - 1, number(0));
  for (std::size_t i = 0; i < left.size(); ++i) {
    if (coeff_is_zero(left[i])) continue;
    for (std::size_t j = 0; j < right.size(); ++j)
      if (!coeff_is_zero(right[j]))
        out[i + j] = canon_coeff(
            make_add({out[i + j], make_mul({left[i], right[j]})}));
  }
  return poly_trimmed(std::move(out));
}

/**
 * @details Leitura recursiva: free_of ⇒ constante; Add/Mul achatam e combinam; Pow inteiro ≥ 0 repete produto; expoente negativo/fracionário/simbólico ou Fn de x ⇒ nullopt (ausência honesta).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<ExprPoly> read_poly(const Expression& e, const Expression& var) {
  if (calc_detail::free_of(e, var)) return ExprPoly{e};
  std::vector<Expression> children;
  NodeIdentity kind = e.type();
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família;
  // fora de Add/Mul/Pow/Symbol: ausência honesta.
  switch (kind.family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(kind.subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
          canon_flatten(e, kind, children);
          break;
        case AlgebraicNodeType::Pow:
          children = {ast_arg_at(e, 0)};
          break;
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(kind.subtype)) {
        case AtomicNodeType::Symbol:
          if (expr_equal(e, var)) return ExprPoly{number(0), number(1)};
          return std::nullopt;
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(kind.subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(kind.subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(kind.subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(kind.subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(kind.subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(kind.subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(kind.subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: return std::nullopt;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: return std::nullopt;
  }
  std::optional<ExprPoly> acc;
  for (const Expression& child : children) {
    const auto part = read_poly(child, var);
    if (!part) return std::nullopt;
    if (kind == identity_of(AlgebraicNodeType::Mul) && !acc) acc = *part;
    else if (kind == identity_of(AlgebraicNodeType::Mul)) acc = poly_mul(*acc, *part);
    else acc = acc ? poly_add(*acc, *part) : *part;
  }
  if (kind != identity_of(AlgebraicNodeType::Pow)) return acc;
  const auto power = ast_arg_at(e, 1).try_rational();
  if (!power || !power->is_integer() || power->is_negative()
      || !power->numerator().fits_long_long()) return std::nullopt;
  const long long times = power->numerator().to_long_long();
  if (times > 8) return std::nullopt;   // teto honesto de repetição (expansão combinatória)
  ExprPoly acc_pow{number(1)};
  for (long long i = 0; i < times; ++i) acc_pow = poly_mul(acc_pow, *acc);
  return acc_pow;
}

// Raiz quadrada de um PRODUTO c·∏u_i^{2n}: agrupamento por base, todos os expoentes pares e
// c quadrado perfeito racional; a identidade E² ≡ produto é PROVADA por expand antes de aceito.
struct FactorTally {
  Rational coefficient{1};
  std::vector<std::pair<Expression, long long>> powers;
};

/**
 * @details Agrupa um produto em coeficiente racional comum e potências por base, somando expoentes iguais.
 * @param product produto a agrupar.
 * @return Talha com coeficiente e pares (base, expoente), ou nullopt para expoente não-inteiro negativo.
 */
std::optional<FactorTally> tally_product(const Expression& product) {
  std::vector<Expression> factors;
  canon_flatten(product, identity_of(AlgebraicNodeType::Mul), factors);
  FactorTally tally;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) {
      tally.coefficient = canon_rat_mul(tally.coefficient, *literal);
      continue;
    }
    Expression base = factor;
    long long exponent = 1;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow)) {
      const auto power = ast_arg_at(factor, 1).try_rational();
      if (!power || !power->is_integer() || power->is_negative()
          || !power->numerator().fits_long_long()) return std::nullopt;
      base = ast_arg_at(factor, 0);
      exponent = power->numerator().to_long_long();
    }
    bool merged = false;
    for (auto& entry : tally.powers)
      if (expr_equal(entry.first, base)) { entry.second += exponent; merged = true; break; }
    if (!merged) tally.powers.emplace_back(base, exponent);
  }
  return tally;
}

/**
 * @details Monta a raiz quadrada de um produto agrupado quando todos os expoentes são pares e o coeficiente é quadrado perfeito racional.
 * @param tally talha do produto.
 * @return Raiz montada, ou nullopt quando algum expoente é ímpar ou o coeficiente não é quadrado perfeito.
 */
std::optional<Expression> assemble_square_root(const FactorTally& tally) {
  for (const auto& [base, exponent] : tally.powers)
    if (exponent % 2 != 0) return std::nullopt;
  const auto coefficient_root = solver_detail::exact_sqrt(tally.coefficient);
  if (!coefficient_root) return std::nullopt;
  Expression root = canon_rat_expr(*coefficient_root);
  for (const auto& [base, exponent] : tally.powers)
    root = canon_coeff(make_mul({root, make_pow(base, number(exponent / 2))}));
  return root;
}

struct PoleConditionsAccum {
  Assumptions conditions;
  std::size_t found = 0;
};

/**
 * @details Polos de uma base de Pow-negative: raízes racionais via DensePoly OU raízes simbólicas de quadrática paramétrica com discriminante quadrado; ambas publicam nonzero(x − raiz) no acumulador devolvido (o ramo denso não aplica o teto por iteração — comportamento herdado preservado).
 * @return Acumulador atualizado (condições publicadas e contagem).
 */
PoleConditionsAccum collect_base_poles(const Expression& base, const Expression& var,
                                       const PoleConditionsAccum& accum) {
  PoleConditionsAccum out = accum;
  if (const auto dense = solver_detail::univariate_coeffs(base, var, Assumptions{})) {
    for (const Rational& root : all_rational_roots(*dense)) {
      // [SHC-100] MESMA forma canônica dos irmãos: fold_exact colapsa add(var,-0)→var para que
      // o polo x=0 publique nonzero(x) — UM polo, UMA forma no canal de condições.
      const Expression shifted =
          calc_detail::fold_exact(make_add({var, canon_rat_expr(canon_rat_neg(root))}));
      if (out.conditions.has_nonzero(shifted)) continue;   // [SHC-100] espelha o dedup do irmão (:822)
      out.conditions = out.conditions.with(nonzero(shifted));
      ++out.found;
    }
    return out;
  }
  const auto quad = read_param_quadratic(base, var);
  if (!quad || !quad->parameterized) return out;
  for (const Expression* root : {&quad->root_plus, &quad->root_minus}) {
    if (out.found >= kMaxPoleConditions) return out;
    const Expression shifted = calc_detail::fold_exact(make_add({var, -(*root)}));
    if (out.conditions.has_nonzero(shifted)) continue;   // [SHC-100] mesma deduplicação estrutural
    out.conditions = out.conditions.with(nonzero(shifted));
    ++out.found;
  }
  return out;
}

/**
 * @details [DEC-11=A, docs/archive/questionario_decisoes.md, §DEC-11 / CAL-003] Fonte do polo de funções com domínio restrito: cada linha é a decomposição DEFINICIONAL que gera o singular — tan = sin/cos (polo nos zeros de cos); seu recíproco cot = cos/sin (polo nos zeros de sin); recíprocos genuínos 1/sin, 1/cos (=sec açúcar DEC-06), 1/sinh; borda de log em u = 0.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note NÃO é tabela de respostas prontas: formas fora daqui caem em ausência honesta (Cosh ≥ 1 nunca anula em R; arcos têm domínio ACOTADO sem polo — onda ramos DEC-04 fora deste escopo).
 */
std::optional<Expression> restricted_pole_fn_source(const Expression& node, bool reciprocal) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(node) != 1) return std::nullopt;
  const Expression u = ast_arg_at(node, 0);
  switch (node.fn_kind()) {
    case FnKind::Tan:
      // CHANGES_REQUIRED do revisor (DEC-11A): o recíproco de tan é cot = cos/sin ⇒ polos nos
      // ZEROS DE SIN — devolver u deixaria lacuna no superconjunto (x=π com sin(π)=0 ficaria
      // fora). Fix semântico escolhido sobre "consertar só o comentário": o canal precisa
      // mentir menos sobre o domínio real.
      return reciprocal ? std::optional<Expression>{make_fn(FnKind::Sin, {u})}
                        : std::optional<Expression>{make_fn(FnKind::Cos, {u})};
    case FnKind::Log:
      return u;   // log(u): borda/polo em u=0 (positividade de ramo: gap DEC-04 documentado)
    case FnKind::Sin:
    case FnKind::Cos:
    case FnKind::Sinh:
      return reciprocal ? std::optional<Expression>{node} : std::nullopt;
    case FnKind::BesselY:
    case FnKind::Ci:
      return u;   // singularidade em 0 (BesselY ~ 1/x; Ci ~ log|x|): fonte de polo restrita

    case FnKind::None:

    case FnKind::ArcSin:

    case FnKind::ArcCos:

    case FnKind::ArcTan:

    case FnKind::Cosh:

    case FnKind::Tanh:

    case FnKind::Exp:

    case FnKind::Gamma:

    case FnKind::Abs:

    case FnKind::Erf:

    case FnKind::Floor:

    case FnKind::Sign:

    case FnKind::BigO:

    case FnKind::Binomial:

    case FnKind::HarmonicNumber:

    case FnKind::Zeta:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::Si:

    case FnKind::Ei:

    case FnKind::LambertW:

    case FnKind::LambertWm1:

    case FnKind::ZetaDeriv:
    default:
      break;
  }
  return std::nullopt;
}

/**
 * @details Corrente de potências aninhadas: zeros de b^(e2) com e2 ≠ 0 SÃO os zeros de b — descer à base profunda preserva o conjunto de singularidades (superconjunto honesto; cobre 1/√x = pow(pow(x,1/2),-1), cujo polo x=0 antes escapava por expoente fracionário intermediário).
 * @return Expression produzido pela operação.
 * @note [CANON-NONZERO/expoente] A leitura do expoente agora passa pelo MESMO canal compartilhado
 * (internal/nonzero_canon.hpp): o parser do REPL entrega 'sqrt(x)' como pow(x, mul(1,pow(2,-1)))
 * — aritmética exacta NÃO dobrada cujo try_rational() é NULL (medido: intg(log(sqrt(x)),x)
 * publicava nonzero(x^(1/2))). Com a dobra canônica a forma peelável não escapa do canal.
 */
Expression peel_power_base(const Expression& base) {
  Expression current = base;
  for (int depth = 0; depth < detail::kPeelDepthLimit && current.type() == identity_of(AlgebraicNodeType::Pow) &&
       ast_arg_count(current) == 2; ++depth) {
    const auto inner_exp = detail::exact_rational_exponent(ast_arg_at(current, 1));
    if (!inner_exp || inner_exp->is_zero()) break;
    current = ast_arg_at(current, 0);
  }
  return current;
}

/**
 * @details Publica nonzero(fonte) no canal F4 somente quando a fonte MENCIONA a variável de integração (sem ruído sobre constantes), respeitando o teto e deduplicando structuralmente.
 */
PoleConditionsAccum publish_restricted_pole(const std::optional<Expression>& source,
                                            const Expression& var,
                                            const PoleConditionsAccum& accum) {
  if (!source || calc_detail::free_of(*source, var)) return accum;
  if (accum.found >= kMaxPoleConditions) return accum;
  // [CANON-NONZERO] zeros de b^e (e racional nao-zero) SÃO os zeros de b: publicar a base
  // profunda canonicaliza nonzero(x^2) -> nonzero(x) sem perder singularidade (mesma regra
  // ja documentada em peel_power_base acima; aqui ela agora e aplicada de fato).
  PoleConditionsAccum out = accum;
  const Expression peeled = peel_power_base(*source);
  const Expression folded = calc_detail::fold_exact(peeled);
  if (out.conditions.has_nonzero(folded)) return out;
  out.conditions = out.conditions.with(nonzero(folded));
  ++out.found;
  return out;
}

/**
 * @details (DensePoly) OU quadrática paramétrica com discriminante quadrado reconhecido; + [DEC-11=A] fontes de polo das funções de domínio restrito em qualquer profundidade da AST.
 */
PoleConditionsAccum collect_pow_poles(const Expression& node, const Expression& var,
                                      const PoleConditionsAccum& accum) {
  if (node.is_null() || accum.found >= kMaxPoleConditions) return accum;
  PoleConditionsAccum current = accum;
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    if (const auto power = ast_arg_at(node, 1).try_rational())
      if (power->is_negative()) {
        const Expression peeled = peel_power_base(ast_arg_at(node, 0));
        current = collect_base_poles(peeled, var, current);
        current = publish_restricted_pole(restricted_pole_fn_source(peeled, true), var, current);
      }
  }
  current = publish_restricted_pole(restricted_pole_fn_source(node, false), var, current);
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    current = collect_pow_poles(arg, var, current);
  }
  return current;
}

}  // namespace

/**
 * @details Indica se uma expressão já aparece na trilha de integrandos visitados, detectando ciclo de integração por partes.
 * @param trail integrandos já vistos.
 * @param e expressão a procurar.
 * @return True somente por igualdade estrutural com algum elemento da trilha.
 */
bool on_trail(const IntegrationTrail& trail, const Expression& e) {
  for (const Expression& seen : trail)
    if (expr_equal(seen, e)) return true;
  return false;
}

std::optional<ImproperSplit> split_improper(const Expression& numerator,
                                            const Expression& denominator,
                                            const Expression& var) {
  auto normalized = normalize_pair(numerator, denominator, var);
  if (!normalized) {
    // Caminho paramétrico: outros átomos (parâmetros livres) — divisão euclidiana com
    // coeficientes Expressão, PROVADA por expand antes de ser aceita.
    const auto num_poly = expr_poly_read(numerator, var);
    const auto den_poly = expr_poly_read(denominator, var);
    if (!num_poly || !den_poly) return std::nullopt;
    return param_divide(*num_poly, *den_poly, var);
  }
  const long long num_degree = degree_in_var(normalized->num);
  const long long den_degree = degree_in_var(normalized->den);
  if (den_degree < 1 || num_degree < den_degree) return std::nullopt;   // própria: fora daqui
  CanonBudget budget{kCanonBudget};
  const auto division = canon_poly_div(normalized->num, normalized->den, budget);
  if (!division) return std::nullopt;
  const auto quotient = canon_render(division->first, normalized->atoms, CanonRenderOrder::DegreeDesc);
  const auto remainder = canon_render(division->second, normalized->atoms,
                                      CanonRenderOrder::DegreeDesc);
  if (!quotient || !remainder) return std::nullopt;
  return ImproperSplit{*quotient, *remainder};
}

/**
 * @details Dispatch da cauda quadrática em ordem determinística: INT-03 quadrado-perfeito → INT-02 u=x² → DEC-63/GAP-AO quartica geral.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Os caminhos legados disparam ANTES (drift-zero estrutural byte-a- byte vs pré-DEC-63); os três esgotados ⇒ ausência estruturada.
 */
std::optional<std::vector<QuadraticPiece>> tail_quadratic_pieces(const DensePoly& num,
                                                                const DensePoly& den,
                                                                const Expression& denominator) {
  (void)denominator;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  if (const auto square = quad_square_pieces(num, den)) {
    TRACE_STEP("integrate/L8_quad_square", denominator, Expression(),
               "denominador = quadrado de quadrática irredutível — parciais com multiplicidade");
    return square;
  }
  if (const auto multi = multi_quadratic_pieces(num, den)) {
    TRACE_STEP("integrate/L8_multi_quad", denominator, Expression(),
               "denom com multiplos fatores quadraticos irredutiveis em Q (G&R 2.102/2.103)");
    return multi;
  }
  if (const auto generic = generic_quartic_pieces(num, den)) {
    TRACE_STEP("integrate/L8_generic_quartic", denominator, Expression(),
               "quartica redutivel em Q sem raizes racionais — fatoracao do dono unico com prova"
               " local dense_mul (DEC-63/GAP-AO)");
    return generic;
  }
  return std::nullopt;                                // fronteira documentada: ausência honesta
}

std::optional<ProperPlan> plan_proper_rational(const Expression& numerator,
                                               const Expression& denominator,
                                               const Expression& var) {
  const auto dense_den = solver_detail::univariate_coeffs(denominator, var, Assumptions{});
  const auto dense_num = solver_detail::univariate_coeffs(numerator, var, Assumptions{});
  if (!dense_den || !dense_num || dense_den->size() < 2) return std::nullopt;
  const LinearFactorization factorization = factor_linear_part(*dense_den);
  const auto covered = cover_up(*dense_den, *dense_num, factorization.groups, var);
  if (!covered) return std::nullopt;
  // [OBS-TRACE-LINALG] restaurado: o refator INT-02 (765fec2) removeu este estágio silenciosamente
  // e o golden integrate_ln_trigger só voltou a ser exercitado agora que o build -DSYMMATH_TRACE=ON compila.
  TRACE_STEP("integrate/L8_cover_up", denominator, Expression(),
             "fatoracao linear + coeficientes por cover-up (G&R 2.102): plano proprio montado");
  std::vector<QuadraticPiece> pieces;
  if (covered->tail_den.size() > 3) {
    const auto tail = tail_quadratic_pieces(covered->tail_num, covered->tail_den, denominator);
    if (!tail) return std::nullopt;                   // fronteira documentada: ausência honesta
    pieces = std::move(*tail);
  }
  return assemble_plan(*covered, pieces);
}

/**
 * @details Ramo log (G&R 2.103-4): parcela (Mx+N)/(Ax²+Bx+C) com disc4 = 4AC−B² < 0
 * (discriminante B²−4AC = D > 0, raízes reais distintas r± = (−B ± √D)/(2A)).
 * Frações parciais por cover-up: s± = (M·r± + N)/(±√D) (s₋ com sinal −), primitiva
 * s₊·log(x−r₊) + s₋·log(x−r₋). Raízes racionais (D quadrado perfeito) usam coeficientes
 * racionais exatos; D irracional usa √D como radixal simbólico (o oráculo de derivação
 * confirma ou rejeita — nunca confiança própria).
 */
std::optional<Expression> log_branch_primitive(const QuadraticPiece& piece,
                                               const Expression& var, const Rational& disc4,
                                               const Assumptions& assumptions) {
  const Rational disc = canon_rat_neg(disc4);   // D = B²−4AC > 0
  const Rational a = piece.quad[2];
  const Rational b = piece.quad[1];
  const Rational m = piece.m_coeff;
  const Rational n = piece.n_coeff;
  auto log_term = [&](const Expression& root, const Expression& coeff) {
    return scale_by(coeff, make_log_abs(
                               calc_detail::fold_exact(make_add({var, make_mul({canon_rat_expr(Rational{-1}), root})})), assumptions));
  };
  if (const auto root_d = solver_detail::exact_sqrt(disc)) {
    const auto two_a = canon_rat_mul(Rational{2}, a);
    const auto r_plus = canon_rat_div(canon_rat_add(canon_rat_neg(b), *root_d), two_a);
    const auto r_minus = canon_rat_div(canon_rat_add(canon_rat_neg(b), canon_rat_neg(*root_d)), two_a);
    if (!r_plus || !r_minus) return std::nullopt;
    const auto s_plus_raw = canon_rat_div(canon_rat_add(canon_rat_mul(m, *r_plus), n), *root_d);
    const auto s_minus_raw = canon_rat_div(canon_rat_add(canon_rat_mul(m, *r_minus), n), *root_d);
    if (!s_plus_raw || !s_minus_raw) return std::nullopt;
    const Rational s_minus = canon_rat_neg(*s_minus_raw);
    Expression total;
    if (!s_plus_raw->is_zero())
      total = log_term(canon_rat_expr(*r_plus), canon_rat_expr(*s_plus_raw));
    if (!s_minus.is_zero()) {
      const Expression term = log_term(canon_rat_expr(*r_minus), canon_rat_expr(s_minus));
      total = total.is_null() ? term : calc_detail::fold_exact(make_add({total, term}));
    }
    if (total.is_null()) return std::optional<Expression>{number(0)};
    return calc_detail::fold_exact(total);
  }
  const Expression sqrt_d = make_pow(canon_rat_expr(disc), rational(1, 2));
  const Expression inv_sqrt_d = make_pow(canon_rat_expr(disc), rational(-1, 2));
  // REVIEW(defect)[LIKELY]: log_branch_primitive with A==0 -> canon_rat_div(1, 2*A) is nullopt, but value_or(Rational{}) silently makes half_a=0 and publishes bogus log terms.
  // Return nullopt when the division fails, as the other coefficient divisions in this function do.
  const Expression half_a = canon_rat_expr(canon_rat_div(Rational{1}, canon_rat_mul(Rational{2}, a)).value_or(Rational{}));
  auto root_expr = [&](int sign) {
    return calc_detail::fold_exact(make_mul(
        {half_a, calc_detail::fold_exact(make_add(
            {canon_rat_expr(canon_rat_neg(b)),
             sign > 0 ? sqrt_d : make_mul({canon_rat_expr(Rational{-1}), sqrt_d})}))}));
  };
  auto coeff_expr = [&](const Expression& root, int sign) {
    const Expression numerator = calc_detail::fold_exact(
        make_add({make_mul({canon_rat_expr(m), root}), canon_rat_expr(n)}));
    const Expression scaled = calc_detail::fold_exact(make_mul({numerator, inv_sqrt_d}));
    return sign > 0 ? scaled : calc_detail::fold_exact(make_mul({canon_rat_expr(Rational{-1}), scaled}));
  };
  const Expression r_plus = root_expr(1);
  const Expression r_minus = root_expr(-1);
  Expression total = log_term(r_plus, coeff_expr(r_plus, 1));
  total = calc_detail::fold_exact(make_add({total, log_term(r_minus, coeff_expr(r_minus, -1))}));
  return calc_detail::fold_exact(total);
}

/**
 * @details Primitiva de UMA parcela (Mx+N)/(Ax²+Bx+C) pela fórmula G&R 2.103-5 (rama arctan, exige AC > B²/4 com sqrt racional EXATO).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note A parte logarítmica emerge naturalmente (M/2A)·log(Q).
 * nullopt fora da dobra exata — ausência honesta, nunca aproximação.
 */
std::optional<Expression> piece_antiderivative(const QuadraticPiece& piece,
                                               const Expression& var, const Assumptions& assumptions) {
  if (piece.power >= 2) return quad_power_primitive(piece, var, assumptions);   // [INT-03] recorrência U_k/V_p
  if (piece.quad.size() != 3) return std::nullopt;
  const Rational disc4 = canon_rat_add(
      canon_rat_mul(Rational{4}, canon_rat_mul(piece.quad[2], piece.quad[0])),
      canon_rat_neg(canon_rat_mul(piece.quad[1], piece.quad[1])));
  if (disc4.is_negative()) return log_branch_primitive(piece, var, disc4, assumptions);   // [C-F03] ramo log 2.103-4
  if (disc4.is_zero()) return std::nullopt;   // raiz dupla: fora das duas famílias
  const auto log_coeff = canon_rat_div(piece.m_coeff, canon_rat_mul(Rational{2}, piece.quad[2]));
  if (!log_coeff) return std::nullopt;
  const Rational atan_coeff = canon_rat_add(
      piece.n_coeff, canon_rat_neg(canon_rat_mul(*log_coeff, piece.quad[1])));
  Expression total = scale_by(canon_rat_expr(*log_coeff),
                              make_log_abs(quadratic_body(piece, var), assumptions));
  /* [BUG-INT grupo 5] √T irracional NÃO é mais ausência cega: T = 4AC−B² > 0 não-quadrado-perfeito
   * entra como radixal simbólico T^(-1/2) na MESMA fórmula (família única √T — o provador de
   * radicais vigente confirma ou rejeita; MEDIDO antes em evidence/bugint/g5_probe). O caminho com
   * raiz EXATA mantém precedência byte-idêntica (perna antiga intacta). */
  if (const auto root = solver_detail::exact_sqrt(disc4)) {
    total = calc_detail::fold_exact(
        make_add({total, atan_piece(*root, atan_coeff, piece, var)}));
  } else {
    const Expression t_inv = make_pow(canon_rat_expr(disc4), rational(-1, 2));
    total = calc_detail::fold_exact(
        make_add({total, atan_piece_radical(t_inv, atan_coeff, piece, var)}));
  }
  return calc_detail::fold_exact(total);
}

std::optional<Expression> quadratic_antiderivative(const ProperPlan& plan, const Expression& var,
                                                   const Assumptions& assumptions) {
  Expression total;
  bool any = false;
  for (const QuadraticPiece& piece : plan.quad_pieces) {
    const auto part = piece_antiderivative(piece, var, assumptions);
    if (!part) return std::nullopt;              // UMA parcela fora da dobra ⇒ plano inteiro ausente
    total = any ? calc_detail::fold_exact(make_add({total, *part})) : *part;
    any = true;
  }
  return any ? std::optional<Expression>{total} : std::nullopt;
}

/**
 * @details Sem tabela de fórmulas: tudo é consequência da regra da cadeia sobre q e x = (q′−b)/(2a): d/dx(q′/q^(k−1)) = ((6−4k)a·q + (k−1)D)/q^k, D = 4AC−B²  ⇒ U_k = q′/((k−1)D·q^(k−1)) + a(4k−6)/((k−1)D)·U_(k−1)     (cadeia de expoentes) V_p = 1/(2a(1−p)·q^(p−1)) − (b/(2a))·U_p                  (parte racional de ∫x/q^p) A base U₁ delega ao fechamento log/atan existente (mesmo domínio exato de 2.103-5).
 * @return Expression produzido pela operação.
 */
Expression quadratic_derivative(const QuadraticPiece& piece, const Expression& var) {
  return calc_detail::fold_exact(make_add({canon_rat_expr(piece.quad[1]),
                                           make_mul({canon_rat_expr(canon_rat_mul(Rational{2},
                                                                                 piece.quad[2])),
                                                     var})}));
}

/**
 * @details Constrói a cadeia de recorrência U_k para uma parcela quadrática de potência p, partindo de U_1.
 * @param piece parcela quadrática.
 * @param var variável.
 * @param disc4 4AC−B² da parcela.
 * @return Cadeia U_p, ou nullopt quando a base U_1 ou um passo da recorrência falha.
 */
std::optional<Expression> unit_power_chain(const QuadraticPiece& piece, const Expression& var,
                                           const Rational& disc4, const Assumptions& assumptions) {
  QuadraticPiece unit{piece.quad, Rational{}, Rational{1}, 1};   // numerador 1, potência 1
  const auto base = piece_antiderivative(unit, var, assumptions);              // U₁ (log/atan existente)
  if (!base) return std::nullopt;
  Expression chain = *base;
  const Expression qb = quadratic_body(piece, var);
  const Expression qd = quadratic_derivative(piece, var);
  Rational level{static_cast<long long>(1)};                     // contador k−1 em Q exato
  for (int k = 2; k <= piece.power; ++k) {
    const auto step = canon_rat_div(Rational{1}, canon_rat_mul(level, disc4));
    if (!step) return std::nullopt;
    const auto lambda = canon_rat_mul(canon_rat_mul(piece.quad[2],
        Rational{static_cast<long long>(4 * k - 6)}), *step);
    const Expression term = scale_by(canon_rat_expr(*step),
                                     make_mul({qd, make_pow(qb, number(1 - k))}));
    chain = calc_detail::fold_exact(make_add({term, scale_by(canon_rat_expr(lambda), chain)}));
    level = canon_rat_add(level, Rational{static_cast<long long>(1)});
  }
  return chain;
}

/**
 * @details M·V_p (parte racional): coeficiente 1/(2a(1−p)) sobre q^(1−p) menos (b/(2a))·U_p.
 * @return Expression produzido pela operação.
 */
Expression linear_power_part(const QuadraticPiece& piece, const Expression& var,
                             const Expression& up) {
  const Rational a = piece.quad[2];
  const Rational b = piece.quad[1];
  const auto rational_coeff = canon_rat_div(
      Rational{1}, canon_rat_mul(canon_rat_mul(Rational{2}, a),
                                 Rational{static_cast<long long>(1 - piece.power)}));
  Expression part = rational_coeff
                        ? scale_by(canon_rat_expr(*rational_coeff),
                                   make_pow(quadratic_body(piece, var), number(1 - piece.power)))
                        : number(0);
  if (!b.is_zero()) {
    const auto b_over_2a = canon_rat_div(b, canon_rat_mul(Rational{2}, a));
    if (b_over_2a)
      part = calc_detail::fold_exact(make_add({part, scale_by(
          canon_rat_expr(canon_rat_neg(*b_over_2a)), up)}));
  }
  return scale_by(canon_rat_expr(piece.m_coeff), part);
}

/**
 * @details Integra uma parcela (Mx+N)/q^p com p ≥ 2 combinando a cadeia U_p com a parte linear racional V_p.
 * @param piece parcela quadrática de potência p.
 * @param var variável.
 * @return Primitiva, ou nullopt fora do domínio exato de discriminante positivo.
 */
std::optional<Expression> quad_power_primitive(const QuadraticPiece& piece, const Expression& var,
                                               const Assumptions& assumptions) {
  if (piece.quad.size() != 3 || piece.power < 2) return std::nullopt;
  const Rational disc4 = canon_rat_add(
      canon_rat_mul(Rational{4}, canon_rat_mul(piece.quad[2], piece.quad[0])),
      canon_rat_neg(canon_rat_mul(piece.quad[1], piece.quad[1])));
  if (disc4.is_zero()) return std::nullopt;  // raiz dupla fora das famílias; disc4<0 via U₁ log [C-F03]
  const auto chain = unit_power_chain(piece, var, disc4, assumptions);           // U_p completa
  if (!chain) return std::nullopt;
  return calc_detail::fold_exact(
      make_add({linear_power_part(piece, var, *chain),
                scale_by(canon_rat_expr(piece.n_coeff), *chain)}));
}

/**
 * @details [INT-01/SR-86 · G&R 2.837-1] Potência RACIONAL não-inteira (√(1−x²), (1+x)^{3/2}…): POTÊNCIA ALGÉBRICA para fins de LIATE — o posto só ORDENA fatores para a escolha de u; a existência da primitiva de v continua sendo papel das linhas existentes (potência/ log-ratio/sqrt-quadrática), que mantêm a ausência honesta quando não fecham.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Expoente inteiro já caiu acima (canon_polynomial): aqui só entra o fracionário.
 */
std::optional<int> radicate_rank(const Expression& factor, const Expression& /*var*/) {
  const auto power = calc_detail::rational_exponent_of(factor);
  if (!power || power->is_integer()) return std::nullopt;
  return Radicate;
}

/**
 * @details Monômio c·x^n (n inteiro ≠ -1): primitiva c·x^(n+1)/(n+1) na linha row_power — dv viável mesmo com n negativo (x^{-2} etc.), que canon_polynomial rejeita por não ser polinômio.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<int> monomial_rank(const Expression& factor, const Expression& var) {
  std::vector<Expression> parts;
  canon_flatten(factor, identity_of(AlgebraicNodeType::Mul), parts);
  bool saw_var = false;
  for (const Expression& part : parts) {
    if (expr_equal(part, var)) {
      if (saw_var) return std::nullopt;
      saw_var = true;
      continue;
    }
    if (part.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(part) == 2 &&
        expr_equal(ast_arg_at(part, 0), var)) {
      if (saw_var) return std::nullopt;
      const auto power = ast_arg_at(part, 1).try_rational();
      if (!power || !power->is_integer() || *power == Rational{-1}) return std::nullopt;
      saw_var = true;
      continue;
    }
    if (!part.try_rational()) return std::nullopt;   // coeficiente não-racional: fora da classe
  }
  return saw_var ? std::optional<int>{Algebraic} : std::nullopt;
}

std::optional<int> liate_rank(const Expression& factor, const Expression& var) {
  if (factor.type() != identity_of(FunctionalNodeType::Fn)) {
    CanonBudget budget{256};
    if (canon_polynomial(factor, Assumptions{}, budget)) return Algebraic;
    if (const auto mono = monomial_rank(factor, var)) return mono;
    return radicate_rank(factor, var);
  }
  if (ast_arg_count(factor) != 1) return std::nullopt;
  if (!calc_detail::affine_shape(ast_arg_at(factor, 0), var)) return std::nullopt;   // arg não afim: fora
  // [CAT-C] classe LIATE derivada da PERTINÊNCIA canônica (TRA-24): rótulos locais mantidos;
  // quem diz quais kinds existem é o catálogo — sets disjointes, ordem de teste irrelevante.
  const auto spec = internal::fn_spec(factor.fn_kind());
  const unsigned family = spec ? static_cast<unsigned>(spec->family) : 0u;
  if (family & internal::kLogarithmic) return Log;
  if (family & (internal::kInverseCircular | internal::kInverseTangent)) return InverseTrig;
  if (family & internal::kTrigExpansionMates) return Trig;
  if (family & internal::kExponential) return Exponential;
  return std::nullopt;
}

namespace {

// (assemble_plan vive no namespace principal anônimo, antes do uso.)

}  // namespace

std::optional<Assumptions> pole_conditions(const Expression& integrand, const Expression& var) {
  const PoleConditionsAccum accumulated = collect_pow_poles(integrand, var, PoleConditionsAccum{});
  if (accumulated.found == 0) return std::nullopt;
  return accumulated.conditions;
}

namespace {

/**
 * @details Evidência construtiva de polo: eval_at do INTEIRO integrando em x=r deixa forma não-racional (pow(0,−k) não dobra).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Null (não avaliado) NÃO conta — Divergent exige prova; sem ela o chamador segue o caminho antigo (ausência honesta), jamais palpite.
 */
bool residue_is_blown_up(const Expression& integrand, const Expression& var,
                         const Rational& root) {
  const Expression value = calc_detail::eval_at(integrand, var, canon_rat_expr(root));
  return !value.is_null() && !value.try_rational();
}

/**
 * @details Varre um nó em busca de polo genuíno em intervalo inclusivo, exigindo resíduo que não dobra exatamente na raiz.
 * @param node nó examinado.
 * @param integrand integrando inteiro, avaliado na raiz.
 * @param var variável.
 * @param lower limite inferior inclusivo.
 * @param upper limite superior inclusivo.
 * @return True somente para raiz racional de base de expoente negativo com resíduo não dobrável.
 */
bool node_has_interior_pow_pole(const Expression& node, const Expression& integrand,
                            const Expression& var, const Rational& lower, const Rational& upper) {
  if (node.is_null()) return false;
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    if (const auto power = ast_arg_at(node, 1).try_rational())
      if (power->is_negative())
        if (const auto dense = solver_detail::univariate_coeffs(ast_arg_at(node, 0), var, Assumptions{}))
          for (const Rational& root : all_rational_roots(*dense))
            // Intervalos INCLUSIVOS: a FTC exige continuidade no fechado — polo na borda também.
            if (lower <= root && root <= upper && residue_is_blown_up(integrand, var, root))
              return true;
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    if (node_has_interior_pow_pole(arg, integrand, var, lower, upper)) return true;
  }
  return false;
}

}  // namespace

bool has_interior_pole(const Expression& integrand, const Expression& var,
                       const Rational& lower, const Rational& upper) {
  return node_has_interior_pow_pole(integrand, integrand, var, lower, upper);
}

namespace {

/**
 * @details Varredura da semi-reta [edge,+∞): mesmo critério racional de node_has_interior_pow_pole (raízes racionais das bases + resíduo que NÃO dobra), mas classify: expoente inteiro negativo ⇒ divergência PROVADA; expoente fracionário ⇒ apenas blow-up (convergência possível — recusa).
 * @return RayPoleStatus produzido pela operação.
 */
RayPoleStatus node_ray_pow_scan(const Expression& node, const Expression& integrand,
                            const Expression& var, const Rational& edge,
                            bool saw_fractional, bool below) {
  if (node.is_null()) return saw_fractional ? RayPoleStatus::FractionalPole : RayPoleStatus::Clear;
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    if (const auto power = ast_arg_at(node, 1).try_rational())
      if (power->is_negative())
        if (const auto dense = solver_detail::univariate_coeffs(ast_arg_at(node, 0), var, Assumptions{}))
          for (const Rational& root : all_rational_roots(*dense))
            // Chaves explícitas: encadeamento de if sem chaves disparava -Wdangling-else no
            // modo default (mesma disciplina do precedente 4fe577d — zero mudança semântica).
            if ((below ? root <= edge : edge <= root) && residue_is_blown_up(integrand, var, root)) {
              if (!power->is_integer()) {
                saw_fractional = true;
              } else {
                return RayPoleStatus::Pole;
              }
            }
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    const RayPoleStatus deeper = node_ray_pow_scan(arg, integrand, var, edge, saw_fractional, below);
    if (deeper == RayPoleStatus::Pole) return RayPoleStatus::Pole;
    if (deeper == RayPoleStatus::FractionalPole) saw_fractional = true;
  }
  return saw_fractional ? RayPoleStatus::FractionalPole : RayPoleStatus::Clear;
}

}  // namespace

RayPoleStatus ray_pole_status(const Expression& integrand, const Expression& var,
                              const Rational& edge, bool below) {
  return node_ray_pow_scan(integrand, integrand, var, edge, false, below);
}

// --- [XDO-07 / QV2 item 6] valor principal de Cauchy — auditoria + fatia recíproca-linear -----.
//
// DEMONSTRAÇÃO (anti-SOLV-003 versionada): para f = c/(a·x+b) com polo simples p=-b/a estritamente
// interior a [lo,hi], a definição de PV é o limite SIMÉTRICO
//   lim_e [ ∫_lo^{p-e} f + ∫_{p+e}^{hi} f ].
// Com primitiva F(x) = (c/a)·log(a·x+b), os termos log(e) dos dois lados CANCELAM e sobra
//   PV = (c/a)·( log|a·hi+b| - log|lo... |a·lo+b| ) = (c/a)·log( |L(hi)| / |L(lo)| ),  L(x)=a·x+b.
// Generalização demonstrada para MÚLTIPLOS polos simples: somando segmentos entre singularidades
// consecutivas, cada par adjacentes comparte o polo e seus termos ±log(e_k) cancelam nos brackets;
// o resíduo telescopeia em Ĝ(hi)-Ĝ(lo) com Ĝ = primitiva continuada por log-valor-absoluto. Por
// isso a rota publica o valor FECHADO exato via aritmética Rational + Log, sem engine de limites:
// ordem PAR (ou expoente não-inteiro) NÃO cancela (F tem termo potência, não log) ⇒ permanece
// Divergent; polo na BORDA nem entra na simetria ⇒ permanece Divergent. Sem prova constructiva
// de simplicidade/interioridade (audit_poles) NADA é publicado: ausência > palpite.
namespace {

/**
 * @details Ordem positiva do expoente negativo INTEIRO que gera o polo; sentinel -1 quando o expoente não é inteiro-inteiro (frações/negative não-inteiros nunca são "simples" ⇒ jamais PV).
 * @return long long produzido pela operação.
 */
long long negative_integer_order(const Rational& power) {
  const bool fits = power.is_integer() && power.numerator().fits_long_long();
  if (!fits || power.numerator().to_long_long() == LLONG_MIN) return -1;  // -LLONG_MIN: UB
  return -power.numerator().to_long_long();
}

/**
 * @details Acumula a ordem de um polo em uma lista de polos, somando quando a raiz já existe.
 * @param poles lista (raiz, ordem) acumulada.
 * @param root raiz do polo.
 * @param order ordem a somar.
 * @return Lista com a ordem somada à raiz existente, ou nova entrada (raiz, ordem) anexada.
 */
std::vector<std::pair<Rational, long long>> bump_pole(
    std::vector<std::pair<Rational, long long>> poles, const Rational& root, long long order) {
  for (auto& entry : poles)
    if (entry.first == root) {
      entry.second += order;
      return poles;
    }
  poles.push_back({root, order});
  return poles;
}

/**
 * @details Coleta polos genuínos de um nó no intervalo fechado, separando polos de borda de polos interiores com multiplicidade total.
 * @param node nó examinado.
 * @param integrand integrando inteiro.
 * @param var variável.
 * @param lower limite inferior.
 * @param upper limite superior.
 * @param audit auditoria acumulada (entrada; devolvida atualizada).
 * @return Auditoria com os polos deste nó e de seus filhos acumulados.
 */
PoleAudit node_collect_pow_poles(const Expression& node, const Expression& integrand,
                                const Expression& var, const Rational& lower,
                                const Rational& upper, const PoleAudit& audit) {
  if (node.is_null()) return audit;
  PoleAudit out = audit;
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    if (const auto power = ast_arg_at(node, 1).try_rational())
      if (power->is_negative())
        if (const auto dense = solver_detail::univariate_coeffs(ast_arg_at(node, 0), var, Assumptions{}))
          for (const Rational& root : all_rational_roots(*dense))
            if (lower <= root && root <= upper && residue_is_blown_up(integrand, var, root)) {
              // Intervalos INCLUSIVOS (herda CAL-001): borda jamais entra na simetria do PV.
              if (root == lower || root == upper) out.boundary = true;
              else out.interior = bump_pole(out.interior, root, negative_integer_order(*power));
            }
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    out = node_collect_pow_poles(arg, integrand, var, lower, upper, out);
  }
  return out;
}

}  // namespace

PoleAudit audit_poles(const Expression& integrand, const Expression& var,
                      const Rational& lower, const Rational& upper) {
  return node_collect_pow_poles(integrand, integrand, var, lower, upper, PoleAudit{});
}

namespace {

/**
 * @details Indica se uma auditoria de polos é elegível para valor principal, exigindo polos interiores simples e nenhum polo de borda.
 * @param audit auditoria de polos.
 * @return True somente quando há polos interiores, todos de ordem 1, sem borda.
 */
bool pv_audit_eligible(const PoleAudit& audit) {
  if (audit.boundary || audit.interior.empty()) return false;
  for (const auto& entry : audit.interior)
    if (entry.second != 1) return false;   // ordem par/múltipla/não-inteira: divergência genuína
  return true;
}

// Lê a forma c·(a·x+b)^(-1): Achata o Mul separando literais racionais do ÚNICO pow(-1) linear.
struct ScaledReciprocal { Rational scale; Rational slope; Rational shift; };

/**
 * @details Reconhece um integrando da forma c·(a·x+b)^(-1), separando escala, inclinação e deslocamento racionais.
 * @param integrand integrando a reconhecer.
 * @param var variável.
 * @return Escala, inclinação e deslocamento, ou nullopt quando há mais de um polo, base não-linear ou numerador não-constante.
 */
std::optional<ScaledReciprocal> match_scaled_reciprocal(const Expression& integrand,
                                                        const Expression& var) {
  std::vector<Expression> factors;
  canon_flatten(integrand, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale(1);
  const Expression* power_node = nullptr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      if (const auto exponent = ast_arg_at(factor, 1).try_rational())
        if (exponent->is_negative()) {
          if (power_node) return std::nullopt;   // dois polos: fora da fatia
          power_node = &factor;
          continue;
        }
    }
    const auto literal = factor.try_rational();
    if (!literal) return std::nullopt;           // numerador não-constante: fora da fatia
    scale = canon_rat_mul(scale, *literal);
  }
  if (!power_node) return std::nullopt;
  const auto dense = solver_detail::univariate_coeffs(power_node->args()[0], var, Assumptions{});
  if (!dense || dense->size() != 2) return std::nullopt;   // base não-linear: fora da fatia
  return ScaledReciprocal{scale, (*dense)[1], (*dense)[0]};
}

/**
 * @details Monta o valor principal fechado (c/a)·log(|L(hi)|/|L(lo)|) de uma fatia recíproca-linear.
 * @param slice escala, inclinação e deslocamento lidos.
 * @param lower limite inferior.
 * @param upper limite superior.
 * @return Valor PV, ou expressão nula quando a razão de valores lineares falha.
 */
std::optional<Expression> build_pv_value(const ScaledReciprocal& slice, const Rational& lower,
                          const Rational& upper) {
  const auto lin_hi = canon_rat_add(canon_rat_mul(slice.slope, upper), slice.shift);
  const auto lin_lo = canon_rat_add(canon_rat_mul(slice.slope, lower), slice.shift);
  const auto ratio = canon_rat_div(detail::rat_abs(lin_hi), detail::rat_abs(lin_lo));
  if (!ratio) return std::nullopt;   // lin_lo anula em uma borda: já barrado pela auditoria
  const auto scale_total = canon_rat_div(slice.scale, slice.slope);
  if (!scale_total) return std::nullopt;
  if (*ratio == Rational(1)) return number(0);   // PV nulo por simetria (log 1 = 0)
  const Expression logarithm = make_fn(FnKind::Log, {canon_rat_expr(*ratio)});
  if (*scale_total == Rational(1)) return logarithm;
  return calc_detail::fold_exact(make_mul({canon_rat_expr(*scale_total), logarithm}));
}

}  // namespace

std::optional<Expression> principal_value_form(const Expression& integrand,
                                               const Expression& var, const Rational& lower,
                                               const Rational& upper, const PoleAudit& audit) {
  if (!pv_audit_eligible(audit)) return std::nullopt;
  const auto slice = match_scaled_reciprocal(integrand, var);
  if (!slice) return std::nullopt;
  // Cross-check de soundness: detector (audit) e matcher DEVERIAM concordar no polo.
  const auto pole = canon_rat_div(canon_rat_neg(slice->shift), slice->slope);
  if (!pole || audit.interior.size() != 1 || !(audit.interior[0].first == *pole))
    return std::nullopt;
  const auto value = build_pv_value(*slice, lower, upper);
  if (!value) return std::nullopt;
  TRACE_STEP("integrate/principal_value", integrand, value,
             "polo simples interior; PV=(c/a)*log(|L(hi)|/|L(lo)|) por cancelamento simetrico");
  return value;
}

// --- [DEC-FUT-01 etapa 3] Rota PV opt-in: canal largo do valor principal de Cauchy -------------
// CONTRATO E PROVA (bloco normativo — ver também o header): rodada APENAS sob pedido explícito
// (options.opts.principal_value == true) e somente após o gate de polos provar polo interno.
// Estratégia: linearidade da PV sobre a soma achatada + decomposição COMPLETA de cada parcela
// racional sobre Q pelas primitivas JÁ LAN DADAS (split_improper divide com prova interna por
// expand; plan_proper_rational faz cover-up G&R 2.102 sobre raízes racionais exatas). Nada aqui
// re-escreve álgebra polinomial: o dono continua sendo quem já existe na unidade.
// Veredicto por parcela A·(x−r)^(-j), r = raiz RACIONAL exata do cover-up:
//   j==1                 => contribui A·log(|hi−r| / |lo−r|); para r interno os termos ±log(e)
//                          dos dois lados do polo se cancelam na exclusion local simétrica (a
//                          demonstração telescópica viva no comentário de principal_value_form);
//                          para r externo é FTC direta — MESMA fórmula (bases de mesmo sinal).
//   [OAD-101] Interior pole of EVEN order j >= 2 => Divergent PROVADO even under the PV: with
//                          1−j odd, G(r−ε) − G(r+ε) = 2·ε^(1−j)/(1−j) → unbounded; the symmetric
//                          exclusion does not cancel the power term. The old comment "ordem >= 2
//                          explode" was only ever true for EVEN orders.
//   [OAD-101] Interior pole of ODD order j >= 3 => CONVERGES: with 1−j even, (−ε)^(1−j) = ε^(1−j),
//                          so the divergent fragment G(r−ε) − G(r+ε) cancels exactly and the PV
//                          value equals the plain antiderivative difference G(hi) − G(lo) — the same
//                          Rational arithmetic already computed for exterior roots below.
//                          Hand witness (WL-measured): PV ∫₋₁² x⁻³ dx = 3/8; PV ∫₋₁¹ x⁻⁵ dx = 0.
//   j>=2 em BORDA          => Divergent PROVADO mesmo com PV (the boundary has no symmetric
//                          exclusion to begin with; unchanged by OAD-101).
//   cauda quadrática       => GAP v1 registrado ( Unsupported ): polos irracionais de um fator
//                          irredutível ficam sem localização/valor alcançável hoje (card follow-up).
// MEDICÃO WL que calibrou o critério (evidence/verify_pv_measure.out): residuos DESIGUAIS casam
// perfeitamente (1/(x−1)+2/(x+1) em [-2,2] => Log[3]); o que QUEBRA a PV é ordem/borda, não
// o pareamento de resíduos — pin decfut01_pv_unequal_residues_closes fixa isso.
namespace {

/**
 * @details Potência inteira EXATA de racional: expoente >= 0 por produto iterado (base zero permitida); expoente < 0 exige base não-nula (recusa honesta; boundary/já filtrado a montante).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Rational> pv_rat_pow(const Rational& base, long long exponent) {
  if (exponent == 0) return Rational{1};
  const bool negative_exponent = exponent < 0;
  const unsigned long long magnitude =
      negative_exponent ? static_cast<unsigned long long>(-(exponent + 1)) + 1ull
                        : static_cast<unsigned long long>(exponent);
  if (negative_exponent && base.is_zero()) return std::nullopt;   // 0^(-k): ausente, jamais palpite
  Rational accumulator{1};
  for (unsigned long long step = 0; step < magnitude; ++step)
    accumulator = canon_rat_mul(accumulator, base);
  if (!negative_exponent) return accumulator;
  return canon_rat_div(Rational{1}, accumulator);
}

/**
 * @details ∫_lo^hi Σ a_k x^k dx em aritmética Rational pura: polinômio nunca tem polo (continuidade é estrutural), então a contribuição é sempre FTC monomial a monomial — sem oráculo necessário (cada passo é a regra da potência validada à mão no comentário do card).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> pv_polynomial_definite(const DensePoly& ascending,
                                                 const Rational& lower, const Rational& upper) {
  Expression total;
  bool any = false;
  for (std::size_t k = 0; k < ascending.size(); ++k) {
    const Rational& coefficient = ascending[k];
    if (coefficient.is_zero()) continue;
    const auto high_power = pv_rat_pow(upper, static_cast<long long>(k) + 1);
    const auto low_power = pv_rat_pow(lower, static_cast<long long>(k) + 1);
    if (!high_power || !low_power) return std::nullopt;
    const auto span = canon_rat_add(*high_power, canon_rat_neg(*low_power));
    const auto scaled = canon_rat_div(canon_rat_mul(coefficient, span),
                                      Rational{static_cast<long long>(k) + 1});
    if (!scaled) return std::nullopt;
    total = any ? calc_detail::fold_exact(make_add({total, canon_rat_expr(*scaled)}))
                : canon_rat_expr(*scaled);
    any = true;
  }
  return any ? std::optional<Expression>{total} : std::optional<Expression>{number(0)};
}

// Leitura estrutural de UMA parcela aditiva do integrando: escalares racionais dobrados no
// numerador, polos (base, multiplicidade > 0) dos nós Pow de expoente inteiro negativo e fatores
// restantes do numerador. Formas fora (expoente fracionário/não-inteiro, Extended, ...) devolvem
// nullopt = Unsupported honesto (o chamador tradcue em recusa nomeada).
struct PvTermParts {
  Rational scalar{1};
  std::vector<std::pair<Expression, long long>> poles;   // (base do Pow, multiplicidade)
  std::vector<Expression> numerators;                    // fatores do numerador (valida o planner)
};

/**
 * @details Decompõe um termo da rota PV em escalar racional, polos com multiplicidades e fatores do numerador, recusando expoentes não-inteiros.
 * @param term termo a decompor.
 * @return Partes do termo, ou nullopt para expoente fracionário.
 */
std::optional<PvTermParts> parse_pv_term(const Expression& term) {
  std::vector<Expression> factors;
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  else factors.push_back(term);
  PvTermParts parts;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) {
      parts.scalar = canon_rat_mul(parts.scalar, *literal);
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
        return std::nullopt;                            // expoente nao-inteiro: fora da rota v1
      const long long power = exponent->numerator().to_long_long();
      if (power == 0) continue;                         // identidade multiplicativa: neutra
      if (power < 0) {
        parts.poles.emplace_back(ast_arg_at(factor, 0), -power);
        continue;
      }
      parts.numerators.push_back(make_pow(ast_arg_at(factor, 0), number(power)));
      continue;
    }
    parts.numerators.push_back(factor);   // Symbol/parametro/Fn: o planner valida (ou recusa)
  }
  return parts;
}

// Lê o termo elementar emitido pelo cover-up (linear_term: A·(x − r)^(-j), base MONICA) de volta
// em (A, r, j). Qualquer desvio de forma (base não-mônica, expoente estranho) => nullopt
// defensivo: a rota nunca adivinha estrutura alheia.
struct PvElementaryTerm {
  Rational coefficient;
  Rational root;
  long long power;
};

/**
 * @details Lê um termo elementar do cover-up A·(x−r)^(-j) de volta em coeficiente, raiz e potência, exigindo base mônica linear.
 * @param term termo elementar.
 * @param var variável.
 * @return Coeficiente, raiz e potência, ou nullopt para forma fora do contrato.
 */
std::optional<PvElementaryTerm> read_elementary_term(const Expression& term,
                                                     const Expression& var) {
  std::vector<Expression> factors;
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  else factors.push_back(term);
  PvElementaryTerm result{Rational{1}, Rational{}, 0};
  bool power_seen = false;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) {
      result.coefficient = canon_rat_mul(result.coefficient, *literal);
      continue;
    }
    if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2) return std::nullopt;
    const auto exponent = ast_arg_at(factor, 1).try_rational();
    if (!exponent || !exponent->is_negative() || !exponent->is_integer()
        || !exponent->numerator().fits_long_long())
      return std::nullopt;                             // expoente estranho: forma fora do contrato
    if (exponent->numerator().to_long_long() == LLONG_MIN) return std::nullopt;  // -LLONG_MIN: UB
    const long long power = -exponent->numerator().to_long_long();
    if (power < 1) return std::nullopt;
    // Base linear MONICA em var: Symbol puro => r = 0; Add{var, c} => r = -c (linear_term monta
    // exatamente make_add({var, -r}), possivelmente colapsado quando r = 0). [ASAN-UAF-FIX]
    // COPIA obrigatoria: Expression::args() devolve std::vector POR VALOR (referência ligada
    // ao temporário seria use-after-free — mesma disciplina do gate de polos acima).
    const Expression base = ast_arg_at(factor, 0);
    Rational shift{0};
    bool linear_seen = false;
    if (expr_equal(base, var)) {
      linear_seen = true;                             // shift 0: polo na origem
    } else if (base.type() == identity_of(AlgebraicNodeType::Add) && ast_arg_count(base) == 2) {
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(base); ++ast_arg_i) {
        const Expression summand = ast_arg_at(base, ast_arg_i);
        if (expr_equal(summand, var)) { linear_seen = true; continue; }
        const auto constant = summand.try_rational();
        if (!constant) return std::nullopt;           // parcela não-linear: defensiva
        shift = canon_rat_add(shift, *constant);
      }
    }
    if (!linear_seen) return std::nullopt;
    if (power_seen) return std::nullopt;              // dois nós de potência: contrato violado
    result.root = canon_rat_neg(shift);               // base = x - r  =>  r = -shift
    result.power = power;
    power_seen = true;
  }
  if (!power_seen || result.coefficient.is_zero()) return std::nullopt;
  return result;
}

struct PvTermOutcome {
  PvVerdict verdict = PvVerdict::Unsupported;
  std::vector<Expression> fragments;   // fragmentos exatos acumulados quando verdict == Closed
};

/**
 * @details Contribuição de UMA parcela aditiva ao PV sobre [lower, upper].
 * @return Veredicto e fragmentos exatos acumulados (vazios salvo quando Closed).
 * @note Divergent aborta a rota inteira (uma parcela genuinamente divergente contamina a soma); Unsupported também (ausência honesta).
 */
PvTermOutcome pv_term_contribution(const PvTermParts& parts, const Expression& var,
                                   const Rational& lower, const Rational& upper) {
  std::vector<Expression> fragments;
  auto finish = [&](PvVerdict verdict) {
    return PvTermOutcome{verdict, std::move(fragments)};
  };
  // Monta a Expressão do numerador e entrega ao dono existente da álgebra (split/planner).
  std::vector<Expression> product;
  if (!parts.scalar.is_zero()) product.push_back(canon_rat_expr(parts.scalar));
  for (const Expression& factor : parts.numerators) product.push_back(factor);
  if (product.empty()) return finish(PvVerdict::Closed);   // parcela identicamente nula: contribui 0
  const Expression numerator = product.size() == 1
                                   ? calc_detail::fold_exact(product.front())
                                   : calc_detail::fold_exact(make_mul(product));
  if (parts.poles.empty()) {
    // Parcela POLINOMIAL (ou constante): sem polo estrutural; FTC monomial direta.
    const auto dense = solver_detail::univariate_coeffs(numerator, var, Assumptions{});
    if (!dense) return finish(PvVerdict::Unsupported);
    const auto value = pv_polynomial_definite(*dense, lower, upper);
    if (!value) return finish(PvVerdict::Unsupported);
    fragments.push_back(*value);
    return finish(PvVerdict::Closed);
  }
  // Denominador: produto das bases elevadas às multiplicidades coletadas.
  std::vector<Expression> denominator_factors;
  for (const auto& entry : parts.poles)
    denominator_factors.push_back(
        entry.second == 1 ? entry.first : make_pow(entry.first, number(entry.second)));
  const Expression denominator = denominator_factors.size() == 1
                                    ? calc_detail::fold_exact(denominator_factors.front())
                                    : calc_detail::fold_exact(make_mul(denominator_factors));
  // Parte própria: cover-up G&R 2.102 (raízes racionais EXATA + aritmética Rational pura).
  // Parte inteira (grau(num) >= grau(den)): divisão euclidiana PROVADA pelo dono split_improper;
  // o quociente entra pela FTC monomial e o RESTO segue para o planejamento (sem dobrar contagem).
  Expression proper_part = numerator;
  if (const auto split = split_improper(numerator, denominator, var)) {
    const auto quotient = solver_detail::univariate_coeffs(split->quotient, var, Assumptions{});
    if (!quotient) return finish(PvVerdict::Unsupported);
    const auto whole_value = pv_polynomial_definite(*quotient, lower, upper);
    if (!whole_value) return finish(PvVerdict::Unsupported);
    fragments.push_back(*whole_value);
    const auto remainder = split->remainder.try_rational();
    if (remainder && remainder->is_zero()) return finish(PvVerdict::Closed);   // divisão exata: fim da parcela
    proper_part = split->remainder;
  }
  const auto plan = plan_proper_rational(proper_part, denominator, var);
  if (!plan) return finish(PvVerdict::Unsupported);
  if (plan->quadratic) return finish(PvVerdict::Unsupported);  // GAP v1 registrado: cauda quadrática
  for (const Expression& term : plan->terms) {
    const auto element = read_elementary_term(term, var);
    if (!element) return finish(PvVerdict::Unsupported);       // forma inesperada: ausência honesta
    const bool on_edge = element->root == lower || element->root == upper;
    if (on_edge) return finish(PvVerdict::Divergent);          // borda fora da simetria local do PV
    const bool interior = lower < element->root && element->root < upper;
    // [OAD-101] Parity discipline: the symmetric exclusion cancels the divergent fragment ONLY when
    // 1−j is even (odd j). Even-order interior poles keep the proven divergence; odd-order interior
    // poles fall through to the antiderivative-difference branch below, which IS their PV value.
    if (interior && element->power != 1 && element->power % 2 == 0)
      return finish(PvVerdict::Divergent);   // even order >= 2: G(r−e) − G(r+e) unbounded, proved
    if (element->power == 1) {
      // Valor telescópico A·log(|hi−r| / |lo−r|): cancelamento ±log(e) no polo interno,
      // FTC direta no externo — mesma fórmula nos dois casos (bases de sinais iguais lá fora).
      const auto high_span = detail::rat_abs(canon_rat_add(upper, canon_rat_neg(element->root)));
      const auto low_span = detail::rat_abs(canon_rat_add(lower, canon_rat_neg(element->root)));
      if (high_span.is_zero() || low_span.is_zero()) return finish(PvVerdict::Divergent);   // defesa
      const auto ratio = canon_rat_div(high_span, low_span);
      if (!ratio) return finish(PvVerdict::Unsupported);
      if (*ratio == Rational{1}) continue;             // log 1 = 0: fragmento nulo legítimo
      const Expression logarithm = make_fn(FnKind::Log, {canon_rat_expr(*ratio)});
      fragments.push_back(element->coefficient.is_one()
                              ? logarithm
                              : scale_by(canon_rat_expr(element->coefficient), logarithm));
      continue;
    }
    // j >= 2 com raiz EXTERIOR: FTC da potência (expoente 1−j negativo inteiro) em Rational.
    const auto high_power = pv_rat_pow(canon_rat_add(upper, canon_rat_neg(element->root)),
                                       1 - element->power);
    const auto low_power = pv_rat_pow(canon_rat_add(lower, canon_rat_neg(element->root)),
                                      1 - element->power);
    if (!high_power || !low_power) return finish(PvVerdict::Unsupported);
    const auto span = canon_rat_add(*high_power, canon_rat_neg(*low_power));
    const auto scaled = canon_rat_div(canon_rat_mul(element->coefficient, span),
                                      Rational{static_cast<long long>(1 - element->power)});
    if (!scaled) return finish(PvVerdict::Unsupported);
    fragments.push_back(canon_rat_expr(*scaled));
  }
  return finish(PvVerdict::Closed);
}

}  // namespace

PvRouteOutcome pv_definite_route(const Expression& integrand, const Expression& var,
                                 const Rational& lower, const Rational& upper) {
  PvRouteOutcome outcome;
  std::vector<Expression> terms;
  if (integrand.type() == identity_of(AlgebraicNodeType::Add)) canon_flatten(integrand, identity_of(AlgebraicNodeType::Add), terms);
  else terms.push_back(integrand);
  std::vector<Expression> fragments;
  for (const Expression& term : terms) {
    const auto parts = parse_pv_term(term);
    if (!parts) {
      TRACE_STEP("integrate/pv_route", integrand, Expression(),
                 "DEC-FUT-01 etapa3: parcela fora da familia racional Q - recusa nomeada");
      return outcome;                                  // Unsupported
    }
    const PvTermOutcome contribution = pv_term_contribution(*parts, var, lower, upper);
    if (contribution.verdict != PvVerdict::Closed) {
      TRACE_STEP("integrate/pv_route", integrand, Expression(),
                 contribution.verdict == PvVerdict::Divergent
                     ? "DEC-FUT-01 etapa3: parcela com polo de ordem>=2 ou na borda - diverge mesmo com PV"
                     : "DEC-FUT-01 etapa3: decomposicao Q indisponivel (cauda/quadratica) - ausencia honesta");
      outcome.verdict = contribution.verdict;
      return outcome;
    }
    fragments.insert(fragments.end(), contribution.fragments.begin(), contribution.fragments.end());
  }
  const Expression value = fragments.empty()
                               ? number(0)             // PV nulo por simetria (soma vazia): legitimO
                               : fragments.size() == 1 ? fragments.front()
                                                       : calc_detail::fold_exact(make_add(fragments));
  outcome.verdict = PvVerdict::Closed;
  outcome.value = value;
  TRACE_STEP("integrate/pv_route", integrand, value,
             "DEC-FUT-01 etapa3: PV exato via parciais Q + cancelamento local simetrico dos polos");
  return outcome;
}
// --- implementações da camada paramétrica (contrato no header) ---------------------------------

std::optional<ExprPoly> expr_poly_read(const Expression& e, const Expression& var) {
  if (e.is_null() || var.is_null()) return std::nullopt;
  return read_poly(e, var);
}

Expression expr_poly_render(const ExprPoly& coeffs, const Expression& var) {
  std::vector<Expression> terms;
  for (std::size_t power = 0; power < coeffs.size(); ++power)
    if (!coeff_is_zero(coeffs[power]))
      terms.push_back(power == 0
                          ? coeffs[power]
                          : canon_coeff(make_mul({coeffs[power], make_pow(var, number(power))})));
  if (terms.empty()) return number(0);
  return calc_detail::fold_exact(make_add(terms));
}

/**
 * @details Um passo da divisão longa: termo = r_deg/den_lead; subtrai term·x^shift·den.
 * @return Progresso (grau do resto caiu), resto e quociente atualizados.
 * @note Estagnação de grau (coeficiente dominante não invertível neste anel) aborta honestamente.
 */
struct DivisionStepResult {
  bool progressed;       // grau do novo resto caiu abaixo do grau anterior
  ExprPoly remainder;    // resto após subtrair term·x^shift·den
  ExprPoly quotient;     // quociente após acumular o termo
};

DivisionStepResult division_step(const ExprPoly& remainder, const ExprPoly& quotient,
                                 const ExprPoly& denominator, long long den_degree) {
  const long long rem_degree = poly_degree(remainder);
  const Expression term =
      canon_coeff(at_coeff(remainder, static_cast<std::size_t>(rem_degree))
                  / at_coeff(denominator, static_cast<std::size_t>(den_degree)));
  const std::size_t shift = static_cast<std::size_t>(rem_degree - den_degree);
  ExprPoly shifted_den(shift, number(0));
  shifted_den.insert(shifted_den.end(), denominator.begin(), denominator.end());
  ExprPoly term_poly(shift, number(0));
  term_poly.push_back(term);
  ExprPoly next_remainder = poly_sub(remainder, poly_mul(term_poly, shifted_den));
  ExprPoly next_quotient = poly_add(quotient, term_poly);
  return DivisionStepResult{poly_degree(next_remainder) < rem_degree,
                            std::move(next_remainder), std::move(next_quotient)};
}

std::optional<ImproperSplit> param_divide(const ExprPoly& numerator,
                                          const ExprPoly& denominator,
                                          const Expression& var) {
  const long long den_degree = poly_degree(denominator);
  if (den_degree < 1 || poly_degree(numerator) < den_degree) return std::nullopt;
  ExprPoly quotient;
  ExprPoly remainder = numerator;
  int guard = 0;
  while (poly_degree(remainder) >= den_degree && ++guard <= 32) {
    const DivisionStepResult step = division_step(remainder, quotient, denominator, den_degree);
    if (!step.progressed) return std::nullopt;
    remainder = std::move(step.remainder);
    quotient = std::move(step.quotient);
  }
  const Expression whole = expr_poly_render(quotient, var);
  const Expression rest = expr_poly_render(remainder, var);
  const Expression proof = calc_detail::fold_exact(
      expand(make_add({make_mul({whole, expr_poly_render(denominator, var)}), rest})));
  const Expression target = calc_detail::fold_exact(expand(expr_poly_render(numerator, var)));
  if (!expr_equal(proof, target)) return std::nullopt;   // identidade não provada: ausência
  return ImproperSplit{whole, rest};
}

std::optional<Expression> symbolic_square_root(const Expression& radicand) {
  if (radicand.is_null()) return std::nullopt;
  const Expression norm = calc_detail::fold_exact(expand(radicand));
  if (const auto value = norm.try_rational()) {
    const auto root = solver_detail::exact_sqrt(*value);
    return root ? std::optional<Expression>{canon_rat_expr(*root)} : std::nullopt;
  }
  if (norm.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(norm) == 2) {
    const auto power = ast_arg_at(norm, 1).try_rational();
    if (!power || !power->is_integer() || power->is_negative()
        || !power->numerator().fits_long_long()) return std::nullopt;
    const long long times = power->numerator().to_long_long();
    if (times % 2 != 0) return std::nullopt;
    const auto inner = symbolic_square_root(ast_arg_at(norm, 0));
    return inner ? std::optional<Expression>{
                       calc_detail::fold_exact(make_pow(*inner, number(times / 2)))}
                 : std::nullopt;
  }
  if (norm.type() == identity_of(AlgebraicNodeType::Mul)) {
    const auto tally = tally_product(norm);
    const auto root = tally ? assemble_square_root(*tally) : std::nullopt;
    if (!root) return std::nullopt;
    const Expression squared = calc_detail::fold_exact(expand(make_mul({*root, *root})));
    return expr_equal(squared, norm) ? root : std::nullopt;   // prova E² ≡ radicando
  }
  return std::nullopt;
}

std::optional<ParamQuadratic> read_param_quadratic(const Expression& base, const Expression& var) {
  const auto coeffs = expr_poly_read(base, var);
  if (!coeffs || coeffs->size() != 3) return std::nullopt;
  ParamQuadratic info;
  info.coeffs = *coeffs;
  info.parameterized = false;
  for (const Expression& coeff : *coeffs)
    if (!coeff.try_rational()) info.parameterized = true;
  const Expression discriminant = canon_coeff(
      make_mul({(*coeffs)[1], (*coeffs)[1]})
      - make_mul({number(4), (*coeffs)[2], (*coeffs)[0]}));
  const auto zero_disc = discriminant.try_rational();
  if (expr_equal(discriminant, number(0))
      || (zero_disc && zero_disc->is_zero())) return std::nullopt;   // raiz dupla: território Q
  const auto root = symbolic_square_root(discriminant);
  if (!root) return std::nullopt;
  const auto zero_root = root->try_rational();
  if (expr_equal(*root, number(0)) || (zero_root && zero_root->is_zero())) return std::nullopt;
  const Expression twice_a = canon_coeff(make_mul({number(2), (*coeffs)[2]}));
  const Expression minus_b = canon_coeff(-(*coeffs)[1]);
  info.root_plus = canon_coeff((minus_b + *root) / twice_a);
  info.root_minus = canon_coeff((minus_b - *root) / twice_a);
  return info;
}

std::optional<Expression> reduce_param_quotient(const Expression& numerator,
                                               const Expression& denominator) {
  CanonBudget budget{kCanonBudget};
  CanonAtoms atoms;
  const auto numer_poly = canon_polynomial(expand(numerator), Assumptions{}, budget, &atoms);
  const auto denom_poly = canon_polynomial(expand(denominator), Assumptions{}, budget, &atoms);
  if (!numer_poly || !denom_poly) return std::nullopt;
  const auto division = canon_poly_div(*numer_poly, *denom_poly, budget);
  if (!division || !division->second.empty()) return std::nullopt;   // divisão não-exata: ausência
  const auto rendered =
      canon_render(division->first, atoms, CanonRenderOrder::DegreeDesc);
  if (!rendered) return std::nullopt;
  return calc_detail::fold_exact(*rendered);
}

/**
 * @details [ABSTRACT-S2B] ∫ simétrico de integrando ÍMPAR declarado: fecha em 0 EXATO sem primitiva — a simetria é estrutural pura e a "integrabilidade nos limites" fica DELEGADA à hypothesis odd(f) publicada pelo chamador em result.conditions (carrier pré-existente, zero símbolo novo).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Bordas simétricas por aritmética racional EXATA completa sobre ℚ (lower + upper == 0); fora
 * de ℚ ou sem hypothesis → nullopt honesto (nunca palpite). Par NÃO fecha aqui: existe gap formal
 * even→2∫₀ᵃ (sem nó de integral incomputada no AST) — ausência-com-motivo, jamais fabricado.
 * [ABSTRACT-S2B FIX S1 — auditoria do revisor] O predicado odd(f) vale para TODA instância
 * f(w) (paridade é da FUNÇÃO), mas o fechamento ∫₋꜀ᶜ f(g(x))dx = 0 exige que g PRESERVE o
 * intervalo simétrico: argumento = PRÓPRIA variável ou produto racional-homogêneo a·x sem termo
 * adicionado (sob u=a·x a imagem de [−c,c] permanece simétrica → fechado PROVADO). Shift/
 * composição/produto ⇒ nullopt honesto — contrexample: f=id daria ∫₋₁¹(x+5)dx=10≠0 sob odd(f).
 */
bool integrates_symmetric_argument(const Expression& arg, const Expression& var) {
  if (expr_equal(arg, var)) return true;
  if (arg.type() != identity_of(AlgebraicNodeType::Mul) || ast_arg_count(arg) != 2) return false;
  for (int slot = 0; slot < 2; ++slot)
    if (ast_arg_at(arg, static_cast<std::size_t>(slot)).type() == identity_of(NumericNodeType::Rational) &&
        expr_equal(ast_arg_at(arg, static_cast<std::size_t>(1 - slot)), var))
      return true;   // a·x homogêneo (a racional qualquer ≠0; sinal negativo só espelha o intervalo)
  return false;
}

std::optional<Expression> symmetric_odd_value(const Expression& integrand,
                                             const IteratedRange& range,
                                             const Assumptions& hypotheses) {
  if (!hypotheses.has_odd(integrand)) return std::nullopt;
  if (ast_arg_count(integrand) != 1 ||
      !integrates_symmetric_argument(ast_arg_at(integrand, 0), range.variable))
    return std::nullopt;   // argumento deslocado: fora da dobra de substituição-simétrica
  const auto lower = range.lower.try_rational();
  const auto upper = range.upper.try_rational();
  if (!lower || !upper) return std::nullopt;
  if (canon_rat_add(*lower, *upper) != Rational(0)) return std::nullopt;   // bordas assimétricas
  if (lower->is_zero() && upper->is_zero()) return std::nullopt;           // [0,0]: FTC resolve
  return number(0);
}

// --- [DEC-55 / SHC-078 fatia-i] Rede de polos transcendentais — detecção EXATA por enclausuração ---
//
// DONO-DOS-DADOS: as famílias vêm de internal/fn_catalog (kCircularTrig); a malha de cada kind é
// consequência definicional do catálogo: tan tem polos simples em π/2+kπ (InnerInvSquare ⇒ cos no
// denominador), zeros de sin são kπ, zeros de cos são π/2+kπ. Unifica-se tudo como múltiplos
// π·n/2 com PARIDADE de n declarada: ímpar ⇔ malha {π/2+kπ}; par arbitrário ⇔ malha {kπ}.
// Decisão WITHOUT float: π é enclausurado por RACIONAIS exatos (kPiLo < π < kPiHi, dígitos
// decimais conferidos no host) e toda comparação vira aritmética Integer arbitrária via
// canon_rat_* — determinística, portátil, sem amostragem (VETADA pela DEC-55 item 2). Fronteira:
// quando o veredicto cai na faixa de incerteza da enclausuração (~1e-15 escalada), o resultado é
// Uncertain — o chamador RECUSA (fail-closed honesto), jamais publica Closed.
namespace {

/**
 * @details [PORT-ESP32] Lazy-init: ctors de objeto global rodavam em __libc_init_array antes do scheduler; no alvo isso travava/crashava em Integer::divmod.
 * @return const Rational& produzido pela operação.
 * @note Function-local static adia a construcao para o primeiro uso real (pos-boot), mantendo o mesmo valor exato.
 */
const Rational& kPiLo() { static const Rational v{3141592653589793LL, 1000000000000000LL}; return v; }  // [exact] < π
/**
 * @details Devolve a cota superior racional exata da enclausura de π, inicializada sob demanda para portabilidade.
 * @return Rational estritamente maior que π.
 */
const Rational& kPiHi() { static const Rational v{3141592653589794LL, 1000000000000000LL}; return v; }  // [exact] > π

enum class PoleSide { Below, Above, Unsure };   // π·m </> fronteira x

/**
 * @details Compara π·m com x usando a enclausuração racional EXATA: decided só quando BOTH bounds concordam; m<0 espelha o problema invertendo Less↔Greater (π(−m) </> −x).
 * @return PoleSide produzido pela operação.
 */
PoleSide pi_scaled_side(const Rational& m, const Rational& x) {
  if (m.is_zero()) return x.is_negative() ? PoleSide::Above
                     : (x.is_zero() ? PoleSide::Unsure : PoleSide::Below);
  const bool flip = m.is_negative();
  const Rational am = flip ? canon_rat_neg(m) : m;
  const Rational ax = flip ? canon_rat_neg(x) : x;
  const Rational lo = canon_rat_mul(am, kPiLo());
  const Rational hi = canon_rat_mul(am, kPiHi());
  if (flip) {
    if (hi < ax) return PoleSide::Above;
    if (lo > ax) return PoleSide::Below;
    return PoleSide::Unsure;
  }
  if (hi < x) return PoleSide::Below;
  if (lo > x) return PoleSide::Above;
  return PoleSide::Unsure;
}

struct RiskNode {
  bool odd_lattice;    // true: malha ímpar {π/2+kπ}; false: malha completa {kπ}
  Expression arg;      // argumento da fn-de-risco (espera-se afim racional em var)
  long long pole_order;  // [OAD-104] PROVEN integer pole order (> 0); 0 = fractional/unproven order
};

// Nó-de-risco da catalogação: Tan nu (polo próprio) e recíprocos Pow(sin|cos|tan, expoente
// negativo) — os zeros dessas funções são exatamente as singularidades dos recíprocos. Hiperbólicas
// ficam FORA por dado de catálogo: cosh ≥ 1 > 0 e sinh só anula em imaginários (sem zero real).
// [OAD-104] ORDER bookkeeping: the exponent of a trig face now decides the PROVEN pole order instead of
// only its integrality — tan alone is order 1 on the odd lattice pi/2+k*pi, tan^2 is order 2, and a
// fractional exponent carries no decidable parity (order 0). Positive exponents are handled here because
// they are how tan reaches order >= 2 (sin/cos raised to a positive power are entire: no singularity), and
// the base child is CONSUMED so that a bare Tan node cannot register a duplicate order-1 witness.
// [OAD-104] ORDER bookkeeping: the exponent of a trig face now decides the PROVEN pole order instead of
// only its integrality — tan alone is order 1 on the odd lattice pi/2+k*pi, tan^2 is order 2, and a
// fractional exponent carries no decidable parity (order 0). Positive exponents are handled here because
// they are how tan reaches order >= 2 (cos/sin raised to a positive power create no singularity), and the
// base child is CONSUMED so that a bare Tan node cannot register a duplicate order-1 witness.
// RETURN VALUE: how many risk nodes the subtree contributed. An ADD node whose children carry risk faces
// composes orders additively (a cancellation may lower the effective order, so no parity is provable):
// that sets `additive_mix`, and the parity consumer then stays fail-closed.
struct RiskMesh {
  std::vector<RiskNode> risks;
  bool additive_mix = false;   // >= 2 additive branches carry risk faces: order composition not provable
};

struct RiskMeshCollection {
  RiskMesh mesh;
  std::size_t found = 0;   // nós de risco contribuídos pela subárvore
};

/**
 * @details Coleta nós de risco de polos transcendentes de um integrando, registrando malha, argumento e ordem provada de cada face.
 * @param node nó examinado.
 * @return Malha da subárvore (incluindo `additive_mix` de qualquer descendente) e número de nós de risco encontrados.
 */
RiskMeshCollection collect_risk_mesh(const Expression& node) {
  if (node.is_null()) return RiskMeshCollection{};
  RiskMesh mesh;
  std::size_t found_here = 0;
  if (node.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(node) == 1 &&
      internal::fn_in_family(node.fn_kind(), internal::kCircularTrig)) {
    if (node.fn_kind() == FnKind::Tan) {   // polos simples de tan: π/2+kπ
      mesh.risks.push_back(RiskNode{true, ast_arg_at(node, 0), 1});
      ++found_here;
    }
  }
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    const Expression base = ast_arg_at(node, 0);   // cópia: args() devolve vetor temporário
    if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
        internal::fn_in_family(base.fn_kind(), internal::kCircularTrig)) {
      const FnKind kind = base.fn_kind();
      const bool catalog_face = kind == FnKind::Cos || kind == FnKind::Sin || kind == FnKind::Tan;
      const std::optional<Rational> power = catalog_face ? ast_arg_at(node, 1).try_rational()
                                                        : std::nullopt;
      if (power && !power->is_zero()) {
        const Integer magnitude = power->numerator().abs();
        const bool integer_exponent = power->is_integer();
        // Proven order: |exponent| when it is an integer that fits in long long; else 0 (parity unknown).
        const long long order =
            (integer_exponent && magnitude.fits_long_long()) ? magnitude.to_long_long() : 0LL;
        // A positive power of sin/cos is entire (no pole); tan with a positive power keeps its poles.
        const bool creates_singularity = power->is_negative() || kind == FnKind::Tan;
        if (creates_singularity) {
          // Lattice of the singular set. Reciprocal faces are singular at the ZEROS of the base
          // (cos -> {pi/2+k*pi}; sin/tan -> {k*pi}), whereas a positive power of tan keeps the POLES of
          // tan itself ({pi/2+k*pi}) with the exponent multiplying their order. Hence: odd lattice for
          // cos (any exponent) and for tan under a positive exponent; even lattice for a reciprocal sin/tan.
          const bool lattice_is_odd = kind == FnKind::Cos || !power->is_negative();
          mesh.risks.push_back(RiskNode{lattice_is_odd, ast_arg_at(base, 0), order});
          ++found_here;
          return RiskMeshCollection{std::move(mesh), found_here};   // consumed node: the child Fn(Tan) must not add a duplicate order-1 witness
        }
      }
    }
  }
  std::size_t branches_with_risk = 0;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression child = ast_arg_at(node, ast_arg_i);
    const RiskMeshCollection child_collection = collect_risk_mesh(child);
    found_here += child_collection.found;
    mesh.risks.insert(mesh.risks.end(), child_collection.mesh.risks.begin(),
                      child_collection.mesh.risks.end());
    if (child_collection.mesh.additive_mix) mesh.additive_mix = true;
    if (child_collection.found > 0) ++branches_with_risk;
  }
  if (node.type() == identity_of(AlgebraicNodeType::Add) && branches_with_risk >= 2) mesh.additive_mix = true;
  return RiskMeshCollection{std::move(mesh), found_here};
}

enum class LatticeHit { Hit, Miss, Unsure };

constexpr int kScanCap = 4096;      // teto defensivo de candidatos (largura < π ⇒ ~3 na prática)

/**
 * @details Converte um múltiplo inteiro n da malha π·n/2 em racional exato.
 * @param n múltiplo inteiro da malha.
 * @return n/2 como Rational.
 */
Rational lattice_multiple(const Integer& n) { return Rational(n, Integer{2}); }

/**
 * @details Varredura DA malha sobre [lo_img, hi_img]: pontos espaçados π; sem short-circuit de largura restam poucos candidatos.
 * @return LatticeHit produzido pela operação.
 * @note Hit exige lados decididos nos dois extremos; qualquerlado Unsure contamina o intervalo inteiro para Unsure (fail-closed: nunca Miss sem cobertura decidida).
 */
LatticeHit scan_lattice(bool odd_lattice, const Rational& lo_img, const Rational& hi_img) {
  Integer step{2};
  Integer two{2};
  Integer n{0};
  const auto seed = canon_rat_div(canon_rat_mul(lo_img, Rational{2}), kPiHi());   // ≈ 2·lo/π
  if (!seed || !seed->numerator().fits_long_long())
    return LatticeHit::Unsure;   // borda astronomica fora do alcance exato prático: recusa
  n = seed->numerator() / seed->denominator();   // truncamento EXATO de Integer (sem float)
  n = n - Integer{4};                           // margem: cobertura do erro de enclausuração do seed
  const Integer rem = n % two;
  const bool even = rem.is_zero();
  if (odd_lattice == even) n = n - Integer{1};  // parity da malha: ímpar ⇔ {π/2+kπ}
  int corrections = 0;
  while (pi_scaled_side(lattice_multiple(n), lo_img) == PoleSide::Below) {
    if (++corrections > kScanCap) return LatticeHit::Unsure;
    n = n + step;
  }
  bool unsure = false;
  for (int scanned = 0; scanned < kScanCap; ++scanned) {
    const PoleSide lower_side = pi_scaled_side(lattice_multiple(n), lo_img);
    const PoleSide upper_side = pi_scaled_side(lattice_multiple(n), hi_img);
    if (lower_side == PoleSide::Below) { n = n + step; continue; }      // ponto abaixo do intervalo
    if (upper_side == PoleSide::Above)
      return unsure ? LatticeHit::Unsure : LatticeHit::Miss;          // cobertura completa acima
    if (lower_side == PoleSide::Unsure || upper_side == PoleSide::Unsure) unsure = true;
    else return LatticeHit::Hit;                                      // interior PROVADO nos dois lados
    n = n + step;
  }
  return LatticeHit::Unsure;
}

/**
 * @details Argumento CONSTANTE a=0: a singularidade exigiria b ∈ ℚ coincidir com ponto da malha — os pontos π·n/2 com n≠0 são irracionais, logo NUNCA igualam b [exact: π irracional].
 * @return LatticeHit produzido pela operação.
 * @note Exceção: malha completa contém 0; b=0 faz o fator recíproco indefinido em todo o intervalo ⇒ recusa.
 */
LatticeHit constant_argument_verdict(const RiskNode& r, const Rational& b) {
  if (!r.odd_lattice && b.is_zero()) return LatticeHit::Unsure;   // malha completa contém 0 = b
  return LatticeHit::Miss;                                        // 0 nunca é ponto da malha ímpar
}

/**
 * @details POSITION-only classification of ONE risk node: where the image of the affine-rational argument a·x+b over [lo,hi] (exact Rationals) sits relative to the lattice.
 * @return LatticeHit produzido pela operação.
 * @note Reading the ORDER is deliberately NOT part of this step — each consumer decides what Hit means for its own question (primitive divergence versus order parity for a requested principal value, [OAD-104]). Outside the affine-rational fold => Unsure.
 */
LatticeHit risk_node_lattice_hit(const RiskNode& r, const Expression& var,
                                 const Rational& lo, const Rational& hi) {
  const auto dense = solver_detail::univariate_coeffs(r.arg, var, Assumptions{});
  if (!dense || dense->size() > 2) return LatticeHit::Unsure;
  const Rational b = dense->empty() ? Rational{} : (*dense)[0];
  const Rational a = dense->size() < 2 ? Rational{} : (*dense)[1];
  if (a.is_zero()) return constant_argument_verdict(r, b);
  const Rational pa = canon_rat_add(canon_rat_mul(a, lo), b);
  const Rational pb = canon_rat_add(canon_rat_mul(a, hi), b);
  const Rational lo_img = pa < pb ? pa : pb;
  const Rational hi_img = pa < pb ? pb : pa;   // min/max da imagem (a pode ser negativo)
  const Rational width = canon_rat_add(hi_img, canon_rat_neg(lo_img));
  if (!(width < kPiHi()))   // largura >= pi PROVADA => fecha conteudo de malha de espacamento pi
    return LatticeHit::Hit;
  return scan_lattice(r.odd_lattice, lo_img, hi_img);
}

/**
 * @details Classificacao de UM no-de-risco: imagem do argumento afim a*x+b sobre [lo,hi] (Racionais exatos) contra a malha.
 * @return TransPoleVerdict produzido pela operação.
 * @note Fora da dobra afim-racional => Uncertain (nao decidivel aqui => recusa).
 */
TransPoleVerdict classify_risk_node(const RiskNode& r, const Expression& var,
                                    const Rational& lo, const Rational& hi) {
  switch (risk_node_lattice_hit(r, var, lo, hi)) {
    case LatticeHit::Hit:
      return r.pole_order > 0 ? TransPoleVerdict::Pole : TransPoleVerdict::Uncertain;
    case LatticeHit::Unsure: return TransPoleVerdict::Uncertain;
    case LatticeHit::Miss:  return TransPoleVerdict::Clear;
  }
  return TransPoleVerdict::Uncertain;
}

// --- [OAD-104] POSITION + PROVEN ORDER of a single risk node ---------------------------------------
enum class NodeOrderVerdict { NoPole, Undecided, ProvenOrder };
struct NodeOrder {
  NodeOrderVerdict verdict;
  long long order = 0;   // proven integer pole order; meaningful only with ProvenOrder
};

/**
 * @details Classifica um nó de risco quanto à posição na malha e à ordem de polo provada, sem decidir o significado do acerto.
 * @param r nó de risco.
 * @param var variável.
 * @param lo limite inferior.
 * @param hi limite superior.
 * @return NoPole, ProvenOrder com ordem, ou Undecided.
 */
NodeOrder risk_node_order(const RiskNode& r, const Expression& var, const Rational& lo,
                          const Rational& hi) {
  switch (risk_node_lattice_hit(r, var, lo, hi)) {
    case LatticeHit::Hit:
      return NodeOrder{r.pole_order > 0 ? NodeOrderVerdict::ProvenOrder : NodeOrderVerdict::Undecided,
                       r.pole_order};
    case LatticeHit::Miss:   return NodeOrder{NodeOrderVerdict::NoPole, 0};
    case LatticeHit::Unsure: return NodeOrder{NodeOrderVerdict::Undecided, 0};
  }
  return NodeOrder{NodeOrderVerdict::Undecided, 0};
}

/**
 * @details Gate de semi-reta [coeff·π, +∞): raízes racionais comparadas com coeff·π pela enclausura exata.
 * @return RayPoleStatus produzido pela operação.
 * @note Pole (expoente negativo inteiro) só quando root > coeff·π é PROVADO (pi_scaled_side == Below); root na janela de incerteza ⇒ Undecidable; expoente fracionário ⇒ FractionalPole (mesma semântica do ray_pole_status racional).
 */
RayPoleStatus ray_pole_status_pi_pow_impl(const Expression& node, const Expression& integrand,
                                      const Expression& var, const Rational& coeff,
                                      bool saw_fractional, bool saw_undecidable) {
  if (node.is_null())
    return saw_undecidable ? RayPoleStatus::Undecidable
                           : saw_fractional ? RayPoleStatus::FractionalPole
                                            : RayPoleStatus::Clear;
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    if (const auto power = ast_arg_at(node, 1).try_rational())
      if (power->is_negative())
        if (const auto dense = solver_detail::univariate_coeffs(ast_arg_at(node, 0), var, Assumptions{}))
          for (const Rational& root : all_rational_roots(*dense)) {
            if (!residue_is_blown_up(integrand, var, root)) continue;
            switch (pi_scaled_side(coeff, root)) {
              case PoleSide::Below:   // coeff·π < root: polo provado na semi-reta
                return power->is_integer() ? RayPoleStatus::Pole : RayPoleStatus::FractionalPole;
              case PoleSide::Unsure:  // janela de enclausura: fail-closed
                if (power->is_integer()) saw_undecidable = true;
                else saw_fractional = true;
                break;
              case PoleSide::Above:   // coeff·π > root: abaixo da semi-reta, ignora
                break;
            }
          }
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const RayPoleStatus deeper = ray_pole_status_pi_pow_impl(ast_arg_at(node, ast_arg_i), integrand,
                                                         var, coeff, saw_fractional,
                                                         saw_undecidable);
    if (deeper == RayPoleStatus::Pole) return RayPoleStatus::Pole;
    if (deeper == RayPoleStatus::Undecidable) saw_undecidable = true;
    if (deeper == RayPoleStatus::FractionalPole) saw_fractional = true;
  }
  if (saw_undecidable) return RayPoleStatus::Undecidable;
  return saw_fractional ? RayPoleStatus::FractionalPole : RayPoleStatus::Clear;
}

}  // namespace

RayPoleStatus ray_pole_status_pi(const Expression& integrand, const Expression& var,
                                 const Rational& coeff) {
  return ray_pole_status_pi_pow_impl(integrand, integrand, var, coeff, false, false);
}

TransPoleVerdict transcendental_pole_verdict(const Expression& integrand, const Expression& var,
                                             const Rational& lower, const Rational& upper) {
  const RiskMesh mesh = collect_risk_mesh(integrand).mesh;
  bool saw_uncertain = false;
  for (const RiskNode& risk : mesh.risks) {
    const TransPoleVerdict verdict = classify_risk_node(risk, var, lower, upper);
    if (verdict == TransPoleVerdict::Pole) return TransPoleVerdict::Pole;
    if (verdict == TransPoleVerdict::Uncertain) saw_uncertain = true;
  }
  return saw_uncertain ? TransPoleVerdict::Uncertain : TransPoleVerdict::Clear;
}

bool has_catalog_pole_risk(const Expression& integrand) {
  return !collect_risk_mesh(integrand).mesh.risks.empty();
}

// [OAD-104] Same mesh and same exact enclosure as transcendental_pole_verdict; what differs is the reading:
// proven orders are composed MULTIPLICATIVELY (a product of catalog faces multiplies orders) and the PARITY
// of the total decides the question a requested principal value raises - odd total: symmetric exclusion
// cancels the logarithmic term and the PV exists mathematically; even total: the -2-order term survives and
// the PV genuinely diverges. Parity accumulates by XOR, so no partial sum can overflow. Any undecided node,
// fractional exponent or additive composition yields Undecided (fail-closed): the consumer refuses instead
// of asserting a convergence or a divergence it did not prove.
// [L-DEC-FUT-05 residual] Parity is PER LATTICE, not global: a pole belongs to exactly one lattice
// (cos {pi/2+k*pi} or sin/tan {k*pi}), and faces singular on the other lattice are regular and
// nonzero there, so they do not change the pole order at this point. XOR-ing both lattices together
// misclassified both-lattice products such as csc*sec / csc*tan (order 1 on each lattice, odd at
// every pole) as even. A hitting lattice with even total order still forces EvenOrderPole; the
// verdict is OddOrderPole only when EVERY hitting lattice has odd total order.
// For a product of two or more faces sharing one argument the parity is read
// from the NET exponents sin^p*cos^q instead: faces can cancel (tan^2*cot =
// tan has order 1, not 2+1), so summing face orders per lattice overcounts.
// Net parity only applies to >= 2 Sin/Cos/Tan faces (bare or integer Pow,
// plus rational scale) on one argument; everything else keeps the per-lattice
// face-order reading above (which preserves the different-arguments refusal).

// Net-exponent parity for a >=2-face product sharing one argument: parses
// every Sin/Cos/Tan face (bare or integer Pow) plus rational scale factors
// into sin^p*cos^q, then reads the pole order on each lattice from the net
// exponent (cos lattice: -q if q<0; sin lattice: -p if p<0). Returns nullopt
// when the shape does not match (caller keeps the per-lattice face-order
// reading).
std::optional<TransPoleParity> net_two_face_parity(const Expression& integrand,
                                                  const Expression& var,
                                                  const Rational& lower,
                                                  const Rational& upper) {
  if (integrand.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(integrand, identity_of(AlgebraicNodeType::Mul), factors);
  struct NetFace { long long p = 0; long long q = 0; Expression arg; };
  std::vector<NetFace> faces;
  for (const Expression& factor : factors) {
    if (factor.try_rational()) continue;  // rational scale
    NetFace face;
    bool parsed = false;
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1) {
      face.arg = ast_arg_at(factor, 0);
      switch (factor.fn_kind()) {
        case FnKind::Sin: face.p = 1; parsed = true; break;
        case FnKind::Cos: face.q = 1; parsed = true; break;
        case FnKind::Tan: face.p = 1; face.q = -1; parsed = true; break;
        default: break;
      }
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const Expression base = ast_arg_at(factor, 0);
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long()) {
        const long long e = exponent->numerator().to_long_long();
        // [L-DEC-FUT-05] Same documented cap as kMaxPvTransOrder in
        // integrate.cpp (255): parity for net exponents above the cap stays
        // undecided (fallback per-lattice reading) instead of asserting a
        // parity the PV slice cannot publish.
        if (e > 255 || e < -255) return std::nullopt;
        face.arg = ast_arg_at(base, 0);
        switch (base.fn_kind()) {
          case FnKind::Tan: face.p = e; face.q = -e; parsed = true; break;
          case FnKind::Cos: face.q = e; parsed = true; break;
          case FnKind::Sin: face.p = e; parsed = true; break;
          default: break;
        }
      }
    }
    if (!parsed) return std::nullopt;
    faces.push_back(face);
  }
  if (faces.size() < 2u) return std::nullopt;
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!expr_equal(faces[i].arg, faces[0].arg)) return std::nullopt;
  long long p = 0;
  long long q = 0;
  for (const NetFace& face : faces) { p += face.p; q += face.q; }
  if (p > 1024 || p < -1024 || q > 1024 || q < -1024) return std::nullopt;
  bool any_hit = false;
  bool any_even_hit = false;
  bool saw_unsure = false;
  if (q < 0) {
    switch (risk_node_lattice_hit(RiskNode{true, faces[0].arg, -q}, var, lower, upper)) {
      case LatticeHit::Hit: any_hit = true; if ((-q) % 2 == 0) any_even_hit = true; break;
      case LatticeHit::Unsure: saw_unsure = true; break;
      case LatticeHit::Miss: break;
    }
  }
  if (p < 0) {
    switch (risk_node_lattice_hit(RiskNode{false, faces[0].arg, -p}, var, lower, upper)) {
      case LatticeHit::Hit: any_hit = true; if ((-p) % 2 == 0) any_even_hit = true; break;
      case LatticeHit::Unsure: saw_unsure = true; break;
      case LatticeHit::Miss: break;
    }
  }
  if (saw_unsure) return std::optional<TransPoleParity>{TransPoleParity::Undecided};
  if (!any_hit) return std::nullopt;
  return std::optional<TransPoleParity>{any_even_hit ? TransPoleParity::EvenOrderPole
                                                     : TransPoleParity::OddOrderPole};
}

TransPoleParity transcendental_pole_parity(const Expression& integrand, const Expression& var,
                                           const Rational& lower, const Rational& upper) {
  const RiskMesh mesh = collect_risk_mesh(integrand).mesh;
  if (mesh.additive_mix) return TransPoleParity::Undecided;   // soma de faces: ordem efetiva nao provavel
  if (const auto net = net_two_face_parity(integrand, var, lower, upper)) return *net;
  bool saw_undecided = false;
  bool any_pole = false;
  bool hit_odd_lattice = false;   // lattice {pi/2+k*pi} (cos / positive tan powers)
  bool hit_even_lattice = false;  // lattice {k*pi} (sin / reciprocal tan)
  bool odd_odd_lattice = false;   // XOR of individual parities, odd lattice only
  bool odd_even_lattice = false;  // XOR of individual parities, even lattice only
  for (const RiskNode& risk : mesh.risks) {
    const NodeOrder node = risk_node_order(risk, var, lower, upper);
    if (node.verdict == NodeOrderVerdict::Undecided) { saw_undecided = true; continue; }
    if (node.verdict == NodeOrderVerdict::NoPole) continue;
    any_pole = true;
    if (risk.odd_lattice) {
      hit_odd_lattice = true;
      if (node.order % 2 != 0) odd_odd_lattice = !odd_odd_lattice;
    } else {
      hit_even_lattice = true;
      if (node.order % 2 != 0) odd_even_lattice = !odd_even_lattice;
    }
  }
  if (!any_pole || saw_undecided) return TransPoleParity::Undecided;
  if ((hit_odd_lattice && !odd_odd_lattice) || (hit_even_lattice && !odd_even_lattice))
    return TransPoleParity::EvenOrderPole;
  return TransPoleParity::OddOrderPole;
}

// --- [DEC-FUT-01] Deflacao de raizes racionais para o gate de polos da FTC (ver contrato no header)
RationalRootDeflation deflate_rational_roots(const std::vector<Rational>& poly) {
  RationalRootDeflation result;
  DensePoly current = poly;                       // convencao crescente, mesma de solver_detail
  const std::size_t original_size = current.size();
  while (current.size() >= 2 && result.roots.size() <= original_size) {
    const RootProbe probe = next_rational_root(current);
    if (!probe.root) {                           // sem raiz racional encontrada a partir daqui
      result.budget_hit = probe.probe_budget_hit;
      break;
    }
    const StrippedFactor stripped = strip_factor(current, *probe.root);
    if (stripped.residual.size() == current.size()) break;   // guarda anti-laco: Ruffini sempre encolhe
    current = std::move(stripped.residual);
    result.roots.emplace_back(*probe.root, static_cast<long long>(stripped.multiplicity));
  }
  result.residual.assign(current.begin(), current.end());
  return result;
}

}  // namespace calc_integ
}  // namespace symmath
