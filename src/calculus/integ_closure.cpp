// integ_closure.cpp — antiderivação por fechamento de órbita sob derivação (UNIDADE 7e).
// Técnica genérica (coeficientes indeterminados como álgebra linear exata): ver cabeçalho.
// Fonte da família: G&R 2.663-2.666 (exp·trig e x·exp·trig); nada aqui memoriza integrais —
// apenas D, expand/fold e um Gauss em Racionais com inteiros arbitrários.
#include "integ_closure.hpp"

#include "calc_detail.hpp"
#include "integ_trigpow.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/format.hpp"
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/rat_detail.hpp"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace symmath {
namespace calc_integ {
namespace {

// Coordenadas de um elemento na base: chave = forma canônica do átomo; valor = coeficiente.
using Coord = flat_ordered_map<std::string, Rational>;   // [MAP-VECTOR] ordem léxica idêntica ao std::map substituído

constexpr int kOrbitCap = 8;        // teto honesto: órbitas que não fecham antes disso → nullopt
constexpr std::size_t kElementNodeCap = 300;  // guarda anti-explosão: elementos gigantes abortam

/**
 * @details Contagem de nós da AST (guarda local e barata: orbitas que NÂO fecham podem crescer geometricamente por passo; o teto mantém a execução linear e determinística).
 * @return std::size_t produzido pela operação.
 */
std::size_t orbit_node_count(const Expression& node) {
  if (node.is_null()) return 0;
  std::size_t total = 1;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    total += orbit_node_count(arg);
  }
  return total;
}

/**
 * @details Guarda barata: a técnica só dispara quando há famílias transcendenciais no integrando.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note [CAT-C] pertinência via CATÁLOGO (TRA-33): conjunto exp-family7 = kTranscendentalSurface,
 * declarado UMA vez em src/internal/fn_catalog.cpp (mesmos elementos, gate preservado).
 */
bool has_exp_fn_family(const Expression& node) {
  if (node.is_null()) return false;
  if (node.type() == identity_of(FunctionalNodeType::Fn) &&
      internal::fn_in_family(node.fn_kind(), internal::kTranscendentalSurface))
    return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    if (has_exp_fn_family(arg)) return true;
  }
  return false;
}

/**
 * @details Termos aditivos de uma expressão normalizada (chain de Add achatada; caso único = 1 termo).
 * @return Vetor produzido pela operação.
 */
std::vector<Expression> additive_terms(const Expression& expr) {
  std::vector<Expression> terms;
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
      const Expression arg = ast_arg_at(expr, ast_arg_i);
      terms.push_back(arg);
    }
    return terms;
  }
  terms.push_back(expr);
  return terms;
}

/**
 * @details Decomposição de UM termo em coeficiente racional × parte atômica; a chave é a forma do átomo.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool split_mul_term(const Expression& term, Rational& coeff, Expression& atom) {
  coeff = Rational{1};
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) {
    const auto literal = term.try_rational();
    if (literal) { coeff = *literal; atom = term; return true; }   // constante é átomo próprio
    atom = term;
    return true;
  }
  std::vector<Expression> rest;
  bool seen_literal = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
    const Expression factor = ast_arg_at(term, ast_arg_i);
    const auto literal = factor.try_rational();
    if (literal && !seen_literal) { coeff = *literal; seen_literal = true; continue; }
    rest.push_back(factor);
  }
  if (rest.empty()) { atom = term; return true; }        // só literal: mantém como constante
  atom = rest.size() == 1 ? rest.front() : make_mul(rest);
  return true;
}

/**
 * @details Coordenadas completas de um elemento normalizado; soma coeficientes de chaves repetidas.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Coord> coordinates_of(const Expression& element) {
  if (element.is_null()) return std::nullopt;
  Coord out;
  for (const Expression& term : additive_terms(element)) {
    Rational coeff{1};
    Expression atom;
    if (!split_mul_term(term, coeff, atom)) return std::nullopt;
    const std::string key = format(atom);
    const auto merged = canon_rat_add(out.count(key) ? out.at(key) : Rational{0}, coeff);
    if (merged.is_zero()) out.erase(key); else out[key] = merged;
  }
  return out;
}

/**
 * @details União determinística (ordem de primeira aparição) das chaves das colunas dadas.
 * @return Vetor produzido pela operação.
 */
