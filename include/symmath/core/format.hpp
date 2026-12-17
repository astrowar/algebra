// Formatador — unica fronteira do sistema capable de produzir texto.
// [POLÍTICA DE STRINGS docs/politica_strings.md] Este header é BORDA declarada: o internal nunca
// constrói texto por conta própria; identidade textual vive no DONO central
// src/internal/atom_intern.hpp e só atravessa estas bordas como std::string aqui. É também o
// ponto onde o backing futuro char[N]/arena se localize sem tocar consumidores.
//
// Nada da semantica depende disto: expressoes, hipoteses e motivos de parada sao
// comparados por igualdade estrutural/enum, nunca por string. O formato atual e um
// dump prefixado estavel (add(x,mul(2,y)), pow(x,3), sin(x)) porque nao ha ainda
// notacao matematica nem tabela de precedencia.
#pragma once
#include "symmath/core/api.hpp"

#include <initializer_list>
#include <string>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

/// Dump prefixado estável da AST (`add(x,mul(2,y))`, `pow(x,3)`, `sin(x)`).
/// Expressão nula imprime exatamente `"<null>"` — ausência visível, nunca string vazia ambígua.
/// Ex.: `format(rational(-1, 2)) == "-1/2"`; `format(Expression()) == "<null>"`.
SYMMATH_API std::string format(const Expression& expression);

/// Uma hipótese como texto diagnosticável (`positive(x)`, `greater(x, 0)`...).
SYMMATH_API std::string format(const Assumption& assumption);
/// Conjunção completa como texto; coleção vazia formata como ausência explícita.
SYMMATH_API std::string format(const Assumptions& assumptions);

// Impressão SEM alocação (D25): escreve em buffer do chamador e devolve quantos bytes foram
// necessários. Se `capacity` é insuficiente, devolve o tamanho exigido e NÃO escreve truncateado
// silenciosamente — em alvo embarcado, output parcial passaria por sucesso.
//
// Conveniência: capacidade 0 serve para sondar o tamanho antes de reservar.
SYMMATH_API std::size_t format_into(const Expression& expression, char* buffer, std::size_t capacity);

// Mesma garantia para hipóteses: em alvo embarcado, imprimir conjunção não deveria exigir std::string.
SYMMATH_API std::size_t format_into(const Assumptions& assumptions, char* buffer, std::size_t capacity);

/// Concatena os dumps de várias expressões com o separador dado (default quebra de linha).
/// Borda puramente textual: nada da semântica depende disto.
/// Ex.: `join({symbol("a"), symbol("b")}, ", ")` une os dois dumps com vírgula.
SYMMATH_API std::string join(const std::initializer_list<Expression>& expressions,
                 const std::string& separator = "\n");

#ifdef SYMMATH_NO_IO
// Perfil embarcado: sem stream nenhum. A saida usa format_into(expr, buffer, capacidade), que
// escreve sem alocar nem puxar iostream/locale para o firmware.
#else
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Expression& expression);
#endif

}  // namespace symmath
