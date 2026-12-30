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

#include "calc_detail.hpp"          // proportional_scale (única regra de proporção do módulo)
#include "internal/ast_args.hpp"
#include "internal/sqrt_detail.hpp"  // detail::exact_sqrt — prova de quadratura perfeita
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

struct CollectedPowFamily {
  std::optional<Expression> family;
  Hits hits;
};

/**
 * @details Coleta os expoentes da ÚNICA família de radicais de `expr`; nullopt quando aparecem duas bases estruturalmente distintas (mais de uma família → a prova sai do domínio deste provador).
 * @return Coletada quando há no máximo uma base distinta; std::nullopt quando há duas bases distintas.
 * @note Uma família pode viver em APENAS UM lado (ex.: (√Q)² ≡ Q): a prova em Q(atomos)[S]/(S^q−b)
 * continua sound — o representante reduzido nonzero denuncia a identidade falsa.
 */
std::optional<CollectedPowFamily> collect_pow_family(const Expression& expr) {
  if (expr.is_null()) return CollectedPowFamily{};
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (exponent && !exponent->is_integer()) {
      CollectedPowFamily found;
      found.family = ast_arg_at(expr, 0);
      found.hits.push_back(*exponent);
      return found;                                           // nó-radical é folha da família
    }
  }
  CollectedPowFamily collected;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const auto child = collect_pow_family(ast_arg_at(expr, i));
    if (!child) return std::nullopt;                            // segunda base distinta
    if (child->family) {
      if (!collected.family) collected.family = child->family;
      else if (!expr_equal(*collected.family, *child->family)) return std::nullopt;
    }
    collected.hits.insert(collected.hits.end(), child->hits.begin(), child->hits.end());
  }
  return collected;
}

/**
 * @details mmc dos denominadores dos expoentes da família, com teto kMaxDenominator; nullopt quando fora do domínio (denominadores gigantes).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Aritmética inteira EXATA (Integer/igcd compartilhados).
 */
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

/**
 * @details true quando `sym` aparece em qualquer posição da árvore (colisão com o símbolo da extensão contaminaria a prova — recusa honesta).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note mentions_symbol: versão única em internal/ast_args.hpp.
 * Expoente INTEIRO novo do radical substituído: m = pᵢ·(q/qᵢ), exato via canon_rat_* (única
 * aritmética racional da biblioteca). nulo quando o produto não é inteiro (improvável dado q =
 * mmc, mas recusado honestamente em vez de confiar).
 */
std::optional<Expression> integer_exponent(const Rational& exponent, long long q) {
  const auto scaled = canon_rat_div(Rational{Integer{q}}, exponent.denominator());   // q/qᵢ exato
  if (!scaled) return std::nullopt;
  const Rational value = canon_rat_mul(Rational{exponent.numerator()}, *scaled);
  if (!value.is_integer()) return std::nullopt;
  return canon_rat_expr(value);
}

/**
 * @details Substituição estrutural da família: todo pow(b, pᵢ/qᵢ) torna-se S^m com m INTEIRO; o resto da árvore é atravessado intacto.
 * @return Expression produzido pela operação.
 * @note Expressão nula propaga recusa (nunca constrói nó com operando nulo — reject() embutido fica intocado).
 */
std::optional<Expression> subst_pow_radicals(const Expression& expr, const Expression& base,
                          const Expression& sym, long long q) {
  if (expr.is_null()) return std::nullopt;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    const Expression arg = ast_arg_at(expr, ast_arg_i);
    const auto folded = subst_pow_radicals(arg, base, sym, q);
    if (!folded) return std::nullopt;
    changed = changed || *folded != arg;
    children.push_back(*folded);
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && children.size() == 2) {
    const auto exponent = children[1].try_rational();
    const bool root_hit = exponent && !exponent->is_integer() &&
                          expr_equal(children[0], base);
    if (root_hit) {
      const auto fresh = integer_exponent(*exponent, q);
      if (!fresh) return std::nullopt;
      return make_pow(sym, *fresh);
    }
  }
  return changed ? std::optional<Expression>{Expression(rebuild_node(expr, children, "integ_radical_subst"))}
                 : std::optional<Expression>{expr};
}

/**
 * @details Mescla ordenada de dois MonoKeys (união de átomos com expoentes somados) — peça da redução.
 * @return MonoKey produzido pela operação.
 */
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

/**
 * @details Lê o expoente do símbolo da extensão S em uma chave monominal, devolvendo 0 quando S está ausente.
 * @param key chave monominal.
 * @param s_atom identificador do símbolo S.
 * @return Expoente de S na chave.
 */
int s_degree(const MonoKey& key, AtomId s_atom) {
  for (const auto& atom : key)
    // [POLÍTICA-STRINGS docs/politica_strings.md] comparação por ID internado — sem texto transitório.
    if (atom.first == s_atom)
      return static_cast<int>(atom.second);
  return 0;
}

