// Integracao REAL (superficie da pagina de referencia de Integrate), validada por
// derivação no oráculo interno; sem fallback numerico silencioso.
//
// Fonte: https://reference.wolfram.com/language/ref/Integrate.html (conteudo real).
// O que a pagina documenta e vira contrato aqui:
//
//   Assumptions         -> condicoes sobre parametros para garantir convergencia
//   GenerateConditions  -> Automatic por padrao; Always gera, Never acelera
//   PrincipalValue      -> valor principal de Cauchy quando ha singularidade interior
//   GeneratedParameters -> constante da indeterminada (C | C[i] | None)
//   regioes/iteradas    -> limites aninhados, PRIMEIRA variavel = MAIS EXTERNA
//
// Duas decisoes que saem do escopo deliberado do Wolfram:
//   * nao ha fallback numerico silencioso (NIntegrate): quando o simbolico falha o status e
//     Unevaluated e a avaliacao numerica vive em solver/numeric.hpp, separada;
//
// [NUMERIC-TYPES] Tipos numéricos ACEITOS e porquê (arbitragem do dono — API genérica):
//   Rational/Integer : aceitos; tabela de linhas (primitivas notáveis) roda em aritmética exata.
//   Constant (pi,e,i): aceitos nas formas cobertas pela tabela/closure.
//   Numeric (ilha D29): aceito ESTRUTURALMENTE pela linearity — a prova de primitiva deriva o
//     resultado e diff_core propaga constantes de qualquer tipo (DIFF-GENERIC). Antes, o nó
//     Numeric derrubava a PROVA (null silencioso) e a recusa caía em not-supported: um choke
//     point em diff travava integrate junto (medido em numeric_injection).
// Motivo geral: integrar é busca de forma + PROVA por derivação; a prova é que exigia Q, não a
// integral — com diff genérico, a linha também fica.
//   * integrais sobre regioes, de linha/superficie e funcoes generalizadas (DiracDelta)
//     ficam FORA deste estagio.
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"          // ConditionPolicy, Assumptions
#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/core/failure.hpp"               // FailureKind em todo resultado estruturado
#include "symmath/core/proof_origin.hpp"          // [SPRINT-2/F1] ProofOrigin append-only
#include "symmath/core/identifier_generator.hpp" // constante deterministica, sem estado global
#include "symmath/engine/limits.hpp"

