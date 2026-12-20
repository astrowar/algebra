// internal/literal.hpp — predicados literais sobre Expression: dona única.
// Antes: cópias idênticas/paralelas em rules.cpp, trig_identities.cpp, simplify_detail.cpp,
// trigonometric.cpp e complex.cpp (ver docs/audit_duplicidade_unificacao.md, F5).
// Semântica ESTRUTURAL: só nó Rational (try_rational). Quem precisa de fold (ex. add(1,-1))
// deve compor com o fold exato do seu módulo — é o caso de engine/rules.cpp::integer_literal,
// deliberadamente NÃO migrado para cá (fold-aware != estrutural).
#pragma once

#include <optional>

#include "symmath/core/expression.hpp"

namespace symmath::internal {

// Valor inteiro de um literal Rational que cabe em long long; nullopt caso contrário.
std::optional<long long> integer_value(const Expression& expr);

// true se expr é literal Rational inteiro (sem exigência de caber em long long).
bool is_integer_exponent(const Expression& expr);

// true se expr é o literal inteiro `value` (nó Rational).
bool is_literal(const Expression& expr, long long value);

// Pow com expoente inteiro negativo (nó Rational): devolve -expoente; nullopt caso contrário.
std::optional<long long> negative_integer_exponent(const Expression& expr);

// Pow com expoente inteiro par >= 2 (nó Rational): devolve o expoente; nullopt caso contrário.
std::optional<long long> even_exponent_at_least_two(const Expression& expr);

}  // namespace symmath::internal
