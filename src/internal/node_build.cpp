// Definicoes dos helpers privados de construcao — ver internal/node_build.hpp.
#include "internal/node_build.hpp"
#include "internal/stack_budget.hpp"
#include "symmath/core/node/node_identity.hpp"

#include "symmath/core/trap.hpp"

#include <string>
#include <utility>
#include <vector>

namespace symmath {

/**
 * @details Adota um handle mutável de nó para a forma const sem recontar referências.
 * @param node Handle mutável a adotar por transferência.
 * @return Handle const do mesmo nó.
 */
NodePtr adopt(MutableNode node) { return NodePtr(std::move(node)); }

namespace {

// CORE-DEPTH-ABORT — teto defensivo compartilhado de PROFUNDIDADE da AST.
// Por que AQUI: todo operando entra na arvore pelas fabricas via push_operand; com a
// profundidade limitada NA CONSTRUCAO, todos os consumers recursivos (~Node implicito com handles
// encadeados, expr_equal, format/dump_arguments, canon) ficam acotados e o abort
// por estouro de pilha deixa de ser alcancavel — inclusive embarcado, onde a pilha de tarefa
// e pequena (medicao: sob pilha de 8 KiB, format ja aborta em ~1.8k niveis e a destruição
// recursiva em ~3.2k; sem limite, N arbitrario aborta o processo).
// Zero superfície pública nova: vive inteiro nesta unidade privada. O redesign maior
// (arena/nó compacto/traversal iterativo) é DES-04/LONG-03 — decisão deliberada fora deste lote.
// [PONTE CONSUMIDA] O constexpr kMaxExpressionDepth que vivia aqui foi substituído pela leitura
// DIRETA do canal único symmath::internal::stack_budget_max_depth() em operand_at_depth_ceiling —
// nenhum número literal duplicado entre lib e testes por construção. Origem dos números por modo:
// docs/size_ledger.md §8 (commit 7c424ce, frames esp-13.2.0) + src/internal/stack_budget.hpp.

/**
 * @details Testa se um operando já esbarra no teto defensivo de profundidade da AST.
 * @return Verdadeiro quando encaixar o operando criaria uma profundidade acima do teto.
 */
bool operand_at_depth_ceiling(const Expression& operand) {
  const NodePtr& root = operand.node();
  if (!root || root->args.empty()) return false;   // folha: nunca excede
  std::vector<std::pair<const Node*, long long>> stack{{root.get(), 1}};
  // Capacidade inicial: 8 cobre a DFS de árvores binárias rasas sem realloc; 16 foi medido
  // +67 kB de churn sobre o teto de alloc_stress (push_operand chama esta função a cada operando,
  // inclusive rasos) — o ganho em árvores profundas vem do crescimento 8→16→… em vez de 1→2→4.
  stack.reserve(8);
  while (!stack.empty()) {
    const auto entry = stack.back();
    stack.pop_back();
    if (entry.second >= internal::stack_budget_max_depth()) return true;
    for (const NodePtr& child : entry.first->args)
      stack.emplace_back(child.get(), entry.second + 1);
  }
  return false;
}

}  // namespace

/**
 * @details Acrescenta um operando a um nó em construção, rejeitando operandos nulos e profundidade acima do teto.
 * @param node Nó em construção.
 * @param operand Operando a acrescentar.
 * @param context Contexto usado na mensagem de recusa.
 */
void push_operand(const MutableNode& node, const Expression& operand,
                  const char* context) {
  if (operand.is_null())
    reject(std::string("construção inválida: operando nulo em ") + context);
  // Limite de recurso atingido => REJEIÇÃO NOMEADA (canal reject_overflow), jamais um abort
  // silencioso por stack overflow nem uma árvore parcial publicada como sucesso.
  if (operand_at_depth_ceiling(operand))
    reject_overflow("construcao recusada: profundidade acima do limite defensivo da AST");
  node->args.push_back(operand.node());
}

/**
 * @details Cria um nó mutável vazio do tipo indicado.
 * @param type Tipo do nó a criar.
 * @return Handle mutável do novo nó.
 */
MutableNode new_node(NodeIdentity type) {
  // Porta de construção: identidade inválida ou reservada (Quantum, Tensor,
  // SpecialFunction) nunca vira nó — rejeição nomeada antes de qualquer
  // placement-new de payload (docs/nodes_passo2.md §3.2/§3.3).
  if (!is_constructible_identity(type))
    reject(std::string("new_node: identidade inválida ou reservada: ") + node_identity_name(type));
  /* [NODE-UNION] O construtor tipado placement-new o membro ativo do pedido — fábricas
   * continuam atribuindo campos SOBRE membro já-construído (mesma forma do layout antigo).
   * [INTRUSIVE-RC] Uma única alocação [rc=1][Node] substitui make_shared (sem controle block). */
  return IntrusivePtr<Node>::make(type);
}

/**
 * @details Reconstrói um nó-fonte com novos operandos, preservando todo o seu payload escalar.
 * @param source Nó-fonte a copiar.
 * @param children Novos operandos.
 * @param context Contexto usado nas recusas de operandos.
 * @return Novo nó com os operandos indicados.
 */
NodePtr rebuild_node(const Expression& source, const std::vector<Expression>& children,
                     const char* context) {
  // Cópia fiel do nó-fonte movida para uma NOVA caixa própria (rc=1); operands trocados abaixo.
  auto node = IntrusivePtr<Node>::make(Node(*source.node()));
  node->args.clear();
  for (const Expression& child : children) push_operand(node, child, context);
  return node;
}

}  // namespace symmath