namespace symmath {

enum class ConstantPolicy { NamedConstant, IndexedConstants, None };  // GeneratedParameters
/**
 * @details Devolve o literal diagnóstico estável da política de constante livre indicada.
 * @param policy política a nomear
 * @return Literal em minúsculas (ex.: "named-constant", "indexed"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* constant_policy_name(ConstantPolicy policy);   // diagnostico

// Primitiva complexa ou real: a mesma formula pode valer em dominios diferentes
// (ex.: Tan), entao o dominio e escolha explicita, nunca silenciosa.
enum class AntiderivativeDomain { Complex, Real };

/**
 * @details Devolve o literal diagnóstico estável do domínio da antiderivada indicado.
 * @param domain domínio a nomear
 * @return Literal "complex" ou "real"; valor fora do enum cai em "?".
 */
SYMMATH_API const char* antiderivative_domain_name(AntiderivativeDomain domain);   // diagnostico

enum class IntegrationStatus {
  Unresolved,             // nada calculado (estagio atual)
  Closed,                 // forma fechada, convergencia verificada
  Conditional,            // valida sob condicoes geradas
  ConditionalUnchecked,   // convergencia assumida (hazard documentado na pagina)
  PrincipalValueOnly,     // vale apenas como valor principal de Cauchy
  Divergent,              // divergencia declarada explicitamente
  ProvenNonElementary,    // sem primitiva elementar demonstrada
  Unevaluated             // motor não resolveu; o caminho numérico vive em solver/numeric.hpp
};

/**
 * @details Devolve o literal diagnóstico estável do status de integração indicado.
 * @param status status a nomear
 * @return Literal em minúsculas com hífens (ex.: "conditional-unchecked"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* integration_status_name(IntegrationStatus status);   // diagnostico

struct IntegrateOptions {
  ConditionPolicy conditions = ConditionPolicy::Automatic;
  ConstantPolicy constants = ConstantPolicy::NamedConstant;
  AntiderivativeDomain domain = AntiderivativeDomain::Complex;
  // [DEC-FUT-01 etapa 3] Opt-in do canal PV LARGO: com true, integrais definidas com polo real
  // interno PROVADO tentam valor principal de Cauchy por parciais Q (todos os polos racionais
  // internos simples => valor EXATO PrincipalValueOnly; ordem>=2/borda => Divergent mesmo-PV;
  // caudas irredutíveis sobre Q => recusa tipada). Default false: comportamento antigo intacto
  // (a fatia recíproca-linear c/(ax+b) segue publica na política C — ver docs/bugfix_shc248.md §8).
  // [OAD-104] Capacity boundary of that opt-in: catalog TRANSCENDENTAL lattice poles (tan, sec, csc, cot
  // and their products/powers) have no exact-form coverage here, so under this flag they return the named
  // refusal `Unevaluated` + `NotSupported` instead of `Divergent`; an EVEN pole order diverges even under
  // the principal value and keeps publishing `Divergent`. Without the flag nothing changes.
  bool principal_value = false;
  ResourceLimits limits;
};  // [A3-unificação] Assumptions NÃO moram em options: o canal canônico é o parâmetro
      // POSICIONAL imediatamente antes de options nas três faces abaixo (mesma convenção
      // de solve()/limit(); o campo legado IntegrateOptions::assumptions foi removido).

// Um intervalo iterado. Ordem em listas: a PRIMEIRA entrada eh a mais externa, feita por
// ultimo (documentado aqui porque e facil inverter).
struct IteratedRange {
  Expression variable;             // variavel como Expressao: comparacao estrutural, coerente
                                   // com series/solve e com D[f, f[x]] das paginas
  Expression lower;
  Expression upper;
};

/// CAUSA estruturada de recusa em integral DEFINIDA (append-only: nunca renumerar valores).
/// Cada valor tem UM literal canonico em definite_refusal_name(); consumidor presentation publica
/// esse literal, nunca inventa texto proprio.
enum class IntegrationRefusal {
  None = 0,               /// sem recusa definida (ou causa ainda nao classificada por esta face)
  /* [FTC-PARAM] Recusa reservada aos caminhos SEM prova da classe paramétrica: sem primitiva
   * verificada pelo oráculo, malha de polos de catálogo (veto DEC-55), colisão de borda, bordas
   * infinitas/autorreferência. Com prova existe, a substituição F(b)−F(a) é PUBLICADA como Expressão
   * paramétrica (Closed quando o gate estrutural prueba continuidade em toda R; caso contrário
   * ConditionalUnchecked + FormalSubstitutionUnverified) — ver docs/ftc_symbolic_bounds.md. */
  SymbolicBounds,         /// limites simbólicos cujos F(b)-F(a) NÃO foram prováveis aqui
  NoVerifiedPrimitive,    /// integrando sem primitiva verificada pelo oraculo de derivacao
  PolePlacementInconclusive, /// polo interior nao decidivel exatamente ou budget do walk estourado
  ClosedFormNotCertified, /// ha candidatas, mas o valor nao foi certificado bem-definido em R
  /* [FORMAL] NAO eh recusa: a substituicao formal F(b)-F(a) FOI obtida e publicada como EXPRESSAO,
   * com status ConditionalUnchecked. A causa fica tipada para presentation rotular e nomear a pendencia
   * (dominio real nao provado quando sobram parametros livres). Append-only no fim. */
  FormalSubstitutionUnverified,

  /* [QUAD-PARAM] Recusas DIAGNOSTICAS de denominador quadrático com parâmetro livre. Três causas, uma
   * por fato distinto — cada uma aponta uma ação diferente para quem lê:
   *   QuadraticSignUndetermined -> nenhum predicado menciona o parâmetro; declarar o sinal é acionável;
   *   NegativeParameterBranch   -> o sinal foi declarado NEGATIVO: a primitiva pertence à família
   *     log/artanh, ainda sem linha nesta fatia (medido: atan sob p<0 seria falso);
   *   QuadraticRuleAbsent       -> hipótese declarada e ainda assim nenhuma regra verificada cobre o
   *     formato (ex.: lead não-quadrado-perfeito): ausência de REGRA, não de verificação.
   * Histórico honesto: a segunda causa chamava-se QuadraticParamSqrtUnsupported com literal
   * "symbolic_sqrt_unverified", alegando incapacidade de verificar radices simbólicas. MEDIDO depois:
   * o provador de radicais (Q(atom)[S]/(S²−b)) PROVA essas identidades hoje — a limitação era da
   * linha proponente, não do verificador. Um literal que deixa de ser verdade é corrigido aqui. */
  QuadraticSignUndetermined,   /* denominador quadrático c/ parâmetro; nenhum sinal declarado */
  NegativeParameterBranch,     /* sinal negativo declarado: falta a família log/artanh */
  QuadraticRuleAbsent,         /* hipótese declarada; nenhuma regra verificada cobre o formato */

