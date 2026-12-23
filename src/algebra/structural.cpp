// Operacoes estruturais: extracao de partes REAL (contrato escrito em core/index.hpp) e
// substituicao profunda REAL via Replacement. numerator/denominator ganham EXTRACAO REAL de
// fracao (T01/F3b): canon unico (internal/poly_canon + algebra/simplify_detail), denominador
// reduzido por gcd quando ha UM atom compartilhado; fora do dominio racional -> NULL explicito
// (politica registrada em docs/TODO.md §BUG F3c). n_evaluate agora e
// REAL (T02/COR-03): politicizacao numerica documentada no anonymous namespace abaixo.
#include "internal/ast_args.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/algebra/simplify.hpp"

#include "algebra/simplify_detail.hpp"

#include "internal/node_build.hpp"
#include "internal/nonzero_canon.hpp"   // detail::nonzero_item (versão única)
#include "internal/poly_canon.hpp"

#include <cmath>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace symmath {

namespace {

// Span inclusivo: a > b eh selecao VAZIA (nao erro); limites fora do alvo sao Error.
Result<Expression> span_part(const std::vector<Expression>& parts, const Index& index) {
  const long long size = static_cast<long long>(parts.size());
  if (index.start > index.stop) return list({});
  if (index.start < 1 || index.stop > size)
    return Error{FailureKind::InvalidArgument, "part: span fora de alcance"};
  return list(std::vector<Expression>(parts.begin() + index.start - 1,
                                      parts.begin() + index.stop));
}

Result<Expression> select_part(const Expression& expression, const Index& index) {
  const auto parts = expression.args();
  const long long size = static_cast<long long>(parts.size());
  switch (index.kind) {
    case IndexKind::Position:
      if (index.start < 1 || index.start > size)
        return Error{FailureKind::InvalidArgument, "part: posicao fora de alcance"};
      return parts[static_cast<std::size_t>(index.start - 1)];
    case IndexKind::FromEnd:
      if (index.start < 1 || index.start > size)
        return Error{FailureKind::InvalidArgument, "part: posicao a partir do fim fora de alcance"};
      return parts[static_cast<std::size_t>(size - index.start)];
    case IndexKind::All:
      if (parts.empty())
        return Error{FailureKind::NotSupported, "part All: raiz atomica sem partes"};
      return list(parts);
    case IndexKind::Span:
      return span_part(parts, index);
  }
  return Error{FailureKind::NotSupported, "part: especie de indice desconhecida"};
}

// Substituicao profunda SEM avaliacao: no igual a algum `from` vira `to`; nos restantes
// sao reconstruidos com os filhos trocados, preservando payloads do no (fn_identity,
// extended_kind, numeric_payload). Reescrita tambem nao desce dentro de um no que casou.
Expression replace_children(const Expression& expression,
                            const std::vector<Replacement>& replacements);

Expression replace_deep(const Expression& expression,
                        const std::vector<Replacement>& replacements) {
  if (expression.is_null()) return expression;
  for (const Replacement& replacement : replacements)
    if (expr_equal(expression, replacement.from)) return replacement.to;
  return replace_children(expression, replacements);
}

Expression replace_children(const Expression& expression,
                            const std::vector<Replacement>& replacements) {
  if (ast_arg_count(expression) == 0) return expression;
  std::vector<Expression> rebuilt;
  bool changed = false;
  rebuilt.reserve(ast_arg_count(expression));
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const Expression child = ast_arg_at(expression, i);
    const Expression fresh = replace_deep(child, replacements);
    changed = changed || !(fresh == child);
    rebuilt.push_back(std::move(fresh));
  }
  if (!changed) return expression;
  // Reconstrução via o helper compartilhado (node_build): payload escalar por cópia do Node.
  return Expression(rebuild_node(expression, rebuilt, "substitute"));
}

