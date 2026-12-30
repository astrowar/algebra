// Operacoes estruturais REAIS (extracao de partes, substituição profunda, leitura numérica).
// Contratos gerais: puramente funcional (C1); extração fora do alcance devolve
// Result<Expression> com Error tipado nas faces `part`/`first`/`last`/`part_path`, e
// Expression() nulo nas consultas puras (`numerator`/`denominator`, ausência estruturada,
// nunca zero/neutro mágico); coordenada inválida por construção é entrada inválida
// (reject(), core/trap.hpp).
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/algebra/rational.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/error.hpp"        // Result<T> (indice fora de alcance)
#include "symmath/core/frontier_report.hpp"       // FrontierReport (n_evaluate_report)
#include "symmath/core/expression.hpp"
#include "symmath/core/index.hpp"

namespace symmath {

/**
 * @details Extrai o numerador de uma fração reconhecível.
 * @param expression Expressão de fração.
 * @return Numerador quando a forma é Rational ou quociente polinomial; Expression nulo para qualquer outra forma.
 */
SYMMATH_API Expression numerator(const Expression& expression);
/**
 * @details Versão `optional` de numerator: nullopt quando a forma não é fração reconhecível
 * (a face `Expression` devolve Expression() nulo no mesmo caso).
 * @param expression Expressão de fração.
 * @return Numerador, ou nullopt quando não há fração canônica.
 */
SYMMATH_API std::optional<Expression> try_numerator(const Expression& expression);
/**
 * @details Extrai o denominador de uma fração reconhecível.
 * @param expression Expressão de fração.
 * @return Denominador quando a forma é Rational ou quociente polinomial; Expression nulo para qualquer outra forma.
 */
SYMMATH_API Expression denominator(const Expression& expression);
/**
 * @details Versão `optional` de denominator: nullopt quando a forma não é fração reconhecível
 * (a face `Expression` devolve Expression() nulo no mesmo caso).
 * @param expression Expressão de fração.
 * @return Denominador, ou nullopt quando não há fração canônica.
 */
SYMMATH_API std::optional<Expression> try_denominator(const Expression& expression);

/**
 * @details Extrai uma parte de uma expressão segundo um índice.
 * @param expression Expressão com a parte extraída.
 * @param index Índice por posição, fim, All ou intervalo.
 * @return Parte selecionada ou Error InvalidArgument fora de alcance.
 */
SYMMATH_API Result<Expression> part(const Expression& expression, const Index& index);
/**
 * @details Extrai a primeira parte de uma expressão.
 * @param expression Expressão consultada.
 * @return Primeira parte, base 1, como part(e, position(1)).
 */
SYMMATH_API Result<Expression> first(const Expression& expression);
/**
 * @details Extrai a última parte de uma expressão.
 * @param expression Expressão consultada.
 * @return Última parte, como part(e, from_end(1)).
 */
SYMMATH_API Result<Expression> last(const Expression& expression);

/**
 * @details Extrai uma parte aninhada por um caminho de índices.
 * @param expression Expressão consultada.
 * @param indices Caminho de índices.
 * @return Parte no caminho indicado ou erro de Result quando fora de alcance.
 */
SYMMATH_API Result<Expression> part_path(const Expression& expression, std::initializer_list<Index> indices);
/**
 * @details Conta as partes diretas da raiz de uma expressão.
 * @param expression Expressão medida.
 * @return Número de partes diretas; raiz atômica tem length 0.
 */
SYMMATH_API long long length(const Expression& expression);

/// Par de substituição: toda ocorrência de `from` vira `to`. Valor imutável —
/// as listas recebidas nunca são consumidas nem mutadas.
struct Replacement {
  Expression from = Expression();   // padrão algébrico a substituir (por padrão ausente)
  Expression to = Expression();     // forma substituta (por padrão ausente)
};

/**
 * @details Substitui profundamente e simultaneamente pares origem e substituto em uma expressão.
 * @param expression Expressão substituída.
 * @param replacements Substituições aplicadas de uma vez.
 * @return Expressão com as substituições aplicadas; ocorrências ausentes deixam a forma inalterada.
 */
SYMMATH_API Expression substitute(const Expression& expression,
                      const std::initializer_list<Replacement>& replacements);
/**
 * @details Substitui profundamente pares origem e substituto vindos de um vetor.
 * @param expression Expressão substituída.
 * @param replacements Substituições aplicadas de uma vez.
 * @return Expressão com as substituições aplicadas.
 */
SYMMATH_API Expression substitute(const Expression& expression,
                      const std::vector<Replacement>& replacements);
/**
 * @details Avalia uma expressão por uma lista de substituições individuais, na ordem recebida.
 * @param target Expressão alvo.
 * @param replacements Substituições aplicadas uma a uma.
 * @param simplify_results Se true, aplica simplify a cada substituto.
 * @return Vetor com um valor por Replacement; ausência de substitute aparece como Expression nulo na mesma posição.
 */
SYMMATH_API std::vector<Expression> evaluate_at_replacements(
    const Expression& target, const std::vector<Replacement>& replacements,
    bool simplify_results = true);

/**
 * @details Substitui uma única ocorrência origem por substituto em uma expressão.
 * @param expression Expressão substituída.
 * @param from Forma substituída.
 * @param to Forma substituta.
 * @return Expressão com a substituição aplicada.
 */
SYMMATH_API Expression substitute(const Expression& expression, const Expression& from,
                      const Expression& to);

/**
 * @details Substitui a cabeça de todos os nós FnKind::from por FnKind::to,
 * preservando os argumentos (recursivamente reescritos). Sem novo motor:
 * `exp(pi).subs(exp, sin)` troca a cabeça sem avaliar. Hold/Inactive e
 * RootOf permanecem intactos (mesma disciplina de `replace_deep`).
 * @param expression Expressão percorrida.
 * @param from Cabeça origem.
 * @param to Cabeça destino.
 * @return Expressão com as cabeças trocadas; entrada preservada quando from == to.
 */
SYMMATH_API Expression substitute(const Expression& expression, FnKind from, FnKind to);

/**
 * @details Substitui em uma expressão guardada propagando as condições de domínio.
 * @param guarded Expressão acompanhada de condições.
 * @param replacements Substituições aplicadas.
 * @return GuardedExpression com as condições transportadas pela substituição; ausência explícita quando um ponto cai dentro do domínio vetado.
 */
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::initializer_list<Replacement>& replacements);
/**
 * @details Substitui em uma expressão guardada propagando as condições de domínio pela substituição.
 * @param guarded Expressão acompanhada de suas condições de domínio.
 * @param replacements Substituições aplicadas simultaneamente.
 * @return GuardedExpression com a substituição aplicada e as condições transportadas; ausência explícita quando um ponto cai dentro do domínio vetado.
 */
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const std::vector<Replacement>& replacements);
/**
 * @details Substitui uma ocorrência em uma expressão guardada propagando as condições de domínio.
 * @param guarded Expressão acompanhada de suas condições de domínio.
 * @param from Forma substituída.
 * @param to Forma substituta.
 * @return GuardedExpression com a substituição aplicada e as condições transportadas; ausência explícita quando o ponto cai dentro do domínio vetado.
 */
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
                             const Expression& from, const Expression& to);