  /* [SPRINT-0/DEF-2] NÃO é recusa (mesma semântica de FormalSubstitutionUnverified): em faixas
   * iteradas com dependência INVERTIDA — a borda de uma faixa externa referencia variável de faixa
   * mais interna já consumida (ex.: {y∈[0,x]},{x∈[0,1]}: x some antes de y fechar) — a forma
   * ConditionalUnchecked continua publicada HONRADAMENTE, mas agora com a causa TIPADA: quem lê
   * distingue "ordem impossível" de "pendência genérica de convergência" (defeito §6.4 do audit
   * repl_gap_audit: refusal=None indistinguível). Append-only no fim (DEC-35). */
  IterRangeInverted,

  /* [SPRINT-2/L1] Variável DE faixas DUPLICADA: duas entradas da lista repetem o mesmo símbolo
   * ({x∈[0,1]},{x∈[0,2]}). Medido antes do fix: o motor dobrava as faixas como se fosse um binding
   * só e PUBLICAVA um número Closed sem validação de domínio (f=x ⇒ 2) — input semanticamente
   * ambíguo (WL também não define a forma: devolve 2·y para x·y). Domínio coerente exige recusa:
   * ausência estruturada InvalidArgument com causa tipada. Append-only no fim (nunca renumerar). */
  DuplicateRangeVariable,
};

/* Nome canonico mantido estavel: 'DefiniteRefusal' descrevia so a face definida, mas o canal passou a
 * decorrer tambem da via INDEFINIDA (mesma recusa, mesma causa). O alias preserva cada consumidor
 * existente bit-a-bit; codigo novo usa IntegrationRefusal. */
using DefiniteRefusal = IntegrationRefusal;

struct IntegrationResult {
  Expression value;                       // forma encontrada; vazia se nao resolvida
  IntegrationStatus status = IntegrationStatus::Unresolved;
  Assumptions conditions;                 // condicoes de validade
  bool has_free_constant = false;         // +C conforme ConstantPolicy
  IdentifierGenerator next_generator;     // gerador avancado: pureza preservada
  FailureKind failure = FailureKind::None;   // limite/nao-suportado reportado explicitamente
  /* [DEFNAMED] CAUSA nomeada da recusa DEFINIDA — canal TIPADO, como manda a norma da familia
   * Calculus na matriz normativa de motivos (kFailureMatrix: row Calculus/NotSupported declara
   * 'canal tipado, sem literal'; aqui o literal vive apenas em definite_refusal_name(), um unico
   * ponto). Sem este campo a recusa chegava ao usuario como 'operacao nao suportada' SEM dizer
   * por que — medido na tela do dono com intg(log(x^2-a^2),x,0,2), cujo diagnostico real
   * (forma fechada nao certificavel em R por causa de parametro simbolico) era identico ao de
   * 'faixa cruza singularidade'. Append-only: membro novo no fim dos dados do agregado. */
  IntegrationRefusal refusal = IntegrationRefusal::None;
  /* [SPRINT-2/F1] ORIGEM DA VALIDAÇÃO — campo append-only no fim do agregado (DEC-35).
   * Default Unverified preserva o comportamento antigo byte-a-byte; a wiring publica origem
   * somente onde a casa JÁ prova (primitiva verificada por derivação => VerificationBySubstitution;
   * FTC-paramétrica sob FormalSubstitutionUnverified permanece Unverified — Def 9.1 do F4:
   * verificar a prova não valida o enunciado). Literal canônico público: proof_origin_name(). */
  ProofOrigin origin = ProofOrigin::Unverified;

/**
 * @details Indica se o resultado de integração contém uma primitiva publicada.
 * @note True quando value não é nula; não afirma convergência verificada — consulte status.
 */
SYMMATH_API bool resolved() const { return !value.is_null(); }
/**
 * @details Indica se o resultado de integração gerou condições de validade.
 * @note True quando conditions não está vazia.
 */
  SYMMATH_API bool needs_conditions() const { return !conditions.empty(); }
/**
 * @details Indica se o resultado de integração publica convergência apenas assumida.
 * @note True quando status é ConditionalUnchecked.
 */
  SYMMATH_API bool unverified() const { return status == IntegrationStatus::ConditionalUnchecked; }

