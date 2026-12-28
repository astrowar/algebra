// Operacoes vetoriais de calculo multivariado — SPRINT-1 (docs/design/api_propostas_calculo.md
// N1/N2/N10; docs/design/repl_roadmap.md Sprint 1). COSTURA PURA sobre as peças já medidas no
// núcleo: differentiate/differentiate_with_reason (regras formais de derivacao), substitute/
// n_evaluate (structural.hpp), equivalent/expand (canonizacao) e os tipos linalg existentes
// (Matrix/Vector). Nenhuma máquina nova: nenhum radical novo, nenhuma tabela nova (ROM
// [MEDIR-DEPOIS] conforme lição ROM-04 / size_ledger §14).
//
// Disciplina da casa aplicada a TODAS as operações daqui:
//   * recusas estruturadas com literais canônicos da failure_matrix (family Calculus, bloco
//     append-only no fim das linhas calculus) — nomes diagnósticos só atravessam a borda;
//   * ausência honesta: componente fora das regras de derivação BLOQUEIA o canal com índice e
//     motivo (verbatim o contrato de DerivativeVectorResult) — jamais placeholder silencioso;
//   * entrada estruturalmente inválida (campo não é nó List, nº de variáveis errado, dimensão
//     do ponto ≠ nº de variáveis) segue a política de dot/matmul/cross: reject() nomeado;
//   * [ONDA-1/LIB item3] DiffVar com ordem NÃO inteira-não-negativa (negativa/fracionária/
//     simbólica/nula/fora-do-intervalo) é RECUSA NOMEADA 'diff_order_not_positive_int'
//     (Calculus×InvalidArgument; zero permanece identidade legítima ∂⁰f=f) — nas portas
//     multivariadas o caso negativo NÃO lança mais domain_error (contrato escalar de
//     differentiate(expr,var,long long) mantém o reject original);
//   * exatidão preservada quando exata: componentes saem como árvores Q-exatas (canon_rat_*
//     dentro do motor de derivação); nada aproxima nem decimaliza (D29/T02);
//   * simetria SCHWARZ visível: hessian publica VerifiedSymmetric somente sob PROVA
//     (expand+equivalent par a par); falha de prova ⇒ ReportedUnverified COM as mistas
//     legítimas apresentadas — pin Ex 6.7 (g=xy(x²−y²)/(x²+y²): f_xy(0,0)=−1 ≠ f_yx(0,0)=+1)
//     nunca crasha nem simetriza em silêncio (o inverso do que WL faz com D duas vezes);
//   * determinismo (contrato C1): mesmos argumentos ⇒ mesma árvore ⇒ mesmo formato, sempre.
//
// Desvios declarados da minuta da spec (motivo: critério obrigatório 8 do roadmap exige canal
// de recusa nomeado, que uma assinatura cru não carrega):
//   * jacobian devolve JacobianResult (não Expression cru) — o campo recusa/blocked precisa
//     de onde morar;
//   * classify_critical_point NÃO consome QuadraticFormReport de N8 (N8 ficou fora deste
//     sprint por decisão de escopo do coordenador); o laço interno de decisão usa os mesmos
//     menores-líderes exactos que N8 especificará, e o Report publica a Hessiana no ponto
//     (hessian_at_point) para auditoria — a fusão com N8 fica pronta para merge sequencial.
#pragma once

#include <cstddef>
#include <initializer_list>
#include <optional>
#include <vector>

#include "symmath/calculus/differentiate.hpp"   // DiffVar/diff_var — variáveis com ordem
#include "symmath/calculus/integrate.hpp"       // IntegrationResult/IteratedRange (L-COV line/green)
#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"             // FailureKind
#include "symmath/linalg/matrix.hpp"            // Matrix/Vector

