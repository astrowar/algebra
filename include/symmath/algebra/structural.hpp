// Operacoes estruturais REAIS (extracao de partes, substituição profunda, leitura numérica).
// Contratos gerais: puramente funcional (C1); extração fora do alcance devolve Expression()
// nulo (ausência estruturada, nunca zero/neutro mágico); coordenada inválida por construção
// é entrada inválida (reject(), core/trap.hpp).
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/algebra/rational.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/error.hpp"        // Result<T> (indice fora de alcance)
#include "symmath/core/expression.hpp"
#include "symmath/core/index.hpp"

namespace symmath {

/// Numerador quando a expressão é fração reconhecível (Rational ou quotient polinomial);
/// AUSÊNCIA tipada: qualquer outra forma devolve Expression() nulo.
/// Ex.: `numerator(rational(3, 4))` carrega 3.
SYMMATH_API Expression numerator(const Expression& expression);
/// Denominador da mesma leitura de fração; mesma ausência tipada que numerator().
/// Ex.: `denominator(rational(3, 4))` carrega 4.
SYMMATH_API Expression denominator(const Expression& expression);

// Extracao de partes. O endereco diz a especie de selecao (posicao, a partir do
// fim, All, intervalo); fora de alcance é Error{InvalidArgument} (Result<Expression>).
SYMMATH_API Result<Expression> part(const Expression& expression, const Index& index);
/// Atalho de `part(e, position(1))` — primeira parte, base 1.
SYMMATH_API Result<Expression> first(const Expression& expression);
/// Atalho de `part(e, from_end(1))` — última parte.
SYMMATH_API Result<Expression> last(const Expression& expression);

// Extração aninhada por caminho: part_path(e, {position(2), position(3)}).
SYMMATH_API Result<Expression> part_path(const Expression& expression, std::initializer_list<Index> indices);
/// Número de partes diretas da raiz (aridade do nó). Raiz atômica tem length 0;
/// Expressão nula é entrada inválida (sem número de partes a reportar).
/// Ex.: `length(add({x, y})) == 2`.
SYMMATH_API long long length(const Expression& expression);

/// Par de substituição: toda ocorrência de `from` vira `to`. Valor imutável —
/// as listas recebidas nunca são consumidas nem mutadas.
struct Replacement {
  Expression from = Expression();   // padrão algébrico a substituir (por padrão ausente)
  Expression to = Expression();     // forma substituta (por padrão ausente)
};

/// Substituição PROFUNDA e SIMULTÂNEA (finding F8): x->y e y->z aplicados de uma vez,
/// sem reação em corrente; preserva payloads dos nós; origem nunca consumida.
/// Ausência: ocorrências ausentes simplesmente não mudam nada (identidade legítima).
/// Ex.: `substitute(pow(x,2), {{x, number(7)}})` reconstrói `pow(7,2)` — a redução
/// numérica é papel posterior (n_evaluate/expanding), nunca automática aqui.
SYMMATH_API Expression substitute(const Expression& expression,
                      const std::initializer_list<Replacement>& replacements);
// Ponte SOLVE→substitute (auditoria cross-domain gr-X03): ligações chegam como
// vector<vector<Replacement>> de SolutionSet; sem esta sobrecarga o consumidor era obrigado a
// reconstruir initializer_list na mão, exatamente onde o header de solve.hpp promete
// "ligações aplicáveis direto em substitute()".
SYMMATH_API Expression substitute(const Expression& expression,
                      const std::vector<Replacement>& replacements);
/// Avaliação em uma LISTA de substituições — a matemática por trás de `at(expr, sol)`
/// do REPL (antes duplicada em ui/adapter/adapter_ops.cpp::eval_at_core): UM valor por
/// `Replacement`, NA ORDEM recebida, cada um via `substitute(target, {replacement})`
/// (substituição individual, nunca simultânea entre os elementos da lista).
/// `simplify_results` (padrão true): aplica `simplify` a cada substituto; se `simplify`
/// devolver nulo, o substituto bruto é preservado (fallback histórico do REPL).
/// Ausência POSICIONAL: se `substitute` devolver Expression() nulo para um Replacement,
/// o vetor carrega Expression() nulo NAQUELA posição — nada é pulado nem fundido, e o
/// chamador decide a recusa (o REPL publica `at_substitute_absent` e descarta o lote).
/// Lista vazia devolve vetor vazio.
SYMMATH_API std::vector<Expression> evaluate_at_replacements(
    const Expression& target, const std::vector<Replacement>& replacements,
    bool simplify_results = true);

/// Forma escalar única: equivale a `substitute(e, {{from, to}})`.
SYMMATH_API Expression substitute(const Expression& expression, const Expression& from,
                      const Expression& to);

// [DEC-05 fase 1 / COR-05] Consumidores receptivos aguas abajo (canal duplo):
// estas sobrecargas ACEIPTAN GuardedExpression, CONSUMEN sus condiciones internamente
// antes de operar y REPROPAGAN la restriccion en la salida:
//   * cada hypothesis se transporta por el MISMO reemplazo (Nonzero(x-1) con x->y
//     llega como Nonzero(y-1));
//   * si un punto reemplazado cae DENTRO del dominio vetado (Nonzero colapsa a
//     Nonzero(0), p.ej. sustituir x=1 bajo Nonzero(x-1)) el resultado es AUSENCIA
//     explicita: GuardedExpression{Expression(), Assumptions()};
//   * los denominadores nuevos que introduce la sustitucion (x -> 1/y) se registran
//     como Nonzero adicionales.
// La condicion NO se descarta: quien entra con dominio sale con dominio.
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::initializer_list<Replacement>& replacements);
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::vector<Replacement>& replacements);
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const Expression& from, const Expression& to);

/// Avaliação NUMÉRICA local da AST (política T02/COR-03 registrada em structural.cpp):
/// converte o que é exatamente avaliável em nós numéricos preservando o restante.
/// Ausência honesta: subárvores não avaliáveis permanecem intactas — nunca palpite.
/// Distinta de `rewrite` (reescrita simbólica) e do caminho aproximado opt-in (`Numeric`).
SYMMATH_API Expression n_evaluate(const Expression& expression);
/// Variante sob hipóteses.
SYMMATH_API Expression n_evaluate(const Expression& expression, const Assumptions& assumptions);

}  // namespace symmath
