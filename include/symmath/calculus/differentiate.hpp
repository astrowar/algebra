// Derivacao — REAL (superficie de D e de Derivative no Wolfram): regras formais
// (produto/cadeia/potencias/trig/exp/log), ausencia honesta fora delas.
//
// duas visoes distintas, ambas necessarias:
//   * derivada como EXPRESSAO      differentiate(f, x)            → D[f, x]
//   * derivada como OPERADOR       derivative_of(f, {n})          → Derivative[n][f]
//
// Decisões registradas:
//   * a variavel é `Expression`, não `Identifier`: as páginas mostram derivação quanto a
//     f(x) e a índices (x₁), e a comparação é estrutural;
//   * ordem também é `Expression`, porque a página aceita ordem simbólica n (inteira positiva);
//   * ordem negativa é ENTRADA INVÁLIDA e lança std::domain_error — devolver a entrada seria
//     exatamente o silêncio que a política de falhas proíbe; ordem zero é identidade legítima;
//   * regras do usuário viram RewriteTable PASSADA COMO VALOR (não own-values globais);
//   * ordem negativa não significa integral: sobrecarga rejeitada, `integrate` tem API própria;
//   * derivada em um ponto é apenas `substitute` do resultado, sem rotina nova.
//
// [NUMERIC-TYPES] Tipos numéricos ACEITOS e porquê (arbitragem do dono — API genérica):
//   Rational/Integer : aceitos; aritmética exata, podas de zero seguras.
//   Constant (pi,e,i): aceitos; derivam ZERO como qualquer constante.
//   Numeric (ilha D29): aceito desde DIFF-GENERIC; constante também deriva zero e a linearity
//     propaga o payload estruturalmente (d/dx ~c·f = ~c·f'). PODAS POR VALOR dentro de Mul/Add
//     continuam só em Rational: double não autoriza decisão de zero sem epsilon nomeado.
//   Symbol/Nulo      : ausência honesta quando fora das regras formais cobertas.
// Motivo geral: derivar é regra FORMAL (linearity/cadeia) — nenhum passo exige avaliar o número,
// então specialização em Racional aqui seria gap, não disciplina (pin: numeric_injection).
#pragma once
#include "symmath/core/api.hpp"

#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/error.hpp"        // ErrorInfo (parâmetro err da face de ordem)
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"       // FailureKind no resultado estruturado (N4=A)
#include "symmath/engine/composition.hpp"    // ExprFunction
#include "symmath/engine/definitions.hpp"    // RewriteTable (regras do usuario)

namespace symmath {

// Uma variável com sua ordem: base das parciais mistas D[f, {{x,2}, {y,1}}].
struct DiffVar {
  Expression variable;
  Expression order;   // padrão 1; aceita expressão inteira simbólica
};

/**
 * @details Monta um par variável-ordem para derivação, usando ordem 1 quando a ordem é nula.
 * @param variable variável da derivada
 * @param order ordem desejada; nula significa ordem 1
 * @return DiffVar montado.
 */
SYMMATH_API inline DiffVar diff_var(const Expression& variable, const Expression& order = Expression()) {
  return DiffVar{variable, order.is_null() ? number(1) : order};
}

/**
 * @details Derivada como EXPRESSÃO: D[f, x] — regras formais do núcleo.
 * @return Expression produzido pela operação.
 * @note Ausência honesta: formas fora das regras cobertas (função do usuário sem definição,
 * |x| sem hipótese...) devolvem expressão NULA (Expression()), NÃ£o a entrada; para motivo
 * nomeado use differentiate_with_reason().
 * Ex.: `differentiate(pow(x,2), x)` vale 2·x como árvore.
 */
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable);
/**
 * @details Variante sob hipóteses.
 * @return Expression produzido pela operação.
 */
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable,
                         const Assumptions& assumptions);

/**
 * @details [DIFF-OP] Canal ADITIVO de AUSÊNCIA NOMEADA: semântica IDÊNTICA à variante sob hipóteses, mas quando o resultado é nula e a causa é um átomo Derivative cuja dependência é indeterminável (forma só-de-ordens SEM FunctionOf(raiz,var) declarado; par cuja variável ≠ dx; ordens não-inteiras), `reason` recebe o literal normativo da failure_matrix ('derivative_chain_undetermined'); nullptr nos demais casos (ausência genérica do domínio das regras — o consumidor mantém o literal próprio, ex. <differentiate_absent>).
 * @return Expression produzido pela operação.
 * @note Puramente diagnostico: nunca muda valor, nunca introduce estado global.
 */
SYMMATH_API Expression differentiate_with_reason(const Expression& expression,
                         const Expression& variable, const Assumptions& assumptions = {},
                         const char** reason = nullptr);

