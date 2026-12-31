// Séries de Taylor/Maclaurin reais (FASE 4b) — coeficientes por derivação formal pública.
//
// DECISÕES DOCUMENTADAS:
//   * coeficientes via DERIVAÇÃO: o caminho genérico itera o differentiate() PÚBLICO e avalia
//     cada derivada no ponto com dobra exata (calc_detail::eval_at). Escolha determinística;
//     nenhum segundo mecanismo de derivação existe aqui. Se qualquer derivada não reduzir a uma
//     CONSTANTE EXATA definida no ponto — racional, ou composição numérica sem Fn aplicado como
//     e¹=e ([TRG-03d]) — a série aborta para ausência honesta (expression nula): jamais
//     coeficiente aproximado ou fabricado.
//   * caminho rápido de POLINÔMIOS: leitura direta pela camada canônica compartilhada
//     (poly_canon), exatos por construção e independentes do oráculo de derivação.
//   * semântica de ordem (alinhada à página da Series): O[x]^n retém expoentes ESTRITAMENTE
//     menores que n — n é o primeiro expoente OMITIDO (limite exclusivo). Ordem 0 não retém nada
//     (expression nula + metadado); ordem negativa é entrada inválida (reject).
//   * ponto no infinito (positive_infinity()): expansões assintóticas pertencem ao engine de
//     limites — aqui a expressão fica ausente e os metadados permanecem coerentes (gap).
#include "internal/ast_args.hpp"
#include <climits>
#include "internal/input_guards.hpp"
#include "symmath/calculus/series.hpp"

#include "calc_detail.hpp"
#include "internal/poly_canon.hpp"
#include "internal/trace.hpp"

#include "symmath/calculus/differentiate.hpp"
#include "symmath/algebra/polynomial.hpp"   // [SER-COEFF] coefficient() é o caminho único de leitura
#include "symmath/algebra/expand.hpp"       // [SER-HANG] expand: base canônica antes da fusão
#include "symmath/core/trap.hpp"
#include "internal/trap_detail.hpp"
#include <functional>

#include <optional>
#include <vector>

namespace symmath {

namespace {

using calc_detail::scale_by;

constexpr std::size_t kCanonBudget = 1024;
constexpr long long kMaxOrder = 64;   // teto local: séries são consultas pequenas

/**
 * @details Termo de deslocamento x − x0 como árvore; em Maclaurin (x0 = 0) dobra para x puro.
 * @return Expression produzido pela operação.
 */
Expression shift_term(const Expression& x, const Expression& x0) {
  return calc_detail::fold_exact(make_add({x, make_mul({number(-1), x0})}));
}

/**
 * @details Grau de x dentro de um monômio canônico; −1 quando há átomo estrangeiro (não é só-polinômio-x).
 * @return int produzido pela operação.
 */
int degree_of_x(const MonoKey& mono, AtomId x_atom) {
  int degree = 0;
  for (const auto& atom : mono) {
    // [POLÍTICA-STRINGS docs/politica_strings.md] comparação por ID internado — mesma semântica
    // léxica histórica; nenhum texto transitório.
    if (atom.first != x_atom) return -1;
    degree = static_cast<int>(atom.second);
  }
  return degree;
}

/**
 * @details Caminho rápido EXATO: f polinômio puro em x (todos os monômios só com x).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Monômios de grau >= order pertencem ao resíduo O(x)^order e são omitidos dos termos conhecidos.
 */
std::optional<std::vector<Expression>> polynomial_terms(const Expression& f, const Expression& x,
                                                        long long order) {
  CanonBudget budget{kCanonBudget};
  const auto poly = canon_polynomial(f, Assumptions{}, budget);
  const auto key = canon_atom_key(x, budget);
  if (!poly || !key) return std::nullopt;
  const AtomId x_atom = atom_intern(*key);   // [POLÍTICA-STRINGS] borda única texto→ID
  std::vector<Expression> terms;
  for (const auto& entry : *poly) {
    const int degree = degree_of_x(entry.first, x_atom);
    if (degree < 0) return std::nullopt;                  // átomo estrangeiro: NÃO é poli em x
    if (entry.second.is_zero()) continue;
    if (degree >= order) continue;                        // absorvido pelo resíduo O(x)^order
    const Expression coeff = canon_rat_expr(entry.second);
    terms.push_back(degree == 1 ? scale_by(coeff, x)
                                : scale_by(coeff, make_pow(x, number(degree))));
  }
  return terms;
}

// Caminho genérico por derivações formais públicas avaliadas no ponto: c_k = f^(k)(x0)/k!.
// Aborta (nullopt) na primeira derivada cujo valor no ponto NÃO for constante exata definida:
// racional, ou composição numérica sem Fn aplicado (ex.: e¹=e em centro 1 — [TRG-03d]).
// CORREÇÃO DE DEFITO (lote FASE-B): o termo linear usava `x` cru em vez de (x−x0) — expansão
// em centro ≠ 0 saía matematicamente errada (f'(x0)·x em vez de f'(x0)·(x−x0)); Maclaurin não
// mudada porque shift_term(x,0) dobra para x puro pela própria camada canônica.
// --- COLEÇÃO GENUÍNA DE POTÊNCIAS (SER-HANG) ------------------------------------------------
// Por que existe: derivative_rational_terms diferencia `order` vezes a MESMA árvore. Quando a forma de
// catálogo devolve potências eninhasdas (InvSqrtSigned, ex.: 1/sqrt(1−u²) de arcsin/arccos), cada
// passo reescreve todos os termos anteriores e o tamanho cresce multiplicativamente (medido:
// len 9→40→108→375→1374→5378 até k=5, ≈×4/ordem) — isso torna ordem alta inviável, não apenas
// lenta. A coleta AchATA a soma em monômios c·∏ b_i^{e_i} e funde fatores de MESMA base somando
// expoentes em Q exato: o tamanho passa a crescer LINEARMENTE por ordem (O(n²) no total).
// Janela honesta: opera só sobre Add/Mul/Pow/Racionais e átomos Symbol/Constant/Fn; qualquer outra
// forma devolve a ENTRADA intacta (ausência de coleção, jamais reconstrução palpite). Bases que não
// são potência permanecem OPACAS — (a·b)^p nunca é decomposto, pois disso exigiria hipótese de
// positividade (DEC-25); idem expoente simbólico.
struct PowerPair {
  Expression base;
  Rational exponent;
  // Igualdade estrutural da base + igualdade exata do expoente: é o critério de fusão.
  friend bool operator==(const PowerPair& left, const PowerPair& right) {
    return left.base == right.base && left.exponent == right.exponent;
  }
};

/**
 * @details Base canônica de comparação: distribuir produtos sobre somas DENTRO da base antes de decidir se duas bases são a mesma.
 * @return Expression produzido pela operação.
 * @note Sem isso, x·x e x² ficam estruturalmente distintos e a fusão não dispara em argumentos escalados (medido: arcsin(x/2) crescia ≈×3,5 por ordem). expand é identidade algébrica exata (distributividade), então não altera VALOR nenhum — só a forma comparada.
 */
Expression canonical_base(const Expression& base) {
  if (base.type() != identity_of(AlgebraicNodeType::Add) && base.type() != identity_of(AlgebraicNodeType::Mul))
    return base;
  return calc_detail::fold_exact(expand(base));
}

// CONTEXTO DE RAMO: a coleção precisa do PONTO de expansão para decidir se um ninho pode ser
// atravessado. Sem isso a identidade (b^q)^p = b^{qp} seria aplicada às cegas.
struct BranchCtx {
  Expression var;
  Expression point;
  // Memo puro (cache de leitura de eval_at): mutable para que o contexto possa ser
  // passado por const& — não é resultado nem parâmetro de saída.
  mutable std::vector<std::pair<Expression, bool>> positive{};   // memo: base -> b(ponto) > 0?
};

/**
 * @details Contexto pronto para um par (variável, ponto) — evita inicialização parcial em cada chamada.
 * @return BranchCtx produzido pela operação.
 */
BranchCtx make_branch_ctx(const Expression& var, const Expression& point) {
  return BranchCtx{var, point, {}};
}

/**
 * @details Base ESTRITAMENTE POSITIVA no ponto de expansão, medido pela mesma dobra exata da casa.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Valor não-racional, zero, negativo ou indeterminado ⇒ falso (recusa conservadora por padrão).
 */
bool base_positive_at(const Expression& base, const BranchCtx& ctx) {
  for (const auto& entry : ctx.positive)
    if (entry.first == base) return entry.second;
  const auto value = calc_detail::eval_at(base, ctx.var, ctx.point).try_rational();
  const bool strictly_positive = value && !value->is_negative() && !value->is_zero();
  ctx.positive.emplace_back(base, strictly_positive);
  return strictly_positive;
}

/**
 * @details A base é analítica e de sinal constante perto do ponto quando b(ponto) > 0: aí o ramo principal real vale e (b^q)^p = b^{qp} é identidade exata.
 * @return Vetor produzido pela operação.
 * @note Com b ≤ 0 no ponto ela FALHA.
 * Pares (base, expoente) de UM fator. `fractional` informa se expoente NÃO-inteiro já foi aplicado
 * ao longo do caminho. Quando a decomposição ATRAVESSA o ninho (a base retornada não é a base
 * inteira do fator) e houve expoente fracionário em qualquer nível, a identidade só vale se a base
 * ATÔMICA resultante for estritamente positiva no ponto: (b^q)^p = b^{qp} falha para b<0.
 * Medido: sqrt((x−2)²) verdadeiro é 2−x; sem essa guarda o coletor publicava 2+x (S1 da QA).
 */
std::vector<PowerPair> power_pairs(const Expression& factor, bool fractional, const BranchCtx& ctx) {
  const auto opaque = std::vector<PowerPair>{PowerPair{canonical_base(factor), Rational{1}}};
  if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2)
    return opaque;
  const auto exponent = ast_arg_at(factor, 1).try_rational();
  if (!exponent) return opaque;
  const Expression base = ast_arg_at(factor, 0);
  std::vector<PowerPair> merged = power_pairs(base, false, ctx);
  if (merged.empty()) return opaque;
  for (PowerPair& item : merged)
    item.exponent = canon_rat_mul(item.exponent, *exponent);
  const bool traversed = !(merged.size() == 1 && merged[0].base == canonical_base(base) &&
                           merged[0].exponent.is_one() && !fractional);
  if (traversed && (fractional || !exponent->is_integer()))
    for (const PowerPair& item : merged)
      if (!base_positive_at(item.base, ctx)) return opaque;   // ramo ambíguo: fica opaco
  return merged;
}

/**
 * @details Toda a subárvore precisa estar DENTRO da janela; um único nó estranho aborta a coleção.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool collect_window_ok(const Expression& expr) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  // Rational/Fn e demais caem na varredura de filhos; Lambda/Approximate recusam.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational: break;
        case NumericNodeType::Approximate: return false;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn: break;
        case FunctionalNodeType::Lambda: return false;
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  const std::size_t arg_count = ast_arg_count(expr);
  for (std::size_t i = 0; i < arg_count; ++i)
    if (!collect_window_ok(ast_arg_at(expr, i))) return false;
  return true;
}

// Monômio decomposto: coeficiente racional acumulado + pares (base, expoente).
struct MonomialParts {
  Rational coeff;
  std::vector<PowerPair> powers;
};

/**
 * @details Um termo-produto vira monômio: Racionais acumulam no coeficiente, o restante entra como pares.
 * @return Monômio decomposto; std::nullopt quando o teto de pares é atingido
 *   (patologia: quem chama devolve a entrada sem coleção).
 */
std::optional<MonomialParts> monomial_of(const Expression& term, std::size_t pair_budget,
                                         const BranchCtx& ctx) {
  Rational coeff = Rational{1};
  std::vector<PowerPair> powers;
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(term);
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(NumericNodeType::Rational)) {
      coeff = canon_rat_mul(coeff, factor.rational_value());
      continue;
    }
    for (const PowerPair& pair : power_pairs(factor, false, ctx)) powers.push_back(pair);
    if (powers.size() > pair_budget) return std::nullopt;
  }
  return MonomialParts{coeff, std::move(powers)};
}

