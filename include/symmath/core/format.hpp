// Formatador — unica fronteira do sistema capable de produzir texto.
//
// Nada da semantica depende disto: expressoes, hipoteses e motivos de parada sao
// comparados por igualdade estrutural/enum, nunca por string. O formato atual e um
// dump prefixado estavel (add(x,mul(2,y)), pow(x,3), sin(x)) porque nao ha ainda
// notacao matematica nem tabela de precedencia.
#pragma once

#include <initializer_list>
#include <string>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

std::string format(const Expression& expression);

std::string format(const Assumption& assumption);
std::string format(const Assumptions& assumptions);

// Impressão SEM alocação (D25): escreve em buffer do chamador e devolve quantos bytes foram
// necessários. Se `capacity` é insuficiente, devolve o tamanho exigido e NÃO escreve truncateado
// silenciosamente — em alvo embarcado, output parcial passaria por sucesso.
//
// Conveniência: capacidade 0 serve para sondar o tamanho antes de reservar.
std::size_t format_into(const Expression& expression, char* buffer, std::size_t capacity);

std::string join(const std::initializer_list<Expression>& expressions,
                 const std::string& separator = "\n");

}  // namespace symmath
