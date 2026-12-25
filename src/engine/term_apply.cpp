// Definicoes da reducao beta — ver term_apply.hpp (contrato e limitacoes la documentados).
#include "engine/term_apply.hpp"

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "symmath/core/identifier_generator.hpp"

#include <utility>
#include <vector>

namespace symmath {

namespace {

using Binding = std::pair<Identifier, Expression>;

// Contexto local de uma substituicao: vive apenas durante a chamada (sem estado global, C1).
struct SubstituteCtx {
  std::vector<Binding> bindings;        // param -> valor pronto (NAO re-substituir dentro dele)
  std::vector<Identifier> free_values;  // simbolos livres do que entra na substituicao
  std::vector<Identifier> shadow;       // params nao-renomeados dos lambdas atravessados
  unsigned long long fresh_round = 0;   // desempate deterministico de nomes alfa
};

/**
 * @details Testa se um identificador pertence a uma lista de identificadores.
 * @param ids Lista consultada.
 * @param id Identificador pesquisado.
 * @return true quando id aparece em ids.
 */
bool id_in(const std::vector<Identifier>& ids, const Identifier& id) {
  for (const Identifier& known : ids)
    if (known == id) return true;
  return false;
}

/**
 * @details Coleta os símbolos livres de uma expressão, respeitando parâmetros de Lambda.
 * @param expression Expressão percorrida.
 * @param bound Identificadores já ligados, excluídos da coleta.
 * @param out Símbolos livres coletados, sem duplicatas.
 * @note Em Lambda, apenas o corpo é analisado, com os parâmetros tratados como ligados.
 */
void collect_free_into(const Expression& expression, const std::vector<Identifier>& bound,
                       std::vector<Identifier>& out) {
  if (expression.is_null()) return;
  if (expression.type() == NodeType::Symbol) {
    const Identifier id = expression.symbol_identity();
    if (!id_in(bound, id) && !id_in(out, id)) out.push_back(id);
    return;
  }
  if (expression.type() == NodeType::Lambda && ast_arg_count(expression) > 0) {
    // Params sao binders; o corpo (ultimo operando) e analizado fora deles.
    std::vector<Identifier> inner = bound;
    const std::size_t count = ast_arg_count(expression);
    for (std::size_t i = 0; i + 1 < count; ++i)
      inner.push_back(ast_arg_at(expression, i).symbol_identity());
    collect_free_into(ast_arg_at(expression, count - 1), inner, out);
    return;
  }
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    collect_free_into(ast_arg_at(expression, i), bound, out);
}

/**
 * @details Coleta os símbolos livres de uma expressão.
 * @param expression Expressão percorrida.
 * @return Símbolos livres em ordem de primeira aparição, sem duplicatas.
 */
std::vector<Identifier> free_symbols_of(const Expression& expression) {
  std::vector<Identifier> out;
  collect_free_into(expression, {}, out);
  return out;
}

/**
 * @details Substitui o valor de uma ligação existente ou acrescenta uma nova ligação.
 * @param bindings Ligações atualizadas.
 * @param id Nome da ligação.
 * @param value Novo valor da ligação.
 */
void replace_or_append(std::vector<Binding>& bindings, const Identifier& id,
                       const Expression& value) {
  for (Binding& binding : bindings)
    if (binding.first == id) { binding.second = value; return; }
  bindings.emplace_back(id, value);
}

/**
 * @details Renomeia um parâmetro para um token gerado determinístico, registrando o novo símbolo.
 * @param param Parâmetro a renomear.
 * @param ctx Contexto de substituição, com contador de rodadas alfa.
 * @return Símbolo renomeado, já registrado como ligação no contexto.
 * @note A renomeação evita captura de símbolos livres pelos valores substituídos.
 */
Expression alpha_rename(const Identifier& param, SubstituteCtx* ctx) {
  const IdentifierGenerator generator(param, ctx->fresh_round++);
  const Identifier fresh = generator.generate();
  replace_or_append(ctx->bindings, param, symbol(fresh));
  return symbol(fresh);
}

Expression subst_node(const Expression& expression, SubstituteCtx& ctx);

/**
 * @details Substitui no corpo de um Lambda, renomeando parâmetros em colisão ou marcando-os como sombra.
 * @param e Lambda a substituir.
 * @param ctx Contexto de substituição.
 * @return Lambda reconstruído com parâmetros renomeados ou sombreados e corpo substituído.
 * @note Parâmetros sem colisão viram sombra, preservando ocorrências internas intactas.
 */
Expression subst_lambda(const Expression& e, SubstituteCtx& ctx) {
  if (ast_arg_count(e) == 0) return e;  // Lambda sem corpo: sem operando a substituir.
  const Expression body = ast_arg_at(e, ast_arg_count(e) - 1);
  const std::vector<Identifier> body_free = free_symbols_of(body);
  std::size_t pushed = 0;
  std::vector<Expression> new_params;
  for (std::size_t i = 0; i + 1 < ast_arg_count(e); ++i) {
    const Identifier param = ast_arg_at(e, i).symbol_identity();
    const bool collision = id_in(ctx.free_values, param) && id_in(body_free, param);
    if (collision) {
      new_params.push_back(alpha_rename(param, &ctx));
    } else {
      new_params.push_back(ast_arg_at(e, i));
      ctx.shadow.push_back(param);
      ++pushed;
    }
  }
  Expression new_body = subst_node(body, ctx);
  ctx.shadow.resize(ctx.shadow.size() - pushed);
  std::vector<Identifier> param_ids;
  for (const Expression& param : new_params) param_ids.push_back(param.symbol_identity());
  return lambda(param_ids, new_body);
}

/**
 * @details Substitui em um nó, respeitando sombras, ligações e Lambdas aninhados.
 * @param expression Expressão a substituir.
 * @param ctx Contexto de substituição.
 * @return Expressão substituída; símbolos sombreados e valores já prontos não são re-substituídos.
 * @note Entrada nula é devolvida intacta.
 */
Expression subst_node(const Expression& expression, SubstituteCtx& ctx) {
  if (expression.is_null()) return expression;
  if (expression.type() == NodeType::Symbol) {
    const Identifier id = expression.symbol_identity();
    if (id_in(ctx.shadow, id)) return expression;
    for (const Binding& binding : ctx.bindings)
      if (binding.first == id) return binding.second;  // valor ja pronto: nunca re-substituir
    return expression;
  }
  if (expression.type() == NodeType::Lambda) return subst_lambda(expression, ctx);
  std::vector<Expression> children;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    children.push_back(subst_node(ast_arg_at(expression, i), ctx));
  return Expression(rebuild_node(expression, children, "term_apply"));
}

/**
 * @details Substitui um parâmetro por um valor em uma expressão, evitando captura.
 * @param expression Expressão a substituir.
 * @param param Parâmetro substituído.
 * @param value Valor substituído.
 * @return Expressão com param substituído por value, sem captura por Lambdas aninhados.
 */
Expression substitution(const Expression& expression, const Identifier& param,
                        const Expression& value) {
  SubstituteCtx ctx;
  ctx.bindings.emplace_back(param, value);
  ctx.free_values = free_symbols_of(value);
  return subst_node(expression, ctx);
}

/**
 * @details Executa uma única rodada beta sobre uma aplicação, somente com cabeça Lambda de aridade exata.
 * @param application Aplicação candidata.
 * @return Forma após a substituição dos parâmetros, ou a própria aplicação quando não reduzível.
 * @note Aplicação parcial, cabeça não-Lambda e Hold ou Inactive permanecem intactos.
 */
Expression beta_once(const Expression& application) {
  if (application.is_null() || application.type() != NodeType::Apply || ast_arg_count(application) == 0)
    return application;
  const Expression head = ast_arg_at(application, 0);
  if (is_held(head) || is_inactive(head)) return application;  // Hold/Inactive nunca avaliam
  if (head.type() != NodeType::Lambda) return application;
  if (ast_arg_count(head) == 0) return application;
  if (ast_arg_count(application) - 1 != ast_arg_count(head) - 1) return application;  // gap: aplicacao parcial
  Expression result = ast_arg_at(head, ast_arg_count(head) - 1);
  for (std::size_t i = 0; i + 1 < ast_arg_count(application); ++i)
    result = substitution(result, ast_arg_at(head, i).symbol_identity(), ast_arg_at(application, i + 1));
  return result;
}

constexpr long long kBetaRounds = 64;  // teto contra redexes encadeados pathologicos

}  // namespace

namespace {

// Shared coredown: reduces until stable or until the internal round ceiling. Reports BOTH the last
// observable form and whether the ceiling was reached ([SHC-205] named-exceedance foundation).
struct BetaRun {
  Expression form;
  bool capped = false;
  bool converged_done = false;
  long long rounds = 0;
};

/**
 * @details Reduz uma aplicação beta até estabilizar ou até o teto interno de rodadas.
 * @param application Aplicação a reduzir.
 * @return BetaRun com a última forma observável, convergência e rodadas usadas.
 * @note Uma confirmação na fronteira do teto distingue estabilização exata da última rodada de resíduo parcial.
 */
BetaRun beta_run(const Expression& application) {
  BetaRun run;
  run.form = application;
  for (long long round = 0; round < kBetaRounds; ++round) {
    Expression next = beta_once(run.form);
    run.rounds = round + 1;
    if (next == run.form) {
      run.converged_done = true;
      return run;
    }
    run.form = next;
  }
  // Confirmação na fronteira do teto ([SHC-205], drift-zero abaixo do teto exigida pelo dispatch):
  // o contrato antigo devolvia a forma-final mesmo ao exaurir as rodadas sem observar a estabilização;
  // uma única beta_once adicional distingue "estabilizado exatamente na última rodada permitida"
  // (comportamento pré-existente byte-idêntico) de "resíduo parcial real" (recusa nomeada agora).
  const Expression confirmation = beta_once(run.form);
  if (confirmation == run.form) {
    run.converged_done = true;
    return run;
  }
  run.capped = true;   // teto interno: forma parcial existe mas NÃO é um sucesso de redução
  return run;
}

}  // namespace

Expression beta_reduce(const Expression& application) {
  return beta_run(application).form;
}

std::optional<Expression> term_apply(const Expression& function_term, const Expression& argument) {
  if (function_term.is_null()) return std::nullopt;
  const Expression applied = apply_function(function_term, {argument});
  if (is_held(function_term) || is_inactive(function_term)) return applied;
  // [SHC-205 / DIR-8] Refusal beats publication: on ceiling exceedance the pure face answers with
  // honest absence instead of leaking a partial residual as a successful value. Below the ceiling the
  // behaviour is byte-identical to the previous contract (drift zero measured on the corpus).
  const BetaRun run = beta_run(applied);
  if (run.capped) return std::nullopt;
  return run.form;
}

TermApplyOutcome term_apply_outcome(const Expression& function_term, const Expression& argument) {
  TermApplyOutcome outcome;
  if (function_term.is_null()) return outcome;
  const Expression applied = apply_function(function_term, {argument});
  if (is_held(function_term) || is_inactive(function_term)) {
    outcome.expression = applied;
    outcome.converged = true;
    return outcome;
  }
  const BetaRun run = beta_run(applied);
  outcome.expression = run.form;
  outcome.converged = !run.capped;
  outcome.rounds_used = run.rounds;
  return outcome;
}

}  // namespace symmath