/**
 * @details Constrói a expressão de um expoente racional, mantendo a forma exata sem truncamento quando o numerador não cabe em long long.
 * @param exponent expoente racional.
 * @return Número inteiro quando aplicável, senão expressão racional canônica.
 */
Expression exponent_expr(const Rational& exponent) {
  if (exponent.is_integer() && exponent.numerator().fits_long_long())
    return number(exponent.numerator().to_long_long());
  return canon_rat_expr(exponent);   // numerador grande: permanece exato, sem truncamento
}

/**
 * @details Monta um monômio a partir de coeficiente racional e pares (base, expoente), omitindo coeficiente 1 e expoentes zero.
 * @param coeff coeficiente racional.
 * @param powers pares base/expoente.
 * @return Monômio como base pura, potência ou produto.
 */
Expression monomial_expr(const Rational& coeff, const std::vector<PowerPair>& powers) {
  std::vector<Expression> factors;
  if (!coeff.is_one()) factors.push_back(canon_rat_expr(coeff));
  for (const PowerPair& pair : powers) {
    if (pair.exponent.is_zero()) continue;
    factors.push_back(pair.exponent.is_one() ? pair.base
                                             : make_pow(pair.base, exponent_expr(pair.exponent)));
  }
  return factors.size() == 1 ? factors.front() : make_mul(factors);
}

/**
 * @details Coleta completa: achatada a soma, monômios com o MESMO multiconjunto (base,expoente) têm os coeficientes somados, coeficiente zero sai da árvore.
 * @return Expression produzido pela operação.
 * @note Fora da janela ou acima do teto de pares a expressão ORIGINAL volta sem alteração.
 */
Expression collect_add_powers(const Expression& expr, BranchCtx ctx) {
  constexpr std::size_t kPairBudget = 512;
  if (!collect_window_ok(expr)) return expr;
  std::vector<Expression> terms;
  canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.empty()) terms.push_back(expr);
  std::vector<Rational> coeffs;
  std::vector<std::vector<PowerPair>> shapes;
  for (const Expression& term : terms) {
    const auto monomial = monomial_of(term, kPairBudget, ctx);
    if (!monomial) return expr;
    bool merged = false;
    for (std::size_t i = 0; i < shapes.size() && !merged; ++i)
      if (shapes[i] == monomial->powers) {
        coeffs[i] = canon_rat_add(coeffs[i], monomial->coeff);
        merged = true;
      }
    if (!merged) {
      coeffs.push_back(monomial->coeff);
      shapes.push_back(monomial->powers);
    }
  }
  std::vector<Expression> rebuilt;
  for (std::size_t i = 0; i < coeffs.size(); ++i)
    if (!coeffs[i].is_zero()) rebuilt.push_back(monomial_expr(coeffs[i], shapes[i]));
  if (rebuilt.empty()) return number(0);
  return rebuilt.size() == 1 ? rebuilt.front() : make_add(rebuilt);
}

// Ponto de expansão "constante": nenhuma folha Symbol (racionais, pi/e/I e
// compostas numéricas como sqrt(2) contam; parâmetros como `a` não contam).
bool series_point_is_symbol_constant(const Expression& point) {
  if (point.type() == identity_of(AtomicNodeType::Symbol)) return false;
  for (std::size_t i = 0; i < ast_arg_count(point); ++i)
    if (!series_point_is_symbol_constant(ast_arg_at(point, i))) return false;
  return true;
}

/**
 * @details Indica se um coeficiente de série é um valor fechado exato aceitável, sem símbolos livres ou formas fora de domínio.
 * @param value valor candidato.
 * @param allow_fn_at_point true quando o ponto de expansão é uma constante não-nula: Fn
 *   avaliado no ponto (ex.: cos(1) em centro 1) é coeficiente EXATO, não palpite.
 * @return True somente para valores fechados recursivamente válidos.
 * @note Sem a permissão (x0 = 0 ou x0 simbólico), Fn aplicado segue recusado —
 *   comportamento histórico preservado byte-a-byte (em x0=0 os valores notáveis
 *   já dobram para racionais; em x0 simbólico cos(a) seria parâmetro, não valor).
 */
bool series_coefficient_fn_ok(const Expression& value, bool allow_fn_at_point = false) {
  if (!calc_detail::is_closed_form(value)) return false;   // símbolo livre/fora-do-domínio
  if (value.type() == identity_of(FunctionalNodeType::Fn) && !allow_fn_at_point)
    return false;                                          // fatia estreita TRG-03d: sem Fn aplicado
  const std::size_t arg_count = ast_arg_count(value);
  for (std::size_t i = 0; i < arg_count; ++i)
    if (!series_coefficient_fn_ok(ast_arg_at(value, i), allow_fn_at_point)) return false;
  return true;
}

/**
 * @details Termo da série dividido pelo fatorial, omitindo coeficientes zero e preservando coeficientes exatos não-racionais.
 * @param value valor avaliado da derivada.
 * @param shifted variável deslocada pelo ponto de expansão.
 * @param k índice do termo.
 * @param factorial fatorial correspondente.
 * @return Três desfechos (MaybeResult): termo a acrescentar, std::nullopt quando o
 *   coeficiente é zero (omitido da árvore) ou Error quando a divisão exata pelo
 *   fatorial falha — o chamador devolve std::nullopt da série nesse caso.
 */
MaybeResult<Expression> push_series_term(const Expression& value, const Expression& shifted,
                                         long long k, const Rational& factorial) {
  const Expression power = k == 1 ? shifted : make_pow(shifted, number(k));
  if (const auto rational_value = value.try_rational()) {
    if (rational_value->is_zero()) return std::nullopt;    // coeficiente zero: omitido da árvore
    const auto coeff = canon_rat_div(*rational_value, factorial);
    if (!coeff) return Error{FailureKind::NotSupported, FailureDetail::None};
    return scale_by(canon_rat_expr(*coeff), power);
  }
  // [TRG-03d] coeficiente constante não-racional exato (ex.: e¹=e): termo = value·(1/k!)·potência —
  // estrutura preservada EXATA, nada aproximado; k=0 dispensa o inverso fatorial.
  const auto inverse = canon_rat_div(Rational{1}, factorial);
  if (!inverse) return Error{FailureKind::NotSupported, FailureDetail::None};
  const Expression coeff =
      k == 0 ? value : calc_detail::fold_exact(make_mul({value, canon_rat_expr(*inverse)}));
  return scale_by(coeff, power);
}

/**
 * @details [CLUSTER-harm / B-03 / SHC-142] Pre-folding gate for the series channel.
 * @return long long produzido pela operação.
 * @note Measured fact (cycle 24): the exact fold cancels identical indeterminate atoms log(-1) - log(-1) BEFORE any coefficient gate can see them, so the series published a real-looking expansion while limit() refuses the same expression and the single-term sister already refuses. House convention: a logarithm of a negative rational is outside the real domain; two occurrences of such an atom within one derived tree are exactly the configuration the fold launders. Local named refusal through the existing channel of this function (std::nullopt = honest absence); no capacity added, nothing published where it should not be.
 * [ROM-08] Local traversal owner for the series gate: same shape as calc_detail's shared scan but a
 * different predicate (the argument is evaluated AT THE EXPANSION POINT before the sign test), so it
 * is not merged with the integration/limit site. Plain recursion over the tree: no std::function
 * type-erasure state is instantiated for this walk.
 */
long long series_count_literal_invalid_log_fn_nodes(const Expression& node,
                                                 const Expression& x,
                                                 const Expression& x0) {
  if (node.is_null()) return 0;
  long long occurrences = 0;
  if (node.type() == identity_of(FunctionalNodeType::Fn) && node.fn_kind() == FnKind::Log && ast_arg_count(node) == 1) {
    const auto arg_at_point = calc_detail::eval_at(ast_arg_at(node, 0), x, x0).try_rational();
    if (arg_at_point && arg_at_point->is_negative()) ++occurrences;
  }
  const std::size_t arg_count = ast_arg_count(node);
  for (std::size_t i = 0; i < arg_count; ++i)
    occurrences += series_count_literal_invalid_log_fn_nodes(ast_arg_at(node, i), x, x0);
  return occurrences;
}