namespace symmath {

// --- N1: gradient / jacobian / hessian ---------------------------------------

// Gradiente ∇f = (∂₁f,…,∂ₙf). Contrato espelho de DerivativeVectorResult: components é o
// prefixo calculado; blocked_at nomeia o primeiro componente fora do domínio das regras com o
// motivo próprio (differentiate_with_reason propaga 'derivative_chain_undetermined'; ausência
// motivo próprio (canal tipado: a ausência geral das regras nomeia por FailureKind sem literal
// novo — trava [OAD-103]; 'derivative_chain_undetermined' propaga com seu par InvalidArgument). Vars vazias = InvalidArgument nomeado
// ('vector_ops_empty_vars'); f que não é expressão escalar coberta compõe ausencia por
// componente — nunca palpite. Entrada List em gradient é INVÁLIDA (gradiente é de escalar):
// recusa nomeada 'vector_field_not_a_list'.
// GT Wolfram medido (evidence/sprint1_wt/wl/gt_out.txt): Grad[x^2*y+Sin[x*y],{x,y}] =
// {2*x*y + y*Cos[x*y], x^2 + x*Cos[x*y]} — forma nua apenas (Grad na forma {{x,y}} não
// avalia no WL, medido em w2/w2b do doc de propostas).
struct GradientResult {
  std::vector<Expression> components;          // ∂₁f..∂ₙf (prefixo até blocked_at)
  std::optional<std::size_t> blocked_at;       // índice do 1º componente bloqueado
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;                // literal da failure_matrix (borda única)
  // [ONDA-1/LIB item1] APPEND-ONLY no FIM (DEC-35): motivo TIPADO do bloqueio (canal sem
  // literal novo — OAD-103 intacta). Preenchido SOMENTE quando blocked_at está presente e não há
  // reason dedicada; Unknown mantém o contrato kind-only antigo idêntico byte-a-byte.
  ComponentBlockCause block_cause = ComponentBlockCause::Unknown;

/**
 * @details Completo = nenhum componente bloqueou E nenhum motivo estruturado foi declarado.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
  SYMMATH_API bool complete() const {
    return !blocked_at.has_value() && failure == FailureKind::None;
  }
};

/**
 * @details Calcula o gradiente de uma função escalar em relação às variáveis dadas, componente a componente.
 * @param f função escalar
 * @param vars variáveis de diferenciação, com ordem
 * @return Prefixo de componentes calculados e, quando houver, o primeiro componente bloqueado nomeado.
 */
SYMMATH_API GradientResult gradient(const Expression& f,
                                    const std::initializer_list<DiffVar>& vars);
/**
 * @details Sobrecarga vetor: mesma semântica (a porta initializer_list exige lista LITERAL pequena; quem carrega variáveis dinâmicas usa AQUI — as duas portas compartilham um único corpo).
 * @return GradientResult produzido pela operação.
 */
SYMMATH_API GradientResult gradient(const Expression& f, const std::vector<DiffVar>& vars);

// Jacobiana de um campo F=(F₁..F_m) nas vars: J[i][j] = ∂ⱼF_i (linha-major). Campo ESCALAR
// único ⇒ linha única (gradiente ASUMIDO como Jacobian 1×n — convenção declarada aqui).
// Estrutura inválida (entrada fora de List quando há mais de um campo implícito, dims
// inconsistentes, vars vazias, componente bloqueada) ⇒ recusa NOMEADA:
//   'vector_field_not_a_list' / 'vector_ops_empty_vars' / motivo próprio do componente.
// GT Wolfram medido: D[{x^2*y, x*y^2}, {{x,y}}] = {{2xy, x^2}, {y^2, 2xy}}.
struct JacobianResult {
  Matrix jacobian;                            // m×n; VAZIA sob recusa total
  std::optional<std::size_t> blocked_row;     // linha (campo) cuja componente bloqueou
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  // [ONDA-1/LIB item1] APPEND-ONLY no FIM — ver GradientResult.block_cause (mesmo contrato).
  ComponentBlockCause block_cause = ComponentBlockCause::Unknown;

/**
 * @details Indica se o gradiente foi calculado por completo sem bloqueio nem falha estrutural.
 * @note True quando nenhum componente foi bloqueado e failure é None.
 */
  SYMMATH_API bool complete() const {
    return !blocked_row.has_value() && failure == FailureKind::None;
  }
};

/**
 * @details Calcula a jacobiana de um campo vetorial (ou escalar) em relação às variáveis dadas.
 * @param field_or_list campo como List de componentes ou escalar único
 * @param vars variáveis de diferenciação
 * @return Matriz linha-major J[i][j] = ∂ⱼFᵢ e, quando houver, a primeira linha bloqueada nomeada.
 */
SYMMATH_API JacobianResult jacobian(const Expression& field_or_list,
                                    const std::initializer_list<DiffVar>& vars);
/**
 * @details Calcula a jacobiana de um campo vetorial (ou escalar) em relação às variáveis dadas.
 * @param field_or_list campo como List de componentes ou escalar único
 * @param vars variáveis de diferenciação
 * @return Matriz linha-major J[i][j] = ∂ⱼFᵢ e, quando houver, a primeira linha bloqueada nomeada.
 */
SYMMATH_API JacobianResult jacobian(const Expression& field_or_list,
                                    const std::vector<DiffVar>& vars);

// APPEND-ONLY desde o primeiro lançamento (DEC-35): valores podem ser acrescentados no fim.
enum class HessianCertainty {
  VerifiedSymmetric,      // f_xᵢyⱼ ≡ f_yⱼxᵢ PROVADO por expand+equivalent par a par
  ReportedUnverified      // mistura assimétrica NÃO provada idêntica — presented, jamais silenciada
};

/**
 * @details Devolve o literal diagnóstico estável da certeza de simetria da Hessiana indicada.
 * @param certainty certeza a nomear
 * @return Literal em snake_case ("verified_symmetric" ou "reported_unverified"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* hessian_certainty_name(HessianCertainty certainty);   // diagnostico

// Hessiana H=[∂ᵢ∂ⱼf]: componentes calculadas EM SEQUÊNCIA (diferenciação aplicada, não nó
// sintático — ∂ⱼ(∂ᵢf) avaliada pelas regras formais). Symmetry verificada ⇒ certainty
// VerifiedSymmetric; contrário ⇒ ReportedUnverified com reason='hessian_symmetry_unchecked'
// (marcador estrutural, FailureKind::None — precedente fixed_point_structural_cycle: parada
// legítima não é erro). Componente fora das regras bloqueia com motivo próprio (mesma regra
// de GradientResult). Pin negativo Ex 6.7: g=xy(x²−y²)/(x²+y²) sai ReportedUnverified com
// as duas mistas legítimas (GT WL medido: f_xy(0,0)=−1, f_yx(0,0)=+1).
struct HessianResult {
  Matrix hessian;                             // [i][j] = ∂ᵢ∂ⱼ f; VAZIA sob recusa/block
  HessianCertainty certainty = HessianCertainty::ReportedUnverified;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  // [ONDA-1/LIB item1] APPEND-ONLY no FIM — ver GradientResult.block_cause (mesmo contrato).
  ComponentBlockCause block_cause = ComponentBlockCause::Unknown;
};

/**
 * @details Calcula a Hessiana de uma função escalar em relação às variáveis dadas.
 * @param f função escalar
 * @param vars variáveis de diferenciação
 * @return Matriz [i][j] = ∂ᵢ∂ⱼf e a certeza de simetria verificada ou apenas reportada.
 */
SYMMATH_API HessianResult hessian(const Expression& f,
                                  const std::initializer_list<DiffVar>& vars);
/**
 * @details Calcula a Hessiana de uma função escalar em relação às variáveis dadas.
 * @param f função escalar
 * @param vars variáveis de diferenciação
 * @return Matriz [i][j] = ∂ᵢ∂ⱼf e a certeza de simetria verificada ou apenas reportada.
 */
SYMMATH_API HessianResult hessian(const Expression& f, const std::vector<DiffVar>& vars);

// --- N2: divergence / curl / scalar_curl_2d ----------------------------------

// Canal de saída vetorial de campo (div publica ESCALAR como lista-de-1; curl publica 3
// componentes). ok() = sem falha E valor presente. Campos não-List são INVALID Argument
// ('vector_field_not_a_list'); curl exige exatamente 3 variáveis ('curl_needs_3_vars');
// componentes bloqueadas propagam o motivo próprio do componente (padrão derivada).
// GT Wolfram medido (w2/gt_out): Div[{y z, x z+2 y, x y},{x,y,z}]=2 (Ex 12.29 fechado≠
// solenoidal: MESMO campo tem curl={0,0,0} E div=2 — par pinado nos testes anti-regressão);
// Curl[{-w y, w x, 0},{x,y,z}]={0,0,2*w} (Ex 15.3); Div[{x,y,z},{x,y,z}]=3 (Ex 15.4).
struct VectorFieldOutcome {
  std::vector<Expression> value;              // componentes (vazio sob recusa total)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  // [ONDA-1/LIB item1] APPEND-ONLY no FIM — ver GradientResult.block_cause (mesmo contrato).
  ComponentBlockCause block_cause = ComponentBlockCause::Unknown;

/**
 * @details Indica se o resultado vetorial está presente sem falha estrutural.
 * @note True quando failure é None e value não está vazia.
 */
  SYMMATH_API bool ok() const { return failure == FailureKind::None && !value.empty(); }
};

/**
 * @details div F = Σ ∂ᵢFᵢ — exige |field| == |vars| (divergência entre campos de comprimentos diferentes é entrada inválida: 'vector_field_length_mismatch').
 * @return VectorFieldOutcome produzido pela operação.
 */
SYMMATH_API VectorFieldOutcome divergence(const Expression& field,
                                          const std::initializer_list<DiffVar>& vars);
/**
 * @details Calcula a divergência de um campo vetorial em relação às variáveis dadas.
 * @param field campo como List de componentes
 * @param vars variáveis de diferenciação
 * @return div F = Σ ∂ᵢFᵢ como lista de um escalar, ou recusa nomeada de entrada inválida.
 */
SYMMATH_API VectorFieldOutcome divergence(const Expression& field,
                                          const std::vector<DiffVar>& vars);

/**
 * @details curl F = (∂ᵧF_z−∂_zFᵧ, ∂_zFₓ−∂ₓF_z, ∂ₓFᵧ−∂ᵧFₓ) — exige EXATAMENTE 3 variáveis e 3 campos.
 * @return VectorFieldOutcome produzido pela operação.
 */
SYMMATH_API VectorFieldOutcome curl(const Expression& field,
                                    const std::initializer_list<DiffVar>& vars);
/**
 * @details Calcula o rotacional de um campo vetorial em relação às três variáveis dadas.
 * @param field campo como List de três componentes
 * @param vars exatamente três variáveis de diferenciação
 * @return curl F com três componentes, ou recusa nomeada de entrada inválida.
 */
SYMMATH_API VectorFieldOutcome curl(const Expression& field, const std::vector<DiffVar>& vars);

/**
 * @details Curl escalar plano (pré-Green, N2 cap 13): ∂ₓq − ∂ᵧp.
 * @return Expression produzido pela operação.
 * @note Composição pura (add + sinal); qualquer derivada fora das regras ⇒ AUSÊNCIA honesta (Expression() nula) — nunca parte muda.
 * GT WL: D[y^3,x]-D[x^2,y] com p=x², q=y³ vale 0 (medido gt_out_c.txt).
 */
SYMMATH_API Expression scalar_curl_2d(const Expression& p, const Expression& q,
                                      const Expression& x, const Expression& y);

// --- N10: classify_critical_point --------------------------------------------

// APPEND-ONLY desde o primeiro lançamento (DEC-35). Thm 7.9 do N2-multivariable-cap 7:
// ponto crítico (∇f(p)=0 PROVADO por substitute+n_evaluate+equivalent) + menores-líderes
// da Hessiana em p decididos em aritmética Q exata:
//   todos positivos        ⇒ StrictMin      (Sylvester positiva-definida)
//   alternância negativa   ⇒ StrictMax      (-H positiva-definida)
//   det≠0 sem nenhum dos dois ⇒ Saddle      (autovalores de ambos os sinais)
//   det=0 (menor líder nulo) ⇒ Degenerate   ("lines are not enough" — x⁴+y⁴ vs −x⁴−y⁴
//                                             vs x⁴−y⁴ têm H=0 e comportamentos diferentes;
//                                             o teste quadrático NÃO classifica, honestamente)
//   ∇f(p)≠0               ⇒ NotACriticalPoint (jamais classifica H de gradiente≠0)
//   hessian com símbolos indecidíveis ou componente ausente ⇒ Unverified (nunca falso-veredito)
// Conditions paramétricas (double-well A2 Ex 10.13-style) chegam com o merge de N8 — aqui
// a fatia DECIDIDA cobre entradas racionais; simbólicas caem em Unverified HONRA (critério 7:
// ausência de decisão ≠ classificação errada).
enum class CriticalPointClass {
  StrictMin, StrictMax, Saddle, Degenerate, NotACriticalPoint, Unverified
};

/**
 * @details Devolve o literal diagnóstico estável da classe de ponto crítico indicada.
 * @param klass classe a nomear
 * @return Literal em snake_case (ex.: "not_a_critical_point"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* critical_point_class_name(CriticalPointClass klass);   // diagnostico

struct CriticalPointReport {
  CriticalPointClass klass = CriticalPointClass::Unverified;
  Expression value_at_point;             // f(p) avaliável; nulo quando não reduzível
  Matrix hessian_at_point;               // publicada também sob Unverified/Degenerate (auditoria)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;          // canal TIPADO (regra 4 da matriz): permanece nullptr
};

/**
 * @details Dimensões: |point| deve igualar |vars| — divergência é entrada inválida (reject() nomeado, política dot/matmul/cross — sem literal de matriz: o trap não publica canal `reason`).
 * @return CriticalPointReport produzido pela operação.
 */
SYMMATH_API CriticalPointReport classify_critical_point(const Expression& f,
                                                        const Vector& point,
                                                        const std::initializer_list<DiffVar>& vars);
/**
 * @details Classifica um ponto crítico a partir do gradiente nulo provado e dos menores-líderes da Hessiana no ponto.
 * @param f função escalar
 * @param point ponto candidato, com dimensão igual ao número de variáveis
 * @param vars variáveis de diferenciação
 * @return Classe decidida ou ausência nomeada quando o ponto não é crítico ou a decisão não é provável.
 */
SYMMATH_API CriticalPointReport classify_critical_point(const Expression& f,
                                                        const Vector& point,
                                                        const std::vector<DiffVar>& vars);

// --- N8: classify_quadratic_form (Sylvester + assinatura) ----------------------

enum class Definiteness {
  PositiveDefinite, NegativeDefinite, PositiveSemidefinite, NegativeSemidefinite,
  Indefinite, Undecided   // Undecided carrega reason — nunca falso-positivo
};

/**
 * @details Devolve o literal diagnóstico estável da definitude indicada.
 * @param kind definitude a nomear
 * @return Literal em snake_case (ex.: "positive_semidefinite"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* definiteness_name(Definiteness kind);   // diagnostico

struct QuadraticFormReport {
  Definiteness kind = Definiteness::Undecided;
  long long signature_pos = -1;   // (p,q) quando decidido; -1 = assinatura não calculada
  long long signature_neg = -1;
  std::vector<long long> leading_minors_ok;  // sinal (+1/0/-1) de cada menor-líder 1..n
  Expression conditions;   // nulo quando decidido em Q (simbólico cai em Undecided)
  FailureKind failure = FailureKind::None;
  /**
   * @details Indica se o relatório de forma quadrática carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
  const char* reason = nullptr;   // "quadratic_form_non_symmetric_input" | "quadratic_form_minor_undecided" | ...
};

/**
 * @details Classifica uma forma quadrática simétrica por menores-líderes (Sylvester,
 * Bareiss exato em Q) e, quando algum menor-líder é nulo, por todos os menores
 * principais (PSD/NSD). Entrada não quadrada/vazia ou não simétrica é recusa
 * nomeada; menor não racional é Undecided honesto, nunca palpite.
 * @param symmetric_a Matriz quadrada simétrica.
 * @return Relatório de definitude com assinatura quando calculável.
 */
SYMMATH_API QuadraticFormReport classify_quadratic_form(const Matrix& symmetric_a);

// --- L-COV (N9a): change_of_variables_2d — |det J| para substituicao de 2 variaveis ---
// Fatia contida do N9 (docs/design/api_propostas_calculo.md:894, Thm 11.8): substituicao
// Phi=(X(u,v), Y(u,v)) como List de 2 expressoes; o helper devolve det J SINALIZADO
// (via jacobian() + determinant() Bareiss/cofatores, com trig_reduce sobre expand quando
// equivalente — ex.: polares: r*sin²θ + r*cos²θ -> r) e |det J| DECIDIDO apenas quando
// o determinante reduz a racional (abs exato em Q); caso contrario |det J| e o no formal
// Abs(det) com abs_decided=false (sinal nao provado — nunca chute). det J PROVADO zero
// (equivalent(expand(det), 0)) e recusa nomeada 'change_of_variables_singular_jacobian'.
// Vars exigidas: exatamente 2, de ordem 1 (ordem != 1 recusa nomeada). Recusa de aridade
// segue o padrao vector_ops (campo nao-List / nº errado). O canal certificado completo
// ChangeOfVariables (N9b, integracao transformada com status) e residual.
struct ChangeOfVariables2dResult {
  Expression det_jacobian;       // det J sinalizado (trig-reduzido quando equivalente); nulo sob recusa
  Expression abs_det_jacobian;   // |det J|: abs racional decidido OU Abs(det) formal; nulo sob recusa/singular
  bool abs_decided = false;      // true somente quando |det J| foi decidido em Q (racional)
  bool det_is_zero = false;      // det J PROVADO zero (Phi degenerada)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;

