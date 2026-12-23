// calc_detail.cpp — implementação dos helpers privados do módulo calculus-integral-series.
// Ver o header para o contrato; resumo: substituição estrutural, dobra EXATA, verificação por
// derivação pública e leitura de forma afim via poly_canon compartilhado.
#include "internal/ast_args.hpp"
#include "calc_detail.hpp"

#include "integ_radical.hpp"
#include "integ_trigpow.hpp"
#include "internal/node_build.hpp"
#include "internal/notable_angles.hpp"
#include "internal/poly_canon.hpp"
#include "internal/special_values.hpp"   // pi_scaled (versão única)
#include "numeric/num_detail.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/trap.hpp"
#include <algorithm>

#include <map>
#include <vector>

namespace symmath {
namespace calc_detail {

namespace {

Expression subst_node(const Expression& expr, const Expression& var, const Expression& replacement) {
  if (expr.is_null()) return expr;
  if (expr.type() == NodeType::Symbol) {
    const bool hit = var.type() == NodeType::Symbol &&
                     expr.symbol_identity() == var.symbol_identity();
    return hit ? replacement : expr;
  }
  std::vector<Expression> children;
  bool changed = false;
  const std::size_t arg_count = ast_arg_count(expr);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression folded = subst_node(arg, var, replacement);
    changed = changed || folded != arg;
    children.push_back(folded);
  }
  return changed ? Expression(rebuild_node(expr, children, "calc_subst")) : expr;
}

// [INT-04] Fusão de termos semelhantes na dobra aditiva — FRONTEIRA EXATA:
//   * RACIONAIS fundem exatamente no coeficiente constante (como antes);
//   * termos POLYNOMIAL-LIKE (canonicalizáveis por internal/poly_canon, grau definido e SEM
//     nó resíduo O(...) em qualquer profundidade) participam da fusão por monômio canônico,
//     emitidos na ordem de primeira aparição: x+x -> 2x, x²+x² -> 2x², 2x+3x -> 5x,
//     x+(x+1) -> 2x+1 (o achatamento traz o +1 para fora do parêntese); cancelamento total
//     faz o termo sumir (x + (-x) -> 0);
//   * FRONTEIRA ASSINTÓTICA (docs/TODO.md §INT-PAR, docs/trace_design.md §4): termos que
//     contêm um nó O(...) (FnKind::BigO) NUNCA são fundidos — seguem a deduplicação estrutural
//     pura de sempre, preservando a absorção O(x²)+O(x²) = O(x²) sobre a qual series e
//     truncate_to_order dependem. Formas não-canonicalizáveis (expoente fraco etc.) também
//     caem no caminho antigo de deduplicação estrutural — ausência honesta, nunca palpite.
struct LikeFold {
  CanonBudget budget{512};
  CanonAtoms atoms;                        // chave-átomo -> Expression original (renderiza o grupo)
  flat_ordered_map<std::vector<MonoKey>, CanonPoly> groups;   // assinatura -> coeficientes acumulados ([MAP-VECTOR])
};

struct FoldPiece {
  bool mergeable = false;
  bool absorbed = false;                 // [INT-03] termo legacy é resíduo O(...) (absorção)
  std::vector<MonoKey> sig;                // conjunto de monômios canônicos do grupo
  Expression legacy;
  int copies = 1;                 // [INT-03/SR-14] multiplicidade de termos legacy IDÊNTICOS
};

// Nó resíduo O(...) em qualquer profundidade: marca o termo como NÃO-fundível (assíntota).
bool contains_residual(const Expression& expr) {
  if (expr.is_null()) return false;
  if (expr.type() == NodeType::Fn && expr.fn_kind() == FnKind::BigO) return true;
  const std::size_t arg_count = ast_arg_count(expr);
  for (std::size_t i = 0; i < arg_count; ++i)
    if (contains_residual(ast_arg_at(expr, i))) return true;
  return false;
}

// Deduplicação/contagem estrutural antiga (ordem de aparição preservada — determinismo sem
// hash próprio). DUAS categorias com SEMÂNTICA MATEMATICAMENTE DISTINTA:
//   * absorb=true (resíduos O(...)): ABSORÇÃO DE SÉRIE — O(x²)+O(x²)=O(x²); primeiro exemplar
//     vence, multiplicidade ignorada (contrato INT-04/truncate_to_order, intocado);
//   * absorb=false (formas fora do domínio polinomial, ex. expoente negativo/fracionário):
//     BUG DE SONORIDADE corrigido em INT-03 — termos structuralmente IGUAIS em uma soma SÃO
//     aditivos: ½q⁻¹+½q⁻¹ = q⁻¹ e √x+√x = 2√x. A dedup pura descartava operandos presentes
//     (saída FALSA) e tornava impossível qualquer prova por derivação de integrandos com
//     expoente ≤ −2 (o oráculo recebia dado errado antes de qualquer perna).
void push_legacy_term(std::vector<FoldPiece>& pieces, const Expression& folded,
                      bool absorb) {
  for (auto& piece : pieces)
    if (!piece.mergeable && piece.absorbed == absorb && expr_equal(piece.legacy, folded)) {
      if (!absorb) ++piece.copies;   // absorção mantém o dedup simples; soma acumula
      return;
    }
  FoldPiece piece;
  piece.legacy = folded;
  piece.absorbed = absorb;
  pieces.push_back(piece);
}

// Roteia um termo já dobrado: polynomial-like sem resíduo entra no grupo canônico da sua
// assinatura; o resto segue o caminho antigo. Polinômio identicamente nulo desaparece (é 0).
void route_fold_term(const Expression& folded, std::vector<FoldPiece>& pieces, LikeFold& fold) {
  if (contains_residual(folded)) { push_legacy_term(pieces, folded, true); return; }
  const auto poly = canon_polynomial(folded, Assumptions{}, fold.budget, &fold.atoms);
  if (!poly) { push_legacy_term(pieces, folded, false); return; }  // forma fora do domínio: soma
  if (canon_is_zero(*poly)) return;                          // provadamente zero: some
  FoldPiece piece;
  piece.mergeable = true;
  for (const auto& entry : *poly) piece.sig.push_back(entry.first);
  CanonPoly& acc = fold.groups[piece.sig];
  acc = canon_poly_add(acc, *poly);
  pieces.push_back(piece);
}

// Grupo canônico acumulado como expressão concreta (render determinística da camada compartilhada).
// Nulo <=> grupo anulou por completo (ou átomo não registrado — impossível: cada membro registrou
// os seus átomos durante canon_polynomial; defensively mantém-se a ausência em vez de palpite).
std::optional<Expression> render_like_group(const LikeFold& fold, const std::vector<MonoKey>& sig) {
  const auto found = fold.groups.find(sig);
  if (found == fold.groups.end() || canon_is_zero(found->second)) return std::nullopt;
  return canon_render(found->second, fold.atoms, CanonRenderOrder::DegreeDesc);
}

// Monte a soma final: grupos fundidos saem na posição de primeira aparição; termos legados mantêm
// a deduplicação estrutural antiga entre si (e contra o que já foi emitido — conservador).
std::vector<Expression> assemble_fold(const std::vector<FoldPiece>& pieces, const LikeFold& fold) {
  std::vector<Expression> rest;
  std::vector<std::vector<MonoKey>> emitted;
  for (const auto& piece : pieces) {
    if (!piece.mergeable) {
      if (piece.copies > 1)
        rest.push_back(make_mul({canon_rat_expr(Rational{static_cast<long long>(piece.copies)}),
                                 piece.legacy}));   // soma correta: n·t com n cópias idênticas
      else
        rest.push_back(piece.legacy);
      continue;
    }
    bool already_emitted = false;
    for (const auto& seen : emitted) already_emitted = already_emitted || seen == piece.sig;
    if (already_emitted) continue;
    emitted.push_back(piece.sig);
    if (const auto group = render_like_group(fold, piece.sig)) rest.push_back(*group);
  }
  return rest;
}

// Nó exponencial normalizado do fator: e^t como está; Pow(e^t, k racional) → e^{k·t}
// ((e^z)^k = e^{kz} incondicional sob log principal — e^z nunca cruza o corte).
std::optional<Expression> exponential_node_of(const Expression& factor) {
  if (factor.type() == NodeType::Fn && factor.fn_kind() == FnKind::Exp &&
      ast_arg_count(factor) == 1)
    return factor;
  if (factor.type() != NodeType::Pow || ast_arg_count(factor) != 2) return std::nullopt;
  const auto base = ast_arg_at(factor, 0);
  if (base.type() != NodeType::Fn || base.fn_kind() != FnKind::Exp || ast_arg_count(base) != 1)
    return std::nullopt;
  const auto power = ast_arg_at(factor, 1).try_rational();
  if (!power) return std::nullopt;
  return make_fn(FnKind::Exp,
                 {fold_exact(make_mul({canon_rat_expr(*power), ast_arg_at(base, 0)}))});
}

// [POLÍTICA-STRINGS docs/politica_strings.md] devolve a VIEW da identidade canônica do nó —
// sem cópia transitória: comparação é byte-a-byte idêntica à das strings históricas.
std::string_view exp_identity_of(const Expression& node) {
  const Expression base = node.type() == NodeType::Pow ? ast_arg_at(node, 0) : node;
  /* [NODE-UNION] identity pertence apenas a nós Fn; fora dele não há membro ativo para ler. */
  if (base.type() != NodeType::Fn) return std::string_view();
  return base.node()->fn_payload.identity.text();
}

// Fusão e^a·e^b = e^{a+b} entre fatores do MESMO produto (incondicional sob log principal);
// expoente zero dobra via ponto notável (exp 0 = 1) no fold posterior. Destrava formas
// definicionais hiperbólicas: sinh/(cosh−sinh) vira (e^{2x}−1)/2 na cadeia de linhas.
// Soma de expoentes com canonicalizacao de ZERO: exp(add(-x, x)) vira exp(0) (que dobra a 1),
// eliminando o fator -- necessario para formas tipo (e^x - e^{-x}) * e^{x} colaterarem.
Expression merge_exponent(const Expression& left_arg, const Expression& right_arg) {
  const Expression sum = fold_exact(make_add({left_arg, right_arg}));
  CanonBudget budget{512};
  if (const auto poly = canon_polynomial(sum, Assumptions{}, budget))
    if (canon_is_zero(*poly)) return number(0);
  return sum;
}

// Âncora viva para fusão: nó Exp com argumento indexável em [0]. A dobra anterior pode ter
// colapsado o âncora a escalar (exp(0)=1 dobra via ponto notável) — aí args()[0] é OOB.
bool exp_anchor_alive(const Expression& e) {
  return e.type() == NodeType::Fn && e.fn_kind() == FnKind::Exp && ast_arg_count(e) != 0;
}

std::vector<Expression> merge_exp_factors(const std::vector<Expression>& rest) {   // [CONSTREF] só lê
  std::vector<bool> consumed(rest.size(), false);
  std::vector<Expression> out;
  bool changed = false;
  for (std::size_t i = 0; i < rest.size(); ++i) {
    if (consumed[i]) continue;   // já fundido no âncora anterior
    auto first = exponential_node_of(rest[i]);
    if (!first) {
      out.push_back(rest[i]);
      continue;
    }
    Expression merged = *first;
    for (std::size_t j = i + 1; j < rest.size(); ++j) {
      // Âncora morta (fusões zeraram expoente e fold dobrou exp(0)→1): parar de consumir;
      // fatores restantes re-ancoram no nível externo e fundem entre si.
      if (!exp_anchor_alive(merged)) break;
      auto other = exponential_node_of(rest[j]);
      if (!other || consumed[j] || exp_identity_of(*other) != exp_identity_of(*first))
        continue;
      // refold imediato: exp(0) dobra a 1 via ponto notavel (merge roda APOS o fold recursivo).
      merged = fold_exact(make_fn(FnKind::Exp, {merge_exponent(ast_arg_at(merged, 0), ast_arg_at(*other, 0))}));
      consumed[j] = true;
      changed = true;
    }
    if (!expr_equal(merged, rest[i])) changed = true;
    out.push_back(merged);
  }
  return changed ? out : rest;
}

// Potência exata de base racional: expoente INTEIRO usa num_detail::exact_power (sinal
// preservado por Integer::pow — flip de sinal LOCAL seria flip duplo, BUG histórico); expoente
// RACIONAL usa exact_rational_power (raiz n-ésima exata + auto-conferência), o que faz dobrar
// potências como 4^(−1/2)=1/2 e destrava série/integrais em pontos onde a avaliação era exata.
std::optional<Expression> exact_power(const Rational& base, const Rational& exponent) {
  if (!exponent.numerator().fits_long_long()) return std::nullopt;
  const auto value =
      exponent.denominator() == Integer{1}
          ? num_detail::exact_power(base, exponent.numerator().to_long_long())
          : num_detail::exact_rational_power(base, exponent);
  if (!value) return std::nullopt;
  return canon_rat_expr(*value);
}

// Pontos notáveis com valor RACIONAL exato: TABELA ÚNICA vive em numeric/num_detail
// (fn_notable_value); este adapter só converte Rational -> Expression. arccos(0) = pi/2 é constante
// (não racional) e fica de fora — honestidade.
std::optional<Expression> notable_fn_value(FnKind kind, const Expression& arg) {
  const auto point = arg.try_rational();
  if (!point) return std::nullopt;
  const auto value = num_detail::fn_notable_value(kind, *point);
  if (!value) return std::nullopt;
  return canon_rat_expr(*value);
}

// --- [SER-NOTABLE] valores exatos fora-de-zero no lado CALCULUS -----------------------------
// [GAP-AX/SHC-088] Camada DELEGANTE da tabela TRG-03: os DADOS (marcas de quartos e valores
// inteiros) vivem dona-única em internal/notable_angles.cpp; aqui fica apenas o LEITOR do ângulo
// (ângulo = c·π lido estruturalmente como Mul{c∈ℚ, átomo pi()}; resíduo mod período com guarda
// própria de recursos). Antes havia um espelho literal das marcas neste arquivo — fundido no dono.
// Polos (tan ≡ ½ mod 1) e k fora dos marcas são AUSÊNCIA honesta — nunca infinito fabricado.
std::optional<Rational> pi_angle(const Expression& arg) {
  Rational factor(1);
  bool saw_pi = false;
  std::vector<Expression> parts;
  canon_flatten(arg, NodeType::Mul, parts);
  if (parts.empty()) parts.push_back(arg);
  for (const Expression& part : parts) {
    const auto literal = part.try_rational();
    if (literal) factor = canon_rat_mul(factor, *literal);
    else if (is_constant_named(part, "pi")) saw_pi = true;
    else return std::nullopt;                        // símbolo livre ou outra folha: fora do domínio
  }
  if (!saw_pi || factor.is_zero()) return std::nullopt;
  return factor;
}

// Resíduo em [0, período): (n mod d·P)/d mantendo denominador d (Rational normaliza na fábrica).
std::optional<Rational> angle_residue(const Rational& angle, long long period) {
  const Integer& denominator = angle.denominator();
  if (!angle.numerator().fits_long_long() || denominator > Integer(4096)) return std::nullopt;
  const long long scale = denominator.to_long_long() * period;
  long long rem = angle.numerator().to_long_long() % scale;
  if (rem < 0) rem += scale;
  return Rational(Integer(rem), denominator);
}

std::optional<Expression> trig_pi_value(FnKind kind, const Expression& arg) {
  const auto angle = pi_angle(arg);
  if (!angle) return std::nullopt;
  const auto residue = angle_residue(*angle, kind == FnKind::Tan ? 1 : 2);
  if (!residue) return std::nullopt;                          // expoente gigante: ausência honrada
  return internal::pi_special_at(kind, *residue);             // marcas/valores: dona única
}

// pi_scaled: versão única em internal/special_values.hpp.

// Linhas das inversas no RAMO PRINCIPAL: os DADOS (pares magnitude→múltiplo-de-π, incluindo as
// linhas cruas de arccos negativo) vivem dona-única em internal/notable_angles.cpp
// ([GAP-AX/SHC-088]); aqui fica só a política de ramo — negativos por FLIP DE SINAL nas funções
// ÍMPARES (arcsin/arctan); arccos NÃO é ímpar — suas linhas negativas são explícitas na tabela.
// Formas negativas sobre radicais seguem AUSENTES até consumidor real pedir (prioridade nº1 = tamanho).
std::optional<Expression> inverse_trig_value(FnKind kind, const Expression& arg) {
  if (const auto raw = internal::inverse_raw_row(kind, arg))
    return pi_scaled(raw->first, raw->second);                // arccos(-1)=π, arccos(-1/2)=2π/3
  bool flip = false;
  Expression magnitude = arg;
  if (kind != FnKind::ArcCos && arg.type() == NodeType::Rational) {
    const Rational value = arg.rational_value();
    if (value.is_negative()) {
      flip = true;
      magnitude = canon_rat_expr(Rational(value.numerator().abs(), value.denominator()));
    }
  }
  const auto row = internal::inverse_mag_row(kind, magnitude);
  if (!row) return std::nullopt;
  return pi_scaled(flip ? -row->first : row->first, row->second);
}

// Identidades LOCAIS fora-de-zero (lote FASE-B): as três regras que o núcleo já podia provar e
// não dobrava — log(e)=1 (borda em `euler()`), arctan(±1)=±π/4 (ramo principal sem ambiguidade;
// fecha ∫₀¹dx/(x²+1)=π/4) e e¹=e (colapso de constantes em centro≠0, [TRG-03d]). A TABELA de
// pontos notáveis RACIONAIS continua sendo dona única em num_detail::fn_notable_value; os demais
// valores notáveis fora-de-zero ([SER-NOTABLE]: sin/cos/tan em c·π e inversas em pontos padrão)
// têm dona-única em internal/notable_angles.cpp ([GAP-AX/SHC-088]) — quem foge delas segue
// AUSENTE (polos, sextos, cos(1)…).
std::optional<Expression> local_identity_fold(FnKind kind, const std::vector<Expression>& children) {
  if (children.size() != 1) return std::nullopt;
  if (kind == FnKind::Log && children.front().type() == NodeType::Constant &&
      children.front().symbol_identity().text() == "e")
    return number(1);
  if (kind == FnKind::Exp && children.front().try_rational() &&
      children.front().try_rational()->is_one())
    return euler();
  if (kind == FnKind::ArcTan)
    if (const auto point = children.front().try_rational()) {
      if (point->is_one()) return make_mul({rational(1, 4), pi()});
      if (point->is_negative() && point->denominator() == Integer{1} &&
          point->numerator() == Integer{-1})
        return make_mul({rational(-1, 4), pi()});
    }
  if (const auto value = trig_pi_value(kind, children.front())) return value;    // [SER-NOTABLE]
  if (const auto value = inverse_trig_value(kind, children.front())) return value;  // [SER-NOTABLE]
  return std::nullopt;
}

Expression fold_fn(const Expression& expr) {
  std::vector<Expression> children;
  const std::size_t arg_count = ast_arg_count(expr);
  for (std::size_t i = 0; i < arg_count; ++i) children.push_back(fold_exact(ast_arg_at(expr, i)));
  // Punto notável dispensa comparação com o original: cos(x) substituído por cos(0) já chega
  // dobrável — a regra é sobre o VALOR do argumento, não sobre ter mudado nesta passada.
  if (children.size() == 1)
    if (const auto value = notable_fn_value(expr.fn_kind(), children.front())) return *value;
  if (const auto identity = local_identity_fold(expr.fn_kind(), children)) return *identity;
  bool changed = false;
  for (std::size_t i = 0; i < children.size(); ++i) changed = changed || children[i] != ast_arg_at(expr, i);
  return changed ? Expression(rebuild_node(expr, children, "calc_subst")) : expr;
}

}  // namespace

// Dobra de uma soma achatada com fusão de termos semelhantes [INT-04]: racionais fundem no
// coeficiente constante; termos polynomial-like (grau definido, sem resíduo O(...)) fundem por
// monômio canônico na ordem de primeira aparição (x+x -> 2x, x²+x² -> 2x², 2x+3x -> 5x,
// x+(x+1) -> 2x+1, x+(-x) -> 0). A fronteira assintótica está documentada em LikeFold acima:
// resíduos O(...) e formas não-canonicalizáveis permanecem deduplicados estruturalmente.
Expression fold_sum(const std::vector<Expression>& terms) {   // [CONSTREF] só lê os termos
  Rational sum;
  std::vector<FoldPiece> pieces;
  LikeFold fold;
  for (const Expression& term : terms) {
    const Expression folded = fold_exact(term);
    if (const auto literal = folded.try_rational()) {
      sum = canon_rat_add(sum, *literal);
      continue;
    }
    route_fold_term(folded, pieces, fold);
  }
  std::vector<Expression> rest = assemble_fold(pieces, fold);
  if (!sum.is_zero()) rest.insert(rest.begin(), canon_rat_expr(sum));
  if (rest.empty()) return number(0);
  return rest.size() == 1 ? rest.front() : make_add(rest);
}

Expression fold_product(const std::vector<Expression>& factors) {   // [CONSTREF] só lê os fatores
  Rational product(1);
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    const Expression folded = fold_exact(factor);
    if (const auto literal = folded.try_rational()) {
      if (literal->is_zero()) return number(0);
      product = canon_rat_mul(product, *literal);
      continue;
    }
    rest.push_back(folded);
  }
  rest = merge_same_base_powers(rest);
  rest = merge_exp_factors(rest);
  if (!product.is_one()) rest.insert(rest.begin(), canon_rat_expr(product));
  if (rest.empty()) return number(1);
  return rest.size() == 1 ? rest.front() : make_mul(rest);
}

