// integ_radical.cpp — PROVADOR DE RADICAIS do módulo calculus-integral-series.
//
// ALGORITMO (tudo EXATO via a camada compartilhada internal/poly_canon + aritmética Rational;
// nada de segunda verdade sobre normalização nem aproximação):
//   1. Coleta recursiva dos nós pow(B, p/q) com expoente racional não-inteiro nos DOIS lados;
//      exige EXATAMENTE UMA base estrutural b presente em ambos os lados (qᵢ ≥ 2).
//   2. q = mmc dos denominadores, teto pequeno (kMaxDenominator); símbolo fresco local S.
//   3. Substituição: cada pow(b, pᵢ/qᵢ) vira S^{pᵢ·q/qᵢ} (expoente INTEIRO, sinal preservado);
//      potências inteiras da mesma base permanecem como estão (constante da extensão).
//   4. Forma racional num/den por canon_rational_form (expoentes negativos de S caem no
//      denominador automaticamente — equivalentes a multiplicar ambos os lados por S^T; poços
//      excetuados, mesmo contexto genérico de confirmação matemática do oráculo).
//   5. Produto cruzado D = num_l·den_r − num_r·den_l e REDUÇÃO módulo S^q = b: monômio S^n·m
//      com n ≥ q vira m·b·S^{n−q} (a soma de graus em S decresce → termina; o budget contém).
//   6. left ≡ right no quociente ⇔ representante reduzido (grau < q em S) é IDENTICAMENTE NULO
//      — divisão por polinômio MÔNICO garante representante único, logo coeficiente a coeficiente
//      exato (comparação == de CanonPoly/Rational, sem nova aritmética racional).
// Soundness: identidade válida em Q(atomos)[S]/(S^q−b) vale para toda raiz de S^q−b, em particular
// a raiz principal que os dois lados usam. Qualquer forma fora do domínio → false honesto.
#include "integ_radical.hpp"

#include "internal/node_build.hpp"

#include "symmath/algebra/expand.hpp"

#include <cstdint>
#include <vector>