/**
 * @details Avalia numericamente os nós exatamente avaliáveis de uma expressão.
 * @param expression Expressão avaliada.
 * @return Forma com nós numéricos exatamente avaliáveis dobrados; subárvores não avaliáveis permanecem intactas.
 */
SYMMATH_API Expression n_evaluate(const Expression& expression);
/**
 * @details Avalia numericamente os nós exatamente avaliáveis sob hipóteses.
 * @param expression Expressão avaliada.
 * @param assumptions Hipóteses aceitas por compatibilidade.
 * @return Forma com nós numéricos exatamente avaliáveis dobrados.
 */
SYMMATH_API Expression n_evaluate(const Expression& expression, const Assumptions& assumptions);
/**
 * @details Relata a avaliação numérica de n_evaluate com a espécie da recusa.
 * @param expression Expressão avaliada.
 * @return FrontierReport com o valor dobrado em sucesso; sob recusa, ecoa a entrada e nomeia
 * entrada nula (InvalidArgument) ou ausência de trajetória exata (NotSupported).
 */
SYMMATH_API FrontierReport n_evaluate_report(const Expression& expression);
/**
 * @details Variante com hipóteses de n_evaluate_report.
 * @param expression Expressão avaliada.
 * @param assumptions Hipóteses aceitas por compatibilidade.
 * @return FrontierReport com o valor dobrado em sucesso; sob recusa, ecoa a entrada e nomeia a recusa.
 */
SYMMATH_API FrontierReport n_evaluate_report(const Expression& expression,
                                             const Assumptions& assumptions);

}  // namespace symmath