/**
 * @details Indica se a expressão carrega log de argumento negativo avaliado no ponto de expansão, ou dois ou mais logs inválidos duplicados.
 * @param e expressão examinada.
 * @param x variável de expansão.
 * @param x0 ponto de expansão.
 * @return True quando há log inválido único na raiz ou pelo menos dois logs inválidos na árvore.
 */
bool carries_duplicate_invalid_fn_log(const Expression& e, const Expression& x,
                                   const Expression& x0) {
  if (e.is_null()) return false;
  if (e.type() == identity_of(FunctionalNodeType::Fn) && e.fn_kind() == FnKind::Log && ast_arg_count(e) == 1) {
    const auto arg_at_point = calc_detail::eval_at(ast_arg_at(e, 0), x, x0).try_rational();
    if (arg_at_point && arg_at_point->is_negative()) return true;   // átomo inválido: conta-as-ocorrências
  }
  return series_count_literal_invalid_log_fn_nodes(e, x, x0) >= 2;
}

/**
 * @details Gera os termos de uma expansão derivando sucessivamente e avaliando em x0, com portões contra log inválido duplicado e coeficientes não-exatos.
 * @param f função a expandir.
 * @param x variável.
 * @param x0 ponto de expansão.
 * @param order número de termos a gerar.
 * @return Termos da série, ou nullopt quando uma avaliação, derivada ou coeficiente falha.
 */
std::optional<std::vector<Expression>> derivative_rational_terms(const Expression& f, const Expression& x,
                                                        const Expression& x0, long long order) {
  // Fn avaliado em constante não-nula (sin(1), cos(1)) é coeficiente exato;
  // x0 = 0 mantém o portão histórico (valores notáveis já dobram p/ racional).
  const bool allow_fn_at_point =
      series_point_is_symbol_constant(x0) &&
      !(x0.type() == identity_of(NumericNodeType::Rational) && x0.rational_value().is_zero());
  const Expression shifted = shift_term(x, x0);
  std::vector<Expression> terms;
  Expression derived = f;
  Rational factorial(1);
  // [EB-05-06-1] Polo na derivada no ponto: eval_at pode dobrar 0·0^(-1) em 0
  // (fold_exact zera o produto quando um fator é zero e o outro é Pow(0,-1)
  // não-extended), fazendo um coeficiente singular parecer zero — a série
  // publicava um O(x^n) nu para x^(1/2) em 0 em vez de recusar. Detecta
  // Pow(base, expoente racional < 0) cuja base anula-se em x0 e recusa
  // (ausência honesta: função não-analítica no ponto).
  auto has_pole_at = [&](const Expression& e, auto&& self) -> bool {
    if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2) {
      const auto power = ast_arg_at(e, 1).try_rational();
      if (power && power->is_negative()) {
        const Expression base_value = calc_detail::eval_at(ast_arg_at(e, 0), x, x0);
        if (const auto base_rat = base_value.try_rational())
          if (base_rat->is_zero()) return true;
      }
    }
    for (std::size_t i = 0; i < ast_arg_count(e); ++i)
      if (self(ast_arg_at(e, i), self)) return true;
    return false;
  };
  for (long long k = 0; k < order; ++k) {
    // [CLUSTER-harm / B-03] Pre-folding gate: identical log(-1) - log(-1) pairs die inside the fold
    // before any gate sees them; refusing here keeps limit() and the single-term sisters consistent
    // (owner directive DIR-8).
    if (carries_duplicate_invalid_fn_log(derived, x, x0)) return std::nullopt;
    if (has_pole_at(derived, has_pole_at)) return std::nullopt;   // derivada singular em x0: ausência
    const Expression value = calc_detail::eval_at(derived, x, x0);
    if (!series_coefficient_fn_ok(value, allow_fn_at_point)) return std::nullopt;   // não-exato/indeterminado: ausência
    const auto term = push_series_term(value, shifted, k, factorial);
    if (!ok(term)) return std::nullopt;
    if (const auto pushed = std::get<std::optional<Expression>>(term)) terms.push_back(*pushed);
    factorial = canon_rat_mul(factorial, Rational{k + 1});
    derived = differentiate(derived, x);
    if (derived.is_null()) return std::nullopt;              // derivação indisponível: ausência
    // Coleção de potências entre passos ([SER-HANG]): mantém a árvore derivada em tamanho linear
    // para famílias cuja derivada de catálogo envolverá potências eninhaçadas. Não muda VALOR nenhum —
    // só a representação intermediária; o coeficiente publicado continua sendo f^(k)(x0)/k! exato.
    derived = collect_add_powers(derived, make_branch_ctx(x, x0));
  }
  return terms;
}

/**
 * @details Monta os termos conhecidos: polinômio em Maclaurin usa o caminho exato direto; qualquer outro caso (ponto arbitrário, funções transcendentais) passa pelo oráculo de derivação pública.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<std::vector<Expression>> build_rational_terms(const Expression& f, const Expression& x,
                                                   const Expression& x0, long long order) {
  const bool at_zero = x0.type() == identity_of(NumericNodeType::Rational) && x0.rational_value().is_zero();
  if (at_zero)
    if (const auto fast = polynomial_terms(f, x, order)) {
      TRACE_STEP("series/terms", f, list(*fast),
                 "caminho rapido de POLINOMIOS: leitura direta pela camada canonica (exato por construcao)");
      return fast;
    }
  const auto terms = derivative_rational_terms(f, x, x0, order);
  if (terms)
    TRACE_STEP("series/terms", f, list(*terms),
               "caminho generico: c_k = f^(k)(x0)/k! via derivacao publica; aborta se alguma derivada nao reduzir a racional exato");
  else
    TRACE_STEP("series/terms", f, Expression(),
               "derivada sem valor EXATO no ponto (ou diferenciacao indisponivel): ausencia honesta da serie");
  return terms;
}

/**
 * @details f = g / Π b_i^{k_i} com k_i inteiro negativo:展开 as séries de Taylor RACIONAIS exatas de g e h = Π b_i^{k_i} em x0, lê a valoração m de h (primeira derivada não-nula), divide as séries em Q exato (recorrência c_j = (g_j − Σ u_i·c_{j−i})/u_0 com u = h/shift^m) e publica os termos c_j·(x−x0)^{j−m}.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Qualquer derivada sem valor racional exato aborta TUDO (ausência honrada — mesma base de confiança da rota de Taylor); valoração não detectada na janela ⇒ ausência.
 * Coeficientes racionais EXATOS c_0..c_{n−1} de Taylor de f em x0 (derivação pública + dobra).
 */
std::optional<std::vector<Rational>> taylor_rational_coeffs(const Expression& f, const Expression& x,
                                                            const Expression& x0, long long n) {
  std::vector<Rational> coeffs;
  Expression derived = f;
  Rational factorial(1);
  for (long long k = 0; k < n; ++k) {
    const auto value = calc_detail::eval_at(derived, x, x0).try_rational();
    if (!value) return std::nullopt;                    // valor não-exato: ausência total
    const auto coeff = canon_rat_div(*value, factorial);
    if (!coeff) return std::nullopt;
    coeffs.push_back(*coeff);
    factorial = canon_rat_mul(factorial, Rational{k + 1});
    derived = differentiate(derived, x);
    if (derived.is_null()) return std::nullopt;
    // Mesma colecao de potencias ([SER-HANG]): o canal Laurent tambem diferencia a MESMA arvore
    // ordem vezes (denominadores h e numeradores g). O VALOR dos coeficientes racionais nao muda.
    derived = collect_add_powers(derived, make_branch_ctx(x, x0));
  }
  return coeffs;
}

// Fator de denominador lido do topo do produto: (base, multiplicidade inteira positiva).
struct DenomFactor {
  Expression base;
  long long power;
};

/**
 * @details Separa f em fatores do numerador × bases do denominador (Pow(base,−k), k inteiro ≥ 1).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note NÃO-quociente ⇒ nullopt (rota de Taylor segue); expoente negativo NÃO-inteiro ⇒ nullopt
 * explícito (Puiseux fora do canal de inteiros — recusa nomeada, jamais palpite).
 */
std::optional<std::pair<std::vector<Expression>, std::vector<DenomFactor>>> quotient_shape(
    const Expression& f) {
  std::vector<Expression> factors;
  canon_flatten(f, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty() && f.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (factors.empty()) factors.push_back(f);
  std::vector<Expression> numer;          // vazio ≡ numerador 1
  std::vector<DenomFactor> denom;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto power = ast_arg_at(factor, 1).try_rational();
      if (power && power->is_negative()) {
        if (!power->is_integer()) return std::nullopt;   // Puiseux: fora deste canal
        if (!power->numerator().fits_long_long() ||
            power->numerator().to_long_long() == LLONG_MIN)
          return std::nullopt;   // -LLONG_MIN é UB em long long: ausência honesta
        denom.push_back(DenomFactor{ast_arg_at(factor, 0), -power->numerator().to_long_long()});
        continue;
      }
    }
    numer.push_back(factor);
  }
  if (denom.empty()) return std::nullopt;
  return std::pair{numer, denom};
}

/**
 * @details Produto das bases do denominador elevadas às multiplicidades (h de g/h).
 * @return Expression produzido pela operação.
 */
Expression denom_product(const std::vector<DenomFactor>& denom) {
  std::vector<Expression> powers;
  for (const DenomFactor& factor : denom)
    powers.push_back(make_pow(factor.base, number(factor.power)));
  return powers.size() == 1 ? powers.front() : make_mul(powers);
}

