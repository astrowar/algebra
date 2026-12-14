// Definicoes dos helpers privados de construcao — ver internal/node_build.hpp.
#include "internal/node_build.hpp"

#include "symmath/core/trap.hpp"

#include <string>
#include <utility>
#include <vector>

namespace symmath {

NodePtr adopt(std::shared_ptr<Node> node) { return NodePtr(std::move(node)); }

namespace {

// CORE-DEPTH-ABORT — teto defensivo compartilhado de PROFUNDIDADE da AST.
// Por que AQUI: todo operando entra na arvore pelas fabricas via push_operand; com a
// profundidade limitada NA CONSTRUCAO, todos os consumers recursivos (~Node implicito com
// shared_ptr encadeado, expr_equal, format/dump_arguments, canon) ficam acotados e o abort
// por estouro de pilha deixa de ser alcancavel — inclusive embarcado, onde a pilha de tarefa
// e pequena (medicao: sob pilha de 8 KiB, format ja aborta em ~1.8k niveis e a destruição
// recursiva em ~3.2k; sem limite, N arbitrario aborta o processo).
// Zero superfície pública nova: vive inteiro nesta unidade privada. O redesign maior
// (arena/nó compacto/traversal iterativo) é DES-04/LONG-03 — decisão deliberada fora deste lote.
constexpr long long kMaxExpressionDepth = 512;
// [PROVISÓRIO — PONTE DE LINHA ÚNICA] Valor calibrado em CONTAGEM DE NÓS sob pilha HOST de
// 8 KiB (MinGW-W64): folga ~3,4x sobre o walker mais frágil medido (format aborta >=~1859)
// e ~6x sobre destruição/eqself/expand (abortam >=~3127-3218). OS FRAMES XTENSA REAIS DIFEREM:
// -fstack-usage esp-13.2.0 mostra ~32 B/nível em destruição e ~1,0-1,5 KB/nível simbólico na
// família de integração — numa tarefa FreeRTOS de 3,5-4 KB o alcance real é MUITO menor que
// aqui; portanto este teto NÃO promete profundidade irrereal no alvo, é guarda host-side.
// Quando o canal symmath::internal::stack_budget_max_depth() landear (dono: otimizacao-
// tamanho, budget/HWM embarcado), TROCAR ESTE CONSTEXPR POR UMA ÚNICA LINHA dentro de
// operand_at_depth_ceiling — nenhum outro call-site conhece o número.

// True quando `operand` NÃO PODE ser filho: sua própria profundidade já esbarra no teto
// (encaixá-lo criaria depth+1 > limite). DFS ITERATIVO com poda antecipada — qualquer nó
// no limite encerra a busca (falha fechada); folha sem argumentos responde em O(1), então
// árvores LARGAS (o caminho ratificado por COR-02) não pagam custo perceptível.
bool operand_at_depth_ceiling(const Expression& operand) {
  const std::shared_ptr<const Node>& root = operand.node();
  if (!root || root->args.empty()) return false;   // folha: nunca excede
  std::vector<std::pair<const Node*, long long>> stack{{root.get(), 1}};
  while (!stack.empty()) {
    const auto entry = stack.back();
    stack.pop_back();
    if (entry.second >= kMaxExpressionDepth) return true;
    for (const NodePtr& child : entry.first->args)
      stack.emplace_back(child.get(), entry.second + 1);
  }
  return false;
}

}  // namespace

void push_operand(const std::shared_ptr<Node>& node, const Expression& operand,
                  const char* context) {
  if (operand.is_null())
    reject(std::string("construção inválida: operando nulo em ") + context);
  // Limite de recurso atingido => REJEIÇÃO NOMEADA (canal reject_overflow), jamais um abort
  // silencioso por stack overflow nem uma árvore parcial publicada como sucesso.
  if (operand_at_depth_ceiling(operand))
    reject_overflow("construcao recusada: profundidade acima do limite defensivo da AST");
  node->args.push_back(operand.node());
}

std::shared_ptr<Node> new_node(NodeType type) {
  auto node = std::make_shared<Node>();
  node->type = type;
  return node;
}

NodePtr rebuild_node(const Expression& source, const std::vector<Expression>& children,
                     const char* context) {
  auto node = std::make_shared<Node>(*source.node());
  node->args.clear();
  for (const Expression& child : children) push_operand(node, child, context);
  return node;
}

}  // namespace symmath