  // [ROM-PAS-6] Membros especiais fora de linha (corpo em integrate.cpp). Explicitly defaulted,
  // therefore NOT user-provided: the struct remains an aggregate and every brace initialization
  // keeps compiling unchanged. Motivation: a consumer that copies or destroys one result no longer
  // instantiates the destruction of Expression/Assumptions/IdentifierGenerator in its own unit.
  SYMMATH_API IntegrationResult();
  /// Destrutor defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API ~IntegrationResult();
  /// Construtor de cópia defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API IntegrationResult(const IntegrationResult&);
  /// Construtor de movimento defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API IntegrationResult(IntegrationResult&&) noexcept;
  /// Atribuição por cópia defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API IntegrationResult& operator=(const IntegrationResult&);
  /// Atribuição por movimento defaulted fora de linha (ver comentário [ROM-PAS-6] acima).
  SYMMATH_API IntegrationResult& operator=(IntegrationResult&&) noexcept;
};

/**
 * @details [DEFNAMED] Nome canonico (ASCII snake_case) da causa de recusa definida.
 * @return Literal diagnóstico estável correspondente.
 * @note Funcao pura e TOTAL: todo valor do enum tem literal, inclusive None ("none") — ausencia de nome nunca vira string nula na cara do consumidor. Fora de faixa devolve "unclassified_definite_refusal": diagnostico honesto em vez de pointer nulo que presentation trataria como silencio.
 */
SYMMATH_API const char* integration_refusal_name(IntegrationRefusal cause);
/**
 * @details Legacy: mesmo canal, nome historico.
 * @return Literal diagnóstico estável correspondente.
 * @note Mantido para consumidores ja escritos.
 */
SYMMATH_API const char* definite_refusal_name(IntegrationRefusal cause);

/**
 * @details Primitiva (antiderivada) em relação a `variable`, com status tipado do que foi provado.
 * @return IntegrationResult produzido pela operação.
 * @note AUSÊNCIA estruturada, nunca exceção de fluxo: quando não resolvido, `value` é nulo e
 * `status`/`failure` nomeiam por que (Unresolved/Unevaluated + NotSupported etc.).
 * Convenção A3: `assumptions` é posicional e vem IMEDIATAMENTE ANTES de `options` —
 * nunca dentro de IntegrateOptions (campo legado removido na unificação).
 * Ex.: `integrate(sin(x), x).value` vale `-cos(x)` como árvore, com has_free_constant conforme policy.
 */
SYMMATH_API IntegrationResult integrate(const Expression& expression, const Expression& variable,
                            const Assumptions& assumptions = {},
                            const IntegrateOptions& options = {});