/**
 * @details Canal Laurent completo: termos c_j·(x−x0)^{j−m} para expoentes retidos (e < order).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<std::vector<Expression>> laurent_terms(const Expression& f, const Expression& x,
                                                     const Expression& x0, long long order) {
  const auto shape = quotient_shape(f);
  if (!shape) return std::nullopt;
  const Expression h = denom_product(shape->second);
  // Budget de coeficientes de h: descobrir a valoração com janela pequena
  // (order+2) e só então pedir exatamente order+valuation. Pedir
  // order+2*kMaxOrder (131) fazia taylor(1/exp(x^2),x,0,3) levar >30s:
  // cada coeficiente custa uma derivação repetida de h.
  long long probe_size = order + 2;
  auto h_probe = taylor_rational_coeffs(h, x, x0, probe_size);
  if (!h_probe) return std::nullopt;
  long long valuation = -1;
  for (std::size_t k = 0; k < h_probe->size(); ++k)
    if (!(*h_probe)[k].is_zero()) { valuation = static_cast<long long>(k); break; }
  // Valoração > order é dado Laurent válido (h_want abaixo já orça order+2*valuation),
  // mas a janela inicial order+2 pode ser toda zero (1/x^5 em ordem 3: valoração 5).
  // Só quando todos os coeficientes da janela são zero, dobrar a sonda até achar a
  // primeira não-nula — com teto (2*kMaxOrder, a escala do orçamento anterior), para
  // h identicamente zero seguir sendo ausência honesta, não varredura sem fim.
  // Casos com valoração 0 (ex.: 1/exp(x^2)) encontram na primeira janela, sem custo extra.
  while (valuation < 0 && probe_size < 2 * kMaxOrder) {
    probe_size = std::min(2 * kMaxOrder, probe_size * 2);
    auto bigger = taylor_rational_coeffs(h, x, x0, probe_size);
    if (!bigger) return std::nullopt;
    h_probe = std::move(bigger);
    for (std::size_t k = 0; k < h_probe->size(); ++k)
      if (!(*h_probe)[k].is_zero()) { valuation = static_cast<long long>(k); break; }
  }
  if (valuation < 0) return std::nullopt;   // valoração não detectada na janela: ausência
  const long long need = order + valuation;                      // nº de coeficientes de g usados
  // O loop abaixo usa h_coeff até valuation+need-1 (order+2*valuation-1):
  // pedir só `need` quebraria valoração > 0 (o pedido de 131 mascarava isto).
  const long long h_want = order + 2 * valuation;
  const auto h_coeff = h_want > static_cast<long long>(h_probe->size())
                           ? taylor_rational_coeffs(h, x, x0, h_want) : h_probe;
  if (!h_coeff) return std::nullopt;
  const auto g_coeff = taylor_rational_coeffs(
      shape->first.empty() ? number(1)
                           : (shape->first.size() == 1 ? shape->first.front()
                                                       : make_mul(shape->first)),
      x, x0, need);
  if (!g_coeff) return std::nullopt;
  const Expression shifted = shift_term(x, x0);
  const Rational lead = (*h_coeff)[static_cast<std::size_t>(valuation)];   // ≠ 0 por construção
  std::vector<Expression> terms;
  std::vector<Rational> solved;
  for (long long j = 0; j < need; ++j) {
    Rational acc = (*g_coeff)[static_cast<std::size_t>(j)];
    for (long long i = 1; i <= j; ++i) {
      const auto u_i = (*h_coeff)[static_cast<std::size_t>(valuation + i)];
      acc = canon_rat_add(acc, canon_rat_neg(canon_rat_mul(u_i, solved[static_cast<std::size_t>(j - i)])));
    }
    const auto coeff = canon_rat_div(acc, lead);
    if (!coeff) return std::nullopt;
    solved.push_back(*coeff);
    if (coeff->is_zero()) continue;
    const long long exponent = j - valuation;
    const Expression power = exponent == 1 ? shifted : make_pow(shifted, number(exponent));
    terms.push_back(calc_detail::scale_by(canon_rat_expr(*coeff), power));
  }
  return terms;
}

}  // namespace

SeriesData series(const Expression& expression, const Expression& variable, long long order,
                  const Expression& expansion_point) {
  SeriesData data;
  data.variable = variable;
  data.expansion_point = expansion_point.is_null() ? std::optional<Expression>{number(0)}
                                                  : std::optional<Expression>{expansion_point};
  data.order = order;                       // metadado da consulta: primeiro expoente OMITIDO
  if (order < 0) { data.failure = FailureKind::InvalidArgument; return data; }
  if (order > kMaxOrder) { data.failure = FailureKind::ResourceLimit; return data; }
  if (data.at_infinity() || is_extended(*data.expansion_point)) {
    data.failure = FailureKind::NotSupported;   // gap documentado: expansão em ponto estendido
    return data;
  }
  if (order == 0) return data;              // nada é retido: sem termos, sem residual claim (vazio legítimo)
  // [CLUSTER-harm small3 / N-3] Entry-point placement: a constant-literal pair log(-1) - log(-1) is
  // folded away inside the term builders before the per-coefficient gate ever runs (measured: the
  // series returned only the O(x^3) residual). Counting invalid-domain logarithm atoms here places the
  // refusal before any folding path; the per-coefficient gate inside derivative_rational_terms stays as second
  // line of defense for derived trees.
  if (carries_duplicate_invalid_fn_log(expression, variable, *data.expansion_point)) {
    data.failure = FailureKind::InvalidArgument;
    return data;
  }
  // CANAL LAURENT tem precedência quando há forma de quociente (polo ou removível): a rota de
  // Taylor pode até dobrar em formas degeneradas, mas só a divisão de séries dá a expansão certa.
  std::optional<std::vector<Expression>> terms = laurent_terms(expression, variable,
                                                               *data.expansion_point, order);
  if (terms)
    TRACE_STEP("series/terms", expression, list(*terms),
               "canal LAURENT: divisao de series de potencias em Q exato apos valoration de h");
  if (!terms) terms = build_rational_terms(expression, variable, *data.expansion_point, order);
  if (!terms) {
    data.failure = FailureKind::NotSupported;   // avaliação inexata no ponto: ausência honesta
    return data;
  }
  std::vector<Expression> all = *terms;
  const auto residuum = big_o(shift_term(variable, *data.expansion_point), order);
  if (!ok(residuum)) { data.failure = error_of(residuum).kind; return data; }
  all.push_back(value_of(residuum));
  // Montagem SEM fold_exact: a dobra distribuía (x−x0)^k em potências de x (medido:
  // series(1/j^3, j, 1, 6) inchava para >256 chars e estourava a capacidade de texto da
  // borda). A série vive na base deslocada (x−x0) — como SeriesData da Wolfram; os termos
  // já nascem dobrados por scale_by. Série de termo único devolve o próprio residual.
  data.expression = all.size() == 1 ? all.front() : make_add(all);
  TRACE_STEP("series/residual_order", expression, data.expression,
             "residuo O(termo)^ordem: expoentes >= ordem absorvidos (primeiro expoente OMITIDO)");
  return data;
}

SeriesData taylor(const Expression& expression, const Expression& variable, long long order) {
  return series(expression, variable, order, number(0));
}

namespace {

// Primeiro nó BigO da árvore: termo residual e ordem declarada (via Pow(termo, ordem)).
struct ResidualInfo {
  Expression term;
  long long order;
};

/**
 * @details Encontra o primeiro nó residual BigO na árvore e lê seu termo e ordem declarada.
 * @param expression expressão examinada.
 * @return Termo e ordem do residual, ou nullopt quando não há residual Pow(termo, ordem) legível.
 */
std::optional<ResidualInfo> find_residual(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && expression.fn_kind() == FnKind::BigO) {
    if (ast_arg_count(expression) == 1) {
      const Expression first = ast_arg_at(expression, 0);
      if (first.type() == identity_of(AlgebraicNodeType::Pow)) {
        if (const auto power = int_literal(ast_arg_at(first, 1)))
          return ResidualInfo{ast_arg_at(first, 0), *power};
      }
    }
    return std::nullopt;
  }
  const std::size_t arg_count = ast_arg_count(expression);
  for (std::size_t i = 0; i < arg_count; ++i)
    if (const auto found = find_residual(ast_arg_at(expression, i))) return found;
  return std::nullopt;
}

/**
 * @details Remove nós BigO recursivamente em contêineres aditivos/multiplicativos (onde resíduos de série vivem); outras formas são devolvidas intactas — reconstruir Ali sem payload perderia fn_kind, e ausência conservadora é melhor que árvore mutilada.
 * @return Forma sem resíduos, ou nullopt quando o termo é descartado (BigO) ou todos os filhos caíram.
 */
std::optional<Expression> strip_residual(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;   // entrada nula: descartada, não sentinela
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && expression.fn_kind() == FnKind::BigO)
    return std::nullopt;   // BigO: descarte tipado (não Expression() nula)
  if (expression.type() != identity_of(AlgebraicNodeType::Add) && expression.type() != identity_of(AlgebraicNodeType::Mul))
    return expression;
  std::vector<Expression> kept;
  bool changed = false;
  const std::size_t arg_count = ast_arg_count(expression);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const auto child = strip_residual(ast_arg_at(expression, i));
    changed = changed || !child;
    if (child) kept.push_back(*child);
  }
  if (!changed) return expression;
  if (kept.empty()) return std::nullopt;   // todos descartados: vazio tipado
  return kept.size() == 1 ? kept.front()
                          : rebuild(expression.type(), kept);
}

/**
 * @details Corpo conhecido de uma série: parte sem residual; série-só-residual vale o polinômio zero (sem isto, compose montaria um Add com operando nulo e rejeitaria entrada legítima).
 * @return Expression produzido pela operação.
 */
Expression known_body(const Expression& expression) {
  return strip_residual(expression).value_or(number(0));
}

// --- [SER-CROSS-I] integração termo-a-termo em Q ---------------------------------------
// Monômio c·base^e reconhecido ESTRUTURALMENTE na árvore publicada por series(): aceita as
// formas emitidas pela casa (constante racional, base pura, potência inteira da base e produto
// delas). Qualquer átomo estrangeiro ⇒ nullopt (ausência honesta, jamais palpite).
// Coeficiente CONSTANTE FECHADO exato (não-racional permitido desde a fatia C-G02: sin(e),
// cos(e), e^k em centro ≠ 0 — constantes avaliadas no ponto, sem variável livre). A integração
// e a derivação termo-a-termo só dividem/multiplicam por inteiros (k+1 / k), operação exata
// sobre qualquer constante fechada; o predicado é calc_detail::is_closed_form (sem Symbol, sem
// log/potência fora de domínio). Coeficiente com variável livre ⇒ fora da família.
struct MonoTerm {
  Expression coeff;   // constante fechada exata (racional é o caso particular)
  long long exponent;
};

