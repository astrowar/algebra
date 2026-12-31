// Definicoes dos helpers privados de construcao — ver internal/node_build.hpp.
#include "internal/node_build.hpp"
#include "internal/stack_budget.hpp"
#include "symmath/core/node/node_identity.hpp"

#include "symmath/core/trap.hpp"
#include "internal/trap_detail.hpp"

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
  // [PERF] O(1): altura cacheada em Node::depth (mantida por push_operand).
  // Mesma semântica do DFS anterior: teto quando a subárvore tem >= stack_budget_max_depth() níveis.
  return root && root->depth >= internal::stack_budget_max_depth();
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
  node->arg_push_back(operand.node());
  const std::uint16_t operand_depth = operand.node() ? operand.node()->depth : 1;
  if (operand_depth >= node->depth) node->depth = static_cast<std::uint16_t>(operand_depth + 1);
}

/**
 * @details Cria um nó mutável vazio do tipo indicado.
 * @param type Tipo do nó a criar.
 * @return Handle mutável do novo nó.
 */
// [S-09/builder-owned depth] Mesma porta de push_operand para os sites que
// inserem o filho diretamente (nodes.cpp/expression.cpp): teto de profundidade
// e operando nulo são verificados AQUI, no builder — nenhum site de inserção
// direta escapa do teto. A migração completa desses sites para push_operand
// (e a remoção deste helper) exige editar src/core, fora da janela de
// coordenação deste lote; até lá, a recusa é a mesma e a árvore parcial é
// descartada pelo caller (trap/abort em no-exceptions, unwind em exceções).
void note_child_depth(MutableNode node, const Expression& child) {
  if (child.is_null())
    reject("construção inválida: operando nulo em note_child_depth");
  if (operand_at_depth_ceiling(child))
    reject_overflow("construcao recusada: profundidade acima do limite defensivo da AST");
  if (child.node()->depth >= node->depth)
    node->depth = static_cast<std::uint16_t>(child.node()->depth + 1);
}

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
  // [MEM] Atalho de identidade: quando todos os filhos são o MESMO nó
  // (ponteiro) que o da fonte, a reconstrução seria uma cópia fiel —
  // devolver a fonte evita uma alocação de Node + cópia do buffer de
  // operandos. A imutabilidade garante que nada muda de observable.
  if (source.node() != nullptr && source.node()->arg_size() == children.size()) {
    bool identical = true;
    for (std::size_t i = 0; i < children.size(); ++i) {
      if (children[i].node() != source.node()->arg_at(i)) { identical = false; break; }
    }
    if (identical) return source.node();
  }
  // Cópia fiel do nó-fonte movida para uma NOVA caixa própria (rc=1); operands trocados abaixo.
  auto node = IntrusivePtr<Node>::make(Node(*source.node()));
  node->arg_clear();
  // [DEPTH-RESET] A cópia herdava o depth cacheado da fonte: reconstruir um
  // nó profundo com filhos rasos manteria depth alto (estale) e um
  // push_operand ancestral abortaria falsamente. Recalcular de 1 —
  // push_operand eleva conforme os filhos reais (mesmo padrão de
  // rebuild_with em algebra/trigonometric.cpp).
  node->depth = 1;
  for (const Expression& child : children) push_operand(node, child, context);
  return node;
}

}  // namespace symmath