/**
 * @details Ordem explícita: 0 devolve a entrada (identidade); negativa é entrada inválida — Result<Expression>: Error{InvalidArgument, reason} em vez de trap (uniforme com a ausência das ordens fracionárias/simbólicas, que devolvem Expression()).
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> differentiate(const Expression& expression, const Expression& variable,
                         long long order);

/**
 * @details Parciais mistas: cada DiffVar entra com sua ordem.
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> differentiate(const Expression& expression, std::initializer_list<DiffVar> variables);

/**
 * @details Regras do usuário (ex.: f'[x_] := ...) como valor explícito, sem estado global.
 * @return Expression produzido pela operação.
 */
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable,
                         const RewriteTable& user_rules);

// --- canal componente-a-componente (decisao N4 = OPCAO_A) ---------------------------------
//
// `list(a, b, ...)` e um NO List da AST; differentiate(List) continua sendo AUSÊNCIA honesta
// (pin XD1d em tests/cross_domain_test.cpp: o canal escalar nao desce List).
// O consumo vetor-like passa por AQUI, sem estado global (contrato C1): cada elemento recebe
// D[elemento, variable] na ordem literal e o PRIMEIRO fora do dominio das regras bloqueia o
// canal com motivo nomeado — nunca vazio mudo nem placeholder silencioso.
//
// CONTRATO DE FALHA: `failure` usa o FailureKind vigente; a ausencia simbolica de derivada
// para uma forma (funcao do usuario, |x| sem hipotese, ...) é reportada como NotSupported,
// que e exatamente a categoria do enum para "as regras ainda nao cobrem esta forma".
// Entrada que nao e um no List => InvalidArgument estruturado (nao e trap: o wrapper devolve
// a falha ao consumidor). Lista vazia eh caso DETERMINISTICAMENTE definido: sucesso completo
// com zero componentes (derivada do nothing é nothing), sem inventar sentinelas.
struct DerivativeVectorResult {
  std::vector<Expression> derivatives;             // prefixo calculado (indices < blocked_at)
  std::optional<std::size_t> blocked_at;           // indice do 1º componente nao-diferenciavel
  FailureKind failure = FailureKind::None;

/**
 * @details Completo = nenhum componente bloqueou o canal E nenhum motivo estruturado foi declarado (entrada fora do dominio também é incomplete: nada foi processado).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
  SYMMATH_API bool complete() const {
    return !blocked_at.has_value() && failure == FailureKind::None;
  }
};

/**
 * @details Deriva componente a componente cada elemento de uma expressão List em relação a uma variável.
 * @param vector_expression expressão List cujos elementos são derivados
 * @param variable variável de diferenciação
 * @return Prefixo calculado e, quando houver, o primeiro componente fora das regras de derivação bloqueando o canal com motivo nomeado.
 */
SYMMATH_API DerivativeVectorResult derive_vector(const Expression& vector_expression,
                                                const Expression& variable);

// --- [ONDA-1/LIB item1] motivo TIPADO do bloqueio de componente -------------------------
// CANAL TIPADO SEM LITERAL NOVO: os nomes abaixo são diagnostico ASCII estável no molde de
// hessian_certainty_name()/critical_point_class_name() — jamais viram literal de recusa na
// failure_matrix. A trava [OAD-103] PERMANECE INTACTA: o par Calculus×NotSupported segue com
// ZERO literais (a ausência geral das regras continua nomeada por kind + reason nullptr); o que
// muda é que o consumidor passa a DISTINGUIR por que o componente bloqueou sem abrir mão desse
// contrato. APPEND-ONLY (DEC-35): valores podem ser acrescentados no fim.
enum class ComponentBlockCause {
  Unknown,                  // ausência não atribuída estruturalmente — canal kind-only intacto
  OutsideDerivationRules,   // família funcional sem forma derivada no catálogo (floor/gamma/…)
  SignHypothesisUndeclared  // |u| sem nonzero/positive declarado — falta INFO na entrada (prova)
};

/**
 * @details Nome diagnóstico estável (borda; nunca semântica): "unknown" / "outside_derivation_rules" / "sign_hypothesis_undeclared".
 * @return Literal diagnóstico estável correspondente.
 */
SYMMATH_API const char* component_block_cause_name(ComponentBlockCause cause);

// [§6/E-02] Recusa TIPADA das faces Result<Expression> de differentiate: antes, os dois
// sitios devolviam free-text duplicado ("differentiate: fora das regras de derivação").
// APPEND-ONLY (DEC-35): valores só são acrescentados no fim. O literal estável de cada
// valor vive ÚNICO em differentiate_refusal_name() — o Error carregado no Result usa esse
// literal como reason (Error não tem campo de enum próprio, core/error.hpp).
enum class DifferentiateRefusal {
  OutsideRules,             // nenhuma regra de derivação cobre a forma
  FractionalOrder,          // ordem fracionária/simbólica/fora-do-intervalo (não-inteira)
  NegativeOrder,            // ordem negativa: entrada inválida (integral é outra API)
  ChainUndetermined,        // átomo Derivative cuja dependência não é determinável
  SignHypothesisUndeclared  // |u| sem hipótese nonzero/positive declarada
};

/**
 * @details Nome diagnóstico estável da recusa tipada de differentiate (único ponto literal).
 * @return Literal em minúsculas (ex.: "outside_derivation_rules"); valor fora do enum cai em "outside_derivation_rules".
 */
SYMMATH_API const char* differentiate_refusal_name(DifferentiateRefusal refusal);

/**
 * @details Derivative[n1, n2, ...][f]; ordens zero em tudo devolvem f (identidade por construcao).
 * @return Result com o valor ou Error com falha estrutural.
 * @note Constrói o nó operador Derivative[ordens][f] SEM aplicar regra nenhuma:
 * é representação, não avaliação. Ordens zero em tudo devolvem f por construção.
 * Ex.: `derivative_of(abstract_function(fid), {2})` é o assento de f''(x).
 */
SYMMATH_API Result<Expression> derivative_of(const Expression& function_term, const std::vector<long long>& orders);

/**
 * @details True quando o nó é o operador de derivação (Derivative).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Predicado puro.
 */
SYMMATH_API bool is_derivative_operator(const Expression& expression);
/**
 * @details Lê as ordens cruas do operador.
 * @return Vetor produzido pela operação.
 * @note Leitura LEGADA silenciosa: elementos não-Rational são pegados pelo numerador sem verificar — para recusa NOMEADA use try_derivative_orders().
 */
SYMMATH_API std::vector<long long> derivative_orders(const Expression& expression);

/**
 * @details [BUG-05b/DEC-24(3)] Leitura de ordens com canal de falha NOMEADO (adição pura: a API antiga segue intacta e silenciosa por contrato). true + orders preenchidas + failure None = leitura exata (paridade com derivative_orders, incluindo ordens negativas e zero legítimas).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note false + orders vazias + failure InvalidArgument quando qualquer elemento da lista de ordens:
 * não é Rational (ex.: símbolo 'n'), tem denominador ≠ 1 (fracionária — a API antiga pegava o
 * numerador sem conferir) ou não cabe em long long (fora-do-intervalo); também invalid para um
 * Derivative malformado (lista de ordens ilegível). Sem palpite: nada é truncado nem ignorado.
 */
SYMMATH_API bool try_derivative_orders(const Expression& expression,
                                       std::vector<long long>& orders, FailureKind& failure);
/**
 * @details Soma das ordens do operador (ordem total da diferenciação).
 * @return long long produzido pela operação.
 * @note Pré-condição: nó Derivative legível — fora disso segue a política de trap da casa (core/trap.hpp).
 * Ex.: `total_order(derivative_of(fterm, {2, 1})) == 3`.
 */
SYMMATH_API long long total_order(const Expression& operator_expression);
/**
 * @details Converte o operador em função-valor aplicável (análogo de OperatorForm): resultado é um ExprFunction pronto para compor/map_terms.
 * @return ExprFunction produzido pela operação.
 * @note Ex.: `operator_form(dop)(expr)` aplica d/dx como lambda C++ sobre expr.
 */
SYMMATH_API ExprFunction operator_form(const Expression& operator_expression);   // analogo de OperatorForm

/**
 * @details O Derivative canonico guarda SO ordens: ∂³f/∂x²∂y colapsava em derivative(f,list(2,1)) sem saber quanto a quê — as variáveis do DiffVar perdiam-se (COR-06).
 * @return Result com o valor ou Error com falha estrutural.
 * @note Este canal ADITIVO preserva a informação reusando o nó EXISTENTE com forma autodescritiva: Derivative[f, list(list(x, 2), list(y, 1))]   (= ∂³f/∂x²∂y) pares (variável, ordem) na lista canônica; ZERO mudança de representação de nó (DES-01/LONG-03 intocados; precedente da fábrica dedicada: BUG-07 `989d2fe`). Política de ordens espelha as sobrecargas irmãs de differentiate(expr, initializer_list<DiffVar>): negativa = Error {InvalidArgument}; fracionária/simbólica/fora-do-intervalo = AUSÊNCIA honesta (Expression()); todas zero ou lista vazia = identidade por construção. Variável repetida é legítima (parciais iteradas); domínio sintático não se verifica aqui — operador é syntático.
 */
SYMMATH_API Result<Expression> mixed_partial_of(const Expression& function_term,
                                        const std::vector<DiffVar>& entries);

/**
 * @details Leitor NOMEADO da forma acima: true + entries preenchidas + failure None quando o nó é Derivative bem-formado com lista de pares (paridade por construção: round-trip exato pela fábrica). false + failure InvalidArgument quando NÃO há canal para esta forma: operador só-de- ordens (as variáveis ali simplesmente não existem — jamais fabricar), nó malformado ou qualquer par ilegível (ordem não-Rational/fracionária/fora-do-intervalo/negativa, variável nula).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Symmetricamente, try_derivative_orders recusa um nó misto (elementos não-Rational): nenhuma
 * rota lê ordens cruas de cima de variáveis sem declarar a perda.
 */
SYMMATH_API bool try_mixed_partial(const Expression& operator_expression,
                                   std::vector<DiffVar>& entries, FailureKind& failure);

}  // namespace symmath
