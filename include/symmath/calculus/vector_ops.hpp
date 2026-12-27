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

}  // namespace symmath