std::vector<std::string> union_keys(const std::vector<Coord>& columns) {
  std::vector<std::string> keys;
  for (const auto& column : columns)
    for (const auto& entry : column)
      if (std::find(keys.begin(), keys.end(), entry.first) == keys.end()) keys.push_back(entry.first);
  return keys;
}


/**
 * @details Tenta escrever `target` nas coordenadas das colunas (chaves fora da união → false imediato).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool express_in(const std::vector<Coord>& columns, const Coord& target,
                std::vector<Rational>& solution) {
  const std::vector<std::string> keys = union_keys(columns);
  for (const auto& entry : target)
    if (std::find(keys.begin(), keys.end(), entry.first) == keys.end()) return false;
  // Eliminacao pelo DONO UNICO do nucleo exato em Racionais: linalg/rat_detail::rat_gauss_solve
  // (consistencia PROVADA por pivot-do-RHS + particular com livres zero — contrato identico ao
  // que esta unidade precisava; evita uma segunda verdade de Gauss-Jordan no repo).
  detail::RatGrid matrix;
  detail::RatVec rhs;
  for (const auto& key : keys) {
    detail::RatVec row;
    for (const auto& column : columns) row.push_back(column.count(key) ? column.at(key) : Rational{0});
    matrix.push_back(std::move(row));
    rhs.push_back(target.count(key) ? target.at(key) : Rational{0});
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.consistent || !solved.decided) return false;
  solution = solved.particular;
  return true;
}

/**
 * @details Derivada normalizada do próximo elemento: D + reescritas mecânicas (base piragráfica, conversão definicional, distributividade) para que átomos de passos sucessivos casem.
 * @return Expression produzido pela operação.
 */
std::optional<Expression> next_orbit_element(const Expression& element,
                                             const Expression& var) {
  const auto derivative = differentiate(element, var);
  if (derivative.is_null()) return std::nullopt;   // D indecidível (ex.: abs): ausência, não trap
  const auto rewritten = power_basis_normalize(hyperbolic_definition_pass(derivative));
  if (rewritten.is_null()) return std::nullopt;
  const Expression expanded = calc_detail::fold_exact(expand(rewritten));
  return expanded.is_null() ? std::nullopt : std::optional<Expression>{expanded};
}

struct OrbitClosure {
  std::vector<Expression> elements;     // f_0..f_{m-1}: base fechada
  std::vector<Coord> coords;            // coordenadas de cada elemento na base
  std::vector<Rational> dependency;     // D[f_{m-1}] = Σ_j dependency[j]·f_j
};

/**
 * @details Constrói a órbita até a PRIMEIRA dependência linear (ou esgota o teto → nullopt honesto).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<OrbitClosure> build_closure(const Expression& integrand, const Expression& var) {
  OrbitClosure closure;
  const auto initial = coordinates_of(integrand);
  if (!initial) return std::nullopt;
  closure.elements.push_back(integrand);
  closure.coords.push_back(*initial);
  while (closure.elements.size() < static_cast<std::size_t>(kOrbitCap)) {
    const auto next_opt = next_orbit_element(closure.elements.back(), var);
    if (!next_opt) return std::nullopt;   // D/expansão ausente: ausência honesta
    const Expression& next = *next_opt;
    if (orbit_node_count(next) > kElementNodeCap) return std::nullopt;   // cresce demais: ausência
    const auto coords = coordinates_of(next);
    if (!coords) return std::nullopt;
    std::vector<Rational> mixture;
    if (express_in(closure.coords, *coords, mixture)) {
      closure.dependency = mixture;      // span fechado: D[f_{m-1}] vive na base
      return closure;
    }
    closure.elements.push_back(next);
    closure.coords.push_back(*coords);
  }
  return std::nullopt;                   // teto atingido sem fechamento: ausência honesta
}

/**
 * @details Soma ponderada: Σ_i dep[i]·coord(f_i) — coordenadas de D[f_{m-1}] na base fechada.
 * @return Coord produzido pela operação.
 */