// ===== Decisão de não-elementaridade (C-G02 residual, fatia contida Risch) =====
// decide_integral_elementarity é uma decisão de CLASSE NARRA, não um
// algoritmo Risch completo: ela só decide integrais da forma (polinômio
// racional | racional A/D em Q) x (exp(P) | sin(P) | cos(P) | erf(P) |
// sin/cos(exp(P)) | exp(P)*sin/cos(Q)), com P/Q polinômios racionais de
// uma variável. Para exp(P) e sin/cos(P) ela resolve exatamente em Q o
// sistema de Liouville S' + P' S = R (resp. o sistema pareado para
// sin/cos): solução => HasElementaryForm; sem solução e deg(P) >= 2 =>
// ProvenNonElementary (um S racional teria polos que S' + P' S amplifica,
// logo S seria polinomial — o sistema é completo). Coeficiente racional
// A/D usa S=U/D (mesmo denominador) e limpa D^2: U'D - U D' + P' U D = A D
// (e análogos pareados), com o mesmo limiar deg>=2. Produtos
// exp(P)*sin/cos(Q) usam o sistema pareado
// S'+P'S-Q'T / Q'S+T'+P'T; sem solução e max(deg P, deg Q)>=2 =>
// ProvenNonElementary (via exp(P ± iQ)). erf(P) com deg(P) >= 2 reduz por
// partes ao caso exp(-P^2) com coeficiente Q*P' (Q antiderivada do
// coeficiente); para coeficiente racional A/D a redução usa a
// antiderivada racional Q=U/D (U'D - U D' = A D, busca completa em
// deg(U) <= deg(A)+1) e decide com coeficiente racional Q*P'; sem
// antiderivada racional (Q logarítmica, ex.: 1/x) => NotInClass.
// sin/cos(exp(P)) só com coeficiente constante racional e deg(P) >= 2 =>
// ProvenNonElementary. exp(P) com P RACIONAL não polinomial (ex.: exp(1/x),
// exp(x^2/(x^2+1))) usa S=U/D com P=Ap/Dp e limpeza D^2*Dp^2: o argumento
// de polo (polo de S de ordem m em polo r de P dá polo m+r+1 em P'S)
// força o denominador de S a dividir D e deg(U) <= max(deg(A)+1, deg(D)),
// logo o sistema é completo sem limiar de grau. Produtos de >2 fatores
// transcendentais (exp*exp fundem-se; sin/cos reduzem por soma de
// produtos par a par) decidem somando os sistemas pareados de <=1 fator
// trig (deg>=2 inconsistente em algum somando distinto =>
// ProvenNonElementary). Logaritmos: R(x)*log(x)^k com R polinomial em Q
// e k inteiro >= 0 => HasElementaryForm pelo sistema de redução por
// partes construído em código (primitiva sum_j P_j*log^j, P_j(0)=0,
// divisão por x sempre polinomial; k<0 => NotInClass). Logaritmos de
// argumento polinomial: R(x)*log(g(x))^k com g polinomial não constante
// => k=1 sempre HasElementaryForm (por partes uma vez: o resto é
// racional Q*g'/g, logo elementar) e k>=2 HasElementaryForm quando a
// construção sum_j P_j*log(g)^j fecha em Q, escolhendo cada constante
// de integração para que P_{j+1}*g' seja divisível por g (ex.:
// log(x^2), log(1+x), log(1+x)^2); falha da construção => NotInClass
// (não é prova de não-elementaridade). Algébricas: R(x)/sqrt(Q) e
// R(x)*sqrt(Q) com Q polinomial de grau 1 ou 2 => HasElementaryForm
// pela substituição de Euler (integral racional em t). Torres:
// exp(H) com H torre não constante em exp(P) (exp(exp(x)),
// exp(2*exp(x)+1), exp(exp(exp(x)))...) e coeficiente constante =>
// ProvenNonElementary pelo teste de torre de Liouville (motivo
// non_elementary_exp_exp_tower); coeficiente não constante =>
// NotInClass. Elíptica estreita: 1/sqrt(Q) com Q cúbica livre de
// quadrados (mdc(Q,Q') constante) e coeficiente constante não nulo =>
// ProvenNonElementary (diferencial dx/y de gênero 1, motivo
// non_elementary_elliptic_cubic); R não constante, fator repetido ou
// expoente != -1/2 => NotInClass. Hiperelíptica graus 4-5: 1/sqrt(Q)
// com Q livre de quadrados de grau 4 ou 5 e coeficiente constante não
// nulo => ProvenNonElementary (gênero 1 ou 2, motivo
// non_elementary_hyperelliptic); as mesmas exclusões de cima.
// Hiperelíptica grau >= 6: 1/sqrt(Q) livre de quadrados, deg(Q) 6..16
// e coeficiente constante não nulo => ProvenNonElementary (gênero
// floor((deg-1)/2) >= 2: deg 6 => 2, deg >= 7 => >= 3; motivo
// non_elementary_hyperelliptic_high_degree); as mesmas exclusões de
// cima, e deg > 16 fica NotInClass (teto do leitor de polinômios).
// Hermite em extensão quadrática: R(x)/sqrt(Q) com Q livre de
// quadrados (mdc(Q,Q') constante) de grau 3 ou 4 e R polinomial —
// redução de grau por (U*y)' (y = sqrt(Q)), sistema linear exato em
// Q para U; resto nulo => HasElementaryForm (primitiva U*y) e, em
// grau 4, resto puro b*x com Q par (u = x^2) => HasElementaryForm;
// resto não nulo com parte holomorfa (constante) ou de segunda
// espécie (x em grau 3, x^2 em grau 4) => ProvenNonElementary
// (motivo non_elementary_hermite_sqrt); resto puro b*x com Q não
// par => NotInClass (terceira espécie, não provada por gênero).
// Potências fracionárias: Q^(-1/3) e Q^(-1/4) com Q livre de
// quadrados, deg(Q) >= 3 e coeficiente constante não nulo =>
// ProvenNonElementary (motivo non_elementary_fractional_power;
// y^q = Q tem gênero >= 1 e dx/y é holomorfo, salvo os casos
// (q,deg) = (3,3), (4,4) de polos simples com resíduos não racionais
// e (4,3) de polo de ordem 2). p != -1, q >= 5, deg < 3 ou R não
// constante ficam NotInClass.
// Torre logarítmica: log(log(x)) com coeficiente constante não nulo =>
// ProvenNonElementary (redução por partes a li(x), motivo
// non_elementary_log_log_tower); coeficiente não constante, log(log(g))
// com g != x ou profundidade > 2 => NotInClass. Hermite
// para racionais: A/D em Q com denominador não constante é decidido
// removendo a parte polinomial e resolvendo o passo de Hermite
// A0*G = S*(U'*G - U*G') + A1*G^2 com G = mdc(D, D') e S = D/G livre
// de quadrados; fechado => HasElementaryForm (frações parciais em S).
// Nenhum racional é ProvenNonElementary (toda integral racional é
// elementar sobre C); sistema não fechado => Undecided, e polinômio
// puro fica NotInClass. Fora da classe
// (erf com outro fator, argumento de sin/cos não polinomial, ...) =>
// NotInClass.
// O veredito NÃO altera integrate(): os casos ProvenNonElementary continuam
// com value nulo e status Unevaluated — só a decisão é nomeada.
enum class ElementarityVerdict {
  Undecided,            // dentro da classe, mas a decisão não completou
  NotInClass,           // fora da classe estreita (não é prova de elementaridade)
  ProvenNonElementary,  // sem primitiva elementar (sistema de Liouville sem solução)
  HasElementaryForm     // o sistema de Liouville tem solução polinomial
};

