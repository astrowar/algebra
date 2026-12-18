// rational_shape.cpp — analyze_rational: assintotas verticais/horizontais/oblíquas + buracos
// [SPRINT-2/F2] S17 cap 11 (Thm 11.8/11.12/11.16/11.21); pins: tests/calculus_rational_shape_test.cpp.
//
// CAMINHOS (todos sobre peças existentes, sem segunda verdade aritmética):
//   1) decomposição num/den pela MESMA forma racional canônica do motor de limites
//      (limit_detail::split_rat sobre internal/poly_canon — monômios {(var,e)} -> Rational);
//   2) redução a termos mínimos por gcd euclidiano EXATO em Rational (canon_rat_*);
//   3) zeros racionais de q por TEOREMA DA RAÍZ RACIONAL: varredura completa de divisores
//      em long long (cota nomeada), avaliação por Horner exato, deflação por Ruffini;
//   4) lados de cada polo por limit() FromAbove/FromBelow (motor existente publica ±∞ Extended);
//   5) horizontal por graus (Thm 11.16); oblíqua por divisão polinomial exata (Thm 11.21);
//   6) cruzamentos da assíntota L: raízes racionais Exatas de f−L = r/den — f(a)=L é PROVA por
//      substituição quando r(a)=0 e den(a)≠0 (pin anti-ingenuidade Ex 11.19: y=2 em x=2).
#include "symmath/calculus/rational_shape.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include "calc_detail.hpp"             // fold_exact: dobra das formas publicadas (só produção exata)
#include "internal/atom_intern.hpp"    // atom_intern + canon_atom_key -> AtomId transportado
#include "internal/poly_canon.hpp"     // CanonPoly/canon_rat_*/CanonBudget (aritmética canônica ÚNICA)
#include "limit_detail.hpp"            // split_rat: decomposição sintática num/den canônica
#include "symmath/calculus/limit.hpp"  // limit()/limit_point/Direction: lados certificados