Expression fold_pow(const Expression& expr) {
  if (ast_arg_count(expr) != 2) return expr;
  const Expression base = fold_exact(ast_arg_at(expr, 0));
  const Expression exponent = fold_exact(ast_arg_at(expr, 1));
  const auto power = exponent.try_rational();
  if (power && power->is_zero()) return number(1);
  if (power && power->is_one()) return base;
  const auto literal_base = base.try_rational();
  if (power && literal_base)
    if (const auto folded = exact_power(*literal_base, *power)) return *folded;
  return make_pow(base, exponent);
}

// Lei de expoentes a^m·a^n = a^{m+n}: INCONDICIONAL para potências principais (mesmo log:
// e^{mL}·e^{nL} = e^{(m+n)L}, sem crossing de ramo dentro do MESMO produto). Funde potências
// de base estruturalmente igual com expoente GERAL (simbólico/complexo incluídos — medido:
// x^(I+1)·x^(-1) e x^a·x^b ficavam sem dobrar, o que recusava intg(x^I·x^(2I),x) e deixava
// simplify/expand sem dobrar): x^{1/2}·x^{-1} → x^{-1/2}; (1+x)·(1+x)^{1/2} → (1+x)^{3/2};
// x^I·x^(2I) → x^(3I) — dá ao oráculo uma forma única nos dois lados.
// Fator como par (base, expoente): nó Pow usa seu expoente; QUALQUER outro fator é a base
// elevada a 1 — assim x·x⁻¹ funde (x⁰ desaparece do produto) sem exigir que o símbolo chegue
// already-wrapped em Pow. Bases distintas permanecem grupos singletons (inócuos). Soma de
// expoentes que não dobra (fold_exact nulo) mantém os fatores separados (nunca chute).
struct BasePower {
  Expression base;
  Expression exponent;
};

