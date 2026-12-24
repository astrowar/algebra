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
                           FunctionOf };

SYMMATH_API const char* predicate_kind_name(PredicateKind kind);

struct Assumption {
  PredicateKind kind = PredicateKind::Real;
  Expression subject = Expression();   // Real / Integer / Positive / Nonzero (nulo = não usado pela kind)
  Expression lhs = Expression();       // Greater / Less / Equal (nulo = predicado unário)
  Expression rhs = Expression();

};

class Assumptions {
 public:
  SYMMATH_API Assumptions() = default;
  SYMMATH_API explicit Assumptions(std::vector<Assumption> items);
  SYMMATH_API Assumptions(std::initializer_list<Assumption> items);

  // Retorna uma nova colecao com o item acrescentado (valor original intacto).
  SYMMATH_API Assumptions with(const Assumption& item) const;

  SYMMATH_API bool empty() const { return items_.empty(); }
  SYMMATH_API std::size_t size() const { return items_.size(); }
  SYMMATH_API const std::vector<Assumption>& items() const { return items_; }

  SYMMATH_API bool has_real(const Expression& x) const;
  SYMMATH_API bool has_integer(const Expression& n) const;
  SYMMATH_API bool has_positive(const Expression& x) const;
  // Negativo declarado: somente a declaração explícita x < 0 (item Less com rhs zero).
  // Semântica exata do scan local de integrate.cpp que substitui (additive-only, T11/SC-03).
  SYMMATH_API bool has_negative(const Expression& x) const;
  SYMMATH_API bool has_nonzero(const Expression& x) const;
  // [ABSTRACT] Paridade por IDENTIDADE DE FUNÇÃO ABSTRATA ([ABSTRACT-S2F P1]: símbolo comum
  // e função nativa do catálogo são RECUSADOS na fábrica — ambiguidade com "inteiros pares"
  // e colisão com identidades conhecidas não entram caladas). Conta item Even/Odd cujo subject
  // declara o MESMO token fn_identity que f OU é estruturalmente igual — cobre as duas formas
  // de declaração: even(abstract_function("f")) e even(f(x)).
  SYMMATH_API bool has_even(const Expression& f) const;
  SYMMATH_API bool has_odd(const Expression& f) const;
  // [DEC-33 O1] Consultas de propriedades de função no padrão has_even/has_odd: casam pelas duas
  // formas de declaração (token fn_identity OU igualdade estrutural). Puras — nada é inferido.
  SYMMATH_API bool has_injective(const Expression& f) const;
  SYMMATH_API bool has_increasing(const Expression& f) const;
  SYMMATH_API bool has_decreasing(const Expression& f) const;
  // [DIFF-OP] "f depende da variável var" foi DECLARADO? Matching no padrão das irmãs (token
  // fn_identity OU igualdade estrutural no sujeito) + igualdade estrutural na variável (lhs).
  // Puras — nenhuma inferência: sem item declarado a resposta é false e o consumidor mantém o
  // default (símbolo livre = constante; átomos Derative indetermináveis = ausência nomeada).
  SYMMATH_API bool has_function_of(const Expression& f, const Expression& variable) const;
  SYMMATH_API bool has_equal(const Expression& lhs, const Expression& rhs) const;

  // Sem motor de inferencia: devolve apenas o que foi declarado diretamente.
  SYMMATH_API bool implies_positive(const Expression& x) const;


 private:
  std::vector<Assumption> items_;
};

// Conjuncao de colecoes: resultado novo, operandos inalterados.
SYMMATH_API Assumptions conjunction(const Assumptions& a, const Assumptions& b);
SYMMATH_API Assumptions operator&&(const Assumptions& a, const Assumptions& b);

