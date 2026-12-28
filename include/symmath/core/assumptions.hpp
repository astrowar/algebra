// Sistema de hipoteses matematicas — ESQUELETO (API puramente funcional).
//
// Uma hipotese e uma representacao padronizada de condicoes (real, integer,
// positive, nonzero, greater, less, equal) compartilhada por simplify, integrate,
// solve, limit, series e factor.
//
// PUREZA: Assumptions e imutavel. Nao existe add(); combinacoes produzem um novo
// valor (`with`, `conjunction`, operator&&), nunca modificam o original. As
// consultas sao funcoes puras sobre a colecao; nao ha inferencia neste estagio.
#pragma once
#include "symmath/core/api.hpp"

#include <initializer_list>
#include <string>
#include <vector>

#include "symmath/core/error.hpp"        // Result<T> (sujeito/escopo inválidos = erro previsível)
#include "symmath/core/expression.hpp"

namespace symmath {

enum class PredicateKind { Real, Integer, Positive, Nonzero, Greater, Less, Equal,
                           // [ABSTRACT] Fatia reduzida QV2-8 (DEC-C=C1): paridade + periodicidade.
                           // Even/Odd: sem argumentos (subject é a função). Periodic: período no
                           // campo lhs EXISTENTE (zero mudança de struct; ratificado pelo lead).
                           Even, Odd, Periodic,
                           // [DEC-33 O1] Propriedades de função com ESCOPO OBRIGATÓRIO: APPEND-ONLY
                           // (valores 0..9 acima são estáveis bit-a-bit — format/switch atuais
                           // seguem válidos). Injetividade usa o campo lhs como domínio;
                           // monotonicidade usa lhs/rhs como limites do intervalo. Nada aqui
                           // infere: só o que foi declarado pelo chamador existe.
                           Injective, Increasing, Decreasing,
                           // [DIFF-OP] 'f é função da variável var' — declaração explícita de DEPENDÊNCIA.
                           // APPEND-ONLY no fim (valores 0..12 estáveis bit-a-bit). Sujeito = f (símbolo ou
                           // token fn); variável viaja no campo lhs EXISTENTE (padrão injective/periodic —
                           // zero mudança de struct). Consumidor: diff_core (calculus) usa esta hipótese para
                           // decidir dependência onde a forma não carrega variável (átomos Derivative só-de-
                           // ordens; símbolo declarado deriva a si próprio como nó formal). Nada é inferido:
                           // só o declarado pelo chamador existe (mesma disciplina de paridade/injective).
                           FunctionOf,
                           // [C-F05] APPEND-ONLY (valores 0..13 estáveis). Reticulado: Integer/Positive/Real
                           // ⇒ Complex; Complex não implica Real.
                           Complex, Imaginary,
                           // [PRED-SIMPL] APPEND-ONLY (valores 0..15 estáveis). Predicados de sinal
                           // unários que faltavam no vocabulário (negative/nonnegative viviam só como
                           // Less(x,0)/Greater(x,0)): Negative(x) é x < 0, Nonnegative(x) é x >= 0.
                           // `negative()`/`nonnegative()` são as fábricas; has_negative()/has_nonnegative()
                           // reconhecem também as encodings Less/Greater existentes. Nenhum outro
                           // consumidor muda: switches por kind ganham os dois casos (default/UNREACHABLE
                           // nos restantes, como Complex/Imaginary já faziam).
                           Negative, Nonnegative };

/**
 * @details Retorna o nome diagnóstico de um PredicateKind.
 * @param kind Espécie consultada.
 * @return Literal ASCII da espécie; "?" para valor fora do enum.
 */
SYMMATH_API const char* predicate_kind_name(PredicateKind kind);

struct Assumption {
  PredicateKind kind = PredicateKind::Real;
  Expression subject = Expression();   // Real / Integer / Positive / Nonzero (nulo = não usado pela kind)
  Expression lhs = Expression();       // Greater / Less / Equal (nulo = predicado unário)
  Expression rhs = Expression();

};

// T-13: veredito de positividade com regra de inferencia e testemunha, em vez de
// bool mudo. `found` e exatamente a projecao que has_positive() devolve.
enum class AssumptionRule {
  None,                  // nao provado
  DirectDeclaration,     // item Positive com sujeito igual a x
  RationalLiteral,       // literal racional estritamente positivo
  GreaterNonNegativeBound  // greater(x, c) com c racional nao-negativo (COR-07)
};

struct AssumptionVerdict {
  bool found = false;
  AssumptionRule rule = AssumptionRule::None;
  // Item de Assumptions::items() que prova (declaracao ou greater); nullptr para
  // literal racional e para nao-encontrado. Valido enquanto a Assumptions vive.
  const Assumption* witness = nullptr;
};

class Assumptions {
 public:
  /**
   * @details Cria uma coleção de hipóteses vazia.
   */
  SYMMATH_API Assumptions() = default;
  /**
   * @details Cria uma coleção a partir de uma lista de hipóteses.
   * @param items Hipóteses iniciais.
   */
  SYMMATH_API explicit Assumptions(std::vector<Assumption> items);
  /**
   * @details Cria uma coleção a partir de uma lista de inicialização.
   * @param items Hipóteses iniciais.
   */
  SYMMATH_API Assumptions(std::initializer_list<Assumption> items);