/**
 * @details Reconhece um monômio na base dada, lendo coeficiente constante fechado e expoente inteiro a partir das formas emitidas pela expansão.
 * @param child expressão candidata.
 * @param base base da série.
 * @return Coeficiente e expoente, ou nullopt para átomos estrangeiros.
 */
std::optional<MonoTerm> monomial_on_base(const Expression& child, const Expression& base) {
  if (child == base) return MonoTerm{number(1), 1};
  if (const auto q = child.try_rational()) return MonoTerm{canon_rat_expr(*q), 0};
  Expression acc = number(1);
  long long exponent = 0;
  bool seen = false;
  std::vector<Expression> factors;
  canon_flatten(child, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(child);
  for (const Expression& factor : factors) {
    if (factor == base) { exponent += 1; seen = true; continue; }
    if (const auto q = factor.try_rational()) {
      acc = calc_detail::fold_exact(make_mul({acc, canon_rat_expr(*q)}));
      seen = true;
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 && ast_arg_at(factor, 0) == base) {
      const auto power = int_literal(ast_arg_at(factor, 1));
      if (!power) return std::nullopt;
      exponent += *power;
      seen = true;
      continue;
    }
    if (calc_detail::is_closed_form(factor)) {   // [C-G02] constante fechada: sin(e), cos(e), e^k...
      acc = calc_detail::fold_exact(make_mul({acc, factor}));
      seen = true;
      continue;
    }
    return std::nullopt;
  }
  if (!seen) return std::nullopt;
  return MonoTerm{acc, exponent};
}

/**
 * @details Integra um monômio: c/(e+1)·base^(e+1).
 * @return MaybeResult<Expression> produzido pela operação.
 * @note Valor nulo dentro do optional = coeficiente zero (omitido da árvore); nullopt do optional = fora da família (polo simples: ∫du/u=log).
 */
MaybeResult<Expression> integrate_monomial(const MonoTerm& term, const Expression& base) {
  // Três desfechos: valor (engaged), termo some (nullopt: coeff zero / divisão não-exata)
  // ou erro (exponente -1: polo simples ∫du/u = log, fora da família).
  if (term.exponent == -1)
    return Error{FailureKind::NotSupported, FailureDetail::IntegrateMonomialPoloSimplesForaDaFamilia};
  const long long next = term.exponent + 1;
  const auto coeff = canon_rat_div(Rational{1}, Rational(next));
  if (!coeff) return std::nullopt;
  if (const auto q = term.coeff.try_rational()) {
    if (q->is_zero()) return std::nullopt;   // coeficiente zero: termo omitido
  }
  const Expression scaled =
      calc_detail::fold_exact(make_mul({term.coeff, canon_rat_expr(*coeff)}));
  const Expression power = next == 1 ? base : make_pow(base, number(next));
  return calc_detail::scale_by(scaled, power);
}

/**
 * @details Deriva um monômio: k·c·base^{k−1}.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Valor nulo dentro do optional = coeficiente zero (exponente 0: termo constante some); nullopt do optional = fora da família (nunca).
 */
std::optional<Expression> differentiate_monomial(const MonoTerm& term, const Expression& base) {
  if (term.exponent == 0) return std::nullopt;
  const Expression scaled =
      calc_detail::fold_exact(make_mul({term.coeff, canon_rat_expr(Rational(term.exponent))}));
  if (const auto q = scaled.try_rational()) {
    if (q->is_zero()) return std::nullopt;   // coeficiente zero: derivada some
  }
  const long long next = term.exponent - 1;
  const Expression power = next == 1 ? base : make_pow(base, number(next));
  return calc_detail::scale_by(scaled, power);
}

}  // namespace

Expression normal_series(const SeriesData& data) {
  if (data.expression.is_null()) return Expression();
  return strip_residual(data.expression).value_or(number(0));   // só-residual vira polinômio zero
}

// Truncamento com residual tipado: mantém monômios de grau-em-x Estritamente menor que order e
// acrescenta O(x)^order. A expansão de Taylor REAL é o caminho principal (sin vira
// x − x³/6 + O(x⁵)); quando a série não fecha, o caminho polinomial canônico devolve formas
// não canonicalizáveis intactas (não se alega truncamento onde não se prova o que caiu).
Result<Expression> truncate_to_order(const Expression& expression, const Expression& variable,
                            long long order) {
  if (order < 0)
    return Error{FailureKind::InvalidArgument, FailureDetail::TruncateToOrderOrdemNegativaEEntradaInvalida};
  const SeriesData expanded = series(expression, variable, order, number(0));
  if (!expanded.expression.is_null()) return expanded.expression;
  CanonBudget budget{kCanonBudget};
  CanonAtoms atoms;
  const auto poly = canon_polynomial(expression, Assumptions{}, budget, &atoms);
  if (!poly) return expression;                          // fallback conservador documentado
  const auto key = canon_atom_key(variable, budget);
  if (!key) return expression;
  const AtomId x_atom = atom_intern(*key);   // [POLÍTICA-STRINGS] borda única texto→ID
  CanonPoly kept;
  for (const auto& entry : *poly)
    if (degree_of_x(entry.first, x_atom) < order) kept[entry.first] = entry.second;
  const Expression body = canon_render(kept, atoms, CanonRenderOrder::DegreeDesc).value_or(number(0));
  return calc_detail::fold_exact(make_add({body, value_of(big_o(variable, order))}));
}

// ComposeSeries (propagação aproximada documentada): substitui a variável da série externa pela
// interna e registra residual de ordem MÍNIMA entre externa e interna, sobre o termo da interna.
// Álgebra completa de séries (reindexação de potências) segue fora desta fase — gap relatado.
Result<Expression> compose_series(const Expression& outer_series, const Expression& inner_series) {
  const auto outer = find_residual(outer_series);
  const auto inner = find_residual(inner_series);
  if (!outer) return outer_series;                      // sem residual: variável indeterminável
  const Expression substituted =
      calc_detail::subst_var(known_body(outer_series), outer->term, known_body(inner_series));
  const long long order = inner ? std::min(outer->order, inner->order) : outer->order;
  // Base do residual: quando a interna NÃO é série (ex.: sen∘x² com g=x² puro), o resíduo deve
  // viver na ESCALA COMPOSTA O(g^order) — usar outer->term produzia árvore inconsistente com o
  // contrato do header (grau retido ≥ ordem; bug gr-X05 da auditoria cross-domain).
  const Expression residuum = inner ? inner->term : known_body(inner_series);
  const auto residuum_term = big_o(residuum, order);
  if (!ok(residuum_term)) return residuum_term;  // propaga o Error — nunca descarta
  return make_add({substituted, value_of(residuum_term)});
}

Result<Expression> big_o(const Expression& term, long long order) {
  if (order < 0)
    return Error{FailureKind::InvalidArgument, FailureDetail::BigOOrdemNegativaEEntradaInvalida};
  return make_fn(FnKind::BigO, {make_pow(term, number(order))});
}

// Face pública: versão única em internal/ast_args.hpp.
bool has_residual_term(const Expression& expression) { return contains_residual(expression); }

SeriesData integrate_series(const SeriesData& data) {
  SeriesData result;
  result.variable = data.variable;
  result.expansion_point = data.expansion_point;
  result.failure = data.failure;   // entrada já recusada propaga o motivo tipado
  if (data.at_infinity() || is_extended(*data.expansion_point)) {
    result.failure = FailureKind::NotSupported;   // gap do infinito
    return result;
  }
  if (data.order < 0) { result.failure = FailureKind::InvalidArgument; return result; }
  if (data.order >= kMaxOrder) { result.failure = FailureKind::ResourceLimit; return result; }
  const auto residual = find_residual(data.expression);
  if (!residual) {
    result.failure = FailureKind::NotSupported;   // sem série/sem residual: ausência preservada
    return result;
  }
  std::vector<Expression> children;
  canon_flatten(known_body(data.expression), identity_of(AlgebraicNodeType::Add), children);
  std::vector<Expression> terms;
  for (const Expression& child : children) {
    const auto mono = monomial_on_base(child, residual->term);
    if (!mono) {
      result.failure = FailureKind::NotSupported;   // forma fora de monômios em constantes fechadas: ausência honrada
      return result;
    }
    const auto integrated = integrate_monomial(*mono, residual->term);
    if (!ok(integrated)) {
      result.failure = error_of(integrated).kind;   // polo simples: log fora da família
      return result;
    }
    if (const auto value = std::get<std::optional<Expression>>(integrated))
      terms.push_back(*value);   // nullopt = termo some: pular
  }
  const auto residuum_term = big_o(residual->term, data.order + 1);
  if (!ok(residuum_term)) { result.failure = error_of(residuum_term).kind; return result; }
  terms.push_back(value_of(residuum_term));
  result.order = data.order + 1;                    // integrar eleva TODO expoente em 1
  result.expression = calc_detail::fold_exact(make_add(terms));
  TRACE_STEP("series/integrated", data.expression, result.expression,
             "integracao termo-a-termo: c_k -> c_k/(k+1) sobre a base do residual; ordem +1");
  return result;
}

SeriesData differentiate_series(const SeriesData& data) {
  SeriesData result;
  result.variable = data.variable;
  result.expansion_point = data.expansion_point;
  result.failure = data.failure;   // entrada já recusada propaga o motivo tipado
  if (data.at_infinity() || is_extended(*data.expansion_point)) {
    result.failure = FailureKind::NotSupported;   // gap do infinito
    return result;
  }
  if (data.order < 0) { result.failure = FailureKind::InvalidArgument; return result; }
  const auto residual = find_residual(data.expression);
  if (!residual) {
    result.failure = FailureKind::NotSupported;   // sem série/sem residual: ausência preservada
    return result;
  }
  if (data.order == 1) {
    // Só o resíduo O(u) era retido: a derivada é O(1), sem termo retido — série vazia
    // de ordem 0 (convenção do header: order == 0 é vazio LEGÍTIMO, sem residual).
    result.order = 0;
    result.failure = FailureKind::None;
    return result;
  }
  std::vector<Expression> children;
  canon_flatten(known_body(data.expression), identity_of(AlgebraicNodeType::Add), children);
  std::vector<Expression> terms;
  for (const Expression& child : children) {
    const auto mono = monomial_on_base(child, residual->term);
    if (!mono) {
      result.failure = FailureKind::NotSupported;   // forma fora de monômios em constantes fechadas: ausência honrada
      return result;
    }
    const auto differentiated = differentiate_monomial(*mono, residual->term);
    // nullopt = termo some (exponente 0 ou coeff zero: derivada é zero).
    if (differentiated) terms.push_back(*differentiated);
  }
  const auto residuum_term = big_o(residual->term, data.order - 1);
  if (!ok(residuum_term)) { result.failure = error_of(residuum_term).kind; return result; }
  terms.push_back(value_of(residuum_term));
  result.order = data.order - 1;                    // derivar baixa TODO expoente em 1
  result.expression = calc_detail::fold_exact(make_add(terms));
  TRACE_STEP("series/differentiated", data.expression, result.expression,
             "derivacao termo-a-termo: c_k*u^k -> k*c_k*u^{k-1} sobre a base do residual; ordem -1");
  return result;
}