BasePower as_powered_factor(const Expression& factor) {
  if (factor.type() == NodeType::Pow && ast_arg_count(factor) == 2)
    return BasePower{ast_arg_at(factor, 0), ast_arg_at(factor, 1)};
  return BasePower{factor, number(1)};
}

std::vector<Expression> merge_same_base_powers(const std::vector<Expression>& factors) {
  std::vector<Expression> out;
  std::vector<bool> consumed(factors.size(), false);
  bool merged_any = false;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    if (consumed[i]) continue;
    const BasePower mine = as_powered_factor(factors[i]);
    Expression sum = mine.exponent;
    for (std::size_t j = i + 1; j < factors.size(); ++j) {
      if (consumed[j]) continue;
      const BasePower other = as_powered_factor(factors[j]);
      if (!expr_equal(other.base, mine.base)) continue;
      const Expression merged = fold_exact(make_add({sum, other.exponent}));
      if (merged.is_null()) continue;   // soma de expoentes não dobra: fatores separados
      sum = merged;
      consumed[j] = true;
      merged_any = true;
    }
    if (expr_equal(sum, number(0))) continue;   // b^0 = 1: fator sai do produto
    out.push_back(make_pow(mine.base, sum));
  }
  return merged_any ? out : factors;
}


bool free_of(const Expression& expr, const Expression& var) {
  // Negação de mentions_symbol(): var não-símbolo nunca casa (symbol_identity() vazio),
  // exatamente como a guarda var_is_symbol da versão anterior.
  return !mentions_symbol(expr, var);
}

