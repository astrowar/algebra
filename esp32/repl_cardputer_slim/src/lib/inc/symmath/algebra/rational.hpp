// Expressoes racionais — ESQUELETO (Together, Cancel, Apart).
#pragma once
#include "symmath/core/api.hpp"

#include <optional>
#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/// Coloca a soma de frações sobre denominador comum único (análogo de Together),
/// em aritmética racional exata sobre internal/poly_canon.
/// Ausência nomeada: para o motivo da recusa use `together_report()`; esta face
/// devolve identidade honesta fora do domínio.
/// Ex.: `together(1/x + 1/y)` produz `(y + x)/(x·y)` como forma canônica.
SYMMATH_API Expression together(const Expression& expression);

/// Decomposicao em frações parciais (análogo de Apart), cover-up rationais exatos.
/// Ausência honesta fora da família coberta; motivo nomeado via `apart_report()`.
/// Ex.: `apart((3*x + 5) / ((x - 1) * (x + 2)))` separa termos em 1/(x-1) e 1/(x+2).
SYMMATH_API Expression apart(const Expression& expression);
/// Variante que declara explicitamente a variável da decomposição.
SYMMATH_API Expression apart(const Expression& expression, const Expression& variable);

/// Cancela fatores comuns entre numerador e denominador.
/// ATENÇÃO: a forma cancelada pode valer em mais pontos que a original — quem precisa
/// preservar o domínio usa `cancel_with_domain()` (GuardedExpression). O motivo estruturado
/// de recusas vive no canal `cancel_report()` (DES12-F).
/// Ex.: `cancel((x^2 - 1)/(x - 1))` vale `x + 1` sob a restrição x != 1 (canal guardado).
SYMMATH_API Expression cancel(const Expression& expression);

/// Restrição de domínio registrada durante a manipulação racional (ex.: Nonzero(x - 1)).
/// Carrega UMA condição por estrutura: o consumidor não pode descartar o witness
/// sem descartar a struct.
struct DomainRestriction {
  Expression condition;
};

// Expressao junto das condicoes sob as quais ela vale. Existe porque uma forma
// simplificada pode ser definida em mais pontos que a original:
//   cancel((x^2-1)/(x-1)) == x + 1, sob a condicao x != 1.
// Mantem dominio e valor juntos, para que o consumidor nao possa descartar um sem o outro.
struct GuardedExpression {
  Expression expression;
  Assumptions conditions;
};

/// Cancel com o DOMÍNIO VIAGRANDO JUNTO: `conditions` carrega as restrições Nonzero
/// dos denominadores; cancelar nunca perde o witness original.
/// Ausência tipada: expressão nula na entrada => GuardedExpression default (tudo nulo).
/// Ex.: `cancel_with_domain((x^2-1)/(x-1))` -> x + 1 sob Nonzero(x - 1).
SYMMATH_API GuardedExpression cancel_with_domain(const Expression& expression);

// [DES12-F] Canal adjunto de recusa ESTRUTURADA (ver FrontierReport em core/failure.hpp).
// Cada report devolve o MESMO resultado da API pura correspondente mais o MOTIVO estruturado
// quando houve recusa: together/apart/cancel reportam InvalidArgument com `reason` nomeado nos
// sitos de recusa catalogados no contrato DES-12 (§2.1); em sucesso, failure==None. A identidade
// em `.expression` sob recusa e um ECO da entrada (precedencia D14), nunca um resultado.
SYMMATH_API FrontierReport together_report(const Expression& expression);
SYMMATH_API FrontierReport apart_report(const Expression& expression);
SYMMATH_API FrontierReport apart_report(const Expression& expression, const Expression& variable);
SYMMATH_API FrontierReport cancel_report(const Expression& expression);

// [DEC-01(B)] Equivalencia como FUNCAO RACIONAL com dominio comum PUBLICADO.
// Prova lhs == rhs por multiplicacao cruzada sobre o motor canonico compartilhado
// (canon_rat_functions_equal — unica verdade da normalizacao; nada de aritmetica nova aqui).
// Porta ADITIVA: o equivalent() booleano publico mantem seu contrato estrito original
// (D01 x/x e D04 0*(1/x) seguem nao provados la); esta funcao e uma porta adicional,
// nunca uma substituicao.
//
// CONTRATO DE DOMINIO: cross-multiplicacao prova igualdade no dominio COMUM. O resultado
// devolvido carrega essa fronteira: GuardedExpression.conditions = premissas dadas + todas
// as restricoes Nonzero dos denominadores sintaticos de ambos os lados (x/x vale 1 sob
// x != 0; 0*(1/x) vale 0 sob x != 0). O consumidor nao pode descartar a condicao junto
// da prova. `.expression` carrega `lhs`: sob `conditions`, lhs e rhs sao identicos.
//
// AUSÊNCIA > PALPITE: std::nullopt significa "sem prova" — formas fora do dominio
// racionalizavel (Numeric aproximado NS-05, Lambda/Hold/List..., orçamento esgotado)
// ou funções genuinamente distintas. Atomos transcendentes (sin(x), sqrt(x^2)...) entram
// como atomos OPAcos no canon: a prova continua sound no dominio comum, incluindo a
// condicao de nao-anulação do proprio átomo; identidades que exigem aritmetica
// transcendental externa (sen^2+cos^2 == 1) NAO passam por este canal.
// Pura e deterministica (contrato C1); malformado (Expressao nula) vira ausencia explicita.
SYMMATH_API std::optional<GuardedExpression>
rational_equivalent(const Expression& lhs, const Expression& rhs,
                    const Assumptions& premises = Assumptions());