// [C-G02] Antiderivada em série: series() + integrate_series(). A primitiva some no ponto de
// expansão por construção (integrate_series integra monômios sobre u = x − x0, sem termo
// constante: c0·u^0 vira c0·u^1). Truncamento nomeado pelo residual O(u^(order+1)) do
// resultado — a condição de validade é exatamente esse residual (interior do raio de
// convergência, finito por construção: sin(exp(x)) é inteira, raio ∞).
SeriesData antiderivative_series(const Expression& expression, const Expression& variable,
                                long long order, const Expression& expansion_point) {
  SeriesData result;
  result.variable = variable;
  result.expansion_point = expansion_point.is_null() ? std::optional<Expression>{number(0)}
                                                    : std::optional<Expression>{expansion_point};
  result.order = order;
  if (order < 0) { result.failure = FailureKind::InvalidArgument; return result; }
  if (result.at_infinity() || is_extended(*result.expansion_point)) {
    result.failure = FailureKind::NotSupported;   // ponto estendido: série pertence ao engine de limites
    return result;
  }
  const SeriesData expanded = series(expression, variable, order, *result.expansion_point);
  if (expanded.failure != FailureKind::None) { result.failure = expanded.failure; return result; }
  if (expanded.expression.is_null()) {
    // order == 0: expansão legítima vazia — a antiderivada é só o residual O(u^1).
    const auto residuum = big_o(shift_term(variable, *result.expansion_point), 1);
    if (!ok(residuum)) { result.failure = error_of(residuum).kind; return result; }
    result.expression = value_of(residuum);
    result.order = 1;
    result.failure = FailureKind::None;
    return result;
  }
  SeriesData integrated = integrate_series(expanded);
  if (integrated.failure != FailureKind::None || integrated.expression.is_null()) {
    result.failure = integrated.failure == FailureKind::None
                         ? FailureKind::NotSupported   // integrate_series recusou sem motivo tipado
                         : integrated.failure;
    return result;
  }
  result.expression = integrated.expression;
  result.order = integrated.order;   // = order + 1: residual O(u^(order+1))
  result.failure = FailureKind::None;
  return result;
}

Result<Expression> series_coefficient(const SeriesData& data, long long k) {
  if (k < 0)
    return Error{FailureKind::InvalidArgument, FailureDetail::SeriesCoefficientIndiceNegativoEEntradaInvalida};
  if (data.expression.is_null())
    return Error{FailureKind::NotSupported, FailureDetail::SeriesCoefficientSerieInexistenteAusencia};
  const auto value = coefficient(normal_series(data), data.variable, k);
  if (!value)
    return Error{FailureKind::NotSupported, FailureDetail::SeriesCoefficientCoeficienteAusente};
  return *value;
}