bool band_declared(const Expression& ratio, const Assumptions& hypotheses) {
  bool below_one = false;
  bool above_minus_one = false;
  for (const Assumption& item : hypotheses.items()) {
    if (item.kind == PredicateKind::Less && expr_equal(item.lhs, ratio) &&
        expr_equal(item.rhs, number(1)))
      below_one = true;
    if (item.kind == PredicateKind::Greater && expr_equal(item.lhs, ratio) &&
        expr_equal(item.rhs, number(-1)))
      above_minus_one = true;
  }
  return below_one && above_minus_one;
}

Expression subst_var(const Expression& expr, const Expression& var, const Expression& replacement) {
  return subst_node(expr, var, replacement);
}

Expression normalize_container(const Expression& root, ContainerSelfRule self_rule) {
  if (root.is_null()) return root;
  const auto type = root.type();
  if (type != NodeType::Add && type != NodeType::Mul && type != NodeType::Pow) return root;
  std::vector<Expression> rebuilt;
  bool changed = false;
  const std::size_t arg_count = ast_arg_count(root);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const Expression arg = ast_arg_at(root, i);
    const Expression child = normalize_container(arg, self_rule);
    changed = changed || !expr_equal(child, arg);
    rebuilt.push_back(child);
  }
  // Tentativa no PRÓPRIO nó reconstruído roda MESMO sem filhos alterados (lição da Unidade 2)
  // e vale para TODO contêiner (piragráficas/peel/produto-soma são regras POR NÓ de qualquer
  // tipo; cada uma guarda seu próprio formato internamente).
  Expression reconstructed = root;
  if (type == NodeType::Add) reconstructed = make_add(rebuilt);
  else if (type == NodeType::Mul) reconstructed = make_mul(rebuilt);
  else reconstructed = make_pow(rebuilt[0], rebuilt[1]);
  if (const auto hit = self_rule(reconstructed)) return *hit;
  if (!changed) return root;
  return reconstructed;
}

