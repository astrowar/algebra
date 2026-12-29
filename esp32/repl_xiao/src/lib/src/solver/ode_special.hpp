// Descritor + casamento em camadas de funções especiais DEFINIDAS por EDO (EDO-008).
// Header PRIVADO do módulo solver-symbolic (mesmo padrão de solve_detail.hpp/trig_solve.hpp):
// a superfície pública vive em include/symmath/solver/ode_exact.hpp (adições da fase EDO-008).
//
// Arquitetura: o descritor de cada família é DADO CONSTANTE (tabela POD em flash: sinais da
// regra de derivada + tipo da recorrência de ordem); o casamento lê os coeficientes c_k(x) da
// OdeSpec como Laurent em x, propõe (peso a, escala b, mudança c, família) e o VERIFICADOR DE
// RESÍDUO audita a proposta substituindo-a na equação ORIGINAL usando a regra de derivada do
// descritor + a recorrência para normalizar ordens deslocadas. Sem prova ⇒ ausência tipada.
#pragma once

#include "symmath/solver/ode_exact.hpp"

namespace symmath {
namespace special {

/**
 * @details Executa a cascata completa de casamento da classe SpecialODE, preenchendo o resultado do núcleo somente com famílias cuja prova de resíduo feche.
 * @param spec especificação da EDO de função especial
 * @return família verificada quando o casamento e a prova fecham; ausência com FailureKind nomeado em qualquer outra saída.
 */
SymbolicOdeResult solve_special_ode(const OdeSpec& spec);

}  // namespace special
}  // namespace symmath