// NodeFamily — primeira camada da arquitetura de nós (docs/nodes.md §1, §3, §8).
//
// Classificação SEMÂNTICA de família matemática. Não é hierarquia de herança C++:
// NodeFamily só agrupa subtipos para despacho; a representação interna de
// Expression permanece uniforme (Node::type) e a identidade composta
// (core/node/node_identity.hpp) é derivada/validada a partir dela.
#pragma once
#include <cstdint>

namespace symmath {

// Famílias matemáticas. Append-only: valores existentes nunca mudam de ordem;
// novos enumeradores entram antes da sentinela Count.
enum class NodeFamily : std::uint8_t {
  Numeric,
  Atomic,
  Algebraic,
  Functional,
  Evaluation,
  Structural,
  Calculus,
  LinearAlgebra,
  Logic,
  Quantum,
  // Sentinela: nunca é família de um nó. Fecha o enumerador para que a contagem
  // de famílias (e a validação de NodeIdentity) seja derivável do enum.
  Count
};

}  // namespace symmath