// --- [DEC-05 fase 1 / COR-05] Receptáculo de GuardedExpression --------------------
// A condição viaja JUNTO da forma: cada hypothesis passa pelo MESMO reemplazo; se um
// Nonzero colapsa a Nonzero(0), o ponto foi vetado pelo dominio -> ausencia explicita.

constexpr std::size_t kCollapseBudget = 4096;

Assumption push_assumption(const Assumption& item, const std::vector<Replacement>& replacements) {
  Assumption out = item;
  if (!out.subject.is_null()) out.subject = replace_deep(out.subject, replacements);
  if (!out.lhs.is_null()) out.lhs = replace_deep(out.lhs, replacements);
  if (!out.rhs.is_null()) out.rhs = replace_deep(out.rhs, replacements);
  return out;
}

// Nonzero colapsa cuando el sujeto sustituido es CERO canónico (p.ej. x=1 bajo
// Nonzero(x-1)): el punto cae DENTRO del dominio vetado -> ausencia honesta. La prueba
// usa el canon compartido; fuera del dominio canónico no se afirma colapso (ausencia
// de prueba != colapso).
bool condition_collapsed(const Assumption& mapped) {
  if (mapped.kind != PredicateKind::Nonzero || mapped.subject.is_null()) return false;
  CanonBudget budget{kCollapseBudget};
  const auto poly = canon_polynomial(mapped.subject, Assumptions(), budget);
  if (!poly) return false;
  return canon_is_zero(*poly);
}

std::optional<Assumptions> pushed_conditions(const Assumptions& conditions,
                                             const std::vector<Replacement>& replacements) {
  Assumptions out;
  for (const Assumption& item : conditions.items()) {
    const Assumption mapped = push_assumption(item, replacements);
    if (condition_collapsed(mapped)) return std::nullopt;   // ponto vetado pelo dominio
    if (item.kind != PredicateKind::Nonzero || !out.has_nonzero(mapped.subject))
      out = out.with(mapped);
  }
  return out;
}

// nonzero_item: versão única em internal/nonzero_canon.hpp (detail::nonzero_item).

// Denominadores NOVOS introduzidos pela substituicao (x -> 1/y obriga y != 0) sao registrados.
Assumptions cover_result_denominators(const Assumptions& conditions, const Expression& result) {
  std::vector<Expression> denominators;
  algebra_detail::collect_denominators(result, denominators);
  Assumptions out = conditions;
  for (const Expression& denominator : denominators)
    if (!out.has_nonzero(denominator) && !out.has_positive(denominator))
      out = out.with(detail::nonzero_item(denominator));
  return out;
}

std::optional<GuardedExpression> substitute_guarded(const GuardedExpression& guarded,
                                                    const std::vector<Replacement>& replacements) {
  if (guarded.expression.is_null()) return std::nullopt;   // malformado: ausencia honesta
  const auto conditions = pushed_conditions(guarded.conditions, replacements);
  if (!conditions) return std::nullopt;                    // substituicao cai no dominio vetado
  const Expression fresh = replace_deep(guarded.expression, replacements);
  return GuardedExpression{fresh, cover_result_denominators(*conditions, fresh)};
}

}  // namespace