  /**
   * @details Indica se a substituicao produziu determinante sem falha estrutural.
   * @return True quando failure é None e det_jacobian está presente.
   */
  SYMMATH_API bool complete() const {
    return failure == FailureKind::None && !det_jacobian.is_null();
  }
};

/**
 * @details Calcula det J e |det J| de uma substituicao 2-variavel Phi=(X(u,v), Y(u,v)).
 * @param substitution List de exatamente 2 expressoes (coordenadas antigas em termos de u,v)
 * @param vars exatamente 2 DiffVars de ordem 1 (u, v)
 * @return det J sinalizado e |det J| decidido em Q quando racional, ou recusa nomeada.
 */
SYMMATH_API ChangeOfVariables2dResult change_of_variables_2d(
    const Expression& substitution, const std::initializer_list<DiffVar>& vars);
/**
 * @details Sobrecarga vetor de change_of_variables_2d (mesma semantica, vars dinamicas).
 * @return ChangeOfVariables2dResult produzido pela operação.
 */
SYMMATH_API ChangeOfVariables2dResult change_of_variables_2d(
    const Expression& substitution, const std::vector<DiffVar>& vars);

// --- L-COV (P3): line_integral — integral de linha de campo 2D sobre curva parametrizada ---
// Reduzida a integral definida 1-D: F=(p,q) em (x,y), curva gamma(s)=(x(s), y(s)) com
// x(s)/y(s) expressoes no parametro s; integrando = p(gamma(s))·x'(s) + q(gamma(s))·y'(s)
// por substituicao simultanea + derivacao formal, integrado por integrate_definite em
// [lower, upper]. O integrando e publicado para conferencia independente (Green). Recusas
// estruturais nomeadas; falha da integracao propaga em integral.failure (status tipado),
// nunca e convertida em valor. Curva de 3D / superficie / integral de superficie: residual.
struct LineIntegralResult {
  Expression integrand;          // p(gamma(s))·x'(s) + q(gamma(s))·y'(s) (forma construida)
  IntegrationResult integral;  // integrate_definite(integrand, {parameter, lower, upper})
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;  // recusa ESTRUTURAL; falha de integracao mora em integral