/**
 * @details Um passo de redução: o monômio mais quente S^n·m (n ≥ q) sai de `poly` e entra como Σβ∈rel c·(m·β)·S^{n−q} (o resíduo n−q em S É preservado — só n = q seria trivial).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note A soma dos graus em S decresce estritamente (rel não contém S — garantido pela recusa
 * de colisão), logo o laço termina; o budget contém o custo.
 */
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

/**
 * @details Reduz `input` módulo S^q = rel até todo monômio ter grau em S menor que q; nullopt quando o orçamento esgota (ausência honesta).
 * @return Polinômio reduzido quando o orçamento permite; std::nullopt quando esgota.
 * @note Determinística: itera Monômios na ordem do mapa. Termina: cada passo diminui estritamente a soma dos graus em S (rel não contém S) e o budget contém.
 */
std::optional<CanonPoly> reduce_mod_radical(const CanonPoly& input, AtomId s_atom, long long q,
                                            const CanonPoly& rel, CanonBudget& budget) {
  CanonPoly poly = input;
  for (;;) {
    bool hot = false;
    for (const auto& entry : poly)
      if (s_degree(entry.first, s_atom) >= q) { hot = true; break; }
    if (!hot) return poly;
    const auto next = reduce_step(poly, s_atom, q, rel, budget);
    if (!next) return std::nullopt;
    poly = *next;
  }
}

/**
 * @details Forma racional canônica (num/den) de um lado já com as raízes trocadas por S^Z.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<CanonRatForm> rational_side(const Expression& side, CanonBudget& budget) {
  return canon_rational_form(side, Assumptions{}, budget);
}

/**
 * @details Produto cruzado num_l·den_r − num_r·den_l (mesma álgebra da perna [L1] do oráculo).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<CanonPoly> cross_difference(const CanonRatForm& left, const CanonRatForm& right,
                                          CanonBudget& budget) {
  const auto across = canon_poly_mul(left.num, right.den, budget);
  const auto back = canon_poly_mul(right.num, left.den, budget);
  if (!across || !back) return std::nullopt;
  return canon_poly_sub(*across, *back);
}

/**
 * @details Núcleo da prova após coletadas base/expoentes válidas: substitui, cruza e reduz.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool prove_in_quotient(const Expression& left, const Expression& right, const Expression& base,
                       const Expression& sym, long long q, CanonBudget& budget) {
  const auto ls = subst_pow_radicals(left, base, sym, q);
  const auto rs = subst_pow_radicals(right, base, sym, q);
  if (!ls || !rs) return false;
  const auto lhs = rational_side(*ls, budget);
  const auto rhs = rational_side(*rs, budget);
  if (!lhs || !rhs) return false;
  const auto difference = cross_difference(*lhs, *rhs, budget);
  if (!difference) return false;
  const auto relation = canon_polynomial(expand(base), Assumptions{}, budget);
  if (!relation) return false;
  const auto key = canon_atom_key(sym, budget);
  if (!key) return false;
  // [POLÍTICA-STRINGS] conversão texto→ID única na borda deste caminho.
  const auto reduced = reduce_mod_radical(*difference, atom_intern(*key), q, *relation, budget);
  if (!reduced) return false;
  return canon_is_zero(*reduced);
}

/**
 * @details Coleta as bases de radicais DISTINCTAS (nós pow(B, p/q) com q ≥ 2), preservando a ordem de aparição e deduplicando por igualdade estrutural.
 * @return Bases distintas encontradas em `expr`, em ordem de aparição.
 */
std::vector<Expression> collect_pow_radical_bases(const Expression& expr) {
  if (expr.is_null()) return {};
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (exponent && !exponent->is_integer())
      return {ast_arg_at(expr, 0)};                            // nó-radical é folha
  }
  std::vector<Expression> bases;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    for (const Expression& base : collect_pow_radical_bases(ast_arg_at(expr, i))) {
      bool seen = false;
      for (const Expression& kept : bases)
        if (expr_equal(kept, base)) { seen = true; break; }
      if (!seen) bases.push_back(base);                        // sem duplicata
    }
  }
  return bases;
}

/**
 * @details Substituição da base velha pela nova NOS NÓS-RAIZ: pow(old_b, n/2) vira d^n · pow(new_b, n/2), onde d² = old/new EXATO como racional positivo.
 * @return Expression produzido pela operação.
 * @note Somente denominador 2 nesta fatia (famílias circulares escaladas do grupo 1): qualquer outro expoente deixa o nó intacto e a re-coleta denuncia a forma fora do domínio (false honesto). Soundness: c > 0 ⇒ √(c·b) = d·√b na raiz principal (mesmo contexto genérico de confirmação — poços excetuados).
 */
