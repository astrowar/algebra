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

#include <initializer_list>
#include <string>
#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath {

enum class PredicateKind { Real, Integer, Positive, Nonzero, Greater, Less, Equal };

const char* predicate_kind_name(PredicateKind kind);

struct Assumption {
  PredicateKind kind = PredicateKind::Real;
  Expression subject;  // Real / Integer / Positive / Nonzero
  Expression lhs;      // Greater / Less / Equal
  Expression rhs;

};

class Assumptions {
 public:
  Assumptions() = default;
  explicit Assumptions(std::vector<Assumption> items) : items_(std::move(items)) {}
  Assumptions(std::initializer_list<Assumption> items) : items_(items) {}

  // Retorna uma nova colecao com o item acrescentado (valor original intacto).
  Assumptions with(const Assumption& item) const;

  bool empty() const { return items_.empty(); }
  std::size_t size() const { return items_.size(); }
  const std::vector<Assumption>& items() const { return items_; }

  bool has_real(const Expression& x) const;
  bool has_integer(const Expression& n) const;
  bool has_positive(const Expression& x) const;
  bool has_nonzero(const Expression& x) const;
  bool has_equal(const Expression& lhs, const Expression& rhs) const;

  // Sem motor de inferencia: devolve apenas o que foi declarado diretamente.
  bool implies_positive(const Expression& x) const;


 private:
  std::vector<Assumption> items_;
};

// Conjuncao de colecoes: resultado novo, operandos inalterados.
Assumptions conjunction(const Assumptions& a, const Assumptions& b);
Assumptions operator&&(const Assumptions& a, const Assumptions& b);

// Predicados elementares (funcoes puras do operador para o expression).
Assumption real(const Expression& x);
Assumption integer(const Expression& n);
Assumption positive(const Expression& x);
Assumption nonzero(const Expression& x);
Assumption greater(const Expression& lhs, const Expression& rhs);
Assumption less(const Expression& lhs, const Expression& rhs);
Assumption equal(const Expression& lhs, const Expression& rhs);

// Fabrica canonica usada pelo codigo do usuario.
Assumptions assumptions(std::initializer_list<Assumption> items);

// Politica de geracao de condicoes (GenerateConditions do Wolfram): tri-estado, usado por
// integrate e limit. Vive aqui porque condicionas sao hipoteses, nao detalhe de um modulo.
// GenerateConditions do Wolfram tem quatro comportamentos relevantes: decidir sozinho,
// exigir condicoes, dispensa-las e — o quarto — recusar devolver um resultado que só valha
// sob condicoes. O ultimo existe para quem prefere ausencia a validade condicionada.
enum class ConditionPolicy { Automatic, Always, Never, RejectConditional };

const char* condition_policy_name(ConditionPolicy policy);   // diagnostico

}  // namespace symmath
