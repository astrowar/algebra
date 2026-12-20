// internal/eval.hpp — esqueleto recursivo único de avaliação por árvore.
// Antes: Add/Mul/Pow/Fn recursivos reimplementados em numeric/num_detail (eval_node,
// sample_node), inequalities/analysis (eval_exact, eval_double) e linalg/vector_geometry
// (rational_tree_value) — ver docs/audit_duplicidade_unificacao.md, §1.3.
// O que é genérico aqui: o LAÇO (filhos, propagação de ausência, ordem fixa de avaliação).
// O que fica por chamador (políticas, por contrato): folha (Rational/Numeric/Symbol/constantes),
// potência (exato capado vs std::pow vs raiz perfeita), função (notáveis vs cmath vs recusada)
// e o valor de Add/Mul vazios (nullopt no num_detail; 0/1 no analysis::eval_double).
// Ausência de um filho propaga nullopt — nunca elemento neutro (proibido "palpite").
#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath::internal {

template <typename Domain, typename Leaf, typename Add, typename Mul, typename Pow, typename Fn>
std::optional<Domain> eval_tree(const Expression& expr, Leaf leaf, Add add, Mul mul, Pow pow_fn,
                                Fn fn_policy, std::optional<Domain> empty_add = std::nullopt,
                                std::optional<Domain> empty_mul = std::nullopt) {
  auto visit = [&](auto&& self, const Expression& node) -> std::optional<Domain> {
    if (node.is_null()) return std::nullopt;
    switch (node.type()) {
      case NodeType::Add: {
        const auto args = node.args();
        if (args.empty()) return empty_add;
        auto acc = self(self, args.front());
        if (!acc) return std::nullopt;
        for (std::size_t i = 1; i < args.size(); ++i) {
          const auto next = self(self, args[i]);
          if (!next) return std::nullopt;
          acc = add(*acc, *next);
        }
        return acc;
      }
      case NodeType::Mul: {
        const auto args = node.args();
        if (args.empty()) return empty_mul;
        auto acc = self(self, args.front());
        if (!acc) return std::nullopt;
        for (std::size_t i = 1; i < args.size(); ++i) {
          const auto next = self(self, args[i]);
          if (!next) return std::nullopt;
          acc = mul(*acc, *next);
        }
        return acc;
      }
      case NodeType::Pow: {
        const auto args = node.args();
        if (args.size() != 2) return std::nullopt;
        const auto base = self(self, args[0]);
        const auto exponent = self(self, args[1]);
        if (!base || !exponent) return std::nullopt;
        return pow_fn(*base, *exponent);
      }
      case NodeType::Fn: {
        const auto args = node.args();
        if (args.size() != 1) return std::nullopt;
        const auto arg = self(self, args[0]);
        if (!arg) return std::nullopt;
        return fn_policy(node, *arg);
      }
      default: return leaf(node);
    }
  };
  return visit(visit, expr);
}

}  // namespace symmath::internal
