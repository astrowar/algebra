// Verificacao de invariantes da AST — instrumentacao, nao semantica.
//
// O Node e uma struct com campos cujo significado depende de `type`, o que permite
// estados conceitualmente invalidos (Rational com argumentos, Pow com tres operandos,
// Fn sem funcao). A resposta deste estagio e um verificador explicito por NodeIdentity:
// cada especie declara o que "no bem formado" significa para ela. A classificacao
// estrutural (folha vs. com filhos) vem da tabela central de NodeProperties
// (docs/nodes.md §5); as regras de aridade por especie seguem proprias.
#include "internal/ast_args.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/core/node/node_properties.hpp"

namespace symmath {

namespace {

/**
 * @details Verifica folhas sem operandos e identidade simbólica quando exigida.
 * @param expression Expressão examinada.
 * @return true apenas para Rational, Symbol ou Constant bem formados.
 */
bool leaf_invariants_hold(const Expression& expression) {
  // Folha = sem filhos por estrutura (tabela central); Extended/Numeric sao folhas
  // estruturais mas caem no helper estrutural (payload escalar), nao aqui.
  if (hasProperty(expression.type(), NodeProperty::HasChildren)) return false;
  
    
  if (is_kind(expression.type(), NumericNodeType::Rational)) {
      return ast_arg_count(expression) == 0;
    
  }
  else if (is_any_of(expression.type(), AtomicNodeType::Symbol, AtomicNodeType::Constant)) {
      return ast_arg_count(expression) == 0 && !expression.symbol_identity().empty();
    
  } else {
      return false;
  
  }
}

/**
 * @details Testa se o modo de um Hold é um Rational inteiro dentro do intervalo de HoldKind.
 * @param expression Expressão examinada.
 * @return true quando args[0] é modo tipado válido.
 */
bool hold_mode_is_typed(const Expression& expression) {
  if (ast_arg_count(expression) == 0 || ast_arg_at(expression, 0).type() != identity_of(NumericNodeType::Rational))
    return false;
  const Rational mode = ast_arg_at(expression, 0).rational_value();
  if (!mode.is_integer()) return false;
  const Integer raw = mode.numerator();   // copiado: rational_value() devolve por valor
  if (!raw.fits_long_long()) return false;
  const long long value = raw.to_long_long();
  return value >= static_cast<long long>(HoldKind::None) &&
         value <= static_cast<long long>(HoldKind::Rest);
}

/**
 * @details Verifica termos de função e modo de Hold.
 * @param expression Expressão examinada.
 * @return true para Lambda, Apply e Hold bem formados.
 */
bool term_invariants_hold(const Expression& expression) {
  const auto arity = ast_arg_count(expression);
  
    
  if (is_any_of(expression.type(), FunctionalNodeType::Lambda, FunctionalNodeType::Apply)) {
      return arity >= 1;
    
  }
  else if (is_kind(expression.type(), EvaluationNodeType::Hold)) {
      return arity >= 1 && hold_mode_is_typed(expression);

    
  } else {
      return false;
  
  }
}

/**
 * @details Verifica operadores e estruturas compostas por aridade.
 * @param expression Expressão examinada.
 * @return true para Add, Mul, List, Pow, Inactive, Extended ou Numeric bem formados.
 */
bool structural_invariants_hold(const Expression& expression) {
  const std::size_t arity = ast_arg_count(expression);
  
    
  if (is_any_of(expression.type(), AlgebraicNodeType::Add, AlgebraicNodeType::Mul)) {
      return arity >= 1;
    
  }
  else if (is_kind(expression.type(), StructuralNodeType::List)) {
      return true;
    
  }
  else if (is_kind(expression.type(), AlgebraicNodeType::Pow)) {
      return arity == 2;
    
  }
  else if (is_kind(expression.type(), EvaluationNodeType::Inactive)) {
      return arity == 1;                   // embrulha exatamente uma expressao
    
  }
  else if (is_any_of(expression.type(), NumericNodeType::Extended, NumericNodeType::Approximate)) {
      return arity == 0;                   // payload escalar, sem operandos

    
  } else {
      return false;
  
  }
}

/**
 * @details Verifica espécies restantes por suas regras próprias.
 * @param expression Expressão examinada.
 * @return true para Fn, Derivative, RootOf, Complex ou Piecewise bem formados.
 */
bool special_invariants_hold(const Expression& expression) {
  const std::size_t arity = ast_arg_count(expression);
  
    
  if (is_any_of(expression.type(), FunctionalNodeType::Fn, CalculusNodeType::Derivative)) {
      return arity == 2 && is_list(ast_arg_at(expression, 1));        // funcao + lista de ordens
    
  }
  else if (is_kind(expression.type(), AlgebraicNodeType::RootOf)) {
      return arity == 2 && ast_arg_at(expression, 1).try_rational().has_value() &&
            ast_arg_at(expression, 1).try_rational()->sign() >= 0;
  }
  else if (is_kind(expression.type(), NumericNodeType::Complex)) {
      return arity == 2;  // par (real, imaginário), ambas REAIS
  }
  else if (is_kind(expression.type(), StructuralNodeType::Piecewise)) {
      // pares (condicao, valor) + padrao opcional: minimo um par. A PARIDADE par/padrão não é
      // observável de fora (nao ha marcador do slot 'otherwise'), entao a forma maxima
      // verificavel aqui e arity >= 2; a fabrica rejeita entrada de tamanho ímpar.
      return arity >= 2;
  }
  return false;
}

}  // namespace

bool node_invariants_hold(const Expression& expression) {
  if (expression.is_null()) return true;
  if (leaf_invariants_hold(expression)) return true;
  if (structural_invariants_hold(expression)) return true;
  if (term_invariants_hold(expression)) return true;
  return special_invariants_hold(expression);
}

const char* invariant_violation(const Expression& expression) {
  if (node_invariants_hold(expression)) return nullptr;
  return "invariante de no violada";
}

}  // namespace symmath