namespace {

constexpr std::size_t kCanonBudget = 4096;

// Aplicacao Fn na arvore torna a expressao nao-racional (transcendental como no P05
// sin(x)+x de polynomial.cpp); mesmo que o canon a trate como atomo, para EXTRAÇÃO de
// fracao a resposta honesta e ausencia — nunca palpite sobre a forma de sin/cos/gamma.
bool has_fn_node(const Expression& expression) {
  if (expression.type() == NodeType::Fn) return true;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    if (has_fn_node(ast_arg_at(expression, i))) return true;
  return false;
}

// Extracao REAL de fracao via o normalizador UNICO (rf_from_expr/rf_reduce/render_poly).
// Convencao deterministica documentada em docs/API.md / TODO T01: num/den sao CanonPoly
// canonicos; o par passa por rf_reduce (cancelamento exato pelo gcd monico quando ha UM
// atom compartilhado — (x^2-4)/(x-2) canoniza para x+2 com denominator 1; fracao que
// sobrevive, ex. (x+y)/(x+z), devolve os FATORES reais). Fora do dominio rational
// (null, nos Fn, lista, piecewise...) -> nullopt; o chamador devolve NULL explicito.
std::optional<std::pair<Expression, Expression>> split_fraction(const Expression& expression) {
  if (expression.is_null() || has_fn_node(expression)) return std::nullopt;
  CanonBudget budget{kCanonBudget};
  auto fn = algebra_detail::rf_from_expr(expression, Assumptions{}, budget);
  if (!fn) return std::nullopt;
  fn = algebra_detail::rf_reduce(*fn, budget);
  CanonBudget atom_budget{kCanonBudget};
  auto atoms = algebra_detail::collect_atoms(expression, atom_budget);
  // Zero/constante nao tem atomos; mapa vazio basta (render_poly recusa Chaves arvoresicas
  // nao registradas -> ausencia honesta, nunca segunda verdade sobre a forma).
  const algebra_detail::AtomMap registry = atoms ? *atoms : algebra_detail::AtomMap{};
  auto num = algebra_detail::render_poly(fn->num, registry);
  auto den = algebra_detail::render_poly(fn->den, registry);
  if (!num || !den) return std::nullopt;
  return std::make_pair(*num, *den);
}

}  // namespace

Expression numerator(const Expression& expression) {
  const auto parts = split_fraction(expression);
  return parts ? parts->first : Expression();
}

Expression denominator(const Expression& expression) {
  const auto parts = split_fraction(expression);
  return parts ? parts->second : Expression();
}

Result<Expression> part(const Expression& expression, const Index& index) {
  return select_part(expression, index);
}

Result<Expression> first(const Expression& expression) { return part(expression, position(1)); }

Result<Expression> last(const Expression& expression) {
  return part(expression, from_end(1));
}

Result<Expression> part_path(const Expression& expression, std::initializer_list<Index> indices) {
  Expression current = expression;
  for (const Index& index : indices) {
    const auto next = part(current, index);
    if (!ok(next)) return error_of(next);   // propaga o Error do passo — nunca descarta
    current = value_of(next);
  }
  return current;
}

long long length(const Expression& e) { return static_cast<long long>(ast_arg_count(e)); }

Expression substitute(const Expression& expression,
                      const std::initializer_list<Replacement>& replacements) {
  return replace_deep(expression, std::vector<Replacement>(replacements));
}

// Sobrecarga vetorial: SolutionSet::solutions é vector<vector<Replacement>>; esta é a ponte
// direta anunciada no header de solve.hpp (gr-X03 da auditoria cross-domain).
Expression substitute(const Expression& expression, const std::vector<Replacement>& replacements) {
  return replace_deep(expression, replacements);
}

Expression substitute(const Expression& expression, const Expression& from,
                      const Expression& to) {
  return substitute(expression, {Replacement{from, to}});
}

// evaluate_at_replacements: um valor por Replacement, na ordem. Ausência de
// substitute é preservada POSICIONALMENTE (entrada nula no vetor) — quem chama
// decide a recusa; aqui nada é pulado, fundido ou lançado.
std::vector<Expression> evaluate_at_replacements(
    const Expression& target, const std::vector<Replacement>& replacements,
    bool simplify_results) {
  std::vector<Expression> values;
  values.reserve(replacements.size());
  for (const Replacement& replacement : replacements) {
    const Expression sub = substitute(target, std::vector<Replacement>{replacement});
    if (sub.is_null()) {
      values.push_back(Expression());
      continue;
    }
    if (!simplify_results) {
      values.push_back(sub);
      continue;
    }
    const Expression simp = simplify(sub);
    values.push_back(simp.is_null() ? sub : simp);
  }
  return values;
}