std::optional<Rational> rational_exponent_of(const Expression& factor) {
  if (factor.type() != NodeType::Pow) return std::nullopt;
  if (ast_arg_count(factor) != 2) return std::nullopt;
  return ast_arg_at(factor, 1).try_rational();
}

Expression fold_exact(const Expression& expr) {
  if (expr.is_null()) return expr;
  switch (expr.type()) {
    case NodeType::Add: {
      std::vector<Expression> flat;
      canon_flatten(expr, NodeType::Add, flat);
      return fold_sum(flat);
    }
    case NodeType::Mul: {
      std::vector<Expression> flat;
      canon_flatten(expr, NodeType::Mul, flat);
      return fold_product(flat);
    }
    case NodeType::Pow: return fold_pow(expr);
    case NodeType::Fn: return fold_fn(expr);
    default: return expr;   // folhas e formas fora da aritmética: intactas (ausência honesta)
  }
}

Expression eval_at(const Expression& expr, const Expression& var, const Expression& point) {
  return fold_exact(subst_var(expr, var, point));
}

Expression scale_by(const Expression& coeff, const Expression& body) {
  if (coeff.is_null() || body.is_null()) reject("calc_detail: escala com operando nulo");
  if (body.type() == NodeType::Rational)
    return canon_rat_expr(canon_rat_mul(coeff.rational_value(), body.rational_value()));
  return fold_exact(make_mul({coeff, body}));
}