Expression subst_radical_pow_base(const Expression& expr, const Expression& old_b,
                             const Expression& new_b, const Rational& d) {
  if (expr.is_null()) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    const Expression arg = ast_arg_at(expr, ast_arg_i);
    const Expression folded = subst_radical_pow_base(arg, old_b, new_b, d);
    children.push_back(folded);
    changed = changed || folded != arg;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && children.size() == 2) {
    const auto exponent = children[1].try_rational();
    if (exponent && !exponent->is_integer() && exponent->denominator() == Integer(2) &&
        expr_equal(children[0], old_b)) {
      const Rational numerator = Rational(exponent->numerator());
      if (exponent->numerator().fits_long_long()) {
        // d^n dobra via fold_exact (potência inteira de base racional é exata na casa)
        const Expression factor = calc_detail::fold_exact(
            make_pow(canon_rat_expr(d), canon_rat_expr(numerator)));
        return calc_detail::fold_exact(
            make_mul({factor, make_pow(new_b, canon_rat_expr(*exponent))}));
      }
    }
  }
  return changed ? Expression(rebuild_node(expr, children, "integ_radical_absorb")) : expr;
}

/**
 * @details [BUG-INT/campanha grupo 1] ABSORÇÃO DE BASES ESCALADAS: quando os dois lados apresentam radicais cujas bases são proporcionais por um racional POSITIVO quadrado-perfeito c = d², reescreve pow(c·B_target, n/2) → d^n · pow(B_target, n/2) em ambos os lados ANTES da coleta — a família colapsa para uma única base e a prova no quociente S^q=b existente cobre o par.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Motivo matemático: d/dx arcsin(x/a) produz base 1−x²/a² enquanto o integrando traz a²−x² — as
 * bases diferem apenas pelo fator racional 1/a² (√(1−x²/9) ≡ √(9−x²)/3). Sem esta perna o provador
 * devolvia false honesto para identidades VERDADEIRAS de formas circulares escaladas.
 * Fail-closed: fator não-proporcional, negativo ou não-quadrado-perfeito, expoente com denominador
 * ≠ 2 ou colapso incompleto → nullopt (o fluxo antigo segue e devolve false honesto).
 */
std::optional<std::pair<Expression, Expression>> absorb_scaled_bases(
    const Expression& left, const Expression& right) {
  std::vector<Expression> bases = collect_pow_radical_bases(left);
  for (const Expression& base : collect_pow_radical_bases(right)) {
    bool seen = false;
    for (const Expression& kept : bases)
      if (expr_equal(kept, base)) { seen = true; break; }
    if (!seen) bases.push_back(base);
  }
  if (bases.size() < 2) return std::nullopt;                 // domínio antigo: nada a absorver
  for (const Expression& target : bases) {
    Expression rewritten_left = left;
    Expression rewritten_right = right;
    bool ok = true;
    for (const Expression& other : bases) {
      if (expr_equal(other, target)) continue;
      const auto scale = calc_detail::proportional_scale(other, target);   // other ≡ c·target
      if (!scale || scale->is_zero() || scale->is_negative()) { ok = false; break; }
      const auto root = detail::exact_sqrt(*scale);           // c = d² EXATO (quadratura perfeita)
      if (!root || root->is_zero()) { ok = false; break; }
      rewritten_left = subst_radical_pow_base(rewritten_left, other, target, *root);
      rewritten_right = subst_radical_pow_base(rewritten_right, other, target, *root);
    }
    if (!ok) continue;
    std::vector<Expression> remaining = collect_pow_radical_bases(rewritten_left);
    for (const Expression& base : collect_pow_radical_bases(rewritten_right)) {
      bool seen = false;
      for (const Expression& kept : remaining)
        if (expr_equal(kept, base)) { seen = true; break; }
      if (!seen) remaining.push_back(base);
    }
    if (remaining.size() <= 1)   // colapso completo: uma única família nos dois lados
      return std::make_pair(rewritten_left, rewritten_right);
  }
  return std::nullopt;
}

}  // namespace

bool radical_forms_equal(const Expression& left_in, const Expression& right_in,
                         const Expression& var, CanonBudget& budget) {
  (void)var;   // prova identiana em todos os átomos: nenhuma hipótese sobre a variável é usada
  if (left_in.is_null() || right_in.is_null() || budget.limit() == 0) return false;
  // Pre-processamento (grupo 1 campanha): colapsa pares de bases proporcionais por fator
  // quadrado-perfeito antes da coleta de família; quando não se aplica, os originais seguem.
  Expression left = left_in;
  Expression right = right_in;
  if (const auto absorbed = absorb_scaled_bases(left_in, right_in)) {
    left = absorbed->first;
    right = absorbed->second;
  }
  const auto left_collected = collect_pow_family(left);
  const auto right_collected = collect_pow_family(right);
  if (!left_collected || !right_collected) return false;   // múltiplas bases
  const std::optional<Expression>& left_base = left_collected->family;
  const std::optional<Expression>& right_base = right_collected->family;
  const Hits& left_hits = left_collected->hits;
  const Hits& right_hits = right_collected->hits;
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
