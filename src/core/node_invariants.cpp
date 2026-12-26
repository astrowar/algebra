// Verificacao de invariantes da AST — instrumentacao, nao semantica.
//
// O Node e uma struct com campos cujo significado depende de `type`, o que permite
// estados conceitualmente invalidos (Rational com argumentos, Pow com tres operandos,
// Fn sem funcao). A resposta deste estagio e um verificador explicito por NodeType:
// cada especie declara o que "no bem formado" significa para ela.
#include "internal/ast_args.hpp"
#include "symmath/core/node_invariants.hpp"

namespace symmath {

namespace {

/**
 * @details Verifica folhas sem operandos e identidade simbólica quando exigida.
 * @param expression Expressão examinada.
 * @return true apenas para Rational, Symbol ou Constant bem formados.
 */
bool leaf_invariants_hold(const Expression& expression) {
  switch (expression.type()) {
    case NodeType::Rational:
      return ast_arg_count(expression) == 0;
    case NodeType::Symbol:
    case NodeType::Constant:
      return ast_arg_count(expression) == 0 && !expression.symbol_identity().empty();

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Fn:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Extended:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:

    case NodeType::Numeric:
    default:
      return false;
  }
}

/**
 * @details Testa se o modo de um Hold é um Rational inteiro dentro do intervalo de HoldKind.
 * @param expression Expressão examinada.
 * @return true quando args[0] é modo tipado válido.
 */
bool hold_mode_is_typed(const Expression& expression) {
  if (ast_arg_count(expression) == 0 || ast_arg_at(expression, 0).type() != NodeType::Rational)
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
  switch (expression.type()) {
    case NodeType::Lambda:
    case NodeType::Apply:
      return arity >= 1;
    case NodeType::Hold:
      return arity >= 1 && hold_mode_is_typed(expression);

    case NodeType::Rational:

    case NodeType::Symbol:

    case NodeType::Constant:

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Fn:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Extended:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:

    case NodeType::Numeric:
    default:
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
  switch (expression.type()) {
    case NodeType::Add:
    case NodeType::Mul:
      return arity >= 1;
    case NodeType::List:
      return true;
    case NodeType::Pow:
      return arity == 2;
    case NodeType::Inactive:
      return arity == 1;                   // embrulha exatamente uma expressao
    case NodeType::Extended:
    case NodeType::Numeric:
      return arity == 0;                   // payload escalar, sem operandos

    case NodeType::Rational:

    case NodeType::Symbol:

    case NodeType::Constant:

    case NodeType::Fn:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::Derivative:

    case NodeType::Piecewise:

    case NodeType::RootOf:

    case NodeType::Complex:
    default:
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
  switch (expression.type()) {
    case NodeType::Fn:
      // Funcao catalogada OU definida pelo usuario com identidade presente.
      return arity > 0 &&
             (expression.fn_kind() != FnKind::None || !expression.node()->fn_payload.identity.empty());
    case NodeType::Derivative:
      return arity == 2 && is_list(ast_arg_at(expression, 1));        // funcao + lista de ordens
    case NodeType::RootOf:
      // Polinomio + indice numerico EXATO (root_of guarda o índice como Rational integral) e
      // NAO-NEGATIVO: indice negativo não nomeia raiz alguma ([DEC-52/SHC-075] gate no detector,
      // regime único de aridade — fábricas permanecem permissivas por blast-radius da DEC-52).
      return arity == 2 && ast_arg_at(expression, 1).type() == NodeType::Rational &&
             ast_arg_at(expression, 1).rational_value().is_integer() &&
             !ast_arg_at(expression, 1).rational_value().is_negative();
    case NodeType::Complex:
      // Par real+imaginario; a prova de REAISIDADE dos operandos e D28 (existe aiantes de mim).
      return arity == 2;
    case NodeType::Piecewise: {
      // pares (condicao, valor) + padrao opcional: minimo um par. A PARIDADE par/padrão não é
      // observável de fora (nao ha marcador do slot 'otherwise'), entao a forma maxima
      // verificavel aqui e arity >= 2; a fabrica rejeita entrada de tamanho ímpar.
      return arity >= 2;
    }

    case NodeType::Rational:

    case NodeType::Symbol:

    case NodeType::Constant:

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Extended:

    case NodeType::Inactive:

    case NodeType::Numeric:
    default:
      return false;
  }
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