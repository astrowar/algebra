// simplify_detail.hpp — camada PRIVADA compartilhada por polynomial/rational/simplify
// (módulo algebra-simplify-rational). Não é API pública.
//
// Tudo que envolve a forma canônica passa por internal/poly_canon: este arquivo apenas
// adapta a entrada/saída (Expression <-> CanonPoly) e adiciona as operações de nível
// polinômico/racional (renderização, razão de polinômios, gcd, avaliações exatas).
// Convencion de renderização (determinística): soma ordenada por grau total DECRESCENTE
// (empate: chave-átomo descendente); dentro do monômio, coeficiente primeiro e depois
// átomo^expoente em ordem crescente de chave.
#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "internal/poly_canon.hpp"

namespace symmath {
namespace algebra_detail {

// ÚNICO tipo de registro átomo→árvore: alias do CanonAtoms de poly_canon (sem segunda definição).
using AtomMap = CanonAtoms;

// Átomos expressionalmente presentes na árvore (Symbol/Constant/Fn), com suas chaves canônicas.
std::optional<AtomMap> collect_atoms(const Expression& expr, CanonBudget& budget);


// CanonPoly -> Expression. std::nullopt quando algum átomo da chave não está em `atoms`
// (ausência honesta; quem chama decide o fallback).
std::optional<Expression> render_poly(const CanonPoly& poly, const AtomMap& atoms);

// [POLÍTICA-STRINGS docs/politica_strings.md] consultas internas por AtomId internado — o texto
// da chave é detalhe da tabela do DONO (internal/atom_intern.hpp), nunca chave transitória.
bool mono_mentions(const MonoKey& mono, AtomId atom);
long long degree_in(const MonoKey& mono, AtomId atom);   // -1 quando ausente

// Consultas univariadas sobre o polinômio inteiro.
bool poly_univariate_in(const CanonPoly& poly, AtomId atom);  // só `atom` aparece
bool poly_mentions(const CanonPoly& poly, AtomId atom);
long long poly_degree_in(const CanonPoly& poly, AtomId atom);   // -1 quando ausente

// Avaliação EXATA de um polinômio univariado em um racional (todos os monômios devem ser
// só `atom`; nullopt caso contrário ou se o orçamento esgotar).
std::optional<Rational> poly_eval_at(const CanonPoly& poly, AtomId atom,
                                     const Rational& value, CanonBudget& budget);

// --- Razão de polinômios num/den ---------------------------------------------------

struct RatFn {
  CanonPoly num;
  CanonPoly den;
};

std::optional<RatFn> rf_from_expr(const Expression& expr, const Assumptions& assumptions,
                                  CanonBudget& budget);
std::optional<RatFn> rf_add(const RatFn& left, const RatFn& right, CanonBudget& budget);
std::optional<RatFn> rf_mul(const RatFn& left, const RatFn& right, CanonBudget& budget);
std::optional<RatFn> rf_reciprocal(const RatFn& fn, CanonBudget& budget);   // exige num != 0
std::optional<RatFn> rf_pow(const RatFn& fn, long long exponent, CanonBudget& budget);
bool rf_den_is_one(const RatFn& fn);
// Cancela o gcd num/den quando há UM átomo compartilhado e ambos são univariados nele;
// fora desse domínio devolve o próprio fn (ausência de cancelamento, nunca palpite).
std::optional<RatFn> rf_reduce(const RatFn& fn, CanonBudget& budget);
// Conversão para Expression; nullopt se algum átomo canônico não está em `atoms`
// (defensivo: nunca acontece quando o ÁtomMap vem da mesma árvore de origem).
std::optional<Expression> rf_to_expr(const RatFn& fn, const AtomMap& atoms);

// Gcd MÔNICO (Euclides) de dois polinômios univariados do MESMO átomo; nullopt quando os
// operandos não estão no domínio suportado ou um dos dois é zero com o outro também.
std::optional<CanonPoly> poly_gcd(const CanonPoly& a, const CanonPoly& b, CanonBudget& budget);

// --- Domínio ------------------------------------------------------------------------

// Bases de Pow com expoente inteiro negativo (denominadores estruturais), pré-ordem, dedup.
void collect_denominators(const Expression& expr, std::vector<Expression>& out);

// Forma linear c*v + d extraída de um canon univariado; slope != 0 exigido.
struct LinearForm {
  Expression variable;
  Rational slope;
  Rational intercept;
};
std::optional<LinearForm> as_linear(const CanonPoly& poly, AtomId atom,
                                    const Expression& variable);
Rational linear_root(const LinearForm& form);   // raiz -intercept/slope (form já valida slope!=0)

// --- [DES12-F] Recusa NOMEADA ----------------------------------------------------------
// Resultado rotulado com o motivo estruturado da operacao que o produziu. reason==nullptr quando
// a operacao concluiu dentro dos limites; caso contrario e um literal diagnostico ASCII que
// nomeia o sitio de recusa (canal FrontierReport.publico). Permite que as APIs *_report e as
// APIs puras antigas compartilhem UMA unica implementacao (fonte unica, sem logica duplicada):
// a API pura ignora `reason`, o report o carrega.
struct Tagged {
  Expression expr;
  const char* reason = nullptr;
};

}  // namespace algebra_detail
}  // namespace symmath