  /**
   * @details Retorna uma nova coleção com o item acrescentado.
   * @param item Hipótese acrescentada.
   * @note O valor original permanece intacto.
   */
  SYMMATH_API Assumptions with(const Assumption& item) const;

  /**
   * @details Testa se a coleção está vazia.
   * @return true quando não há hipóteses.
   */
  SYMMATH_API bool empty() const { return items_.empty(); }
  /**
   * @details Retorna a quantidade de hipóteses.
   * @return Número de itens da coleção.
   */
  SYMMATH_API std::size_t size() const { return items_.size(); }
  /**
   * @details Retorna as hipóteses da coleção.
   * @return Vetor de hipóteses.
   */
  SYMMATH_API const std::vector<Assumption>& items() const { return items_; }

  /**
   * @details Testa se x foi declarado real ou é literal racional.
   * @param x Expressão consultada.
   * @return true quando há declaração Real para x ou x é racional literal.
   */
  SYMMATH_API bool has_real(const Expression& x) const;
  /**
   * @details Testa se n foi declarado inteiro.
   * @param n Expressão consultada.
   * @return true quando há declaração Integer estruturalmente igual a n.
   */
  SYMMATH_API bool has_integer(const Expression& n) const;
  /**
   * @details Testa se x foi declarado positivo ou se isso decorre de declaração maior que racional não negativo.
   * @param x Expressão consultada.
   * @return true por declaração Positive, literal racional positivo ou x > c com c racional não negativo.
   */
  SYMMATH_API bool has_positive(const Expression& x) const;
  /**
   * @details Veredito de positividade com regra e testemunha (T-13).
   * @param x Expressao consultada.
   * @return AssumptionVerdict; has_positive(x) == positive_verdict(x).found.
   */
  SYMMATH_API AssumptionVerdict positive_verdict(const Expression& x) const;
  /**
   * @details Testa se foi declarado explicitamente que x é negativo.
   * @param x Expressão consultada.
   * @return true apenas para declaração Less com x < 0.
   */
  SYMMATH_API bool has_negative(const Expression& x) const;
  /**
   * @details Testa se x foi declarado não nulo.
   * @param x Expressão consultada.
   * @return true apenas por declaração Nonzero para x.
   */
  SYMMATH_API bool has_nonzero(const Expression& x) const;
  /**
   * @details Testa se x foi declarado complexo ou isso decorre do reticulado.
   * @param x Expressão consultada.
   * @return true por declaração Complex, ou por Integer/Positive/Real (e has_negative) —
   * reticulado sound de C-F05; literal racional e nó Complex também contam.
   */
  SYMMATH_API bool has_complex(const Expression& x) const;
  /**
   * @details Testa se x foi declarado imaginário puro.
   * @param x Expressão consultada.
   * @return true por declaração Imaginary, ou por nó Complex com parte imaginária racional não nula.
   */
  SYMMATH_API bool has_imaginary(const Expression& x) const;
  /**
   * @details Testa se f foi declarado par por identidade de função abstrata.
   * @param f Função consultada.
   * @return true quando há item Even com o mesmo token ou igualdade estrutural.
   */
  SYMMATH_API bool has_even(const Expression& f) const;
  /**
   * @details Testa se f foi declarado ímpar por identidade de função abstrata.
   * @param f Função consultada.
   * @return true quando há item Odd com o mesmo token ou igualdade estrutural.
   */
  SYMMATH_API bool has_odd(const Expression& f) const;
  /**
   * @details Testa se f foi declarado injetivo.
   * @param f Função consultada.
   * @return true quando há item Injective com o mesmo token ou igualdade estrutural.
   */
  SYMMATH_API bool has_injective(const Expression& f) const;
  /**
   * @details Testa se f foi declarado crescente.
   * @param f Função consultada.
   * @return true quando há item Increasing com o mesmo token ou igualdade estrutural.
   */
  SYMMATH_API bool has_increasing(const Expression& f) const;
  /**
   * @details Testa se f foi declarado decrescente.
   * @param f Função consultada.
   * @return true quando há item Decreasing com o mesmo token ou igualdade estrutural.
   */
  SYMMATH_API bool has_decreasing(const Expression& f) const;
  /**
   * @details Testa se foi declarado que f depende da variável indicada.
   * @param f Função consultada.
   * @param variable Variável declarada.
   * @return true quando há item FunctionOf para f e variável.
   */
  SYMMATH_API bool has_function_of(const Expression& f, const Expression& variable) const;
  /**
   * @details Testa se foi declarada a igualdade entre lhs e rhs.
   * @param lhs Primeiro termo.
   * @param rhs Segundo termo.
   * @return true quando há item Equal estruturalmente igual.
   */
  SYMMATH_API bool has_equal(const Expression& lhs, const Expression& rhs) const;

