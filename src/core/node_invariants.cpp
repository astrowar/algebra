// Verificacao de invariantes da AST — instrumentacao, nao semantica.
//
// O Node e uma struct com campos cujo significado depende de `type`, o que permite
// estados conceitualmente invalidos (Rational com argumentos, Pow com tres operandos,
// Fn sem funcao). A resposta deste estagio e um verificador explicito; a resposta
// definitiva (fabricas validadas em detail:: + Node internal) esta anotada no header.
#include "symmath/core/node_invariants.hpp"

namespace symmath {

bool node_invariants_hold(const Expression& expression) {
  if (expression.is_null()) return true;
  const auto args = expression.args();
  switch (expression.type()) {
    case NodeType::Pow:
      return args.size() == 2;
    case NodeType::Fn:
      // Either a catalogued function or a user-defined one carrying an Identifier.
      return !args.empty() &&
             (expression.fn_kind() != FnKind::None || !expression.node()->fn_identity.empty());
    case NodeType::Symbol:
    case NodeType::Constant:
      return args.empty() && !expression.symbol_identity().empty();
    case NodeType::Rational:
      return args.empty();
    case NodeType::Lambda:
    case NodeType::Apply:
    case NodeType::Hold:
      // Os três compartilham "pelo menos um operando nominal + algo aplicado". A regra é escrita
      // uma vez de propósito: enquanto as invariantes coincidirem, repeti-las só cria chances de
      // divergência acidental. Quando alguma especificar (Lambda exige corpo, Apply termo
      // funcional, Hold exatamente um modo tipado), o caso se separa.
      return args.size() >= 2;
    case NodeType::Derivative:
      // args[0] = funcao, args[1] = lista de ordens.
      return args.size() == 2 && is_list(args[1]);
    case NodeType::Extended:
      return args.empty();                       // valor estendido nao tem operandos
    case NodeType::RootOf:
      // args[0] = polinomio, args[1] = indice.
      return args.size() == 2;
    case NodeType::Numeric:
      // Ilha aproximada: sem operandos; o payload é escalar.
      return args.empty();
    case NodeType::Complex:
      // args[0] = parte real, args[1] = parte imaginária; ambas são expressões REAIS e presentes.
      return args.size() == 2;
    case NodeType::Inactive:
      return args.size() == 1;                   // embrulha exatamente uma expressao
    case NodeType::Piecewise:
      // pares (condicao, valor) com opcionalmente um padrao no final: precisa de >= 2 itens.
      return args.size() >= 2;
    case NodeType::Add:
    case NodeType::Mul:
    case NodeType::List:
      return true;               // arity livre neste estagio
  }
  return false;
}

const char* invariant_violation(const Expression& expression) {
  if (node_invariants_hold(expression)) return nullptr;
  return "invariante de no violada";
}

}  // namespace symmath
