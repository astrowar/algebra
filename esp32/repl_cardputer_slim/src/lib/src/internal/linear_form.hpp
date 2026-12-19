// linear_form.hpp — DONO ÚNICO da leitura de FORMA LINEAR a·v + b sobre a AST.
//
// [DESIG-FASE2/REUSE — arbitragem do dono] Antes desta unidade existiam DUAS implementações do
// conceito "coeficiente afim em x": o leitor paramétrico de solve.cpp (read_x_term →
// read_param_coeffs → parametric_linear_root, rota exp/log/Bhaskara) e o linearize local das
// desigualdades (normalize_linear). Lei da casa (precedente REUSE/CANON 51ec302; contrato
// "nenhuma segunda verdade aritmética" de internal/rat_detail.hpp): funcionalidades não se
// duplicam. Este módulo consolida a EXTRAÇÃO AFIM — algoritmo IDÊNTICO ao probado pelo solver
// (achatamento aditivo canon_flatten + decomposição por termo + montagem canônica dos slots),
// com comportamento observável byte-a-byte preservado para ambas as rotas. As camadas SEMÂNTICAS
// continuam com cada dono: solve mantém root=(-b)/a + condições nonzero(líder); inequalities
// acrescenta a decisão de SENTIDO via sinal do líder (SignAnalysis/ordem canônica em Q).
//
// Aritmética exclusivamente canônica (canon_rat_* / fabricas do core); sem estado global; puro.
#pragma once

#include <optional>

#include "symmath/core/expression.hpp"

namespace symmath {
namespace internal {

/// Forma linear lida de `expr` na variável `var`: coeff·var + rest.
/// NULO em qualquer campo significa AUSENTE (= zero — regressão SOLV-001: slot ausente nunca é
/// unidade). Os campos são Expressões da própria AST (o líder pode ser paramétrico/simbólico —
/// a decisão sobre ele é papel do consumidor, nunca deste leitor).
struct LinearForm {
  Expression coeff;   // líder 'a' (grau 1); nulo = ausente
  Expression rest;    // constante 'b' (grau 0); nulo = ausente
};

/// Lê `expr` como forma linear em `var`. Recusa honesta (nullopt — ausência tipada, jamais
/// palpite) quando: algum termo tem grau ≠ 0/1 na variável (x², x^-1...), há material de
/// coeficiente que MENCIONA a variável (sin(x)·x etc.), ou expoente de pow(var,n) não-inteiro.
///Montagem determinística espelhando o algoritmo histórico do solver: termos zerados são
/// ignorados; líderes/constantes de múltiplos termos acumulam por make_add na ordem de
/// primeira aparição; materiais de coeficiente de um termo montam por make_mul na ordem
/// encontrada; coeficiente unitário vira number(1) apenas quando o termo é a própria variável.
std::optional<LinearForm> linear_form(const Expression& expr, const Expression& var);

}  // namespace internal
}  // namespace symmath