// Predicados elementares (funcoes puras do operador para o expression).
/// Hipótese "x é real" como valor imutável (nada é verificado nem inferido —
/// só o declarado existe). Ex.: `assumptions({real(x)})`.
SYMMATH_API Assumption real(const Expression& x);
/// Hipótese "n é inteiro".
SYMMATH_API Assumption integer(const Expression& n);
/// Hipótese "x > 0": habilita regras condicionadas em simplify/refine/equivalent.
SYMMATH_API Assumption positive(const Expression& x);
/// Hipótese "x != 0": witness de domínio para cancelamento racional guardado.
SYMMATH_API Assumption nonzero(const Expression& x);
// [ABSTRACT] Predicados de paridade/periodicidade da fatia QV2-8 (funções abstratas Fase 1):
// even(f)/odd(f)/periodic(f,T) exigem sujeito FN ABSTRATO (Fn com fn_identity) — símbolo comum
// e função nativa do catálogo são RECUSADOS com motivo nomeado ([ABSTRACT-S2F P1/P4]).
// T racional precisa ser positivo (P2); T simbólico (pi etc.) passa sem prova aqui.
// Consumidor: regra de paridade/periodicidade em algebra/simplify (canal refine/hypothesis);
// contradição even+odd fica NAMED em simplify_report (FrontierReport InvalidArgument).
SYMMATH_API Result<Assumption> even(const Expression& f);
SYMMATH_API Result<Assumption> odd(const Expression& f);
SYMMATH_API Result<Assumption> periodic(const Expression& f, const Expression& period);
// [DEC-33 O1] Propriedades de função com escopo OBRIGATÓRIO VALIDADO NA FÁBRICA:
// injective(f, domain) exige domínio explícito (não-nulo); increasing_on/decreasing_on(f, lo, hi)
// exigem os dois limites não-nulos. Escopo nulo => reject() nomeado, nunca valor silencioso:
// sin NÃO é injetora em R e exp NÃO é injetora em C — claim global sem escopo é S1 esperando
// acontecer, e por isso nem existe overload sem escopo. O sujeito pode ser função nativa DESDE
// QUE o escopo seja declarado (axioma do usuário, ao contrário da paridade de catálogo conhecida).
SYMMATH_API Result<Assumption> injective(const Expression& f, const Expression& domain);
SYMMATH_API Result<Assumption> increasing_on(const Expression& f, const Expression& lo,
                                    const Expression& hi);
SYMMATH_API Result<Assumption> decreasing_on(const Expression& f, const Expression& lo,
                                    const Expression& hi);
/// [DIFF-OP] `f` é função DA variável `var` (canal da ponte sessão→lib: 'y=function(x)' declara
/// exatamente isto). Escopo OBRIGATÓRIO validado na fábrica — sujeito E variável não-nulos,
/// nulo => reject() nomeado (nunca claim silencioso). Sem inferência: quem declara assume
/// a dependência (axioma do usuário, mesma disciplina de injective com escopo declarado).
SYMMATH_API Result<Assumption> function_of(const Expression& f, const Expression& variable);
/// Desigualdade estrita como hipótese (`lhs > rhs`); os campos viajam em Assumption::lhs/rhs.
/// Distinta dos relacionais NÍVEL EXPRESSION cond_greater()/... (equações que solve devolve).
SYMMATH_API Assumption greater(const Expression& lhs, const Expression& rhs);
/// `lhs < rhs`, mesma disciplina de greater().
SYMMATH_API Assumption less(const Expression& lhs, const Expression& rhs);
/// Igualdade sob hipótese (`lhs == rhs`).
SYMMATH_API Assumption equal(const Expression& lhs, const Expression& rhs);

// Fabrica canonica usada pelo codigo do usuario.
SYMMATH_API Assumptions assumptions(std::initializer_list<Assumption> items);

// Politica de geracao de condicoes (GenerateConditions do Wolfram): tri-estado, usado por
// integrate e limit. Vive aqui porque condicionas sao hipoteses, nao detalhe de um modulo.
// GenerateConditions do Wolfram tem quatro comportamentos relevantes: decidir sozinho,
// exigir condicoes, dispensa-las e — o quarto — recusar devolver um resultado que só valha
// sob condicoes. O ultimo existe para quem prefere ausencia a validade condicionada.
enum class ConditionPolicy { Automatic, Always, Never, RejectConditional };

SYMMATH_API const char* condition_policy_name(ConditionPolicy policy);   // diagnostico

}  // namespace symmath