/**
 * @details Devolve o literal diagnóstico estável do veredito de elementaridade indicado.
 * @param verdict Veredito a nomear.
 * @return Literal em minúsculas com hífens (ex.: "proven-non-elementary"); valor fora do enum cai em "undecided".
 */
SYMMATH_API const char* elementarity_verdict_name(ElementarityVerdict verdict);

struct IntegralElementarityDecision {
  ElementarityVerdict verdict = ElementarityVerdict::Undecided;
  const char* reason = nullptr;  // literal nomeado quando ProvenNonElementary ou NotInClass
  SYMMATH_API bool proven_non_elementary() const { return verdict == ElementarityVerdict::ProvenNonElementary; }
};

/**
 * @details Decide, na classe estreita documentada, se a integral de `expression` em `variable` tem primitiva elementar.
 * @param expression Integrando candidato.
 * @param variable Variável de integração.
 * @return Veredito ProvenNonElementary com motivo nomeado, HasElementaryForm, NotInClass ou Undecided; integrate() permanece Unevaluated nos casos provados.
 */
SYMMATH_API IntegralElementarityDecision decide_integral_elementarity(
    const Expression& expression, const Expression& variable);

/**
 * @details Integral definida sobre um intervalo simples; convergência segue ConditionPolicy (`options.conditions`).
 * @return IntegrationResult produzido pela operação.
 * @note Ausência: mesma disciplina de integrate() — o canal carrega motivo.
 * `options.opts.constants` (ConstantPolicy) não altera o VALOR: a constante cancela em
 * F(b)−F(a); principal_value é intenção registrada, com o mesmo status declarativo.
 * Convenção A3: `assumptions` posicional imediatamente antes de `options`.
 * [FTC-PARAM] Bordas COM SÍMBOLO LIVRE ('a','b','x'): sob primitiva confirmada pelo oráculo e sem
 * veto de polo de catálogo/colisão de borda, publica F(upper)−F(lower) como Expressão paramétrica —
 * status Closed quando o integrando é estruturalmente contínuo em toda R (ex.: polinômios, sin/cos,
 * exp); caso contrário ConditionalUnchecked + FormalSubstitutionUnverified (convergência assumida).
 * Sem prova qualquer, a recusa atual SymbolicBounds permanece intacta. Matriz completa:
 * docs/ftc_symbolic_bounds.md.
 * Ex.: `integrate_definite(exp, {{x, 0, 1}}).status == IntegrationStatus::Closed` quando provado.
 */