// Normalizador de PROVA (não-canônico): combina potências da MESMA base somando os
// expoentes — b^e1·b^e2 → b^(e1+e2) e (b^e)^m → b^(e·m) para m inteiro. Sob a convenção
// log-principal da casa (pow(b,z) = exp(z·ln b)) a soma de expoentes vale sem restrição de
// ramo (soma de exponenciais); a torre só colapsa com expoente externo inteiro (produto
// iterado). expand()/fold_exact só combinam expoentes INTEIROS (medido: x^(I+1)·x^(-1) ficava
// sem dobrar e o oráculo rejeitava primitivas corretas de x^p). Prova-side apenas: o
// contrato público de expand permanece intacto.
Expression combine_same_base_powers(const Expression& expression) {
  if (expression.is_null()) return expression;
  if (expression.type() == NodeType::Add || expression.type() == NodeType::Fn) {
    std::vector<Expression> arguments;
    for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
      arguments.push_back(combine_same_base_powers(ast_arg_at(expression, i)));
    // rebuild_node preserva o payload do nó-fonte (fn_kind de Fn etc.) — rebuild() o perderia.
    return Expression(rebuild_node(expression, arguments, "combine_same_base_powers"));
  }
  if (expression.type() == NodeType::Pow && ast_arg_count(expression) == 2) {
    // Torre (b^e)^m com m inteiro: colapsa antes da varredura de fatores.
    const Expression base = combine_same_base_powers(ast_arg_at(expression, 0));
    const Expression exponent = combine_same_base_powers(ast_arg_at(expression, 1));
    if (base.type() == NodeType::Pow && ast_arg_count(base) == 2) {
      if (const auto m = exponent.try_rational(); m && m->is_integer()) {
        const Expression merged = fold_exact(
            make_mul({ast_arg_at(base, 1), number(m->numerator().to_long_long())}));
        if (!merged.is_null())
          return combine_same_base_powers(make_pow(ast_arg_at(base, 0), merged));
      }
    }
    return make_pow(base, exponent);
  }
  if (expression.type() != NodeType::Mul) return expression;
  std::vector<Expression> factors;
  canon_flatten(expression, NodeType::Mul, factors);
  std::vector<Expression> bases;
  std::vector<Expression> exponents;
  std::vector<Expression> plain;
  for (const Expression& factor : factors) {
    const Expression normalized = combine_same_base_powers(factor);
    Expression base;
    Expression exponent;
    if (normalized.type() == NodeType::Pow && ast_arg_count(normalized) == 2) {
      base = ast_arg_at(normalized, 0);
      exponent = ast_arg_at(normalized, 1);
    } else {
      // Fator nu vale como expoente 1 (b·b^e → b^(e+1)); o fold_exact final simplifica
      // b^1 → b quando o grupo não funde com nada.
      base = normalized;
      exponent = number(1);
    }
    std::size_t slot = 0;
    while (slot < bases.size() && !expr_equal(bases[slot], base)) ++slot;
    if (slot == bases.size()) {
      bases.push_back(base);
      exponents.push_back(exponent);
    } else {
      const Expression merged = fold_exact(make_add({exponents[slot], exponent}));
      if (!merged.is_null()) exponents[slot] = merged;
      else plain.push_back(normalized);
    }
  }
  std::vector<Expression> result = plain;
  for (std::size_t i = 0; i < bases.size(); ++i) {
    if (expr_equal(exponents[i], number(0))) continue;   // b^0 = 1: some do produto
    result.push_back(make_pow(bases[i], exponents[i]));
  }
  if (result.empty()) return number(1);
  if (result.size() == 1) return result.front();
  return fold_exact(make_mul(result));
}

