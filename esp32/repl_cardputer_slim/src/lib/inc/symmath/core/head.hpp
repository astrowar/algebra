// Cabeçalhos extensíveis — identidade tipada da "cabeça" de uma expressão.
//
// NodeType classifica a especie de no do nucleo (enumeracao fechada); Head responde
// "sob qual identidade esta expressao", incluindo definicoes do usuario. Sem isso o
// Rule Engine precisaria tratar cabecalhos internos e funcoes definidas pelo usuario
// em categorias incompativeis.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"

namespace symmath {

enum class HeadKind { Structural, Symbolic, Functional };

class Head {
 public:
  SYMMATH_API Head() = default;

  // Cabecalhos estruturais do nucleo (Add, Mul, Pow, Fn, Lambda, Apply, Hold, List...).
  SYMMATH_API static Head structural(NodeType type);
  // Definicao associada a um simbolo (f[x_] := ..., Plus, Pi).
  SYMMATH_API static Head symbolic(Identifier symbol);
  // Termo funcional arbitrario (outro expression usado como cabeca).
  // [CONSTREF] const& em vez de por-valor: os unicos consumidores (head() em head.cpp)
  // passam lvalue, entao o corpo copia direto para term_ — a copia+movimento do parametro
  // anterior (par atomico de refcount em shared_ptr) desaparece. Rvalues continuavam moveis,
  // mas nenhum chamador existe fora do TU; assinatura publicas permanece source-compatible.
  SYMMATH_API static Head functional(const Expression& term);

  SYMMATH_API HeadKind kind() const { return kind_; }
  SYMMATH_API NodeType structural_type() const;      // NodeType::Rational quando nao for estrutural
  SYMMATH_API Identifier symbolic_name() const;      // Identifier() vazio quando nao for simbolico
  SYMMATH_API Expression functional_term() const;    // Expression() quando nao for funcional

  SYMMATH_API bool operator==(const Head& other) const;
  SYMMATH_API bool operator!=(const Head& other) const { return !(*this == other); }

 private:
  HeadKind kind_ = HeadKind::Structural;
  NodeType structural_type_ = NodeType::Rational;
  Identifier symbol_;
  Expression term_;
};

/// Cabeçalho de QUALQUER expressão, incluindo termos de usuário:
/// Structural ( NodeType ), Symbolic (definições/own-values) ou Functional (termo arbitrário).
/// É a visão extensível que o Rule Engine consulta; `expression_head` continua sendo o
/// enumerador fechado do núcleo.
/// Ex.: `head(add({x,y})).kind() == HeadKind::Structural`.
SYMMATH_API Head head(const Expression& expression);

/// Nome diagnóstico do discriminador (borda humana; nunca semântica).
SYMMATH_API std::string_view head_kind_name(HeadKind kind);  // diagnostico

}  // namespace symmath