/// Restrições de domínio explícitas de uma expressão (denominadores sintáticos ≠ 0).
/// Sem restrições detectáveis devolve vetor VAZIO (ausência tipada por contêiner).
/// Ex.: `domain_restrictions(rational(1, symbol("x")))` reporta Nonzero(x).
SYMMATH_API std::vector<DomainRestriction> domain_restrictions(const Expression& original);

// --- [ONDA-1/LIB item2] redução racional CANÔNICA compacta --------------------------
// MOTIVAÇÃO MEDIDA (evidence/onda1_hess_size_measure.txt): componentes da hessiana do pin Ex 6.7
// (g = x·y·(x²−y²)/(x²+y²), ReportedUnverified) nascem com ~480–530B no formato cru e NENHUMA
// forma vigente os leva abaixo de SYM_UI_MAX_TEXT=256 na borda (expand/simplify/full_simplify:
// 377–403B; together/cancel PIORAM para 505–509B; o Euclides geral multivariado trava >100s nos
// componentes diagonais — REJEITADO por custo). CAUSA RAIZ: a representação carrega potencias
// não-combinadas do MESMO denominador estrutural.
// ALGORITMO (opção (b) registrada em evidence/onda1lib_progress.md — exposição estrutural compacta
// COM certificado): distribui produto-sobre-soma, recolhe os denominadores como bases
// estruturais (Pow de expoente inteiro negativo) e combina cada termo sobre o MMC das potencias
// dessas bases — aritmética 100% CanonPoly (internal/poly_canon, dono único), bases preservadas
// FOLDADAS (pow(B,k)); o numerador resultante já sai REDUZIDO (cancelamento natural, sem GCD
// geral). Medido: os 4 componentes de Ex 6.7 saem 135–167B (<256) e batem com a redução manual
// f_xx = (−4x³y³+12xy⁵)/(x²+y²)³.
// CERTIFICADO EMBUTIDO: publica SOMENTE quando canon_rat_functions_equal prova igualdade como
// função racional com a entrada recebida (falha ⇒ recusa 'rebuild_failed' — nunca palpite).
// COTAS DA ONDA 1 (domínio declarado, ausência honesta nomeada 'outside_polynomial_domain'):
// expoentes |k| ≤ 64, folhas distribuídas ≤ 64, bases distintas ≤ 8. Zero literais novos na
// matriz: os três motivos reusados já normatizados com produtor acrescentado.
// PUREZA/DETERMINISMO: funcional (C1); render canônico DegreeDesc determinístico; exatidão Q
// preservada (critério 6); limites respeitados (critério 9). NÃO substitui simplify/equivalent:
// é normalização ADITIVA de apresentação — quem publica árvore crua (hessian) não muda nada.
/// Reduz `expression` à forma racional canônica num/den (den unitário vira o numerador direto).
/// Ausência honesta (Expression nula) fora do domínio da redução ou sob recusa nomeada do report.
/// Ex.: `rational_reduce(<componente hess Ex6.7>)` vale a fração reduzida PROVADA idêntica.
SYMMATH_API Expression rational_reduce(const Expression& expression);
/// Sibling de recusa ESTRUTURADA (padrão DES12-F): mesma decisão da face pura via corpo único
/// (`rational_reduce_report` É a dona; a face pura é value_or(nulo) do mesmo veredito).
/// Sucesso: `.expression` = forma reduzida PROVADAMENTE idêntica à entrada; falhas nomeadas:
///   InvalidArgument "null_expression"             — entrada nula;
///   InvalidArgument "outside_polynomial_domain"   — expoente/fracionamento/bases/cotas fora
///                                                   da dobra declarada acima (domínio da onda 1);
///   InvalidArgument "rebuild_failed"              — o certificado de igualdade NÃO fechou
///                                                   (defensivo: jamais publicar forma não provada).
/// REGRA DE PRECEDÊNCIA D14: sob recusa `.expression` ecoa a entrada recebida.
SYMMATH_API FrontierReport rational_reduce_report(const Expression& expression);

}  // namespace symmath