// Portas guardadas [DEC-05/COR-05]: ausencia explicita = GuardedExpression{nulo, vazio}.
GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::initializer_list<Replacement>& replacements) {
  const auto result = substitute_guarded(guarded, std::vector<Replacement>(replacements));
  return result ? *result : GuardedExpression{};
}

GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::vector<Replacement>& replacements) {
  const auto result = substitute_guarded(guarded, replacements);
  return result ? *result : GuardedExpression{};
}

GuardedExpression substitute(const GuardedExpression& guarded, const Expression& from,
                             const Expression& to) {
  return substitute(guarded, {Replacement{from, to}});
}

// ---------------------------------------------------------------------------
// T02/COR-03 — POLITICIZAÇÃO NUMÉRICA de n_evaluate (decisão registrada aqui).
//
// O que conta como "literal puro": árvore SEM nenhum átomo Symbol. Qualquer símbolo livre
// curto-circuta para identidade — nunca se inventa valor para o que é simbólico (pins:
// tests/api_shape_test.cpp, tests/usage_scenarios_test.cpp, trig_structural pinam isso).
// Descemos SOMENTE por Add/Mul/Pow/Fn/Complex; formas opacas (Hold, Inactive, Piecewise,
// Lambda, Apply, Derivative, RootOf, List, Extended, funções custom) NUNCA são atravessadas,
// mesmo puras — avaliação não abre involucros de segurança/inércia.
//
// Inteiros/racionais avaliam EXATAMENTE (+,-,*,potência inteira, divisão com denominador
// não-nulo) via canon_rat_* de internal/poly_canon: NUNCA passa por double. Constantes pi/e/i
// são folhas sem valor conhecido no núcleo: permanecem intactas dentro da árvore reconstruída.
//
// Como um valor aproximado é representado: ÚNICO caminho é o nó explícito approximate()
// (ilha opt-in D29). Quando uma operação exige ponto flutuante — função transcendental sobre
// literal, potência fracionária de base positiva, mistura com Numeric já na AST — devolvemos
// approximate(Numeric); JAMAIS fabricamos um Rational falso a partir de um double. A escolha
// conservadora (aproximar só quando unavoidable, com nó de tipo distinto) preserva a fronteira
// exato/aproximado que numeric_value.hpp existe para proteger.
//
// Ausência honesta: pedido malformado (divisão por zero, log(x<=0), arcsin(|x|>1), resultado
// NaN/Inf, expoente gigante fora do teto) devolve Expression() NO MÁXIMO NÍVEL — nunca exceção.
// Subelementos apenas "não dobráveis" (pi, gamma(3), 0^0, exponencial enorme) ficam intactos.
// Gaps adiados e documentados nos testes: aritmética complexa entre dois Complex, Gamma/Erf,
// 0^0, racionais além de long long não sobem para double, derivada/integral numéricas vivem
// no módulo numeric (fora daqui).
// ---------------------------------------------------------------------------

namespace {

// Visão double defensiva: Numeric direto; Rational somente quando num e den cabem em
// long long (fits_long_long evita o LANÇA de to_long_long fora do intervalo).
struct DoubleView { bool ok = false; double value = 0.0; };

DoubleView rational_to_double(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) return {};
  const double num = static_cast<double>(value.numerator().to_long_long());
  const double den = static_cast<double>(value.denominator().to_long_long());
  return {true, num / den};
}

DoubleView as_double(const Expression& value) {
  if (value.type() == NodeType::Numeric) return {true, value.numeric_payload()};
  const auto rat = value.try_rational();
  return rat ? rational_to_double(*rat) : DoubleView{};
}