SYMMATH_API IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range,
                                     const Assumptions& assumptions = {},
                                     const IntegrateOptions& options = {});

// [C-F06 — DECISÃO ADOTADA 2026-12-27, documentação apenas; sem mudança de código]
// NÃO criar um tipo público `Poly` de retorno para integrais multivariadas.
// `Expression` + `IntegrationResult` bastam: `integrate_iterated` já devolve
// `IntegrationResult` (value/status/conditions/refusal/origin) e trata limites
// dependentes ({x,0,1},{y,0,x}) — pins em tests/noint_multidim_test.cpp (E6).
// O `CanonPoly` (`src/internal/poly_canon.*`) permanece representação interna de
// trabalho, como em todo o motor polinomial; as faces públicas de polinômios são
// funções sobre `Expression`. Reabrir só se o SymMath ganhar `Poly` como valor
// de primeira classe (FUTURE.md §27) — até lá, qualquer retorno "polinomial"
// novo é `Expression` dentro de um `*Result`, nunca um tipo `Poly` paralelo.
/**
 * @details Integrais iteradas/aninhadas: a PRIMEIRA entrada é a mais externa (feita por último).
 * @return IntegrationResult produzido pela operação.
 * @note Limites internos podem depender das externas ({x,0,1},{y,0,x}).
 * Ausência estruturada idêntica às irmãs — nada de palpite sobre ordem de integração.
 * Convenção A3: `assumptions` posicional imediatamente antes de `options`.
 */
SYMMATH_API IntegrationResult integrate_iterated(const Expression& expression,
                                     const std::vector<IteratedRange>& ranges,
                                     const Assumptions& assumptions = {},
                                     const IntegrateOptions& options = {});

// ===== IntegrateOverRegion: retangulo (produto de dois intervalos) ========================
// API minima da operacao IntegrateOverRegion (A.4/L-DEC-STACK): integrar sobre o retangulo
// [x_lower, x_upper] x [y_lower, y_upper] por integracao ITERADA — primeiro em x (estagio
// interno), depois em y (estagio externo), cada estagio pela face definida do motor
// integrate() (integrate_definite). NAO e uma generalizacao de integrate_iterated: limites
// que mencionam x ou y (regiao dependente, ex. {y,0,x}) sao recusados aqui, porque nao sao
// produto de intervalos. Quando um estagio nao resolve, a recusa e nomeada por estagio
// (InnerIntegralFailed / OuterIntegralFailed) em vez de um generico NotSupported.
/// CAUSA estruturada de recusa em integral sobre retangulo (append-only: nunca renumerar).
/// Cada valor tem UM literal canonico em rectangle_integration_refusal_name().
enum class RectangleIntegrationRefusal {
  None = 0,                 /// sem recusa (ou integral resolvida)
  InvalidInput,             /// entrada nula, variavel nula ou x == y
  BoundDependsOnVariable,   /// alguma borda menciona x ou y: nao e produto de intervalos
  InnerIntegralFailed,      /// estagio interno (em x, o primeiro) nao resolveu
  OuterIntegralFailed       /// estagio externo (em y, o segundo) nao resolveu
};

/**
 * @details Nome canonico (ASCII snake_case) da causa de recusa sobre retangulo.
 * @return Literal diagnostico estavel correspondente; valor fora do enum cai em "unclassified_rectangle_refusal".
 */
SYMMATH_API const char* rectangle_integration_refusal_name(RectangleIntegrationRefusal refusal);

struct IntegrateOverRectangleResult {
  Expression value;  // forma fechada; nula sob recusa nomeada (nunca palpite)
  IntegrationStatus status = IntegrationStatus::Unresolved;
  FailureKind failure = FailureKind::None;
  RectangleIntegrationRefusal refusal = RectangleIntegrationRefusal::None;
  Assumptions conditions;  // conjuncao das condicoes dos dois estagios, quando resolvida