// --- [SER-SUM-slice] fatia geométrica de somas infinitas (DEC-32 @8d5e073) -------------------------
// Leitor ESTRUTURAL privado: reconhece SOMENTE a forma a·r^k sobre o símbolo `index`. Nada de motor
// CAS genérico — qualquer outra estrutura devolve recusa nomeada (jamais valor plausível).
// Oráculo externo independente do motor: evidence/exec-series/oracle_geom_sum.py (mpmath dps=80 + prova
// telescópica exata em Q) — rótulo [numeric-evidence] nos testes que consome os valores.
namespace {

// O nó menciona estruturalmente o símbolo do somatório?
// Leitura a·r^{c·k}: achatada a soma (multi-child sai fora da fatia) e o produto, exatamente UM
// fator potência-do-índice com base livre do index é a razão; os demais fatores formam o
// coeficiente `a`. Falha => nullopt (fora da família). Wrappers triviais ((e)*1, e+0) morrem no
// fold anterior.
// [DEC-36 A2] REINDEXAÇÃO: quando o expoente é c·index, a soma pertence à MESMA família via a
// razão EFETIVA s=r^c (composição pura: o gate DEC-32 continua sendo o mesmo, sobre s).
// `scale` retém o inteiro-estrutural c (=1 para índice puro, comportamento pré-A2 intacto);
// `scale_unproven` marca expoente c·index cujo c NÃO é inteiro-estrutural (fracionário/simbólico)
// => AUSÊNCIA nomeada fail-closed. Por que só inteiro entra: reindexação toca o LATTICE DE
// EXPOENTES e colide com as regras de ramo canônicas da missão — (b^{1/2})² ≠ b para b<0; com c
// inteiro a identidade r^{ck}=(r^c)^k vale SEM ambiguidade de ramo até em base negativa (expoente
// inteiro é bem-definido em ℂ principal), então a redução é exata por construção.
struct GeometricReading {
  Expression coeff;
  Expression ratio;
  long long scale = 1;
  bool scale_unproven = false;
  // [DEC-36 A3] fator linear do índice (k como FATOR do produto): a soma pertence à família
  // ARITMÉTICO-GEOMÉTRICA Σ k·r^k — mesma leitura de razão/expoente de A2, fechado diferente.
  // k² e afins (índice duas vezes ou em base de potência) seguem fora da fatia (nullopt).
  bool poly_factor = false;
};

// Leitura do expoente escalado c·index: aceita APENAS produto (tipo Mul) = index × literais
// racionais com multiplicador INTEIRO-estrutural, ou index × átomo simbólico (c declarado pelo
// chamador não existe => ausência). Fracionário ou simbólico => NonStructural (ausência nomeada):
// sem hypothesis declarável de integralidade na casa, c não-inteiro fica FORA da publicação
// (padrão consolidado fail-closed). Formas OUTRAS (k+1, k·k, k²…) devolvem Plain e permanecem
// exatamente no comportamento pré-A2 (fora-da-família nomeado) — o lote não toca afins.
enum class ScaleRead { Plain, Structural, NonStructural };

// Teto nomeado do eixo c [DEC-36 A2/S2]: padrão de budget da casa (espelho conceitual do
// kSumIndexCap±64 de validated_start) MAS calibrado por medição: o ladder medido para r=½ é
// c=1024→0.2 s, 2048→0.68 s, 4096→3.1 s publicados e travamento >60 s a partir de c≈20 000
// (accumulation linear em rational_power é quadrático em bignum). O espelho estrito ±64 RECUSARIA
// c ∈ (64,2048] que hoje publica em <1 s — regressão de capacidade legítima — logo o teto fica em
// 2048 e tudo ACIMA sai por reject_overflow nomeado em vez de travar (QA mediu c=1e6 > 30 s).
constexpr long long kMaxScaleCap = 2048;

// Leitura de escala: `scale` só é válida quando kind == ScaleRead::Structural.
struct ScaleReadResult {
  ScaleRead kind;
  Rational scale;
};

/**
 * @details Lê um expoente da forma c·index, classificando-o como escala estrutural inteira dentro do teto ±2048.
 * @param expo expoente candidato.
 * @param index símbolo do somatório.
 * @return Structural, Plain ou NonStructural conforme a forma do expoente (com a escala lida
 *   quando Structural).
 */
ScaleReadResult read_scaled_mul_exponent(const Expression& expo, const Expression& index) {
  if (expo.type() != identity_of(AlgebraicNodeType::Mul)) return ScaleReadResult{ScaleRead::Plain, Rational{1}};
  std::vector<Expression> parts;
  canon_flatten(expo, identity_of(AlgebraicNodeType::Mul), parts);
  Rational mult(1);
  bool index_seen = false;
  bool symbolic_coeff = false;
  for (const Expression& part : parts) {
    if (expr_equal(part, index)) {
      if (index_seen) return ScaleReadResult{ScaleRead::Plain, Rational{1}};   // k·k e afins: não é escala, segue intacto
      index_seen = true;
      continue;
    }
    const auto lit = part.try_rational();
    if (!lit) symbolic_coeff = true;             // c simbólico: ausência nomeada
    else mult = canon_rat_mul(mult, *lit);
  }
  if (!index_seen) return ScaleReadResult{ScaleRead::Plain, Rational{1}};
  if (symbolic_coeff) return ScaleReadResult{ScaleRead::NonStructural, Rational{1}};
  if (mult.is_one()) return ScaleReadResult{ScaleRead::Plain, Rational{1}};
  if (!mult.is_integer()) return ScaleReadResult{ScaleRead::NonStructural, Rational{1}};
  // Borde LLONG_MIN [S2]: a comparação ocorre em Q EXATO ANTES de qualquer conversão —
  // LLONG_MIN cabe em fits_long_long, mas -(-2^63) dá UB em rational_power (count negativo)
  // e o ciclo nunca termina. Fora do teto ⇒ trap nomeado, jamais publicação parcial ou trava.
  const Rational bound(kMaxScaleCap);
  if (mult < canon_rat_neg(bound) || bound < mult)
    reject_overflow("series_sum: escala do expoente acima do teto local ±2048");
  return ScaleReadResult{ScaleRead::Structural, mult};
}

/**
 * @details Lê um termo dobrado como forma geométrica a·r^{c·k}, expondo razão, coeficiente, fator polinomial e escala.
 * @param folded_term termo já dobrado.
 * @param index símbolo do somatório.
 * @return Leitura geométrica, ou nullopt quando o termo não é um único produto com razão legível.
 */
std::optional<GeometricReading> read_geometric(const Expression& folded_term,
                                               const Expression& index) {
  std::vector<Expression> summands;
  canon_flatten(folded_term, identity_of(AlgebraicNodeType::Add), summands);
  if (summands.empty()) summands.push_back(folded_term);
  if (summands.size() > 1) return std::nullopt;             // soma de termos: fora da fatia
  std::vector<Expression> factors;
  canon_flatten(summands.front(), identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(summands.front());
  GeometricReading reading{};
  std::vector<Expression> rest;
  bool ratio_seen = false;
  for (const Expression& factor : factors) {
    if (expr_equal(factor, index)) {                     // [DEC-36 A3] peso linear k do somatório
      // k·k e afins defensivos: o fold canônico normalmente já fundiu k*k em k² antes daqui,
      // mas a recusa nomeada fica declarada caso flatten algum dia preserve fatores duplicados.
      if (reading.poly_factor) return std::nullopt;
      reading.poly_factor = true;
      continue;
    }
    const bool is_pow = factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2;
    const bool is_power_of_index = is_pow && expr_equal(ast_arg_at(factor, 1), index);
    ScaleReadResult scaled{ScaleRead::Plain, Rational{1}};
    bool scaled_hit = false;
    if (is_pow && !is_power_of_index && mentions(ast_arg_at(factor, 1), index)) {
      scaled = read_scaled_mul_exponent(ast_arg_at(factor, 1), index);
      if (scaled.kind == ScaleRead::NonStructural) {   // c·index, c não-inteiro: ausência nomeada
        reading.scale_unproven = true;
        return reading;
      }
      scaled_hit = scaled.kind == ScaleRead::Structural;
    }
    if (is_power_of_index || scaled_hit) {
      if (ratio_seen || mentions(ast_arg_at(factor, 0), index)) return std::nullopt;
      reading.ratio = ast_arg_at(factor, 0);
      if (scaled_hit) reading.scale = scaled.scale.numerator().to_long_long();
      ratio_seen = true;
      continue;
    }
    if (mentions(factor, index)) return std::nullopt;  // index fora de expoente único
    rest.push_back(factor);
  }
  if (!ratio_seen) return std::nullopt;                      // termo constante: sem razão legível
  const auto coeff_factors =
      rest.empty() ? std::vector<Expression>{number(1)} : rest;
  reading.coeff = calc_detail::fold_exact(make_mul(coeff_factors));
  return reading;
}

/**
 * @details band_declared: versão única em calc_detail.
 * @return Assumptions produzido pela operação.
 * @note Par de hipóteses que PROVAM |r|<1 (viaja em conditions quando a publicação é simbólica).
 */
Assumptions band_assumptions(const Expression& ratio) {
  return Assumptions{less(ratio, number(1)), greater(ratio, number(-1))};
}

/**
 * @details Potência inteira de racional EXATA (r^L com L>=0; L<0 exige r≠0 — nullopt nomeia a impossibilidade).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Rational> rational_power(const Rational& base, long long exponent) {
  Rational acc(1);
  const std::size_t count = static_cast<std::size_t>(exponent < 0 ? -exponent : exponent);
  const Rational unit(1);
  for (std::size_t i = 0; i < count; ++i)
    acc = canon_rat_mul(acc, base);
  if (exponent >= 0) return acc;
  return canon_rat_div(unit, acc);
}

/**
 * @details Valor fechado a·r^L/(1−r) em ARITMÉTICA RACIONAL EXATA (r decides por cálculo, DEC-32(i)).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note nullopt => denominador 1−r==0 (impossível sob |r|<1; defensivo) ou r^L indefinida.
 */
std::optional<Expression> rational_closed_form(const Rational& a, const Rational& r, long long start) {
  const auto shifted = rational_power(r, start);
  if (!shifted) return std::nullopt;
  const auto numerator = canon_rat_mul(a, *shifted);
  const auto denominator = canon_rat_add(Rational(1), canon_rat_neg(r));
  const auto value = canon_rat_div(numerator, denominator);
  if (!value) return std::nullopt;
  return canon_rat_expr(*value);
}

/**
 * @details Valor fechado ARITMÉTICO-GEOMÉTRICO Σ_{k>=start} a·k·q^k em Q EXATO (séries formais: q^start·(q + start·(1−q))/(1−q)²). nullopt => r^L indefinida ou denominador nulo (defensivo; |q|<1 já garante (1−q)² ≠ 0 antes desta chamada).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> rational_poly_closed_form(const Rational& a, const Rational& q,
                                                    long long start) {
  const auto powered = rational_power(q, start);
  if (!powered) return std::nullopt;
  const Rational one_minus_q = canon_rat_add(Rational(1), canon_rat_neg(q));
  const Rational bracket = canon_rat_add(q, canon_rat_mul(Rational(start), one_minus_q));
  const auto numerator = canon_rat_mul(canon_rat_mul(a, *powered), bracket);
  const auto denominator = canon_rat_mul(one_minus_q, one_minus_q);
  const auto value = canon_rat_div(numerator, denominator);
  if (!value) return std::nullopt;
  return canon_rat_expr(*value);
}

/**
 * @details Valor fechado SIMBÓLICO Σ_{k>=start} a·k·s^k como árvore canônica (só sob hipóteses declaradas).
 * @return Expression produzido pela operação.
 * @note Para start=0 colapsa na identidade clássica s/(1−s)² (derivada da geométrica); start≠0 mantém
 * o bracket completo s+start·(1−s) — nenhum passo algétrico extra é avaliado além do fold.
 */
Expression symbolic_poly_closed_form(const Expression& a, const Expression& s, long long start) {
  const Expression one_minus_s =
      calc_detail::fold_exact(make_add({number(1), make_mul({number(-1), s})}));
  const Expression bracket = start == 0
      ? s
      : calc_detail::fold_exact(make_add({s, make_mul({number(start), one_minus_s})}));
  const Expression numer = start == 0
      ? calc_detail::fold_exact(make_mul({a, s}))
      : calc_detail::fold_exact(make_mul({a, make_pow(s, number(start)), bracket}));
  return calc_detail::fold_exact(make_mul({numer, make_pow(one_minus_s, number(-2))}));
}

/**
 * @details Valor fechado SIMBÓLICO a·r^L/(1−r) como árvore canônica (só sob hipóteses declaradas).
 * @return Expression produzido pela operação.
 */
Expression symbolic_closed_form(const Expression& a, const Expression& r, long long start) {
  const Expression powered =
      start == 0 ? a : calc_detail::fold_exact(make_mul({a, make_pow(r, number(start))}));
  const Expression denominator =
      calc_detail::fold_exact(make_add({number(1), make_mul({number(-1), r})}));
  return calc_detail::fold_exact(make_mul({powered, make_pow(denominator, number(-1))}));
}

/**
 * @details Recusa nomeada com o canal preenchido: value nulo SEMPRE (divergente nunca vira número).
 * @return SeriesSumOutcome produzido pela operação.
 */
SeriesSumOutcome named_refusal(SeriesSumStatus status, FailureKind failure) {
  SeriesSumOutcome outcome;
  outcome.status = status;
  outcome.failure = failure;
  return outcome;
}

constexpr long long kSumIndexCap = 64;   // teto local do índice inicial (espelho de kMaxOrder)

/**
 * @details Valida um limite inicial de somatório como inteiro dentro do teto local ±64.
 * @param lower limite inicial candidato.
 * @return Valor inteiro validado, ou nullopt fora do teto/não-inteiro.
 */
std::optional<long long> validated_start(const Expression& lower) {
  const auto value = int_literal(lower);
  if (!value) return std::nullopt;
  if (*value < -kSumIndexCap || *value > kSumIndexCap) return std::nullopt;
  return *value;
}

/**
 * @details Caminho RACIONAL (DEC-32(i)): a e r LITERAIS decidem por aritmética exata — |r|<1 publica a/(1−r) com conditions VAZIAS-provadas; |r|>=1 (bordas ±1 inclusas) é RefusedDivergent sempre.
 * @return SeriesSumOutcome produzido pela operação.
 * @note Coeficiente simbólico NÃO entra aqui: DEC-32(ii) exige hypothesis para átomo livre em ANY parte
 * do termo — esse caso desce para symbolic_path mesmo com razão racional convergente.
 */
SeriesSumOutcome rational_path(const Rational& a, const Rational& r, long long start,
                               bool poly) {
  const Rational magnitude = r.is_negative() ? canon_rat_neg(r) : r;
  if (!(magnitude < Rational(1)))
    return named_refusal(SeriesSumStatus::RefusedDivergent, FailureKind::NotSupported);
  const auto closed = poly ? rational_poly_closed_form(a, r, start)
                           : rational_closed_form(a, r, start);
  if (!closed) return named_refusal(SeriesSumStatus::RefusedOutOfFamily, FailureKind::InvalidArgument);
  SeriesSumOutcome outcome;
  outcome.value = *closed;
  outcome.status = SeriesSumStatus::ConvergedConditional;
  outcome.failure = FailureKind::None;
  return outcome;
}

/**
 * @details Caminho SIMBÓLICO (DEC-32(ii)): publica a/(1−r) SOMENTE com o par |r|<1 declarado; sem ele, AUSÊNCIA nomeada (value nulo + NotProven, E-01) — jamais valor silencioso.
 * @return SeriesSumOutcome produzido pela operação.
 */
SeriesSumOutcome symbolic_path(const Expression& a, const Expression& r, long long start,
                               const Assumptions& hypotheses, bool poly) {
  if (!calc_detail::band_declared(r, hypotheses))
    return named_refusal(SeriesSumStatus::ConvergedConditional, FailureKind::NotProven);
  SeriesSumOutcome outcome;
  outcome.value = poly ? symbolic_poly_closed_form(a, r, start)
                       : symbolic_closed_form(a, r, start);
  outcome.status = SeriesSumStatus::ConvergedConditional;
  outcome.failure = FailureKind::None;
  outcome.conditions = band_assumptions(r);
  return outcome;
}

/**
 * @details Gate DEC-32 aplicado a UM termo a·r^{c·k} já lido estruturalmente: mesma máquina que o caminho de termo único e cada parte do split [DEC-36 A1] enfrenta — nenhuma parte tem gate mais frouxo.
 * @return SeriesSumOutcome produzido pela operação.
 * @note [DEC-36 A2]: com c≠1 a razão EFETIVA s=r^c entra nos MESMOS gates DEC-32 — racionais decidem
 * |s|<1 por aritmética exata (DEC-32(i)); simbólicos exigem a band DECLARADA sobre s PRÓPRIA
 * (nada é inferido de bands sobre r: inferência é vedada pela política da casa — "só o declarado
 * pelo chamador viaja"). c não-inteiro-estrutural ⇒ AUSÊNCIA nomeada (ConvergedConditional+
 * NotProven, value nulo, E-01): mesmo canal da hipótese insuficiente de DEC-32(ii).
 */
SeriesSumOutcome classify_reading(const GeometricReading& reading, long long start,
                                  const Assumptions& hypotheses) {
  if (reading.scale_unproven)
    return named_refusal(SeriesSumStatus::ConvergedConditional, FailureKind::NotProven);
  const auto ratio = reading.ratio.try_rational();
  const auto coeff = reading.coeff.try_rational();
  if (ratio && coeff) {
    const auto effective = rational_power(*ratio, reading.scale);   // scale=1: identidade
    // r^c indefinida (0^{-k}) OU 0⁰ em k=lower<=0: fora da fatia por construção (mapeamento no header).
    if (!effective || (effective->is_zero() && start <= 0))
      return named_refusal(SeriesSumStatus::RefusedOutOfFamily, FailureKind::InvalidArgument);
    return rational_path(*coeff, *effective, start, reading.poly_factor);
  }
  const Expression effective_ratio = reading.scale == 1
      ? reading.ratio
      : calc_detail::fold_exact(make_pow(reading.ratio, number(reading.scale)));
  return symbolic_path(reading.coeff, effective_ratio, start, hypotheses, reading.poly_factor);
}

/**
 * @details Condições MESCLAM no canal existente ([DEC-36 A1]): acrescenta hipóteses ainda ausentes (dedup estructural via expr_equal); nada é inferido, só o declarado pelo chamador viaja.
 * @return Assumptions produzido pela operação.
 */
Assumptions merge_condition(Assumptions merged, const Assumptions& extra) {
  for (const Assumption& item : extra.items()) {
    bool present = false;
    for (const Assumption& known : merged.items())
      if (known.kind == item.kind && expr_equal(known.subject, item.subject) &&
          expr_equal(known.lhs, item.lhs) && expr_equal(known.rhs, item.rhs))
        present = true;
    if (!present) merged = merged.with(item);
  }
  return merged;
}

/**
 * @details Publicação puramente racional do split: cada parte foi PROVADA por aritmética exata, logo as conditions seguem VAZIAS-provadas (mesma política de rational_path).
 * @return SeriesSumOutcome produzido pela operação.
 */
SeriesSumOutcome rational_outcome(const Rational& value) {
  SeriesSumOutcome outcome;
  outcome.value = canon_rat_expr(value);
  outcome.status = SeriesSumStatus::ConvergedConditional;
  outcome.failure = FailureKind::None;
  return outcome;
}

// Acumulador do split: soma racional exata + partes simbólicas + condições mescladas.
struct SplitAccumulator {
  Rational total;   // default 0: acumulador exato
  Assumptions merged;
  std::vector<Expression> parts;
  bool symbolic = false;
};

// Destino de uma parte dentro do split: Published (convergida), Unproven (ausência propaga ao
// todo), Blocked (divergente ⇒ recusa nomeada DO TODO — cancelamento entre partes nunca é
// calculado: σ(aₙ)+σ(bₙ) com uma parte divergente pode convergir classicamente e isso exigiria
// machinery de prova que não existe aqui; classe vedada de "resposta plausível sem prova").
enum class PartFate { Published, Unproven, Blocked };

// Resultado de absorver uma parte: destino + acumulador ATUALIZADO (retornado por valor).
struct AbsorbResult {
  PartFate fate;
  SplitAccumulator accumulator;
};

/**
 * @details Absorve uma parte de soma dividida no acumulador, somando racionais exatos e coletando partes simbólicas com condições mescladas.
 * @param part resultado de uma parte.
 * @param acc acumulador do split (consumido por valor; o atualizado volta no resultado).
 * @return Published, Unproven ou Blocked quando a parte é divergente, com o acumulador atualizado.
 */
AbsorbResult absorb_part(const SeriesSumOutcome& part, SplitAccumulator acc) {
  if (part.status == SeriesSumStatus::RefusedDivergent)
    return AbsorbResult{PartFate::Blocked, std::move(acc)};
  if (part.value.is_null()) return AbsorbResult{PartFate::Unproven, std::move(acc)};
  if (const auto rational_part = part.value.try_rational()) {
    acc.total = canon_rat_add(acc.total, *rational_part);
    return AbsorbResult{PartFate::Published, std::move(acc)};
  }
  acc.symbolic = true;
  acc.parts.push_back(part.value);
  acc.merged = merge_condition(std::move(acc.merged), part.conditions);
  return AbsorbResult{PartFate::Published, std::move(acc)};
}

/**
 * @details Publicação mista (≥1 parte simbólica): árvore-soma com a constante racional EXATA fundida pela camada canônica + as condições das partes simbólicas mescladas (parte racional prova nada).
 * @return SeriesSumOutcome produzido pela operação.
 * @note [CONSTREF] total/merged por const& (só são lidos; merged é copiado uma única vez na atribuição).
 * parts PERMANECE por valor: o corpo o MUTA (insert no início) — sink deliberado.
 */
SeriesSumOutcome split_published(const Rational& total, std::vector<Expression> parts,
                                 const Assumptions& merged) {
  parts.insert(parts.begin(), canon_rat_expr(total));
  SeriesSumOutcome outcome;
  outcome.value = calc_detail::fold_exact(make_add(parts));
  outcome.status = SeriesSumStatus::ConvergedConditional;
  outcome.failure = FailureKind::None;
  outcome.conditions = merged;
  return outcome;
}

/**
 * @details [DEC-36 A1] SPLIT-LINEARIDADE em Σ(aₙ+bₙ+…): só publica quando TODAS as partes passam os gates DEC-32 — racionais somam por aritmética exata (conditions vazias-provadas); partes simbólicas viajam como árvore com conditions MESCLADAS.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Composição pura: cada somando enfrenta exatamente read_geometric+classify_reading do caminho de termo único (o fold anterior já achatou o Add).
 * QUALQUER parte divergente ⇒ RefusedDivergent do todo; qualquer parte não-provada ⇒ AUSÊNCIA do
 * todo; parte fora-da-família contamina o todo (fail-closed consolidado pela própria série).
 */
std::optional<SeriesSumOutcome> geometric_add_split(const Expression& folded, const Expression& index,
                                                long long start, const Assumptions& hypotheses) {
  std::vector<Expression> summands;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Add), summands);
  if (summands.size() < 2) return std::nullopt;   // caso único: caminho existente segue intacto
  SplitAccumulator acc;
  bool unproven = false;
  for (const Expression& summand : summands) {
    const auto reading = read_geometric(summand, index);
    if (!reading)
      return named_refusal(SeriesSumStatus::RefusedOutOfFamily, FailureKind::NotSupported);
    const SeriesSumOutcome part = classify_reading(*reading, start, hypotheses);
    // Parte fora-da-família (ex.: 0⁰ em base inferior ≤0) contamina o todo com o MESMO motivo
    // nomeado do caminho de termo único — consistência de canal entre os dois caminhos.
    if (part.status == SeriesSumStatus::RefusedOutOfFamily) return part;
    const AbsorbResult absorbed = absorb_part(part, std::move(acc));
    acc = std::move(absorbed.accumulator);
    switch (absorbed.fate) {
      case PartFate::Blocked:
        return named_refusal(SeriesSumStatus::RefusedDivergent, FailureKind::NotSupported);
      case PartFate::Unproven:
        unproven = true;   // continua varrendo: divergência domina a ausência em qualquer posição
        break;
      case PartFate::Published:
        break;
    }
  }
  if (unproven)
    return named_refusal(SeriesSumStatus::ConvergedConditional, FailureKind::NotProven);  // E-01
  if (!acc.symbolic) return rational_outcome(acc.total);
  return split_published(acc.total, acc.parts, acc.merged);
}

}  // namespace