// Expansão que desce em argumentos de Fn (só para o oráculo): expand/expand_all tratam
// exp(...) como átomo — e^{−(x²+y²)} só colapsa quando o expoente aninhado é distribuído.
Expression expand_fn_args(const Expression& expr) {
  if (ast_arg_count(expr) == 0) return expand_all(expr);
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    Expression child = expand_fn_args(ast_arg_at(expr, i));
    changed = changed || !expr_equal(child, ast_arg_at(expr, i));
    children.push_back(child);
  }
  const Expression rebuilt = changed ? Expression(rebuild_node(expr, children, "oracle_expand"))
                                     : expr;
  return expand_all(rebuilt);
}

// Ordem canônica de filhos Add (só para a comparação do oráculo): `fold_exact` preserva a
// ordem de encontro — exp(−x²−y²) chega como add(−y², −x²) num lado e add(−x², −y²) no
// outro, e expr_equal é sensível a ordem. Ordenar recursivamente por format() (determinístico)
// fecha a lacuna sem tocar o contrato público de expand/fold (prova-side, como as outras pernas).
Expression sort_add_children(const Expression& expr) {
  if (ast_arg_count(expr) == 0) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    Expression child = sort_add_children(ast_arg_at(expr, i));
    changed = changed || !expr_equal(child, ast_arg_at(expr, i));
    children.push_back(child);
  }
  if (expr.type() == NodeType::Add) {
    std::stable_sort(children.begin(), children.end(),
                     [](const Expression& a, const Expression& b) {
                       return format(a) < format(b);
                     });
    changed = true;   // reconstruir sempre: a ordenação pode ter permutado
  }
  return changed ? Expression(rebuild_node(expr, children, "oracle_sort")) : expr;
}

bool confirms_antiderivative(const Expression& integrand, const Expression& primitive,
                             const Expression& var) {
  if (integrand.is_null() || primitive.is_null()) return false;
  const Expression derived = differentiate(primitive, var);
  if (derived.is_null()) return false;
  // Dobra os DOIS lados após expand: funde associações e números exatos, tornando
  // identidades com divisão (f'/f, potências racionais) prováveis por igualdade
  // estrutural sem segundo normalizador — fold/poly_canon são a camada compartilhada.
  // combine_same_base_powers fecha a lacuna de expoentes não-inteiros (x^(I+1)·x^(-1) →
  // x^I) que expand() não cobre; prova-side, sem tocar o contrato público.
  // expand_fn_args: distribui também DENTRO de argumentos de Fn — e^{−(x²+y²)} só colapsa
  // ao lado expandido do derivado quando o expoente aninhado é distribuído.
  const Expression left = sort_add_children(combine_same_base_powers(fold_exact(expand_fn_args(derived))));
  const Expression right = sort_add_children(combine_same_base_powers(fold_exact(expand_fn_args(integrand))));
  if (expr_equal(left, right)) return true;
  if (equivalent(left, right)) return true;
  // [L1] Terceira perna: cancelamento RACIONAL canônico (produto cruzado num/den da camada
  // compartilhada). Prova k*f'/f ≡ numer/f que equivalent() público não prova por contrato de
  // domínio D01/D04 — aqui o contexto é confirmação matemática genérica (polos excetuados),
  // então a forma mais forte é correta; o contrato público do core permanece intacto.
  CanonBudget budget{4096};
  if (canon_rat_functions_equal(left, right, Assumptions{}, budget)) return true;
  // [Provador de radicais] Quarta perna: identidades que exigem a RELAÇÃO algébrica da única
  // família de raízes pow(b, p/q) dos dois lados — ex. (1+x/Q^{1/2})/(x+Q^{1/2}) ≡ Q^{-1/2},
  // verdadeira só porque (√Q)² = Q. Prova em Q(atomos)[S]/(S^q − b), tudo EXATO via poly_canon;
  // bases distintas / q > 6 / forma fora do domínio → false honesto.
  CanonBudget radical_budget{4096};
  if (calc_integ::radical_forms_equal(left, right, var, radical_budget)) return true;
  // [Unidade 5] Quinta perna: normalização de BASE DE POTÊNCIAS — potências de sen/cos/sinh/
  // cosh reescritas na base piragráfica (cos²→1−sin², cosh²→1+sinh², peel ímpar) antes da
  // comparação canônica; prova as recorrências G&R 2.414/2.511/2.512 sem tocar o core.
  CanonBudget power_budget{4096};
  return calc_integ::power_basis_equal(left, right, power_budget);
}