namespace symmath {

// ---------------------------------------------------------------------------
// Literais canônicos públicos (ponto único da borda; norma R1 — nunca renumerar).
const char* rational_shape_verdict_name(RationalShapeVerdict verdict) {
  switch (verdict) {
    case RationalShapeVerdict::Analyzed: return "analyzed";
    case RationalShapeVerdict::NotARationalRatio: return "not_a_rational_ratio";
    case RationalShapeVerdict::OutOfBudget: return "out_of_budget";
  }
  return "?";
}

const char* horizontal_asymptote_case_name(HorizontalAsymptoteCase k) {
  switch (k) {
    case HorizontalAsymptoteCase::Unmeasured: return "unmeasured";
    case HorizontalAsymptoteCase::ZeroLine: return "zero_line";
    case HorizontalAsymptoteCase::NonzeroConstant: return "nonzero_constant";
    case HorizontalAsymptoteCase::NoneByDegree: return "none_by_degree";
    case HorizontalAsymptoteCase::SlantReplaces: return "slant_replaces";
  }
  return "?";
}

const char* real_root_completeness_name(RealRootCompleteness k) {
  switch (k) {
    case RealRootCompleteness::Unknown: return "unknown";
    case RealRootCompleteness::CompleteRationalSplit: return "complete_rational_split";
    case RealRootCompleteness::CompleteNoRealRoots: return "complete_no_real_roots";
    case RealRootCompleteness::IrrationalRealRootsExist: return "irrational_real_roots_exist";
    case RealRootCompleteness::ResidualOutOfScanScope: return "residual_out_of_scan_scope";
  }
  return "?";
}

namespace {

using Dense = std::vector<Rational>;   // coeficientes ASCENDENTES c0..cn

// Subtracao canonica (a - b): soma com o simetrico — mesma aritmetica unica da casa.
Rational rat_sub(const Rational& a, const Rational& b) { return canon_rat_add(a, canon_rat_neg(b)); }


// Cota da varredura de divisores (parede NOMEADA, não silêncio): trial division é O(√m);
// acima disto a ausência vira ResidualOutOfScanScope em vez de travar o embedder.
constexpr long long kMaxDivisorMagnitude = 1'000'000LL;

struct RootScanResult {
  bool complete = false;               // true <=> a varredura FEBOU sem cota (restante sem raíz racional)
  bool aborted = false;                // cota/tipo estourou: sem veredicto de completude
  std::vector<std::pair<Rational, unsigned>> roots;   // (raiz, multiplicidade acumulada)
};

void trim_high(Dense& v) { while (!v.empty() && v.back().is_zero()) v.pop_back(); }

// Horner EXATO (canon_rat_*; nenhum double em lugar nenhum).
Rational horner(const Dense& coeffs, const Rational& t) {
  if (coeffs.empty()) return Rational(0LL);
  Rational acc = coeffs.back();
  for (std::size_t k = coeffs.size() - 1; k-- > 0;)
    acc = canon_rat_add(canon_rat_mul(acc, t), coeffs[k]);
  return acc;
}

// Deflação por Ruffini: quociente de coeffs por (x − r), EXATO (resto zero garantido).
Dense ruffini_deflate(const Dense& coeffs, const Rational& r) {
  Dense q(coeffs.size() - 1);
  q.back() = coeffs.back();
  for (std::size_t k = coeffs.size() - 2; k-- > 0;)
    q[k] = canon_rat_add(coeffs[k + 1], canon_rat_mul(q[k + 1], r));
  return q;
}

// Varredura COMPLETA por teorema da raíz racional: p | a0, q | an (|a0|,|an| dentro da cota);
// candidatos avaliados por Horner exato; cada ocorrência removida por deflação e re-varrida
// (raízes repetidas saem como entradas separadas, agregadas abaixo). Ausência != palpite.
RootScanResult scan_rational_roots(Dense coeffs) {
  RootScanResult result;
  while (true) {
    trim_high(coeffs);
    if (coeffs.size() <= 1) {           // constante (inclusive zero): nada mais a deflar
      result.complete = true;
      break;
    }
    const Rational a0 = coeffs.front();
    const Rational an = coeffs.back();
    if (!a0.is_integer() || !an.is_integer()) { result.aborted = true; break; }
    const Integer ia0 = a0.numerator();
    const Integer ian = an.numerator();
    if (!ia0.fits_long_long() || !ian.fits_long_long()) { result.aborted = true; break; }
    const long long A0 = ia0.to_long_long();
    const long long AN = ian.to_long_long();
    if (A0 == 0) {                      // raiz zero: defla imediatamente e re-varre
      coeffs.erase(coeffs.begin());
      result.roots.push_back({Rational(0LL), 1});
      continue;
    }
    const long long magA0 = A0 < 0 ? -A0 : A0;
    const long long magAN = AN < 0 ? -AN : AN;
    if (magA0 > kMaxDivisorMagnitude || magAN > kMaxDivisorMagnitude) {
      result.aborted = true;            // parede nomeada: sem veredicto, nunca chute
      break;
    }
    std::vector<long long> divA0, divAN;
    for (long long d = 1; d * d <= magA0; ++d)
      if (magA0 % d == 0) { divA0.push_back(d); if (d != magA0 / d) divA0.push_back(magA0 / d); }
    for (long long d = 1; d * d <= magAN; ++d)
      if (magAN % d == 0) { divAN.push_back(d); if (d != magAN / d) divAN.push_back(magAN / d); }

    bool found_any = false;
    for (const long long p : divA0) {
      if (found_any) break;
      for (const long long q : divAN) {
        if (found_any) break;
        for (const int sign : {1, -1}) {
          const Rational cand(static_cast<long long>(sign) * p, q);
          if (!horner(coeffs, cand).is_zero()) continue;
          coeffs = ruffini_deflate(coeffs, cand);   // remove UMA ocorrência
          result.roots.push_back({cand, 1});
          found_any = true;
          break;
        }
      }
    }
    if (!found_any) {                   // sem raiz racional neste restante
      result.complete = true;
      break;
    }
  }
  // Agregação determinística: mesma raiz vira uma entrada com multiplicidade somada,
  // na ordem canônica Crescente de Rational (determinismo léxico da casa).
  std::sort(result.roots.begin(), result.roots.end(),
            [](const auto& left, const auto& right) { return left.first < right.first; });
  std::vector<std::pair<Rational, unsigned>> merged;
  for (const auto& entry : result.roots) {
    if (!merged.empty() && merged.back().first == entry.first) merged.back().second += entry.second;
    else merged.push_back(entry);
  }
  result.roots.swap(merged);
  return result;
}

// Euclides EXATO em Rational para densos ascendentes; devolve o gcd MÔNICO.
Dense poly_gcd_monic(Dense a, Dense b) {
  trim_high(a);
  trim_high(b);
  auto monic = [](Dense v) {
    trim_high(v);
    if (v.empty()) return v;
    const Rational lead = v.back();
    // lead foi provado nao-nulo pelo trim: divisao sempre definida.
    for (Rational& c : v) c = *canon_rat_div(c, lead);
    return v;
  };
  if (a.empty()) return monic(b);
  if (b.empty()) return monic(a);
  Dense rem;
  while (true) {
    trim_high(a);
    trim_high(b);
    if (b.empty()) return monic(a);
    rem = a;
    const Rational lead_b = b.back();
    while (rem.size() > b.size()) {
      const long long shift = static_cast<long long>(rem.size()) - static_cast<long long>(b.size());
      const Rational factor = *canon_rat_div(rem.back(), lead_b);   // lead_b nao-nulo (trim)
      for (std::size_t j = 0; j < b.size(); ++j) {
        const std::size_t idx = j + static_cast<std::size_t>(shift);
        if (idx < rem.size())
          rem[idx] = rat_sub(rem[idx], canon_rat_mul(factor, b[j]));
      }
      trim_high(rem);
    }
    if (rem.size() == b.size() && !rem.back().is_zero()) {
      // grau igual sobrou: um passo de eliminação a mais resolve (lead/lead_b constante)
      const Rational factor = *canon_rat_div(rem.back(), lead_b);   // lead_b nao-nulo (trim)
      for (std::size_t j = 0; j < b.size(); ++j)
        rem[j] = rat_sub(rem[j], canon_rat_mul(factor, b[j]));
      trim_high(rem);
    }
    if (rem.empty()) { a.swap(b); break; }
    a.swap(b);
    b.swap(rem);
  }
  return monic(a);
}

// Divisão polinomial EXATA com resto (densos ascendentes; deg a >= deg b exigido pelo chamador).
struct DivWithRemainder { Dense quotient; Dense remainder; };

std::optional<DivWithRemainder> poly_div(Dense a, const Dense& bb_src) {
  trim_high(a);
  Dense bb = bb_src;
  trim_high(bb);
  if (bb.empty()) return std::nullopt;
  if (a.size() < bb.size()) return std::nullopt;
  const std::size_t db = bb.size() - 1;
  Dense work = a;
  Dense quotient(a.size() - bb.size() + 1, Rational(0LL));
  for (long long i = static_cast<long long>(a.size()) - 1; i >= static_cast<long long>(db); --i) {
    const Rational c = *canon_rat_div(work[static_cast<std::size_t>(i)], bb.back());   // bb.back() nao-nulo (trim)
    const std::size_t k = static_cast<std::size_t>(i) - db;
    quotient[k] = c;
    for (std::size_t j = 0; j <= db; ++j)
      work[k + j] = rat_sub(work[k + j], canon_rat_mul(c, bb[j]));
  }
  DivWithRemainder out;
  out.quotient = quotient;
  trim_high(out.quotient);
  out.remainder.assign(work.begin(), work.begin() + static_cast<long long>(db) + 1);
  trim_high(out.remainder);
  return out;
}

// Quociente EXATO (resto deve zerar; uso com gcd). nullopt se não divide exatamente.
std::optional<Dense> poly_exact_quotient(const Dense& a, const Dense& b) {
  const auto div = poly_div(a, b);
  if (!div || !div->remainder.empty()) return std::nullopt;
  if (div->quotient.empty()) return std::nullopt;
  return div->quotient;
}

// CanonPoly (monômios {(var,e)}) -> denso ascendente; nullopt fora do domínio univariado.
std::optional<Dense> dense_from_canon(const CanonPoly& poly, AtomId var_atom) {
  std::size_t max_deg = 0;
  bool any = false;
  for (const auto& entry : poly) {
    const MonoKey& key = entry.first;
    if (key.empty()) { any = true; continue; }
    if (key.size() != 1 || key[0].first != var_atom) return std::nullopt;
    max_deg = std::max(max_deg, static_cast<std::size_t>(key[0].second));
    any = true;
  }
  Dense coeffs(max_deg + 1, Rational(0LL));
  for (const auto& entry : poly) {
    const MonoKey& key = entry.first;
    const std::size_t deg = key.empty() ? 0 : static_cast<std::size_t>(key[0].second);
    coeffs[deg] = entry.second;
  }
  trim_high(coeffs);
  if (coeffs.empty() && !any) return Dense{};   // zero explícito (numerador nulo é caso válido)
  return coeffs;
}

// Denso ascendente -> Expression em x (construtores da casa + fold exato; nada de texto).
Expression expr_from_dense(const Dense& coeffs, const Expression& x) {
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < coeffs.size(); ++k) {
    if (coeffs[k].is_zero()) continue;
    const Expression coeff = canon_rat_expr(coeffs[k]);
    if (k == 0) terms.push_back(coeff);
    else if (k == 1) terms.push_back(make_mul({coeff, x}));
    else terms.push_back(make_mul({coeff, make_pow(x, number(static_cast<long long>(k)))}));
  }
  if (terms.empty()) return number(0);
  if (terms.size() == 1) return calc_detail::fold_exact(terms[0]);
  return calc_detail::fold_exact(make_add(terms));
}

RationalShapeReport refused(RationalShapeVerdict verdict, FailureKind failure) {
  RationalShapeReport report;
  report.verdict = verdict;
  report.failure = failure;
  report.origin = ProofOrigin::Unverified;   // recusa não fecha origem de prova (Def 9.1)
  return report;
}

// Normaliza uma expressões polynomial em `variable` para denso ascendente. Aceita também
// constantes racionais ≠ 0 como denominador (fold escalar exato). nullopt fora da família.
std::optional<Dense> dense_polynomial_of(const Expression& expr, const Expression& variable,
                                         AtomId var_atom, CanonBudget& budget) {
  auto parts = limit_detail::split_rat(expr, variable, budget);
  if (!parts) return std::nullopt;
  if (!canon_is_zero(parts->den)) {
    // Polinômio puro tem denominador UNITÁRIO (caso normal). Constante inteira ≠ 1 é
    // foldável por escala exata; qualquer outro denominador sai da família pura.
    if (parts->den.size() != 1) return std::nullopt;
    const Rational only = parts->den.begin()->second;
    if (!only.is_integer() || only.is_zero()) return std::nullopt;
    auto num = dense_from_canon(parts->num, var_atom);
    if (!num) return std::nullopt;
    if (!only.is_one())
      for (Rational& c : *num) c = *canon_rat_div(c, only);   // only não-nulo (guardado acima)
    return num;
  }
  return dense_from_canon(parts->num, var_atom);
}

}  // namespace