  /**
   * @details Indica se a integral de linha fechou sem falha estrutural nem de integracao.
   * @return True quando failure é None e a integral definida tem valor.
   */
  SYMMATH_API bool ok() const {
    return failure == FailureKind::None && integral.failure == FailureKind::None &&
           !integral.value.is_null();
  }
};

/**
 * @details Calcula a integral de linha de um campo 2D sobre uma curva parametrizada.
 * @param field List de 2 componentes (p, q) nas variaveis x, y
 * @param curve List de 2 componentes (x(s), y(s)) no parametro
 * @param x variavel do campo (primeira coordenada)
 * @param y variavel do campo (segunda coordenada)
 * @param parameter variavel do parametro da curva
 * @param lower limite inferior do parametro
 * @param upper limite superior do parametro
 * @return Integrando publicado e integral definida sobre [lower, upper].
 */
SYMMATH_API LineIntegralResult line_integral(const Expression& field, const Expression& curve,
                                             const Expression& x, const Expression& y,
                                             const Expression& parameter,
                                             const Expression& lower, const Expression& upper);

// --- L-COV (P3/P5): green_theorem_2d — verificacao de Green num retangulo concreto ---
// Duas rotas independentes sobre o MESMO retangulo [x0,x1] × [y0,y1] e campo (p,q):
//   * area: integrate_iterated(scalar_curl_2d(p,q,x,y) = ∂x q - ∂y p, retangulo);
//   * circulacao: soma de 4 line_integral sobre os lados interpolados CCW (base -> direita
//     -> topo -> esquerda), cada um com o parametro s em [0,1].
// verified=true SOMENTE quando ambas as rotas fecham E equivalent(expand(area),
// expand(circulacao)) prova a igualdade exata. Sem prova, verified=false (ausencia
// honesta, nao falso-veredito). Regioes nao-retangulares / superficies (Stokes) e
// volume (Gauss): residual.
struct GreenTheoremResult {
  Expression scalar_curl_value;  // ∂x q - ∂y p (publicado para auditoria)
  Expression area_integral;      // ∬ (∂x q - ∂y p) dA sobre o retangulo
  Expression circulation;        // ∮ p dx + q dy, CCW, soma dos 4 lados
  bool verified = false;         // ambas fecharam E equivalencia exata provada
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Verifica o Teorema de Green sobre um retangulo concreto por duas rotas independentes.
 * @param field List de 2 componentes (p, q) nas variaveis x, y
 * @param x primeira variavel do campo
 * @param y segunda variavel do campo
 * @param x0 limite inferior em x
 * @param x1 limite superior em x
 * @param y0 limite inferior em y
 * @param y1 limite superior em y
 * @param parameter variavel do parametro dos lados (s in [0,1] internamente)
 * @return curl escalar, integral de area e circulacao, com verified somente sob prova exata.
 */
SYMMATH_API GreenTheoremResult green_theorem_2d(const Expression& field,
                                                const Expression& x, const Expression& y,
                                                const Expression& x0, const Expression& x1,
                                                const Expression& y0, const Expression& y1,
                                                const Expression& parameter);

// --- L-COV residual (a): Stokes 2D no disco — Green para regiao nao-retangular ---
// Analogue planar de Stokes: circulacao de F=(p,q) ao longo do circulo de raio R
// (CCW, via line_integral) vs integral de superficie de scalar_curl_2d(p,q,x,y)
// sobre o disco, calculada em coordenadas polares (x=r·cosθ, y=r·sinθ) com o
// fator |det J| = r PROVADO por change_of_variables_2d (r in [0,R], R racional
// > 0). verified=true SOMENTE quando ambas as rotas fecham E
// equivalent(expand(area), expand(boundary)) prova a igualdade exata. Superficies
// 3D (z=f(x,y), normal orientada) seguem residuais.
struct StokesTheoremDiskResult {
  Expression scalar_curl_value;  // ∂x q - ∂y p (publicado para auditoria)
  Expression area_integral;      // ∬ (∂x q - ∂y p) dA sobre o disco (via polares)
  Expression boundary_integral;  // ∮ p dx + q dy no circulo, CCW
  bool verified = false;         // ambas fecharam E equivalencia exata provada
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Verifica Stokes 2D (Green no disco) por duas rotas independentes: circulacao
 * no circulo de raio racional positivo e integral de superficie em polares com |det J|=r.
 * @param field List de 2 componentes (p, q) nas variaveis x, y
 * @param x primeira variavel do campo
 * @param y segunda variavel do campo
 * @param radius raio racional positivo do disco/circulo
 * @param r_var variavel radial das coordenadas polares (distinta de x, y, theta, parameter)
 * @param theta_var variavel angular das coordenadas polares
 * @param parameter variavel do parametro do circulo
 * @return curl escalar, integral de area e integral de fronteira, com verified somente sob prova exata.
 */
SYMMATH_API StokesTheoremDiskResult stokes_theorem_disk(const Expression& field,
                                                        const Expression& x, const Expression& y,
                                                        const Expression& radius,
                                                        const Expression& r_var,
                                                        const Expression& theta_var,
                                                        const Expression& parameter);

// --- L-COV residual (b): Gauss (teorema da divergencia) no cubo ---
// Volume integral de divergence(F) sobre o cubo [x0,x1]×[y0,y1]×[z0,z1] vs fluxo
// de F pela fronteira: 6 integrais de superficie 2D, uma por face, com o sinal do
// normal exterior (+1 nos limites superiores, -1 nos inferiores). Cada face e
// integrada por integrate_iterated apos fixar a coordenada da face. verified=true
// SOMENTE quando ambas as rotas fecham E equivalent(expand(volume),
// expand(flux)) prova a igualdade exata. Regioes nao-cubicas (esfera, elipsoide)
// seguem residuais.
struct GaussTheoremCubeResult {
  Expression divergence_value;  // div F (publicado para auditoria)
  Expression volume_integral;   // ∭ div F dV sobre o cubo
  Expression flux;              // ∯ F·n dS pela fronteira (soma das 6 faces)
  bool verified = false;        // ambas fecharam E equivalencia exata provada
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Verifica o teorema da divergencia sobre um cubo concreto por duas rotas independentes.
 * @param field List de 3 componentes em (x, y, z)
 * @param x primeira variavel do campo
 * @param y segunda variavel do campo
 * @param z terceira variavel do campo
 * @param x0 limite inferior em x
 * @param x1 limite superior em x
 * @param y0 limite inferior em y
 * @param y1 limite superior em y
 * @param z0 limite inferior em z
 * @param z1 limite superior em z
 * @return divergencia, integral de volume e fluxo, com verified somente sob prova exata.
 */
SYMMATH_API GaussTheoremCubeResult gauss_theorem_cube(const Expression& field,
                                                      const Expression& x, const Expression& y,
                                                      const Expression& z,
                                                      const Expression& x0, const Expression& x1,
                                                      const Expression& y0, const Expression& y1,
                                                      const Expression& z0, const Expression& z1);

// --- L-COV residual (c): multiplicadores de Lagrange (fatia afim/quadratica) ---
// Condicao de gradiente ∇f = λ·∇g com g(x,y) = c, restrita a fatia VERIFICAVEL:
// ∇f afim em (x,y) (f quadratica), ∇g constante (g afim) e c racional — entao o
// sistema de 3 equacoes em (x, y, λ) e LINEAR e resolvido por linear_solve; a
// solucao so e publicada se linear_solve for unica E a condicao de gradiente e a
// restricao forem reprovadas por substituicao em f/g originais. O tipo de extremo
// vem do teste de segunda ordem reduzido vᵀ·H·v sobre a reta tangente (v ⊥ ∇g):
// negativo ⇒ maximo local, positivo ⇒ minimo local, nulo/nao-simétrico ⇒
// StationaryOnly (ponto estacionario verificado, extremo nao decidido).
// Restricoes nao-afins, f de grau > 2, mais de 2 variaveis e KKT com desigualdades
// seguem residuais.
enum class LagrangeExtremumKind { LocalMaximum, LocalMinimum, StationaryOnly };

/**
 * @details Devolve o literal ASCII canonico de um tipo de extremo de Lagrange.
 * @param kind tipo de extremo a nomear
 * @return Literal em snake_case; valor fora do enum cai em "?".
 */
SYMMATH_API const char* lagrange_extremum_kind_name(LagrangeExtremumKind kind);   // diagnostico

struct LagrangeMultiplierResult {
  Vector point;                                // (x*, y*) — vazio sob recusa
  Expression multiplier;                       // λ da condicao ∇f = λ·∇g
  Expression objective_value;                  // f(x*, y*) avaliado
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  bool verified = false;                       // condicao de gradiente + restricao reprovadas
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Resolve o problema restrito f(x,y) s.t. g(x,y)=constraint_value pela condicao de gradiente.
 * @param objective funcao f(x, y) (gradiente afim exigido)
 * @param constraint funcao g(x, y) (gradiente constante exigido)
 * @param constraint_value valor racional c da restricao g(x, y) = c
 * @param x primeira variavel
 * @param y segunda variavel
 * @return Ponto, multiplicador e tipo de extremo, ou recusa tipada (InvalidArgument com
 * literal para entrada estrutural; NotSupported sem literal, OAD-103, fora da fatia afim/quadratica).
 */
SYMMATH_API LagrangeMultiplierResult lagrange_multiplier(const Expression& objective,
                                                         const Expression& constraint,
                                                         const Expression& constraint_value,
                                                         const Expression& x, const Expression& y);

// --- L-COV residual: Lagrange exato em n variaveis (KKT linear, UMA restricao afim) ---
// Generalizacao exata de lagrange_multiplier: gradiente de f afim (f
// quadratica em n variaveis), gradiente de g constante (g afim) e c
// racional => o sistema KKT (n+1 equacoes) e linear em (x, lambda) e
// resolvido por linear_solve; publicacao so se unica e reprovada por
// substituicao nos originais. Extremo por segunda ordem reduzida sobre
// o nucleo de (nabla g)^T (base racional, menores-lideres de Sylvester
// exatos). Residual: multiplas restricoes e desigualdades (KKT com
// multiplos lambdas / complementaridade) — aqui exatamente uma
// restricao de igualdade.
struct LagrangeMultiplierNResult {
  Vector point;                // (x1*, ..., xn*) — vazio sob recusa
  Expression multiplier;       // lambda da condicao nabla f = lambda*nabla g
  Expression objective_value;  // f(ponto) avaliado
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  bool verified = false;       // condicao de gradiente + restricao reprovadas
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Resolve o problema restrito f(x) s.t. g(x)=constraint_value em n>=2
 * variaveis pela condicao de gradiente, exato em Q (sistema KKT linear).
 * @param objective funcao f (gradiente afim exigido)
 * @param constraint funcao g (gradiente constante exigido)
 * @param constraint_value valor racional c da restricao g(x) = c
 * @param vars variaveis distintas (n>=2)
 * @return Ponto, multiplicador e tipo de extremo, ou recusa tipada
 * (InvalidArgument com literal para entrada estrutural; NotSupported sem
 * literal, OAD-103, fora da fatia afim/quadratica de uma restricao).
 */
SYMMATH_API LagrangeMultiplierNResult lagrange_multiplier_n(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars);

// --- L-COV residual: Lagrange EXATO (racional) com restricao NAO-afim quadratica ---
// Fatia contida de 2 variaveis: objetivo f quadratico (pelo menos um termo
// quadratico) e UMA restricao quadratica nao-afim g(x,y)=c (pelo menos um
// termo quadratico), c racional. O sistema KKT nabla f = lambda*nabla g tem
// gradientes afins, logo a eliminacao de lambda por cross-multiplicacao
// fx*gy - fy*gx = 0 e a restricao g-c=0 formam um sistema de duas
// quadraticas; resolve-se por RESULTANTE em y (Sylvester exato em Q[x])
// com solve_one univariado para x e solve_one para y em cada x racional,
// filtrando por substituicao nas duas quadraticas. Um candidato so e
// publicado se racional, com nabla g != 0 no ponto (lambda unico), e
// REPROVADO por substituicao nos gradientes/restricao ORIGINAIS. O
// extremo vem da Hessiana reduzida sobre a tangente (1-dim, v perp. a
// nabla g): o unico menor-lider de Sylvester, v^T H_f v, em Q. Se varios
// candidatos racionais verificarem, publica-se o lexicograficamente maior
// (x, depois y) — regra deterministica, sem alegacao de unicidade.
// Residual: f ou g de grau > 2, restricao afim (rota de lagrange_multiplier),
// cross-equacao identicamente nula / resultante nula, pontos singulares
// (nabla g = 0) e candidatos nao-racionais.
struct LagrangeMultiplierQuadResult {
  Vector point;                 // (x*, y*) racional — vazio sob recusa
  Expression multiplier;        // lambda da condicao nabla f = lambda*nabla g
  Expression objective_value;   // f(ponto) avaliado
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  bool verified = false;        // KKT + restricao reprovados nos originais
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Resolve f(x,y) s.t. g(x,y)=constraint_value exato em Q, com f
 * quadratico e g quadratico nao-afim (2 variaveis), pela eliminacao de
 * lambda por cross-multiplicacao e resultante em y via solve_one.
 * @param objective funcao f quadratica (pelo menos um termo quadratico)
 * @param constraint funcao g quadratica nao-afim (pelo menos um termo quadratico)
 * @param constraint_value valor racional c da restricao g(x, y) = c
 * @param x primeira variavel
 * @param y segunda variavel
 * @return Ponto, multiplicador e tipo de extremo, ou recusa tipada
 * (InvalidArgument com literal para entrada estrutural; NotSupported sem
 * literal, OAD-103, fora da fatia quadratica nao-afim ou sem candidato
 * racional verificado).
 */
SYMMATH_API LagrangeMultiplierQuadResult lagrange_multiplier_quad(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y);

// --- L-COV residual: Lagrange EXATO (racional) com restricao CUBICA ---
// Fatia contida de 2 variaveis: objetivo f quadratico (pelo menos um termo
// quadratico, nenhum cubico) e UMA restricao cubica nao-afim h(x,y)=c de
// grau TOTAL exatamente 3 (pelo menos um termo cubico; a prova por
// reconstrucao rejeita graus > 3), c racional. O sistema KKT nabla f =
// lambda*nabla h tem gradiente de f afim e gradiente de h quadratico, logo
// a eliminacao de lambda por cross-multiplicacao fx*hy - fy*hx = 0 e a
// restricao h-c=0 formam um sistema de duas cubicas; resolve-se por
// RESULTANTE em y (Sylvester exato em Q[x], graus reais em y de cada
// cubica) com solve_one univariado para x e solve_one para y em cada x
// racional, filtrando por substituicao nas duas cubicas. Um candidato so
// e publicado se racional, com nabla h != 0 no ponto (lambda unico), e
// REPROVADO por substituicao nos gradientes/restricao ORIGINAIS. O
// extremo vem da Hessiana reduzida sobre a tangente (1-dim, v perp. a
// nabla h): o unico menor-lider de Sylvester, v^T H_f v, em Q. Se varios
// candidatos racionais verificarem, publica-se o lexicograficamente maior
// (x, depois y) — regra deterministica, sem alegacao de unicidade.
// Residual: f ou h de grau fora da fatia, cross-equacao identicamente
// nula / resultante nula, pontos singulares (nabla h = 0) e candidatos
// nao-racionais (raizes irracionais/complexas do resultante sao filtradas
// e, sem nenhum candidato racional verificado, recusadas pelo canal
// tipado NotSupported — nunca publicadas).
struct LagrangeMultiplierCubicResult {
  Vector point;                 // (x*, y*) racional — vazio sob recusa
  Expression multiplier;        // lambda da condicao nabla f = lambda*nabla h
  Expression objective_value;   // f(ponto) avaliado
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  bool verified = false;        // KKT + restricao reprovados nos originais
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Resolve f(x,y) s.t. h(x,y)=constraint_value exato em Q, com f
 * quadratico e h cubica de grau exatamente 3 (2 variaveis), pela
 * eliminacao de lambda por cross-multiplicacao e resultante em y via solve_one.
 * @param objective funcao f quadratica (pelo menos um termo quadratico)
 * @param constraint funcao h cubica de grau exatamente 3
 * @param constraint_value valor racional c da restricao h(x, y) = c
 * @param x primeira variavel
 * @param y segunda variavel
 * @return Ponto, multiplicador e tipo de extremo, ou recusa tipada
 * (InvalidArgument com literal para entrada estrutural; NotSupported sem
 * literal, OAD-103, fora da fatia cubica ou sem candidato racional verificado).
 */
SYMMATH_API LagrangeMultiplierCubicResult lagrange_multiplier_cubic(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y);

// --- L-COV residual: Lagrange exato com MULTIPLAS restricoes de igualdade ---
// Generalizacao de lagrange_multiplier_n para m>=2 restricoes afins
// g_j(x)=c_j (j=1..m) com gradiente de f afim (f quadratica) e valores
// c_j racionais: o sistema KKT (n+m equacoes em x e nos lambdas
// lambda_1..lambda_m, nabla f = sum_j lambda_j nabla g_j) e linear e
// resolvido por linear_solve; publicacao so se unica e reprovada por
// substituicao nos originais (condicao de gradiente com todos os
// lambdas e cada restricao). Extremo por segunda ordem reduzida sobre
// o nucleo de (nabla g_1; ...; nabla g_m) (base racional via RREF em Q,
// menores-lideres de Sylvester da forma reduzida B^T H B). Residual:
// restricoes nao-afins, f de grau > 2, sistema KKT nao-unico.
struct LagrangeMultiplierMultiResult {
  Vector point;                 // (x1*, ..., xn*) — vazio sob recusa
  Vector multipliers;           // (lambda_1, ..., lambda_m) na ordem das restricoes
  Expression objective_value;   // f(ponto) avaliado
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  bool verified = false;        // condicao de gradiente + restricoes reprovadas
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Resolve f(x) s.t. g_j(x)=c_j (j=1..m, m>=2) exato em Q (KKT linear).
 * @param objective funcao f (gradiente afim exigido)
 * @param constraints restricoes g_j (gradiente constante exigido)
 * @param constraint_values valores racionais c_j, um por restricao
 * @param vars variaveis distintas (n>=2)
 * @return Ponto, multiplicadores e tipo de extremo, ou recusa tipada
 * (InvalidArgument com literal para entrada estrutural; NotSupported sem
 * literal, OAD-103, fora da fatia afim/quadratica).
 */
SYMMATH_API LagrangeMultiplierMultiResult lagrange_multiplier_multi(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars);

// --- L-COV residual: KKT de DESIGUALDADE (uma restricao g(x) <= c, afim) ---
// Active-set contido para f quadratica (gradiente afim) e g afim, c
// racional, n>=2: prova-se primeiro o candidato ATIVO (g=c, KKT de
// igualdade, lambda com sinal de KKT para a direcao pedida:
// lambda>=0 ao maximizar, lambda<=0 ao minimizar, com nabla f =
// lambda*nabla g) e depois o inativo (nabla f=0, lambda=0, g(ponto)<c
// estrito). Um candidato so e publicado se unico, reprovado por
// substituicao nos originais e com a segunda ordem reduzida (ativa) ou
// plena (inativa) definita na direcao pedida; senao NotSupported
// tipado. verified=true apenas sob essa reprovacao exata em Q.
struct LagrangeInequalityResult {
  Vector point;                 // ponto verificado; vazio sob recusa
  Expression multiplier;         // lambda (0 quando inativo)
  Expression objective_value;    // f(ponto) avaliado
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  bool constraint_active = false;  // true: g(ponto)=c (ativo); false: g(ponto)<c
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Resolve f(x) s.t. g(x) <= c por KKT com active-set (uma desigualdade afim).
 * @param objective funcao f (gradiente afim exigido)
 * @param constraint funcao g (gradiente constante exigido)
 * @param constraint_value valor racional c da restricao g(x) <= c
 * @param vars variaveis distintas (n>=2)
 * @param maximize true para maximizar, false para minimizar
 * @return Ponto, multiplicador e tipo de extremo, ou recusa tipada
 * (InvalidArgument com literal para entrada estrutural; NotSupported
 * sem literal, OAD-103, quando nenhum candidato passa nos testes).
 */
SYMMATH_API LagrangeInequalityResult lagrange_kkt_inequality(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars,
    bool maximize);

// --- L-COV residual: KKT de DESIGUALDADE com m>=2 restricoes g_j(x) <= c_j ---
// Enumeracao exata de active-sets: para cada subconjunto S das restricoes
// (m <= 6, teto de enumeracao 2^m), resolve o sistema KKT linear de
// igualdade g_j = c_j (j em S) com nabla f = sum_{j em S} lambda_j nabla g_j
// (f quadratica, gradiente afim; g_j afins, c_j racionais). Um candidato
// so e aceito se unico, reprovado por substituicao nas equacoes
// originais, com lambda_j de sinal KKT para a direcao pedida
// (lambda >= 0 ao maximizar, lambda <= 0 ao minimizar), restricoes
// inativas estritas g_j(ponto) < c_j e segunda ordem reduzida sobre o
// nucleo das restricoes ativas na direcao pedida (nucleos vazios com
// posto n sao aceitos pelo argumento de primeira ordem: todo
// deslocamento viavel satisfaz nabla g_j . d <= 0). Se varios
// subconjuntos passam, publica-se o de melhor valor objetivo em Q
// (desempate pela enumeracao); o extremo e LOCAL a face ativa, nao
// uma prova de otimalidade global (regiao nao-compacta pode ser
// ilimitada mesmo com candidato KKT verificado). verified=true apenas
// sob essa reprovacao exata em Q.
struct LagrangeInequalitiesResult {
  Vector point;                  // ponto verificado; vazio sob recusa
  Vector multipliers;            // lambda_j na ordem das restricoes (0 se inativa)
  Expression objective_value;    // f(ponto) avaliado
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  std::vector<bool> active;      // active[j]: g_j(ponto) = c_j (estrito <c_j se false)
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Resolve f(x) s.t. g_j(x) <= c_j (j=1..m, m>=2) por KKT com
 * enumeracao de active-sets (restricoes afins, f quadratica, exato em Q).
 * @param objective funcao f (gradiente afim exigido)
 * @param constraints restricoes g_j (gradiente constante exigido)
 * @param constraint_values valores racionais c_j, um por restricao
 * @param vars variaveis distintas (n>=2)
 * @param maximize true para maximizar, false para minimizar
 * @return Ponto, multiplicadores, conjunto ativo e tipo de extremo, ou
 * recusa tipada (InvalidArgument com literal para entrada estrutural;
 * NotSupported sem literal, OAD-103, quando nenhum active-set passa).
 */
SYMMATH_API LagrangeInequalitiesResult lagrange_kkt_inequalities(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars, bool maximize);

// --- L-COV residual: Gauss na esfera (volume em coordenadas esfericas) ---
// Volume integral de divergence(F) sobre a bola de raio racional positivo R vs
// fluxo pela esfera: elemento de area via produto vetorial das derivadas
// parciais da parametrizacao esferica em r=R (sem fator pre-assumido). O fator
// de volume r^2*sin(phi) e PROVADO por jacobian()+determinant() com
// equivalent(expand(det), expand(r^2*sin(phi))); sem a prova, recusa tipada.
// verified=true SOMENTE quando ambas as rotas fecham E equivalent(expand)
// prova a igualdade exata.
struct GaussTheoremSphereResult {
  Expression divergence_value;  // div F (publicado para auditoria)
  Expression volume_integral;   // proint div F dV sobre a bola
  Expression flux;              // proi F.n dS pela esfera
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API GaussTheoremSphereResult gauss_theorem_sphere(const Expression& field,
                                                           const Expression& x,
                                                           const Expression& y,
                                                           const Expression& z,
                                                           const Expression& radius,
                                                           const Expression& r_var,
                                                           const Expression& phi_var,
                                                           const Expression& theta_var);

// --- L-COV residual: Gauss num elipsoide (mudanca de variaveis da esfera) ---
// Elipsoide x^2/a^2+y^2/b^2+z^2/c^2=1 (a,b,c racionais >0). Rota de
// volume: mudanca de variaveis da bola unitaria, (r,phi,theta) ->
// (a*r*sin(phi)*cos(theta), b*r*sin(phi)*sin(theta), c*r*cos(phi)),
// com det J PROVADO por jacobian()+determinant() igual a a*b*c*r^2*sin(phi)
// (sem fator pre-assumido; r in [0,1]). Rota de fluxo: parametrizacao da
// superficie em r=1, elemento de area = d_phi X x d_theta X por derivadas
// formais. verified=true SOMENTE quando ambas fecham E equivalent(expand)
// prova a igualdade exata. Elipsoide deslocado/rotacionado segue residual.
struct GaussTheoremEllipsoidResult {
  Expression divergence_value;  // div F
  Expression volume_integral;   // proint div F dV sobre o elipsoide (via esfera unitaria)
  Expression flux;              // proi F.n dS pela superficie parametrizada
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API GaussTheoremEllipsoidResult gauss_theorem_ellipsoid(const Expression& field,
                                                                const Expression& x,
                                                                const Expression& y,
                                                                const Expression& z,
                                                                const Expression& a,
                                                                const Expression& b,
                                                                const Expression& c,
                                                                const Expression& r_var,
                                                                const Expression& phi_var,
                                                                const Expression& theta_var);

// --- L-COV residual: Gauss num elipsoide deslocado (centro racional) ---
// Elipsoide (x-cx)^2/a^2+(y-cy)^2/b^2+(z-cz)^2/c^2=1, eixos alinhados
// (sem rotacao), centro (cx,cy,cz) racional. Mesmas duas rotas do
// elipsoide centrado: volume via esfera unitaria com det J PROVADO
// a*b*c*r^2*sin(phi) (a translacao nao altera o Jacobiano) e fluxo pela
// parametrizacao deslocada em r=1 (d_phi X x d_theta X por derivadas
// formais; o centro some nas derivadas, mas entra na avaliacao de F na
// superficie). verified=true SOMENTE quando ambas fecham E
// equivalent(expand) prova a igualdade exata. Elipsoides rotacionados
// seguem residuais.
struct GaussTheoremEllipsoidOffsetResult {
  Expression divergence_value;
  Expression volume_integral;
  Expression flux;
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API GaussTheoremEllipsoidOffsetResult gauss_theorem_ellipsoid_offset(
    const Expression& field, const Expression& x, const Expression& y,
    const Expression& z, const Expression& cx, const Expression& cy,
    const Expression& cz, const Expression& a, const Expression& b,
    const Expression& c, const Expression& r_var, const Expression& phi_var,
    const Expression& theta_var);

// --- L-COV residual: Gauss num paraboloides z=x^2+y^2 sobre um disco ---
// Regiao {(x,y,z): x^2+y^2<=R^2, 0<=z<=x^2+y^2}, R racional >0. Rota de
// volume: coordenadas polares (x=r*cos(theta), y=r*sin(theta), z) com det J
// PROVADO igual a r por jacobian()+determinant() (expand/trig_reduce +
// equivalent, como change_of_variables_2d); z em [0, r^2], r em [0,R].
// Rota de fluxo: a fronteira tem TRES faces, nao duas — o corte
// x^2+y^2<=R^2 gera tambem a parede cilindrica r=R, 0<=z<=R^2, cujo
// fluxo sozinho faz as rotas fecharem (ex.: F=(x,0,0), R=1: paraboloide
// -pi/2, cilindro +pi, volume +pi/2; omitir o cilindro quebraria o
// teorema). Paraboloide: X(r,theta)=(r*cos, r*sin, r^2), elemento
// X_r x X_theta por derivadas formais (normal exterior, z>0). Base
// z=0: normal (0,0,-1), integrando -F_z(x,y,0)*r em polares. Cilindro:
// X(theta,z)=(R*cos, R*sin, z), elemento X_theta x X_z por derivadas
// formais (normal radial exterior). verified=true SOMENTE quando ambas
// as rotas fecham E equivalent(expand) prova a igualdade exata.
struct GaussTheoremParaboloidResult {
  Expression divergence_value;  // div F (publicado para auditoria)
  Expression volume_integral;   // proint div F dV sobre a regiao (via polares)
  Expression flux;              // proi F.n dS: paraboloide + base + cilindro r=R
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API GaussTheoremParaboloidResult gauss_theorem_paraboloid(
    const Expression& field, const Expression& x, const Expression& y,
    const Expression& z, const Expression& radius, const Expression& r_var,
    const Expression& theta_var);

// --- L-COV residual: Stokes 3D num triangulo plano (z=0) ---
// Superficie integral de (curl F).n (n=+z) sobre o triangulo (0,0,0),(1,0,0),
// (0,1,0) por integrate_iterated com limite dependente y in [0,1-x] vs
// circulacao de F ao longo dos 3 lados parametrizados (integral de linha 3D).
// verified=true SOMENTE quando ambas as rotas fecham E equivalent(expand)
// prova a igualdade exata.
struct StokesTheoremTriangleResult {
  std::vector<Expression> curl_value;  // curl F (3 componentes)
  Expression surface_integral;         // proi (curl F).n dS
  Expression circulation;              // poi F.dr nos 3 lados
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API StokesTheoremTriangleResult stokes_theorem_triangle(const Expression& field,
                                                                 const Expression& x,
                                                                 const Expression& y,
                                                                 const Expression& z,
                                                                 const Expression& parameter);

// --- L-COV residual: Stokes num hemiesferio (superficie parametrizada) ---
// Hemisferio superior z>=0 da esfera de raio racional R>0, parametrizado
// por (R*sin(phi)*cos(theta), R*sin(phi)*sin(theta), R*cos(phi)),
// phi in [0,pi/2], theta in [0,2*pi]. Integral de superficie de (curl F).
// (X_phi x X_theta) por derivadas formais vs circulacao de F no circulo
// grande z=0 parametrizado (R*cos(s), R*sin(s), 0), s in [0,2*pi].
// verified=true SOMENTE quando ambas fecham E equivalent(expand) prova a
// igualdade exata. Superficies gerais z=f(x,y) seguem residuais.
struct StokesTheoremHemisphereResult {
  std::vector<Expression> curl_value;  // curl F (3 componentes)
  Expression surface_integral;         // proi (curl F).(X_phi x X_theta) dphi dtheta
  Expression circulation;              // poi F.dr no circulo grande
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API StokesTheoremHemisphereResult stokes_theorem_hemisphere(
    const Expression& field, const Expression& x, const Expression& y,
    const Expression& z, const Expression& radius, const Expression& phi_var,
    const Expression& theta_var, const Expression& parameter);

// --- L-COV residual: Stokes numa superficie grafica z = f(x, y) ---
// Superficie X(x,y) = (x, y, f(x, y)) sobre o retangulo [x0,x1]x[y0,y1]:
// X_x x X_y = (-f_x, -f_y, 1) por derivadas formais; integral de
// superficie de (curl F).(-f_x,-f_y,1) por integrate_iterated vs
// circulacao de F ao longo do retangulo CCW (4 lados via line_integral_3d,
// com z = f nos lados). verified=true SOMENTE quando ambas fecham E
// equivalent(expand) prova a igualdade exata. f qualquer expressao
// diferenciavel em x/y (ex.: x^2); superfícies parametrizadas gerais
// seguem residuais.
struct StokesTheoremGraphResult {
  std::vector<Expression> curl_value;  // curl F (3 componentes)
  Expression surface_integral;         // proi (curl F).(-f_x,-f_y,1) dA
  Expression circulation;              // poi F.dr no retangulo CCW
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API StokesTheoremGraphResult stokes_theorem_graph(
    const Expression& field, const Expression& x, const Expression& y,
    const Expression& z, const Expression& surface_function,
    const Expression& x0, const Expression& x1, const Expression& y0,
    const Expression& y1, const Expression& parameter);

// --- L-COV residual: Stokes num paraboloides z = x^2+y^2 sobre um disco ---
// Mesma regiao do gauss_theorem_paraboloid, agora para Stokes: superficie
// X(r,theta) = (r*cos(theta), r*sin(theta), r^2), r in [0,R], theta in
// [0,2*pi], com elemento X_r x X_theta por derivadas formais (sem normal
// pre-assumida: X_r x X_theta = (-2*r^2*cos(theta), -2*r^2*sin(theta), r)).
// Integral de superficie de (curl F).(X_r x X_theta) vs circulacao de F no
// circulo de fronteira r=R, z=R^2, CCW visto de cima, via line_integral_3d.
// verified=true SOMENTE quando ambas as rotas fecham E equivalent(expand)
// prova a igualdade exata. R racional > 0.
struct StokesTheoremParaboloidResult {
  std::vector<Expression> curl_value;  // curl F (3 componentes)
  Expression surface_integral;         // proi (curl F).(X_r x X_theta) dr dtheta
  Expression boundary_integral;        // poi F.dr no circulo r=R, z=R^2, CCW
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

/**
 * @details Verifica Stokes sobre o paraboloides z=x^2+y^2 por duas rotas independentes:
 * integral de superficie via X_r x X_theta e circulacao no circulo de fronteira.
 * @param field List de 3 componentes (polinomiais) em (x, y, z)
 * @param x primeira variavel do campo
 * @param y segunda variavel do campo
 * @param z terceira variavel do campo
 * @param radius raio racional positivo do disco/circulo
 * @param r_var variavel radial da parametrizacao (distinta de x, y, z, theta, parameter)
 * @param theta_var variavel angular da parametrizacao
 * @param parameter variavel do parametro do circulo de fronteira
 * @return curl, integral de superficie e integral de fronteira, com verified somente sob prova exata.
 */
SYMMATH_API StokesTheoremParaboloidResult stokes_theorem_paraboloid(
    const Expression& field, const Expression& x, const Expression& y,
    const Expression& z, const Expression& radius, const Expression& r_var,
    const Expression& theta_var, const Expression& parameter);

// --- L-COV residual: Lagrange nao-linear por Newton no sistema KKT ---
// Newton (double, maximo 50 iteracoes, eliminacao gaussiana com pivoteo
// parcial) sobre F=(fx-lam*gx, fy-lam*gy, g-c) com gradientes/Hessianas
// obtidos por differentiate. O candidato e REVERIFICADO por substituicao
// independente nas equacoes originais (gradientes de f e g, restricao):
// verified=true somente se o residuo maximo recomputado <= 1e-9. Isto e
// verificacao NUMERICA, nao prova racional exata (contraste com
// lagrange_multiplier, que e exata na fatia afim/quadratica). Ponto e
// multiplicador saem como approximate(Numeric) rotulados por construcao.
struct LagrangeNewtonResult {
  Vector point;                // (x*, y*) aproximados; vazio sob recusa
  Expression multiplier;       // lambda aproximado
  Expression objective_value;  // f(x*, y*) aproximado
  long long iterations = 0;    // iteracoes de Newton executadas
  Expression max_residual;     // maior |residuo| recomputado por substituicao
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API LagrangeNewtonResult lagrange_multiplier_newton(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y,
    const Vector& initial_point, const Expression& initial_multiplier);

// --- L-COV residual: Lagrange por Newton em n variaveis ---
// Generalizacao do solver KKT de 2 variaveis para n>=2 variaveis e UMA
// restricao g(x)=c (restricao escalar, nao vetor de restricoes): Newton
// (double, maximo 50 iteracoes, Gauss com pivoteo parcial de tamanho n+1)
// sobre F=(grad f - lam*grad g, g-c), com gradientes/Hessianas de
// gradient()/hessian(). Verificacao INDEPENDENTE por substituicao nas
// equacoes originais: verified somente se residuo maximo recomputado
// <= 1e-9 (verificacao numerica, nao prova exata). Restricoes multiplas,
// desigualdades e KKT com multiplos lambdas seguem residuais.
struct LagrangeNewtonNResult {
  Vector point;                // ponto aproximado (n componentes); vazio sob recusa
  Expression multiplier;       // lambda aproximado
  Expression objective_value;  // f(ponto) aproximado
  long long iterations = 0;
  Expression max_residual;     // maior |residuo| recomputado por substituicao
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API LagrangeNewtonNResult lagrange_multiplier_newton_n(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars,
    const Vector& initial_point, const Expression& initial_multiplier);

// --- L-COV residual: Lagrange por Newton com MULTIPLAS restricoes nao-afins ---
// Generalizacao de lagrange_multiplier_newton_n para m>=1 restricoes
// escalares g_j(x)=c_j NAO afins (restricao nao-linear, ex.: x*y=1) e
// n>=2 variaveis: Newton (double, maximo 50 iteracoes, Gauss com
// pivoteio parcial de tamanho n+m) sobre F=(grad f - sum_j lambda_j
// grad g_j, g_j - c_j), com gradientes/Hessianas de gradient()/hessian().
// Verificacao INDEPENDENTE por substituicao nas equacoes originais:
// verified somente se residuo maximo recomputado <= 1e-9 (verificacao
// numerica, nao prova racional exata). A fatia de objetivo quadratico
// (ex.: minimizar x^2+y^2 s.t. x*y=1) e coberta como caso particular;
// objetivo/restricoes meramente diferenciaveis tambem entram, como nos
// Newtons de uma restricao. Restricoes com posto deficiente no ponto
// (Jacobiano KKT singular) seguem recusa tipada NotSupported.
struct LagrangeNewtonMultiResult {
  Vector point;                 // ponto aproximado (n componentes); vazio sob recusa
  Vector multipliers;           // lambdas aproximados (m componentes, na ordem)
  Expression objective_value;   // f(ponto) aproximado
  long long iterations = 0;
  Expression max_residual;      // maior |residuo| recomputado por substituicao
  bool verified = false;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

SYMMATH_API LagrangeNewtonMultiResult lagrange_multiplier_newton_multi(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars, const Vector& initial_point,
    const Vector& initial_multipliers);

// --- L-COV residual: integrate_iterated_with_change_of_variables ---
// Fatia contida da mudanca de variaveis em integrais iteradas (Thm 11.8):
// dado f(x,y), a substituicao Phi=(X(u,v), Y(u,v)) como List de 2 expressoes
// (imagem inversa: x=X(u,v), y=Y(u,v)), as faixas originais em (x,y) e as
// faixas novas em (u,v) (ambas com exatamente 2 IteratedRange, primeira =
// mais externa), o integrando transformado e (f o Phi) * |det J|, com
// |det J| e det J obtidos de change_of_variables_2d (nunca pre-assumido).
// Publicacao certificada SOMENTE quando (a) o Jacobiano fecha: Phi com 2
// componentes, det J provado nao-nulo e |det J| decidido em Q
// (abs_decided; det provado zero recusa com o literal existente
// 'change_of_variables_singular_jacobian'), e (b) a transformacao de
// fronteira fecha: integrate_iterated((f o Phi)*|det J|, new_ranges) e
// integrate_iterated(f, original_ranges) ambas fecham e sao provadas
// iguais por equivalent(expand(...)). Sem a prova, verified=false
// (ausencia honesta, como Green/Stokes: valores publicados para
// auditoria, ok()==false). |det J| formal (Abs nao decidido, ex. polares)
// ou integracao que nao fecha segue canal tipado NotSupported (OAD-103,
// reason=nullptr), nunca palpite. Fatia residual: regioes nao-retangulares
// em (u,v) sao aceitas apenas na forma de limites dependentes que
// integrate_iterated fecha (ex.: o losango u in [|v|, 2-|v|] para
// (u,v)=(x+y, x-y) no quadrado unitario); a igualdade das duas rotas e
// o certificado da fronteira, nao uma checagem geometrica de cantos.
struct ChangeOfVariablesIntegralResult {
  Expression transformed_integrand;  // (f o Phi) * |det J| (nulo sob recusa estrutural)
  IntegrationResult integral;        // integrate_iterated(transformed_integrand, new_ranges)
  Expression direct_value;           // integrate_iterated(f, original_ranges).value, quando fecha
  bool verified = false;             // Jacobiano decidido + transformada == direta (provado)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;      // literal InvalidArgument da failure_matrix, ou nullptr (tipado)

/**
 * @details Indica se a integral transformada fecha e foi verificada contra a integral direta.
 * @return True quando failure é None, verified é true e a integral transformada tem valor.
 */
  SYMMATH_API bool ok() const {
    return failure == FailureKind::None && verified && integral.failure == FailureKind::None &&
           !integral.value.is_null();
  }
};

/**
 * @details Avalia uma integral iterada dupla por mudanca de variaveis Phi=(X(u,v),Y(u,v)),
 * verificando o Jacobiano e a igualdade com a integral direta.
 * @param integrand integrando f(x,y) nas coordenadas originais
 * @param x primeira variavel original
 * @param y segunda variavel original
 * @param substitution List de 2 expressoes (X(u,v), Y(u,v))
 * @param u primeira variavel nova
 * @param v segunda variavel nova
 * @param original_ranges exatamente 2 faixas em (x,y) (primeira = mais externa)
 * @param new_ranges exatamente 2 faixas em (u,v) (primeira = mais externa)
 * @param assumptions hipoteses repassadas a integrate_iterated
 * @param options opcoes repassadas a integrate_iterated
 * @return Integrando transformado, integral transformada e valor direto, com verified somente sob prova.
 */
SYMMATH_API ChangeOfVariablesIntegralResult integrate_iterated_with_change_of_variables(
    const Expression& integrand, const Expression& x, const Expression& y,
    const Expression& substitution, const Expression& u, const Expression& v,
    const std::vector<IteratedRange>& original_ranges,
    const std::vector<IteratedRange>& new_ranges,
    const Assumptions& assumptions = {}, const IntegrateOptions& options = {});

}  // namespace symmath