  /**
   * @details Indica se a integral sobre o retangulo foi resolvida.
   * @return True quando value nao e nulo e failure e None.
   */
  SYMMATH_API bool resolved() const { return !value.is_null() && failure == FailureKind::None; }
};

/**
 * @details Integra `expression` sobre o retangulo [x_lower, x_upper] x [y_lower, y_upper].
 * @return IntegrateOverRectangleResult com o valor fechado, ou recusa tipada por estagio.
 * @note Integra em x primeiro e depois em y (integrate_definite em cada estagio). Bordas
 * devem ser livres de x e de y: borda dependente de variavel e recusa
 * BoundDependsOnVariable, nao integracao sobre regiao dependente. Ausencia estruturada:
 * quando um estagio nao resolve, value e nulo e refusal nomeia o estagio que falhou.
 * Convenção A3: `assumptions` posicional imediatamente antes de `options`.
 * Ex.: `integrate_over_rectangle(x*y, x, 0, 1, y, 0, 1).value` vale 1/4.
 */
SYMMATH_API IntegrateOverRectangleResult integrate_over_rectangle(
    const Expression& expression,
    const Expression& x, const Expression& x_lower, const Expression& x_upper,
    const Expression& y, const Expression& y_lower, const Expression& y_upper,
    const Assumptions& assumptions = {}, const IntegrateOptions& options = {});

// ===== Transformada de Laplace (C-F18) =====================================================
// L{f(t)}(s) = integral_0^inf exp(-s*t) * f(t) dt. Tabela sobre as familias de
// `integrate` (polinomios, exponenciais, trig): a tabela propoe o candidato e a
// integral indefinida de integrate() (avaliada em 0) verifica-o quando fecha;
// `verified_by_integral` distingue candidato verificado por integral de
// candidato de tabela (ex.: t^n*trig, via derivacao em s). Fora da tabela:
// recusa nomeada tipada (LaplaceRefusal), nunca palpite. Fourier fora de escopo.
// Convergencia: `conditions` carrega greater(s, deslocamento) por termo
// (Re(s) acima do deslocamento exponencial/trig de cada termo).
enum class LaplaceRefusal {
  None = 0,
  InvalidInput,            // entrada nula / variavel de transformacao igual a da funcao
  OutOfTable,              // forma fora das familias da tabela (polinomio/exp/trig)
  ExpArgumentNotLinear,    // exp(arg) com arg nao afim em t
  TrigArgumentNotLinear,   // sin/cos(arg) com arg nao afim em t
  TrigPhaseUnsupported,    // sin/cos(b*t + fase) com fase nao nula
  NegativePower,           // t^n com n < 0
  NonIntegerPower,         // t^n com n nao inteiro
  PowerTooLarge,           // n acima do teto local
  DifferentiateFailed      // t^n*trig: derivacao em s nao fechou
};

/// Nome canonico (ASCII snake_case) da causa de recusa de Laplace, ou "?" fora do enum.
SYMMATH_API const char* laplace_refusal_name(LaplaceRefusal refusal);

struct LaplaceResult {
  Expression value;                       // forma fechada; nula sob ausencia nomeada
  FailureKind failure = FailureKind::NotSupported;
  LaplaceRefusal refusal = LaplaceRefusal::None;
  Assumptions conditions;                 // convergencia: greater(s, deslocamento) por termo
  bool verified_by_integral = false;      // primitiva de integrate() de exp(-s*t)*f confirmou -G(0)
  SYMMATH_API bool resolved() const { return !value.is_null() && failure == FailureKind::None; }
};

/**
 * @details Transformada de Laplace de `expression` na variavel `variable`, na variavel de transformacao `transform_variable` (padrao s).
 * @return LaplaceResult com a forma fechada da tabela quando a familia fecha; recusa tipada (NotSupported/InvalidArgument) fora dela.
 * @note Linhas: c -> c/s; t^n -> n!/s^(n+1); exp(a*t) -> 1/(s-a); sin(b*t) -> b/(s^2+b^2); cos(b*t) -> s/(s^2+b^2); deslocamento exp(a*t)*g(t) -> G(s-a); linearidade por soma/multiplicacao por constante livre de t.
 */
SYMMATH_API LaplaceResult laplace_transform(const Expression& expression, const Expression& variable,
                                            const Expression& transform_variable = symbol("s"),
                                            const Assumptions& assumptions = {});

}  // namespace symmath