namespace symmath {
namespace calc_integ {

namespace {

// Símbolo fresco DETERMINÍSTICO da extensão: nome fixo é ok porque vive só dentro da prova
// (nenhum estado global); colisão com expressão do chamador é detectada e recusada abaixo.
constexpr const char* kRadicalSymbol = "_radical_S";

// Teto do mmc dos denominadores: acima disso a expansão de grau explode sem ganho real de prova
// nas identidades algébricas de integração — ausência honesta, nunca palpite.
constexpr long long kMaxDenominator = 6;

using Hits = std::vector<Rational>;   // expoentes racionais não-inteiros de uma família

// Coleta os expoentes da ÚNICA família de radicais de `expr`; false quando aparecem duas bases
// estruturalmente distintas (mais de uma família → a prova sai do domínio deste provador).
// Uma família pode viver em APENAS UM lado (ex.: (√Q)² ≡ Q): a prova em Q(atomos)[S]/(S^q−b)
// continua sound — o representante reduzido nonzero denuncia a identidade falsa.
bool collect_family(const Expression& expr, std::optional<Expression>& family, Hits& hits) {
  if (expr.is_null()) return true;
  const auto args = expr.args();
  if (expr.type() == NodeType::Pow && args.size() == 2) {
    const auto exponent = args[1].try_rational();
    if (exponent && !exponent->is_integer()) {
      if (!family) family = args[0];
      else if (!expr_equal(*family, args[0])) return false;   // segunda base distinta
      hits.push_back(*exponent);
      return true;                                            // nó-radical é folha da família
    }
  }
  for (const auto& arg : args)
    if (!collect_family(arg, family, hits)) return false;
  return true;
}

// mmc dos denominadores dos expoentes da família, com teto kMaxDenominator; nullopt quando fora
// do domínio (denominadores gigantes). Aritmética inteira EXATA (Integer/igcd compartilhados).
std::optional<long long> lcms_denominators(const Hits& left_hits, const Hits& right_hits) {
  Integer lcm{1};
  for (const Hits* side : {&left_hits, &right_hits}) {
    for (const Rational& exponent : *side) {
      const Integer& d = exponent.denominator();
      lcm = lcm / igcd(lcm, d) * d;
      if (!lcm.fits_long_long() || lcm > Integer{kMaxDenominator}) return std::nullopt;
    }
  }
  return lcm.fits_long_long() ? std::optional<long long>(lcm.to_long_long()) : std::nullopt;
}

// true quando `sym` aparece em qualquer posição da árvore (colisão com o símbolo da extensão
// contaminaria a prova — recusa honesta).
bool mentions_symbol(const Expression& expr, const Expression& sym) {
  if (expr.is_null()) return false;
  if (expr.type() == NodeType::Symbol) return expr.symbol_identity() == sym.symbol_identity();
  for (const auto& arg : expr.args())
    if (mentions_symbol(arg, sym)) return true;
  return false;
}

// Expoente INTEIRO novo do radical substituído: m = pᵢ·(q/qᵢ), exato via canon_rat_* (única
// aritmética racional da biblioteca). nulo quando o produto não é inteiro (improvável dado q =
// mmc, mas recusado honestamente em vez de confiar).
std::optional<Expression> integer_exponent(const Rational& exponent, long long q) {
  const auto scaled = canon_rat_div(Rational{Integer{q}}, exponent.denominator());   // q/qᵢ exato
  if (!scaled) return std::nullopt;
  const Rational value = canon_rat_mul(Rational{exponent.numerator()}, *scaled);
  if (!value.is_integer()) return std::nullopt;
  return canon_rat_expr(value);
}

// Substituição estrutural da família: todo pow(b, pᵢ/qᵢ) torna-se S^m com m INTEIRO; o resto da
// árvore é atravessado intacto. Expressão nula propaga recusa (nunca constrói nó com operando
// nulo — reject() embutido fica intocado).
Expression subst_radicals(const Expression& expr, const Expression& base, const Expression& sym,
                          long long q) {
  if (expr.is_null()) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (const auto& arg : expr.args()) {
    const Expression folded = subst_radicals(arg, base, sym, q);
    if (folded.is_null()) return Expression();
    changed = changed || folded != arg;
    children.push_back(folded);
  }
  if (expr.type() == NodeType::Pow && children.size() == 2) {
    const auto exponent = children[1].try_rational();
    const bool root_hit = exponent && !exponent->is_integer() &&
                          expr_equal(children[0], base);
    if (root_hit) {
      const auto fresh = integer_exponent(*exponent, q);
      if (!fresh) return Expression();
      return make_pow(sym, *fresh);
    }
  }
  return changed ? Expression(rebuild_node(expr, children, "integ_radical_subst")) : expr;
}

// Mescla ordenada de dois MonoKeys (união de átomos com expoentes somados) — peça da redução.
MonoKey merge_mono(const MonoKey& rest, const MonoKey& extra) {
  MonoKey merged;
  std::size_t i = 0;
  std::size_t j = 0;
  while (i < rest.size() || j < extra.size()) {
    // [ALLOC-R1] ordem por CONTEUDO de chave (ids so sao identidade): "rest <= extra" vale
    // quando extra NAO vem antes de rest na ordem lexica historica.
    if (j >= extra.size() ||
        (i < rest.size() && !atom_key_before(extra[j].first, rest[i].first))) {
      merged.emplace_back(rest[i]);
      ++i;
    } else {
      merged.emplace_back(extra[j]);
      ++j;
    }
    if (merged.size() > 1 && merged.back().first == merged[merged.size() - 2].first) {
      merged[merged.size() - 2].second += merged.back().second;
      merged.pop_back();
    }
  }
  return merged;
}

int s_degree(const MonoKey& key, AtomId s_atom) {
  for (const auto& atom : key)
    // [POLÍTICA-STRINGS docs/politica_strings.md] comparação por ID internado — sem texto transitório.
    if (atom.first == s_atom)
      return static_cast<int>(atom.second);
  return 0;
}

// Um passo de redução: o monômio mais quente S^n·m (n ≥ q) sai de `poly` e entra como
// Σβ∈rel c·(m·β)·S^{n−q} (o resíduo n−q em S É preservado — só n = q seria trivial).
// A soma dos graus em S decresce estritamente (rel não contém S — garantido pela recusa
// de colisão), logo o laço termina; o budget contém o custo.
std::optional<CanonPoly> reduce_step(const CanonPoly& poly, AtomId s_atom, long long q,
                                     const CanonPoly& rel, CanonBudget& budget) {
  for (const auto& entry : poly) {
    const int degree = s_degree(entry.first, s_atom);
    if (degree < q) continue;
    MonoKey rest;
    for (const auto& atom : entry.first)
      // [POLÍTICA-STRINGS] id transportado direto (mesma ordem léxica histórica).
      if (atom.first != s_atom) rest.emplace_back(atom);
    // expoente em largo mantem a semantica anterior.
    if (degree > q)
      rest.emplace_back(s_atom, static_cast<std::uint32_t>(degree - q));
    CanonPoly reduced;
    for (const auto& piece : rel) {
      if (!canon_budget_spend(budget, 1)) return std::nullopt;
      CanonPoly term;
      term.emplace(merge_mono(rest, piece.first), canon_rat_mul(entry.second, piece.second));
      reduced = canon_poly_add(reduced, term);
    }
    CanonPoly result = poly;
    result.erase(entry.first);
    return canon_poly_add(result, reduced);
  }
  return poly;
}

// Reduz `poly` módulo S^q = rel até todo monômio ter grau em S menor que q; false quando o
// orçamento esgota (ausência honesta). Determinística: itera Monômios na ordem do mapa. Termina:
// cada passo diminui estritamente a soma dos graus em S (rel não contém S) e o budget contém.
bool reduce_mod_radical(CanonPoly& poly, AtomId s_atom, long long q,
                        const CanonPoly& rel, CanonBudget& budget) {
  for (;;) {
    bool hot = false;
    for (const auto& entry : poly)
      if (s_degree(entry.first, s_atom) >= q) { hot = true; break; }
    if (!hot) return true;
    const auto next = reduce_step(poly, s_atom, q, rel, budget);
    if (!next) return false;
    poly = *next;
  }
}

// Forma racional canônica (num/den) de um lado já com as raízes trocadas por S^Z.
std::optional<CanonRatForm> rational_side(const Expression& side, CanonBudget& budget) {
  return canon_rational_form(side, Assumptions{}, budget);
}

// Produto cruzado num_l·den_r − num_r·den_l (mesma álgebra da perna [L1] do oráculo).
std::optional<CanonPoly> cross_difference(const CanonRatForm& left, const CanonRatForm& right,
                                          CanonBudget& budget) {
  const auto across = canon_poly_mul(left.num, right.den, budget);
  const auto back = canon_poly_mul(right.num, left.den, budget);
  if (!across || !back) return std::nullopt;
  return canon_poly_sub(*across, *back);
}

// Núcleo da prova após coletadas base/expoentes válidas: substitui, cruza e reduz.
bool prove_in_quotient(const Expression& left, const Expression& right, const Expression& base,
                       const Expression& sym, long long q, CanonBudget& budget) {
  const Expression ls = subst_radicals(left, base, sym, q);
  const Expression rs = subst_radicals(right, base, sym, q);
  if (ls.is_null() || rs.is_null()) return false;
  const auto lhs = rational_side(ls, budget);
  const auto rhs = rational_side(rs, budget);
  if (!lhs || !rhs) return false;
  const auto difference = cross_difference(*lhs, *rhs, budget);
  if (!difference) return false;
  const auto relation = canon_polynomial(expand(base), Assumptions{}, budget);
  if (!relation) return false;
  const auto key = canon_atom_key(sym, budget);
  if (!key) return false;
  CanonPoly poly = *difference;
  // [POLÍTICA-STRINGS] conversão texto→ID única na borda deste caminho.
  if (!reduce_mod_radical(poly, atom_intern(*key), q, *relation, budget)) return false;
  return canon_is_zero(poly);
}

}  // namespace

bool radical_forms_equal(const Expression& left, const Expression& right,
                         const Expression& var, CanonBudget& budget) {
  (void)var;   // prova identiana em todos os átomos: nenhuma hipótese sobre a variável é usada
  if (left.is_null() || right.is_null() || budget.limit == 0) return false;
  std::optional<Expression> left_base;
  std::optional<Expression> right_base;
  Hits left_hits;
  Hits right_hits;
  if (!collect_family(left, left_base, left_hits)) return false;      // múltiplas bases
  if (!collect_family(right, right_base, right_hits)) return false;   // múltiplas bases
  if (!left_base && !right_base) return false;                        // nenhum radical: fora do domínio
  // Famílias de lados distintos precisam ser a MESMA base estrutural (diverge → false honesto).
  if (left_base && right_base && !expr_equal(*left_base, *right_base)) return false;
  const Expression* family = left_base ? &*left_base : &*right_base;
  const auto q = lcms_denominators(left_hits, right_hits);
  if (!q || *q < 2) return false;                                     // fora do domínio
  const Expression sym = symbol(kRadicalSymbol);
  if (mentions_symbol(left, sym) || mentions_symbol(right, sym)) return false;
  return prove_in_quotient(left, right, *family, sym, *q, budget);
}

}  // namespace calc_integ
}  // namespace symmath