// Símbolo livre em qualquer profundidade torna a árvore NÃO pura (identidade garantida).
// Um passo de acumulação soma/produto; false = "não dobra" (operandos não-numéricos ou
// racional grande demais para double).
bool linear_step(bool is_add, bool& approx_mode, Rational& exact_acc,
                 double& approx_acc, const Expression& child) {
  if (!approx_mode && child.type() == NodeType::Numeric) {
    const DoubleView promoted = rational_to_double(exact_acc);
    if (!promoted.ok) return false;
    approx_acc = is_add ? approx_acc + promoted.value : approx_acc * promoted.value;
    approx_mode = true;
  }
  if (child.type() == NodeType::Numeric) {
    const double v = child.numeric_payload();
    approx_acc = is_add ? approx_acc + v : approx_acc * v;
    return true;
  }
  const auto rat = child.try_rational();
  if (!rat) return false;
  if (approx_mode) {
    const DoubleView view = rational_to_double(*rat);
    if (!view.ok) return false;
    approx_acc = is_add ? approx_acc + view.value : approx_acc * view.value;
    return true;
  }
  exact_acc = is_add ? canon_rat_add(exact_acc, *rat) : canon_rat_mul(exact_acc, *rat);
  return true;
}

// Soma/produto de filhos JÁ avaliados. nullopt = "não dobra"; Expression vazia engatada =
// "poison" (overflow do double) -> ausência no topo. Regra de promoção: o primeiro Numeric
// promotes TODA a parcela exata acumulada para double (parcela exata nunca é descartada).
std::optional<Expression> fold_linear(bool is_add, const std::vector<Expression>& children) {
  if (children.empty()) return std::nullopt;
  Rational exact_acc{};                 // neutro aditivo/multiplicativo (0 / 1)
  if (!is_add) exact_acc = Rational{Integer{1}};
  double approx_acc = is_add ? 0.0 : 1.0;
  bool approx_mode = false;
  for (const Expression& child : children)
    if (!linear_step(is_add, approx_mode, exact_acc, approx_acc, child)) return std::nullopt;
  if (!approx_mode) return canon_rat_expr(exact_acc);
  if (!std::isfinite(approx_acc)) return Expression();   // overflow IEEE -> ausência
  return approximate(Numeric{approx_acc});
}

// Potência EXATA de base racional por expoente INTEIRO. nullopt = leave intact
// (expoente 0 — decisão 0^0 adiada — ou magnitude acima do teto, para não estourar custo).
std::optional<Expression> fold_rat_int_pow(const Rational& base, const Rational& expo) {
  const Integer& magnitude = expo.numerator().abs();
  if (expo.is_zero() || magnitude.bit_length() > 13) return std::nullopt;  // |n| <= 8191
  const unsigned exp = static_cast<unsigned>(magnitude.to_long_long());
  const Integer num = base.numerator().pow(exp);
  const Integer den = base.denominator().pow(exp);
  if (expo.is_negative()) {
    if (base.is_zero()) return Expression();               // divisão por zero -> ausência
    return canon_rat_expr(Rational{den, num});             // (n/d)^-m = d^m/n^m
  }
  return canon_rat_expr(Rational{num, den});
}

// Pow pós-avaliação. Base racional + expoente inteiro => caminho exato acima; senão a ilha
// double assume (transcendental/fracionária), exigindo domínio real e resultado finito.
std::optional<Expression> fold_pow(const Expression& base, const Expression& expo) {
  const auto integral = expo.try_rational();
  if (base.type() == NodeType::Rational && integral && integral->is_integer())
    return fold_rat_int_pow(base.rational_value(), *integral);
  const DoubleView b = as_double(base);
  const DoubleView x = as_double(expo);
  if (!b.ok || !x.ok) return std::nullopt;
  if (b.value == 0.0 && x.value == 0.0) return std::nullopt;   // 0^0 segue a política exata
  const double result = std::pow(b.value, x.value);
  if (!std::isfinite(result)) return Expression();        // NaN/Inf -> ausência honesta
  return approximate(Numeric{result});
}