  /**
   * @details Testa se x foi declarado positivo, sem inferência além da declaração.
   * @param x Expressão consultada.
   * @return true quando has_positive(x) é true.
   */
  SYMMATH_API bool implies_positive(const Expression& x) const;
  /**
   * @details Testa se x foi declarado não-negativo (x >= 0).
   * @param x Expressão consultada.
   * @return true por declaração Nonnegative, por positividade (has_positive), por
   * greater(x, c) com c racional não-negativo, ou por literal racional não-negativo.
   */
  SYMMATH_API bool has_nonnegative(const Expression& x) const;


 private:
  std::vector<Assumption> items_;
};

/**
 * @details Concatena duas coleções em uma nova coleção.
 * @param a Primeira coleção.
 * @param b Segunda coleção.
 * @note Os operandos permanecem inalterados.
 */
SYMMATH_API Assumptions conjunction(const Assumptions& a, const Assumptions& b);
/**
 * @details Concatena duas coleções em uma nova coleção.
 * @param a Primeira coleção.
 * @param b Segunda coleção.
 * @note Equivale a conjunction(a, b).
 */
SYMMATH_API Assumptions operator&&(const Assumptions& a, const Assumptions& b);

/**
 * @details Cria a hipótese de que x é real.
 * @param x Expressão declarada real.
 */
SYMMATH_API Assumption real(const Expression& x);
/**
 * @details Cria a hipótese de que x é complexo [C-F05].
 * @param x Expressão declarada complexa.
 */
SYMMATH_API Assumption complex(const Expression& x);
/**
 * @details Cria a hipótese de que x é imaginário puro [C-F05].
 * @param x Expressão declarada imaginária.
 */
SYMMATH_API Assumption imaginary(const Expression& x);
/**
 * @details Cria a hipótese de que n é inteiro.
 * @param n Expressão declarada inteira.
 */
SYMMATH_API Assumption integer(const Expression& n);
/**
 * @details Cria a hipótese de que x é positivo.
 * @param x Expressão declarada positiva.
 */
SYMMATH_API Assumption positive(const Expression& x);
/**
 * @details Cria a hipótese de que x é não nulo.
 * @param x Expressão declarada não nula.
 */
SYMMATH_API Assumption nonzero(const Expression& x);
/**
 * @details Cria a hipótese de que x é negativo (x < 0) [PRED-SIMPL].
 * @param x Expressão declarada negativa.
 * @note Equivalência estrutural com less(x, 0): has_negative() reconhece as duas
 * encodings; simplify_conditions() trata as duas como negativa.
 */
SYMMATH_API Assumption negative(const Expression& x);
/**
 * @details Cria a hipótese de que x é não-negativo (x >= 0) [PRED-SIMPL].
 * @param x Expressão declarada não-negativa.
 */
SYMMATH_API Assumption nonnegative(const Expression& x);
/**
 * @details Cria a hipótese de paridade par para uma função abstrata.
 * @param f Função declarada par.
 * @return A hipótese em sucesso; erro InvalidArgument quando f não é função abstrata.
 */
SYMMATH_API Result<Assumption> even(const Expression& f);
/**
 * @details Cria a hipótese de paridade ímpar para uma função abstrata.
 * @param f Função declarada ímpar.
 * @return A hipótese em sucesso; erro InvalidArgument quando f não é função abstrata.
 */
SYMMATH_API Result<Assumption> odd(const Expression& f);
/**
 * @details Cria a hipótese de periodicidade para uma função abstrata.
 * @param f Função declarada periódica.
 * @param period Período declarado.
 * @return A hipótese em sucesso; erro InvalidArgument quando f não é abstrata ou o período racional é não positivo.
 */
SYMMATH_API Result<Assumption> periodic(const Expression& f, const Expression& period);
/**
 * @details Cria a hipótese de injetividade de f em um domínio.
 * @param f Função declarada injetora.
 * @param domain Domínio obrigatório.
 * @return A hipótese em sucesso; erro InvalidArgument quando sujeito ou domínio são nulos.
 */
SYMMATH_API Result<Assumption> injective(const Expression& f, const Expression& domain);
/**
 * @details Cria a hipótese de que f é crescente em um intervalo.
 * @param f Função declarada crescente.
 * @param lo Limite inferior obrigatório.
 * @param hi Limite superior obrigatório.
 * @return A hipótese em sucesso; erro InvalidArgument quando sujeito ou limites são nulos.
 */
SYMMATH_API Result<Assumption> increasing_on(const Expression& f, const Expression& lo,
                                    const Expression& hi);
/**
 * @details Cria a hipótese de que f é decrescente em um intervalo.
 * @param f Função declarada decrescente.
 * @param lo Limite inferior obrigatório.
 * @param hi Limite superior obrigatório.
 * @return A hipótese em sucesso; erro InvalidArgument quando sujeito ou limites são nulos.
 */
SYMMATH_API Result<Assumption> decreasing_on(const Expression& f, const Expression& lo,
                                    const Expression& hi);
/**
 * @details Cria a hipótese de que f é função da variável indicada.
 * @param f Função declarada dependente.
 * @param variable Variável declarada.
 * @return A hipótese em sucesso; erro InvalidArgument quando sujeito ou variável são nulos.
 */
SYMMATH_API Result<Assumption> function_of(const Expression& f, const Expression& variable);
/**
 * @details Cria a hipótese de desigualdade estrita lhs > rhs.
 * @param lhs Primeiro termo.
 * @param rhs Segundo termo.
 */
SYMMATH_API Assumption greater(const Expression& lhs, const Expression& rhs);
/**
 * @details Cria a hipótese de desigualdade estrita lhs < rhs.
 * @param lhs Primeiro termo.
 * @param rhs Segundo termo.
 */
SYMMATH_API Assumption less(const Expression& lhs, const Expression& rhs);
/**
 * @details Cria a hipótese de igualdade lhs == rhs.
 * @param lhs Primeiro termo.
 * @param rhs Segundo termo.
 */
SYMMATH_API Assumption equal(const Expression& lhs, const Expression& rhs);
/**
 * @details Fabrica validada de greater (T-13): recusa lhs/rhs nulos em vez de
 * aceitar silenciosamente. A fabrica legada greater() permanece intacta.
 * @param lhs Primeiro termo.
 * @param rhs Segundo termo.
 * @return A hipotese em sucesso; erro InvalidArgument quando algum termo e nulo.
 */
SYMMATH_API Result<Assumption> greater_checked(const Expression& lhs, const Expression& rhs);
/**
 * @details Fabrica validada de less (T-13); recusa lhs/rhs nulos.
 * @param lhs Primeiro termo.
 * @param rhs Segundo termo.
 * @return A hipotese em sucesso; erro InvalidArgument quando algum termo e nulo.
 */
SYMMATH_API Result<Assumption> less_checked(const Expression& lhs, const Expression& rhs);
/**
 * @details Fabrica validada de equal (T-13); recusa lhs/rhs nulos.
 * @param lhs Primeiro termo.
 * @param rhs Segundo termo.
 * @return A hipotese em sucesso; erro InvalidArgument quando algum termo e nulo.
 */
SYMMATH_API Result<Assumption> equal_checked(const Expression& lhs, const Expression& rhs);

/**
 * @details Cria uma coleção de hipóteses a partir de uma lista de inicialização.
 * @param items Hipóteses iniciais.
 */
SYMMATH_API Assumptions assumptions(std::initializer_list<Assumption> items);

// ===== Simplificador genérico de predicados [PRED-SIMPL] =====================================
// `simplify_conditions` reescreve uma coleção de hipóteses PUBLICAÇÃO (Assumptions de
// resultados) em forma canônica, preservando o domínio: cada regra é uma equivalência
// sobre expressões reais, nunca um descarte silencioso. Regras unárias:
//   nonzero(abs(x)) -> nonzero(x)          nonzero(x^e) -> nonzero(x)  (e racional != 0)
//   positive(abs(x)) -> nonzero(x)         positive(x^(2k)) -> nonzero(x) (k inteiro > 0)
//   nonnegative(x^(2k)) -> true            positive(exp(x)) -> true
//   nonzero(exp(x)) -> true                nonnegative(abs(x)/exp(x)) -> true
//   nonzero(a*b) -> nonzero(a) && nonzero(b)  (fatores racionais decididos: != 0 sai, 0 é falso)
// Regras de conjunto (mesmo sujeito):
//   positive(x) && nonzero(x) -> positive(x);  nonnegative(x) && nonzero(x) -> positive(x)
//   positive(x) && negative(x) -> false  (negative = Negative ou less(x, 0); idem
//   greater(x, 0) contra less(x, 0)); itens duplicados colapsam para o primeiro.
// "true" é a ausência do item (conjunção sem aquele predicado); "false" é reportado
// como `unsatisfiable` — NUNCA como coleção vazia (vazia significa sem restrição).
// Itens fora das regras (real/integer/greater/less/equal/function kinds, potências de
// expoente par negativo ou ímpar, produtos sob positive, ...) voltam VERBATIM e na ordem.
// Os chamadores que publicam Conditions usam `unsatisfiable` para preservar a coleção
// original (sem reescrever uma conjunção contraditória em silêncio).
struct SimplifiedConditions {
  bool unsatisfiable = false;  // conjunção provadamente falsa (ex.: positive(x) && negative(x))
  Assumptions conditions;      // forma simplificada; vazia apenas quando tudo era tautologia
};
/**
 * @details Simplifica uma coleção de hipóteses de publicação preservando domínio.
 * @param conditions Coleção a simplificar.
 * @return Forma simplificada, ou `unsatisfiable=true` (conditions ignorada) quando a
 * conjunção é provadamente falsa. Entrada vazia devolve vazia, satisfiável.
 * @note Pura e imutável: o chamador original permanece intacto (mesma disciplina de
 * `with()`/`conjunction()`). Só regras reais do cabeçalho acima; nada de inferência
 * além das equivalências listadas.
 */
SYMMATH_API SimplifiedConditions simplify_conditions(const Assumptions& conditions);

// ===== Inferencia de propriedades (prove) ====================================================
// Veredito tri-estado de prova conservadora: True = provado; False = provado que a
// propriedade NAO vale; Unknown = nao provado (nunca significa negativo). O motor
// cobre literais, potencias (x^2 nao-negativo; positivo sse base nao-nula provada),
// somas/produtos por intervalos racionais (sin/cos em [-1,1], exp/cosh > 0,
// sin^2+cos^2 = 1, quadratica de discriminante < 0), Abs, predicados
// `nonnegative`/`negative` de `Assumptions` (NonNegative/NonPositive, e intervalo
// lo=0 para simbolos nonnegative) e certificados SOS (Add de quadrados de
// polinomios, escalados por racionais >= 0; x^2-y^2 nao e SOS). Convenção:
// intervalos de sin/cos e potencias pares sao os do ramo real (o dominio das
// primitivas de `integrate`); fora dessas provas devolve Unknown — nunca palpite.
enum class TruthValue { False, True, Unknown };

enum class Property { Positive, Negative, NonNegative, NonPositive, NonZero, Real, Integer, Defined };

/**
 * @details Prova (ou refuta) uma propriedade de `expr` sob `assumptions`.
 * @param expr Expressao examinada.
 * @param prop Propriedade procurada.
 * @param assumptions Hipoteses do chamador (lookup direto + limites greater/less).
 * @return True quando provada, False quando provada falsa, Unknown quando nao provado.
 */
SYMMATH_API TruthValue prove(const Expression& expr, Property prop,
                             const Assumptions& assumptions = Assumptions{});
/** @details Nome diagnostico de uma Property; "?" fora do enum. */
SYMMATH_API const char* property_name(Property prop);

// Politica de geracao de condicoes (GenerateConditions do Wolfram): tri-estado, usado por
// integrate e limit. Vive aqui porque condicionas sao hipoteses, nao detalhe de um modulo.
// GenerateConditions do Wolfram tem quatro comportamentos relevantes: decidir sozinho,
// exigir condicoes, dispensa-las e — o quarto — recusar devolver um resultado que só valha
// sob condicoes. O ultimo existe para quem prefere ausencia a validade condicionada.
enum class ConditionPolicy { Automatic, Always, Never, RejectConditional };

/**
 * @details Retorna o nome diagnóstico de uma ConditionPolicy.
 * @param policy Política consultada.
 * @return Literal ASCII da política; "?" para valor fora do enum.
 */
SYMMATH_API const char* condition_policy_name(ConditionPolicy policy);   // diagnostico

}  // namespace symmath