SeriesSumOutcome series_sum(const Expression& term, const Expression& index,
                            const Expression& lower, const Assumptions& hypotheses) {
  if (index.is_null() || index.type() != identity_of(AtomicNodeType::Symbol))
    return named_refusal(SeriesSumStatus::RefusedOutOfFamily, FailureKind::InvalidArgument);
  const auto start = validated_start(lower.is_null() ? number(0) : lower);
  if (!start)
    return named_refusal(SeriesSumStatus::RefusedOutOfFamily, FailureKind::InvalidArgument);
  const Expression folded = calc_detail::fold_exact(term);   // wrappers triviais ((e)*1, e+0) morrem aqui
  if (const auto zero = folded.try_rational(); zero && zero->is_zero()) {
    // TODOS os termos são identicamente nulos: Σ 0 = 0 convergido não importa a razão (prova direta).
    SeriesSumOutcome outcome;
    outcome.value = number(0);
    outcome.status = SeriesSumStatus::ConvergedConditional;
    outcome.failure = FailureKind::None;
    return outcome;
  }
  // [DEC-36 A1] split-linearidade: o fold acima já achatou o Add; soma de somandos só publica se
  // CADA parte passa os mesmos gates DEC-32 do termo único (composição pura, zero API nova).
  if (const auto split = geometric_add_split(folded, index, *start, hypotheses)) return *split;
  const auto reading = read_geometric(folded, index);
  if (!reading)
    return named_refusal(SeriesSumStatus::RefusedOutOfFamily, FailureKind::NotSupported);
  TRACE_STEP("series/sum", term, Expression(),
             "fatia GEOMETRICA: leitor estrutural a*r^k; divergente/recusa nunca publicam numero");
  return classify_reading(*reading, *start, hypotheses);
}

}  // namespace symmath