RationalShapeReport analyze_rational(const Expression& numerator,
                                     const Expression& denominator,
                                     const Expression& variable) {
  if (numerator.is_null() || denominator.is_null() || variable.is_null())
    return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::InvalidArgument);
  CanonBudget budget{65536};
  const auto key = canon_atom_key(variable, budget);
  if (!key) return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::InvalidArgument);
  const AtomId var_atom = atom_intern(*key);

  std::optional<Dense> p_opt = dense_polynomial_of(numerator, variable, var_atom, budget);
  std::optional<Dense> q_opt = dense_polynomial_of(denominator, variable, var_atom, budget);
  if (!p_opt || !q_opt)
    return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::NotSupported);
  Dense p_orig = *p_opt;
  Dense q_orig = *q_opt;
  trim_high(p_orig);
  trim_high(q_orig);
  if (q_orig.empty())   // denominador identicamente nulo: fora do domínio da razão
    return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::InvalidArgument);

  RationalShapeReport report;
  report.verdict = RationalShapeVerdict::Analyzed;
  // Toda decisão publicada sai de aritmética exata em Q + rotas de limit provadas:
  report.origin = ProofOrigin::ExactComputation;

  const Expression f = expr_from_dense(p_orig, variable) / expr_from_dense(q_orig, variable);

  // --- Redução a termos mínimos (Thm 11.12): gcd mônico exato --------------------------
  const Dense g = poly_gcd_monic(p_orig, q_orig);
  const bool g_trivial = g.size() <= 1;
  Dense p1 = p_orig;
  Dense q1 = q_orig;
  if (!g_trivial) {
    std::optional<Dense> pq = poly_exact_quotient(p_orig, g);
    std::optional<Dense> qq = poly_exact_quotient(q_orig, g);
    if (!pq || !qq)
      return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::NotSupported);
    p1 = *pq;
    q1 = *qq;
  }

  // --- Zeros racionais de q ORIGINAL (com multiplicidade) ------------------------------
  const RootScanResult scan = scan_rational_roots(q_orig);
  for (const auto& [root, total_mult] : scan.roots) {
    (void)total_mult;
    if (horner(p_orig, root).is_zero()) {
      // BURACO (Thm 11.12): altura = p1(a)/q1(a) EXATO na forma reduzida.
      Hole hole;
      hole.location = canon_rat_expr(root);
      const std::optional<Rational> height = canon_rat_div(horner(p1, root), horner(q1, root));
      hole.height = height ? canon_rat_expr(*height) : Expression();
      report.holes.push_back(hole);
    } else {
      // ASSÍNTOTA VERTICAL (Thm 11.8).
      RationalSingularity pole;
      pole.location = canon_rat_expr(root);
      // Multiplicidade medida DIRETAMENTE em q1 por deflação repetida exata.
      {
        Dense work = q1;
        unsigned count = 0;
        while (work.size() > 1 && horner(work, root).is_zero()) {
          work = ruffini_deflate(work, root);
          trim_high(work);
          ++count;
        }
        pole.multiplicity = count == 0 ? 1 : count;
      }
      LimitResult above = limit(f, limit_point(variable, pole.location,
                                              Direction{DirectionKind::FromAbove}));
      LimitResult below = limit(f, limit_point(variable, pole.location,
                                              Direction{DirectionKind::FromBelow}));
      if (above.status == LimitStatus::Exists && above.resolved()) pole.side_above = above.value;
      if (below.status == LimitStatus::Exists && below.resolved()) pole.side_below = below.value;
      report.poles.push_back(pole);
    }
  }

  // --- Completude da enumeração dos zeros reais de q1 ----------------------------------
  if (scan.aborted) {
    report.real_root_completeness = RealRootCompleteness::ResidualOutOfScanScope;
  } else if (q1.size() <= 1) {
    report.real_root_completeness = RealRootCompleteness::CompleteRationalSplit;
  } else if (q1.size() == 3) {
    // Quadrático residual SEM raiz racional: discriminante EXATO decide (sem double).
    const Rational disc = rat_sub(canon_rat_mul(q1[1], q1[1]),
                                        canon_rat_mul(canon_rat_mul(q1[0], q1[2]), Rational(4LL)));
    report.real_root_completeness =
        disc.is_negative() ? RealRootCompleteness::CompleteNoRealRoots
                           : RealRootCompleteness::IrrationalRealRootsExist;
  } else {
    report.real_root_completeness = RealRootCompleteness::ResidualOutOfScanScope;
  }

  // --- Horizontais/oblíqua por graus (Thm 11.16/11.21) na forma REDUZIDA ---------------
  const std::size_t m = p1.empty() ? 0 : p1.size() - 1;
  const std::size_t n = q1.size() - 1;
  if (m < n) {
    report.horizontal_case = HorizontalAsymptoteCase::ZeroLine;
    report.horizontal_asymptote = number(0);
  } else if (m == n) {
    const std::optional<Rational> ratio = canon_rat_div(p1.back(), q1.back());
    report.horizontal_case = HorizontalAsymptoteCase::NonzeroConstant;
    report.horizontal_asymptote = ratio ? canon_rat_expr(*ratio) : Expression();
    // Cruzamentos PROVADOS da horizontal L: raízes racionais de p1 − L·q1 com q1(raiz) ≠ 0
    // (f − L = (p1 − L·q1)/q1 ⟹ f(a)=L quando o numerador anula e o denominador não).
    if (ratio) {
      Dense diff = p1;
      if (diff.size() < q1.size()) diff.resize(q1.size(), Rational(0LL));
      for (std::size_t k = 0; k < q1.size(); ++k)
        diff[k] = rat_sub(diff[k], canon_rat_mul(*ratio, q1[k]));
      trim_high(diff);
      const RootScanResult cross = scan_rational_roots(diff);
      for (const auto& [root, mult] : cross.roots) {
        (void)mult;
        if (!horner(q1, root).is_zero()) report.crossings.push_back(canon_rat_expr(root));
      }
    }
  } else if (m == n + 1) {
    // Thm 11.21: divisão p1 = Q·q1 + r; a oblíqua é y = Q(x) e o RESTO r define os
    // cruzamentos. Resto zero => f coincide com o polinômio Q: não há assíntota própria.
    const auto div = poly_div(p1, q1);
    if (!div || div->remainder.empty()) {
      report.horizontal_case = HorizontalAsymptoteCase::NoneByDegree;
    } else {
      report.slant_present = true;
      report.horizontal_case = HorizontalAsymptoteCase::SlantReplaces;
      report.slant_asymptote = expr_from_dense(div->quotient, variable);
      // Cruzamentos PROVADOS da oblíqua: raízes racionais do RESTO r com q1(raiz) ≠ 0.
      const RootScanResult rem_scan = scan_rational_roots(div->remainder);
      for (const auto& [root, mult] : rem_scan.roots) {
        (void)mult;
        if (!horner(q1, root).is_zero()) report.crossings.push_back(canon_rat_expr(root));
      }
    }
  } else {
    // m > n+1: nenhuma assíntota retilínea — resposta honesta (ausência nomeada, parte 3).
    report.horizontal_case = HorizontalAsymptoteCase::NoneByDegree;
  }

  return report;
}

RationalShapeReport analyze_rational(const Expression& ratio, const Expression& variable) {
  if (ratio.is_null())
    return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::InvalidArgument);
  CanonBudget budget{65536};
  auto parts = limit_detail::split_rat(ratio, variable, budget);
  if (!parts) return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::NotSupported);
  const auto key = canon_atom_key(variable, budget);
  if (!key) return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::InvalidArgument);
  const AtomId var_atom = atom_intern(*key);
  auto num_dense = dense_from_canon(parts->num, var_atom);
  auto den_dense = dense_from_canon(parts->den, var_atom);
  if (!num_dense || !den_dense)
    return refused(RationalShapeVerdict::NotARationalRatio, FailureKind::NotSupported);
  return analyze_rational(expr_from_dense(*num_dense, variable),
                          expr_from_dense(*den_dense, variable), variable);
}

}  // namespace symmath