Coord scaled_dependency(const std::vector<Rational>& dep, const std::vector<Coord>& coords) {
  Coord out;
  for (std::size_t i = 0; i < dep.size() && i < coords.size(); ++i) {
    if (dep[i].is_zero()) continue;
    for (const auto& entry : coords[i]) {
      const auto start = out.count(entry.first) ? out.at(entry.first) : Rational{0};
      const auto merged = canon_rat_add(start, canon_rat_mul(dep[i], entry.second));
      if (merged.is_zero()) out.erase(entry.first); else out[entry.first] = merged;
    }
  }
  return out;
}

/**
 * @details Coeficientes indeterminados: P = Σ p_j·f_j com D(P) = f vira M·p = coord(f_0), onde as colunas de M são as coordenadas de D[f_j] na base fechada.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Gauss EXATO decide.
 */
std::optional<std::vector<Rational>> indeterminate_coeffs(const OrbitClosure& closure) {
  const std::size_t size = closure.elements.size();
  std::vector<Coord> columns(size);
  for (std::size_t j = 0; j + 1 < size; ++j) columns[j] = closure.coords[j + 1];
  columns[size - 1] = scaled_dependency(closure.dependency, closure.coords);
  std::vector<Rational> solution;
  if (!express_in(columns, closure.coords.front(), solution)) return std::nullopt;
  bool nontrivial = false;
  for (const auto& coeff : solution) nontrivial = nontrivial || !coeff.is_zero();
  // Solução toda-zero só é legítima para integrando ZERO (primitiva constante 0); caso
  // contrário o sistema era DEGENERADO (órbita algébrica sem átomo linear) → ausência honesta.
  if (!nontrivial && !closure.coords.front().empty()) {
    for (const auto& entry : closure.coords.front()) nontrivial = !entry.second.is_zero();
    if (!nontrivial) return std::nullopt;
  } else if (!nontrivial) {
    return std::nullopt;   // integrando identicamente nulo já tem linha própria no motor
  }
  return solution;
}

/**
 * @details Combina os elementos da órbita nos coeficientes encontrados (construção final da primitiva).
 * @return Expression produzido pela operação.
 */
Expression combine_elements(const OrbitClosure& closure, const std::vector<Rational>& coeffs) {
  std::vector<Expression> pieces;
  for (std::size_t j = 0; j < closure.elements.size(); ++j) {
    if (coeffs[j].is_zero()) continue;
    pieces.push_back(calc_detail::fold_exact(make_mul({canon_rat_expr(coeffs[j]), closure.elements[j]})));
  }
  if (pieces.empty()) return number(0);
  return pieces.size() == 1 ? pieces.front()
                            : calc_detail::fold_exact(make_add(pieces));
}

}  // namespace

std::optional<Expression> closure_antiderivative(const Expression& integrand,
                                                 const Expression& var) {
  if (!has_exp_fn_family(integrand)) return std::nullopt;   // fora da família: nem tenta
  const auto normalized = calc_detail::fold_exact(expand(integrand));
  const auto closure = build_closure(normalized, var);
  if (!closure) return std::nullopt;                     // órbita não fecha: ausência honesta
  const auto coefficients = indeterminate_coeffs(*closure);
  if (!coefficients) return std::nullopt;                // sistema inconsistente: ausência honesta
  return combine_elements(*closure, *coefficients);
}

}  // namespace calc_integ
}  // namespace symmath