// Sign/Abs/Floor sobre racional: EXATOS (nenhum double entra; Floor usa comparação
// racional, robusto ao sinal normalizado do denominador).
std::optional<Expression> fold_fn_exact(FnKind kind, const Expression& arg) {
  const auto rat = arg.try_rational();
  if (!rat) return std::nullopt;
  switch (kind) {
    case FnKind::Sign: return number(rat->sign());
    case FnKind::Abs:
      return canon_rat_expr(rat->is_negative() ? canon_rat_neg(*rat) : *rat);
    case FnKind::Floor: {
      // Truncamento só erra para NEGATIVOS: trunc(-3.5) = -3 mas floor = -4. Para positivos
      // trunc já é piso, então o ajuste só desce (nunca sobe).
      const Integer quotient = rat->numerator() / rat->denominator();   // truncado
      Rational floored{quotient};
      if (floored > *rat) floored = canon_rat_add(floored, Rational{Integer{-1}});
      return canon_rat_expr(floored);
    }
    default: return std::nullopt;
  }
}

// Transcendentes sobre literal totalmente avaliado: domínio real verificado ANTES do cálculo;
// violação (log(<=0), |arg|>1 em arco-seno/cosseno) ou resultado não-finito -> ausência.
std::optional<Expression> fold_fn_trans(FnKind kind, const Expression& arg) {
  const DoubleView v = as_double(arg);
  if (!v.ok) return std::nullopt;
  if (kind == FnKind::Log && v.value <= 0.0) return Expression();
  const double magnitude = std::fabs(v.value);
  if ((kind == FnKind::ArcSin || kind == FnKind::ArcCos) && magnitude > 1.0)
    return Expression();
  double result = 0.0;
  switch (kind) {
    case FnKind::Sin: result = std::sin(v.value); break;
    case FnKind::Cos: result = std::cos(v.value); break;
    case FnKind::Tan: result = std::tan(v.value); break;
    case FnKind::ArcSin: result = std::asin(v.value); break;
    case FnKind::ArcCos: result = std::acos(v.value); break;
    case FnKind::ArcTan: result = std::atan(v.value); break;
    case FnKind::Sinh: result = std::sinh(v.value); break;
    case FnKind::Cosh: result = std::cosh(v.value); break;
    case FnKind::Tanh: result = std::tanh(v.value); break;
    case FnKind::Exp: result = std::exp(v.value); break;
    case FnKind::Log: result = std::log(v.value); break;
    case FnKind::Gamma: result = std::tgamma(v.value); break;  // polo em inteiros <= 0 -> inf -> ausencia
    case FnKind::Erf: result = std::erf(v.value); break;
    case FnKind::Si: {
      // Si(x) por série de Taylor: Σ (−1)^k x^{2k+1}/((2k+1)(2k+1)!), recorrência de termos;
      // teto de 80 termos com critério de convergência (termo < 1e-14·(1+|soma|)).
      double term = v.value;
      result = term;
      bool converged = false;
      for (int k = 0; k < 80; ++k) {
        term = -term * (v.value * v.value) / ((2.0 * k + 2.0) * (2.0 * k + 3.0));
        result += term;
        if (std::fabs(term) < 1e-14 * (1.0 + std::fabs(result))) { converged = true; break; }
      }
      if (!converged) return Expression();
      break;
    }
    case FnKind::Floor: result = std::floor(v.value); break;
    case FnKind::Sign:
      result = v.value > 0.0 ? 1.0 : v.value < 0.0 ? -1.0 : 0.0;
      break;
    default: return std::nullopt;   // relacionais/BigO/PolyGamma: GAP adiado (documentado)
  }
  if (!std::isfinite(result)) return Expression();
  return approximate(Numeric{result});
}

// Filhos avaliados bottom-up. false + null child = poison propagado para o topo.
Expression eval_numeric_node(const Expression& expression);

bool eval_children(const Expression& source, std::vector<Expression>& children,
                   bool* changed) {
  *changed = false;
  for (std::size_t i = 0; i < ast_arg_count(source); ++i) {
    const Expression child = ast_arg_at(source, i);
    const Expression evaluated = eval_numeric_node(child);
    if (evaluated.is_null()) return false;
    *changed = *changed || !(evaluated == child);
    children.push_back(evaluated);
  }
  return true;
}

