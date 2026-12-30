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

#include "symmath/core/assumptions_fwd.hpp"  // so declaracoes: const Assumptions&
#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression&

namespace symmath {

/**
 * @details Formata uma expressão como dump prefixado estável.
 * @param expression Expressão formatada.
 * @return Texto prefixado; "<null>" para expressão nula.
 */
SYMMATH_API std::string format(const Expression& expression);

/**
 * @details Formata uma hipótese como texto diagnosticável.
 * @param assumption Hipótese formatada.
 * @return Texto diagnosticável da hipótese.
 */
SYMMATH_API std::string format(const Assumption& assumption);
/**
 * @details Formata uma coleção de hipóteses como conjunção textual.
 * @param assumptions Coleção formatada.
 * @return Texto da conjunção; ausência explícita quando vazia.
 */
SYMMATH_API std::string format(const Assumptions& assumptions);

/**
 * @details Escreve a formatação de uma expressão em buffer do chamador sem alocar.
 * @param expression Expressão formatada.
 * @param buffer Buffer de destino.
 * @param capacity Capacidade do buffer.
 * @return Bytes necessários; se insuficiente, não escreve truncado.
 * @note Capacidade 0 serve para sondar o tamanho.
 */
SYMMATH_API std::size_t format_into(const Expression& expression, char* buffer, std::size_t capacity);

/**
 * @details Escreve a formatação de hipóteses em buffer do chamador sem alocar.
 * @param assumptions Coleção formatada.
 * @param buffer Buffer de destino.
 * @param capacity Capacidade do buffer.
 * @return Bytes necessários; se insuficiente, não escreve truncado.
 * @note Capacidade 0 serve para sondar o tamanho.
 */
SYMMATH_API std::size_t format_into(const Assumptions& assumptions, char* buffer, std::size_t capacity);

/**
 * @details Concatena os dumps de várias expressões com um separador.
 * @param expressions Expressões concatenadas.
 * @param separator Separador entre dumps.
 * @return Texto concatenado.
 */
SYMMATH_API std::string join(const std::initializer_list<Expression>& expressions,
                 const std::string& separator = "\n");

#ifdef SYMMATH_NO_IO
// Perfil embarcado: sem stream nenhum. A saida usa format_into(expr, buffer, capacidade), que
// escreve sem alocar nem puxar iostream/locale para o firmware.
#else
/**
 * @details Imprime uma expressão via o formatador único.
 * @param os Stream de saída.
 * @param expression Expressão impressa.
 * @return O stream.
 */
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Expression& expression);
#endif

}  // namespace symmath
