// Definicoes da reducao beta — ver term_apply.hpp (contrato e limitacoes la documentados).
#include "engine/term_apply.hpp"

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

bool id_in(const std::vector<Identifier>& ids, const Identifier& id) {
  for (const Identifier& known : ids)
    if (known == id) return true;
  return false;
}

void collect_free_into(const Expression& expression, const std::vector<Identifier>& bound,
                       std::vector<Identifier>& out) {
  if (expression.is_null()) return;
  if (expression.type() == NodeType::Symbol) {
    const Identifier id = expression.symbol_identity();
    if (!id_in(bound, id) && !id_in(out, id)) out.push_back(id);
    return;
  }
  const std::vector<Expression> parts = expression.args();
  if (expression.type() == NodeType::Lambda && !parts.empty()) {
    // Params sao binders; o corpo (ultimo operando) e analizado fora deles.
    std::vector<Identifier> inner = bound;
    for (std::size_t i = 0; i + 1 < parts.size(); ++i) inner.push_back(parts[i].symbol_identity());
    collect_free_into(parts.back(), inner, out);
    return;
  }
  for (const Expression& child : parts) collect_free_into(child, bound, out);
}

std::vector<Identifier> free_symbols_of(const Expression& expression) {
  std::vector<Identifier> out;
  collect_free_into(expression, {}, out);
  return out;
}

void replace_or_append(std::vector<Binding>& bindings, const Identifier& id,
                       const Expression& value) {
  for (Binding& binding : bindings)
    if (binding.first == id) { binding.second = value; return; }
  bindings.emplace_back(id, value);
}

// Renameacao alfa deterministica: registra param -> novo token gerado (D2) para que as
// ocorrencias seguintes no corpo resolvam pelo binding em vez de capturar.
Expression alpha_rename(const Identifier& param, SubstituteCtx* ctx) {
  const IdentifierGenerator generator(param, ctx->fresh_round++);
  const Identifier fresh = generator.generate();
  replace_or_append(ctx->bindings, param, symbol(fresh));
  return symbol(fresh);
}

Expression rebuild_shell(const Expression& source, const std::vector<Expression>& children) {
  // Payload escalar via o helper compartilhado (node_build); aqui só entram os operandos novos.
  auto shell = clone_scalars(source);
  for (const Expression& child : children) push_operand(shell, child, "term_apply");
  return Expression(adopt(std::move(shell)));
}

Expression subst_node(const Expression& expression, SubstituteCtx& ctx);

// Lambda: renomeia alfa parametros em colisao com os valores que entram e substitui no corpo.
// Parametros SEM colisao viram sombra: ocorrencias internas ficam intactas mesmo se houver
// binding externo com o mesmo nome (shadowing lexico correto).
Expression subst_lambda(const Expression& e, SubstituteCtx& ctx) {
  const std::vector<Expression> parts = e.args();
  const Expression body = parts.back();
  const std::vector<Identifier> body_free = free_symbols_of(body);
  std::size_t pushed = 0;
  std::vector<Expression> new_params;
  for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
    const Identifier param = parts[i].symbol_identity();
    const bool collision = id_in(ctx.free_values, param) && id_in(body_free, param);
    if (collision) {
      new_params.push_back(alpha_rename(param, &ctx));
    } else {
      new_params.push_back(parts[i]);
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
  for (const Expression& child : expression.args()) children.push_back(subst_node(child, ctx));
  return rebuild_shell(expression, children);
}

Expression substitution(const Expression& expression, const Identifier& param,
                        const Expression& value) {
  SubstituteCtx ctx;
  ctx.bindings.emplace_back(param, value);
  ctx.free_values = free_symbols_of(value);
  return subst_node(expression, ctx);
}

// Uma rodada beta sobre um no Apply: reduz somente cabeca Lambda com arity exata.
Expression beta_once(const Expression& application) {
  if (application.is_null() || application.type() != NodeType::Apply) return application;
  const std::vector<Expression> parts = application.args();
  const Expression head = parts[0];
  if (is_held(head) || is_inactive(head)) return application;  // Hold/Inactive nunca avaliam
  if (head.type() != NodeType::Lambda) return application;
  const std::vector<Expression> formals = head.args();
  if (formals.empty()) return application;
  if (parts.size() - 1 != formals.size() - 1) return application;  // gap: aplicacao parcial
  Expression result = formals.back();
  for (std::size_t i = 0; i + 1 < parts.size(); ++i)
    result = substitution(result, formals[i].symbol_identity(), parts[i + 1]);
  return result;
}

constexpr long long kBetaRounds = 64;  // teto contra redexes encadeados pathologicos

}  // namespace

Expression beta_reduce(const Expression& application) {
  Expression current = application;
  for (long long round = 0; round < kBetaRounds; ++round) {
    Expression next = beta_once(current);
    if (next == current) return current;
    current = next;
  }
  return current;  // teto interno atingido: devolve a forma observavel (residuo documentado)
}

Expression term_apply(const Expression& function_term, const Expression& argument) {
  if (function_term.is_null()) return Expression();
  const Expression applied = apply_function(function_term, {argument});
  if (is_held(function_term) || is_inactive(function_term)) return applied;
  return beta_reduce(applied);
}

}  // namespace symmath