Expression eval_add_or_mul(const Expression& source) {
  std::vector<Expression> children;
  bool changed = false;
  if (!eval_children(source, children, &changed)) return Expression();
  if (auto folded = fold_linear(source.type() == NodeType::Add, children)) return *folded;
  return changed ? Expression(rebuild_node(source, children, "n_evaluate")) : source;
}

Expression eval_pow_node(const Expression& source) {
  std::vector<Expression> children;
  bool changed = false;
  if (!eval_children(source, children, &changed)) return Expression();
  if (children.size() == 2) {
    if (auto folded = fold_pow(children[0], children[1])) return *folded;
  }
  return changed ? Expression(rebuild_node(source, children, "n_evaluate")) : source;
}

Expression eval_fn_node(const Expression& source) {
  std::vector<Expression> children;
  bool changed = false;
  if (!eval_children(source, children, &changed)) return Expression();
  const auto kind = source.try_fn_kind();
  /* [NODE-UNION] identity só existe em nó Fn: o portão por tipo agora é OBRIGATÓRIO (antes a
   * leitura sem guarda tocava bytes alheios na união). Semântica preservada: kind presente
   * implica Fn; fora disso "builtin" é falso e a condição abaixo nem chega em *kind. */
  const bool builtin = kind.has_value() && source.node()->fn_payload.identity.empty();   // fn custom: forma opaca
  if (kind && children.size() == 1 && builtin && *kind != FnKind::None) {
    if (auto folded = fold_fn_exact(*kind, children[0])) return *folded;
    if (auto folded = fold_fn_trans(*kind, children[0])) return *folded;
  }
  return changed ? Expression(rebuild_node(source, children, "n_evaluate")) : source;
}

Expression eval_complex_node(const Expression& source) {
  std::vector<Expression> children;
  bool changed = false;
  if (!eval_children(source, children, &changed)) return Expression();
  // Sem aritmética ENTRE Complex (gap registrado): só as partes internas dobram.
  return changed ? Expression(rebuild_node(source, children, "n_evaluate")) : source;
}

// Despachante: nós avaliáveis descem; todo o resto (Hold/Inactive/List/Piecewise/Extended/
// RootOf/Derivative/Lambda/Apply/Constant/Symbol/Rational/Numeric) retorna a entrada.
Expression eval_numeric_node(const Expression& expression) {
  switch (expression.type()) {
    case NodeType::Add:
    case NodeType::Mul: return eval_add_or_mul(expression);
    case NodeType::Pow: return eval_pow_node(expression);
    case NodeType::Fn: return eval_fn_node(expression);
    case NodeType::Complex: return eval_complex_node(expression);
    default: return expression;
  }
}

}  // namespace

Expression n_evaluate(const Expression& expression) {
  if (expression.is_null()) return expression;
  // Símbolo livre em qualquer parte => identidade total (pin das suites api_shape/usage/trig).
  if (has_free_symbol(expression)) return expression;
  // Literal puro: dobra bottom-up; Expression() = AUSÊNCIA honesta de resultado numérico
  // (divisão por zero, domínio violado, overflow) — nunca exceção, nunca palpite.
  return eval_numeric_node(expression);
}

// Assumptions IGNORADAS de forma explícita: a política de hipóteses relevantes para avaliação
// numérica é decisão ADIADA (GAP F4 — veja tests/algebra_simplify_rational_test.cpp).
// Literal puro dobra igual com ou sem hipóteses; árvore com símbolo livre é identidade de qualquer
// forma, então nenhuma restrição atual muda o comportamento observável. Nada de suporte fingido.
Expression n_evaluate(const Expression& expression, const Assumptions&) {
  return n_evaluate(expression);
}

}  // namespace symmath