std::optional<AffineShape> affine_shape(const Expression& expr, const Expression& var) {
  CanonBudget budget{512};
  const auto key = canon_atom_key(var, budget);
  if (!key) return std::nullopt;
  const auto poly = canon_polynomial(expr, Assumptions{}, budget);
  if (!poly) return std::nullopt;
  AffineShape shape{Rational{}, Expression()};
  Rational intercept;
  bool seen_slope = false;
  for (const auto& entry : *poly) {
    int degree = 0;
    for (const auto& atom : entry.first) {
      // [ALLOC-R1] borda string<->id via tabela inversa do interner.
      if (atom_key_text(atom.first) != *key) return std::nullopt;   // átomo estranho
      if (atom.second > 1u) return std::nullopt;                   // grau >= 2: não é afim
      degree = static_cast<int>(atom.second);
    }
    if (degree == 1) {
      if (seen_slope) return std::nullopt;                 // dois termos lineares: inconsistente
      seen_slope = true;
      shape.slope = entry.second;
    } else {
      intercept = canon_rat_add(intercept, entry.second);
    }
  }
  if (!seen_slope || shape.slope.is_zero()) return std::nullopt;
  shape.intercept = canon_rat_expr(intercept);
  return shape;
}

namespace {

// Domínio REAL de um nó Pow racional: base q e expoente m/n.
// q>0 sempre definido; q<0 exige expoente INTEIRO (ramo real); q=0 exige expoente positivo
// (0^0 fica fora por soundness EQN-R09 — o núcleo não prova identidade sem nonzero(base)).
bool pow_domain_real(const Rational& base, const Rational& power) {
  if (base.is_zero()) return power.sign() > 0;
  if (base.sign() > 0) return true;
  return power.is_integer();                            // base negativa: expoente inteiro
}

bool closed_form_node(const Expression& node) {
  if (node.is_null()) return false;
  if (node.type() == NodeType::Symbol) return false;      // variável livre ≠ valor fechado
  if (node.type() == NodeType::Pow && ast_arg_count(node) == 2) {
    const auto base = ast_arg_at(node, 0).try_rational();
    const auto power = ast_arg_at(node, 1).try_rational();
    if (base && power && !pow_domain_real(*base, *power)) return false;
  }
  if (node.type() == NodeType::Fn && node.fn_kind() == FnKind::Log && ast_arg_count(node) != 0) {
    const auto arg = ast_arg_at(node, 0).try_rational();
    if (arg && arg->sign() <= 0) return false;          // log(q≤0): fora do domínio real
  }
  const std::size_t arg_count = ast_arg_count(node);
  for (std::size_t i = 0; i < arg_count; ++i)
    if (!closed_form_node(ast_arg_at(node, i))) return false;
  return true;
}

}  // namespace

bool is_closed_form(const Expression& value) { return closed_form_node(value); }

// [ROM-08] Shared traversal owner for the duplicate-literal-invalid-log family (integration and
// limit). Semantics are exactly those of the two former local closures: every Log node with one
// operand whose argument folds to a negative rational counts, null nodes contribute nothing, and
// the walk covers the whole subtree. The refusal threshold stays with the caller.
long long count_literal_invalid_log_nodes(const Expression& root) {
  if (root.is_null()) return 0;
  long long occurrences = 0;
  if (root.type() == NodeType::Fn && root.fn_kind() == FnKind::Log && ast_arg_count(root) == 1) {
    const auto arg = calc_detail::fold_exact(ast_arg_at(root, 0)).try_rational();
    if (arg && arg->is_negative()) ++occurrences;
  }
  const std::size_t arg_count = ast_arg_count(root);
  for (std::size_t i = 0; i < arg_count; ++i)
    occurrences += count_literal_invalid_log_nodes(ast_arg_at(root, i));
  return occurrences;
}

// [BUG-INT grupo 1] Regra de proporção MOVIDA de integrate.cpp (namespace anônimo) para cá:
// corpo idêntico, mesmo contrato — agora compartilhada com o provador de radicais (integ_radical)
// na absorção de bases escaladas. Sem segunda verdade: mesma camada canônica (poly_canon).
std::optional<Rational> proportional_scale(const Expression& numer, const Expression& den_prime) {
  // Normalização como FORMA RACIONAL (canon_rational_form): expoentes negativos/fracionários
  // entram como átomos — N = s·D' ⇔ numN·denD' = s·numD·denN monomial a monomial. Cobre
  // jacobianos x^{-1} (d log x) que o canon_polynomial estrito rejeitava.
  CanonBudget budget{512};
  const auto lhs_form = canon_rational_form(expand(numer), Assumptions{}, budget);
  const auto rhs_form = canon_rational_form(expand(den_prime), Assumptions{}, budget);
  if (!lhs_form || !rhs_form) return std::nullopt;
  const auto left = canon_poly_mul(lhs_form->num, rhs_form->den, budget);
  const auto right = canon_poly_mul(rhs_form->num, lhs_form->den, budget);
  if (!left || !right || left->empty()) return std::nullopt;
  std::optional<Rational> ratio;
  auto li = left->begin();
  auto ri = right->begin();
  while (li != left->end() && ri != right->end()) {
    if (li->first != ri->first) return std::nullopt;   // suportes distintos: sem escala constante
    const auto step = canon_rat_div(li->second, ri->second);
    if (!step) return std::nullopt;
    if (ratio && *ratio != *step) return std::nullopt;
    ratio = step;
    ++li;
    ++ri;
  }
  if (li != left->end() || ri != right->end()) return std::nullopt;
  return ratio;
}

}  // namespace calc_detail
}  // namespace symmath