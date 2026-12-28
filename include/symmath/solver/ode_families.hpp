// Familias SIMBOLICAS de EDO — as classes do roadmap (`docs/roadmap_edo.txt` §3 "Solucoes simbolicas")
// que AINDA nao existem como face em `include/symmath/solver/ode_exact.hpp`. Triagem completa,
// fronteira medida por familia e decisoes pendentes: `docs/tests/ode_familias_simbolicas.md`.
//
// ADDITIVE-ONLY (regra da casa): nenhuma assinatura existente muda. `OdeSpec`,
// `SymbolicOdeResult`, `SymbolicIvResult`, `OdeInitialValue` e os CANAIS DE FALHA da casa
// (`FailureKind` nomeado) sao REUSADOS, nunca reinventados. Cada familia nova carrega a MESMA
// arquitetura do nucleo EDO-006: descricao estruturada da equacao + oraculo de verificacao +
// ausencia tipada. Nada aqui publica resultado sem prova; ausencia != palpite.
//
// DIVERGENCIA DELIBERADA DA API CONCEITUAL DO WOLFRAM (`DSolve[M + N·D[y,x] == 0, y[x], x]`): o
// modelo da casa continua sendo Expression simbolico tipado + struct de entrada propria por classe.
// Lambdas de `double` nao existem aqui (esse mundo e numeric/ode.hpp); esta superficie e o eixo
// EXATO, com verificacao por substituicao e canonicalizacao antes da prova de zero.
//
// CANAIS DE AUSENCIA (mesma taxonomia do nucleo, aplicada por familia):
//   InvalidArgument  ⇒ entrada fora do dominio declarado desta classe (campo obrigatorio ausente,
//                      ordem/expoente/dados fora da forma aceita);
//   NotSupported     ⇒ a FORMA pedida esta fora da familia publicada (M dx+N dy=0 nao-exata;
//                      coeficiente nao-racional na recursao de series; transformada de Laplace —
//                      facility inexistente na casa, ver OAF-005);
//   ResourceLimit    ⇒ "nao provei dentro do orcamento": a proposta existe mas o oraculo de residuo
//                      nao fechou a prova (em Bernoulli: normalizacao de Pow aninhado — medido).
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/solver/ode_exact.hpp"   // OdeSpec/SymbolicOdeResult/SymbolicIvResult reusados

namespace symmath {

// Diagnostico das familias desta superficie (irmao de `ode_class_name` do nucleo).
//
// ENUMERACAO AMPLIADA (spec do dono "familias de ODE") — APPEND-ONLY no fim do enumerador: os
// seis primeiros valores NAO mudam de ordinal nem de literal. Os nomes novos casam com a lista da
// spec preservando os identificadores existentes do repo.
enum class OdeFamily {
  Unspecified,              // deteccao automatica — NAO existe nesta superficie (ver ode_family_name)
  ExactDifferential,        // M(x,y)·dx + N(x,y)·dy = 0 — potencial F (OAF-001)
  HomogeneousFirstOrder,    // y' = F(y/x) — reducao v = y/x para separaveis (OAF-002)
  Bernoulli,                // y' + P(x)·y = Q(x)·y^n — substitucao z = y^(1−n) (OAF-003)
  PowerSeriesLocal,         // Σ p_k·y^(k) = 0, p_k ∈ Q — recursao de potencias (OAF-004)
  LaplaceInitialValue,      // IVP via transformada de Laplace (OAF-005 — ordens 1 e 2 constantes)
  // --- abaixo daqui: EXTENSAO append-only (ordinais acima intocados) — spec do dono -----------
  Separable,                // y' = f(x)·g(y) — rota NUCLEAR OdeClass::Separable/Autonomous (EDO-006.2)
  LinearFirstOrder,         // y' + p(x)y = q(x) — fator integrante (spec) ⇔ OdeClass::FirstOrderLinear
  Riccati,                  // y' = q0+q1·y+q2·y² — requer PARTICULAR verificada (rota condicional)
  Clairaut,                 // y = x·p + f(p) — família geral y=C·x+f(C) (envoltória omitida honestamente)
  Lagrange,                 // y = x·φ(p)+ψ(p) — SEM face publicada (recusa nomeada `lagrange`)
  Logistic,                 // y' = r·y·(1−y/K) — rotas Autônoma/Separável herdadas + equilibrios verificados
  LinearHigherOrder,        // ordem ≥2 linear — rotas DirectIntegrate / ConstantCoefficients (ordens 2–4)
  ConstantCoefficients,     // soma p_k·y^(k) = q(x), p_k ∈ Q — característica P(r) (EDO-006.4/.5/.6)
  VariableCoefficients,     // coeficientes variáveis GENÉRICA — fatias via SpecialODE/CauchyEuler;
                            // forma genérica permanece recusa nomeada (status `Recognized` na tabela)
  CauchyEuler               // Σ a_k·x^k·y^(k) = 0 — equação indicial via y=x^r (fatia homogênea)
};

// ===== Separações ortogonais (spec do dono item 2) =========================================
// UMA EDO pode ser simultaneamente FAMÍLIA (OdeFamily/OdeClass) + MÉTODO (abaixo) + TIPO de
// problema (mais abaixo): LinearHigherOrder + VariationOfParameters + InitialValueProblem é uma
// combinação legítima, não contraditória. Nomes da spec materializados aqui.
//
// NOTA DE COMPATIBILIDADE (colisão medida na Fase 1): `OdeMethod` JÁ EXISTE em
// include/symmath/numeric/ode.hpp (métodos NUMÉRICOS Adams/BDF/RK, mesmo namespace `symmath`).
// Um segundo `OdeMethod` no nível do namespace quebraria o build — por isso o enum dos métodos
// SIMBÓLICOS recebe o nome `OdeSolutionMethod`. Escolha conservadora documentada: renomear de
// volta para o literal da spec é barato se o dono confirmar outro nome (sub-namespace ou alias).
enum class OdeSolutionMethod {
  Unspecified,
  DirectIntegration,          // y^(n) = f(x) — primitivas sucessivas (⇔ OdeClass::DirectIntegrate)
  SeparationOfVariables,      // G(y)=F(x)+C implícita (⇔ OdeClass::Separable/Autonomous)
  IntegratingFactor,          // μ=e^{∫p} na rota linear (⇔ OdeClass::FirstOrderLinear)
  Substitution,               // Bernoulli z=y^{1−n}, homogenea v=y/x, Riccati w=1/(y−yp)
  ReductionOfOrder,           // F(y,y',y'')=0 sem y explícito — SEM face (recusa nomeada)
  VariationOfParameters,      // variação .6/.7 dentro de ConstantCoefficients (rota publicada)
  UndeterminedCoefficients,   // rota equivalente à variação na casa (mesma família provada)
  PowerSeries,                // série local formal truncada (OAF-004)
  Frobenius,                  // ponto singular regular — SEM face (follow-up registrado)
  LaplaceTransform,           // transformada AUSEENTE na casa — recusa nomeada (semantica migrada
                              //  de OdeFamily::LaplaceInitialValue conforme spec item 3)
  GreenFunction               // kernel resolvente — SEM face (recusa nomeada)
};

// Tipo do PROBLEMA (não da equação): orthogonal às famílias. BVP/Eigenvalue são DECLARADOS aqui
// para que a ausência seja parte da superfície pública — nenhuma face publicada ainda.
enum class OdeProblemType {
  Unspecified,
  InitialValueProblem,        // condições y^(order)(point)=value (ode_solve_ivp / SymbolicIvResult)
  BoundaryValueProblem,       // SEM face (ausência declarada)
  EigenvalueProblem           // SEM face (ausência declarada)
};

// ===== REGRA DE OURO DO DONO — estados distintos ==========================================
// Reconhecimento matemático NÃO é capacidade efetiva de resolução. Cada rota reporta seu status
// real; nunca se marca família como suportada só porque o classificador reconhece a forma.
enum class OdeSupportStatus {
  Unsupported,   // sem face/facility publicadas (recusa nomeada é o resultado correto)
  Recognized,    // a forma É reconhecida, mas a capacidade atual NÃO resolve (ex.: Riccati sem yp;
                 //  ResourceLimit "proposta existe, prova não fechou")
  Solvable,      // a rota pública resolve a entrada contratual da classe
  Solved,        // medição INDIVIDUAL: esta chamada específica publicou com residuo provado zero
};

/**
 * @details Devolve o literal ASCII canônico de um método de solução simbólica de EDO.
 * @param method método a nomear
 * @return literal ASCII do método; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_solution_method_name(OdeSolutionMethod method);
/**
 * @details Devolve o literal ASCII canônico de um tipo de problema de EDO.
 * @param type tipo de problema a nomear
 * @return literal ASCII do tipo; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_problem_type_name(OdeProblemType type);
/**
 * @details Devolve o literal ASCII canônico de um status de suporte de família de EDO.
 * @param status status de suporte a nomear
 * @return literal ASCII do status; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_support_status_name(OdeSupportStatus status);

/**
 * @details Reporta a capacidade declarada de uma família de EDO, medida contra o estado real das rotas publicadas e não derivada do reconhecimento da forma.
 * @param family família a consultar
 * @return status de suporte declarado para a família.
 */
SYMMATH_API OdeSupportStatus ode_family_support_status(OdeFamily family);

/**
 * @details Mede o status real de uma chamada individual derivando-o do resultado devolvido, distinguindo reconhecimento da forma de capacidade efetiva de resolução.
 * @param spec especificação da EDO resolvida
 * @param result resultado devolvido pela resolução
 * @return Solved quando há família com resíduo provado; Solvable quando há família sem prova; Recognized para forma reconhecida sem capacidade ou sem prova; Unsupported para entrada malformada.
 */
SYMMATH_API OdeSupportStatus ode_support_status(const OdeSpec& spec,
                                                const SymbolicOdeResult& result);

/**
 * @details Traduz uma classe do núcleo de EDO para a família equivalente na superfície de famílias, quando há contraparte documentada.
 * @param kind classe do núcleo a traduzir
 * @return família equivalente, ou Unspecified quando a classe não tem contraparte nessa superfície.
 */
SYMMATH_API OdeFamily ode_family_of_class(OdeClass kind);


/**
 * @details Devolve o nome ASCII estável de uma família de EDO para diagnóstico e log, com literal próprio para a ausência de detecção automática.
 * @param family família a nomear
 * @return literal ASCII da família; Unspecified não dispara detecção automática.
 */
SYMMATH_API const char* ode_family_name(OdeFamily family);

// ===== OAF-001 — EQUACAO EXATA M(x,y)·dx + N(x,y)·dy = 0 ==============================
// A condicao de exatidao ∂M/∂y = ∂N/∂x e PROVADA antes de qualquer publicacao (residuo identico a
// zero no oraculo da casa). O potencial vive em duas primitivas encadeadas:
//   F₀(x,y) = ∫M dx             (ConstantPolicy::None — nada de "+C" enterrado na arvore)
//   G(x,y)  = ∫(N − ∂F₀/∂y) dy
// e a familia publicada e a RELACAO IMPLICITA cond_equal(F₀+G, C#1), provada pelos dois lados
// (∂F/∂x ≡ M e ∂F/∂y ≡ N structuralmente apos canonicalizacao). Nao se finge explicitabilidade.
struct OdeExactSpec {
  Expression mx;             // M(x,y): coeficiente de dx
  Expression nx;             // N(x,y): coeficiente de dy
  Expression x_variable;     // variavel independente (nula => symbol("x"))
  Expression y_variable;     // dependente (nula => symbol("y"))
};

/**
 * @details Resolve uma equação diferencial exata M(x,y)·dx + N(x,y)·dy = 0 publicando o potencial F = C somente com exatidão provada e ambos os lados de F verificados.
 * @param spec coeficientes M e N e variáveis da equação exata
 * @return relação implícita verificada quando a exatidão e as verificações fecham; InvalidArgument para campo ausente, NotSupported para equação não exata e ResourceLimit quando a prova não fecha.
 */
SYMMATH_API SymbolicOdeResult ode_solve_exact_differential(const OdeExactSpec& spec);

// ===== OAF-002 — HOMOGENEA DE PRIMEIRA ORDEM y' = F(y/x) ==============================
// O chamador fornece F(v) como ARVORE EM v (forma estruturada, mesma disciplina das demais
// classes). A reducao e a canonica do catalogo: y = v·x ⇒ v + x·v' = F(v) ⇒ dv/(F(v)−v) = dx/x,
// que e exactamente a classe Separable ja landeada no nucleo — portanto a prova sao as DUAS
// primitivas do nucleo (dG/dv ≡ 1/g e dH/dx ≡ f) mais um passo LOCAL: a relacao volta a (x,y) por
// substituicao estrutural v ↦ y/x e e auditada pela derivada TOTAL
//   dR/dx + F(y/x)·dR/dy ≡ 0,
// que e a condicao "R = 0 define solucao" sem precisar de diferenciacao total no motor.
struct OdeHomogeneousSpec {
  Expression ratio_function;  // F(v): arvore na variavel auxiliar v
  Expression variable{};        // variavel independente (nula => symbol("x"))
  Expression dependent{};       // dependente (nula => symbol("y")); usada so na relacao publicada
};

/**
 * @details Resolve uma EDO homogênea de primeira ordem y' = F(y/x) pela redução v = y/x, publicando a relação implícita em (x,y) somente quando a derivada total fecha.
 * @param spec função F(v) e variáveis da equação homogênea
 * @return relação implícita verificada com domínio que viaja; ResourceLimit quando a prova não fecha; InvalidArgument quando F(v) está ausente ou contaminada com x ou y.
 */
SYMMATH_API SymbolicOdeResult ode_solve_homogeneous(const OdeHomogeneousSpec& spec);

// ===== OAF-003 — BERNOULLI y' + P(x)·y = Q(x)·y^n =====================================
// Substituicao do catalogo: z = y^(1−n) transforma a equacao em
//   z' + (1−n)·P·z = (1−n)·Q,
// que e FirstOrderLinear e por isso entra pela face JA VERIFICADA do nucleo (prova herdada, nao
// repetida). Dois regimes honestos e distintos:
//   n = 0 ou n = 1  ⇒ a equacao É linear (y'+Py=Q, respectivamente y'+(P−Q)y=0): a familia do
//                     nucleo e publicada com `residual_verified = true` por IDENTIDADE DE FORMA — o
//                     residuo foi provado sobre a mesma equacao, nao sobre uma traducao;
//   n geral         ⇒ y = Z(x)^(1/(1−n)) e construida e o residuo e tentado DIRETAMENTE pela
//                     substituicao explicita (canonicalizacao + expand). Fechou ⇒ publica com prova;
//                     NAO fechou ⇒ ResourceLimit: a reducao e matematicamente valida, mas a prova
//                     nao fecha hoje por normalizacao de Pow aninhado do motor (medido em seis
//                     instancias — ver docs/tests/ode_familias_simbolicas.md §BERNOULLI). Aqui a
//                     ausencia e a resposta certa: sem prova, nada e publicado.
struct OdeBernoulliSpec {
  Expression px;          // P(x)
  Expression qx;          // Q(x)
  Expression exponent;    // n: precisa ser RACIONAL para publicacao (senao NotSupported)
  Expression variable;    // nula => symbol("x")
  Expression dependent;   // nula => symbol("y")
};

/**
 * @details Resolve uma EDO de Bernoulli y' + P(x)·y = Q(x)·y^n, delegando os casos lineares n = 0 ou n = 1 ao núcleo e verificando diretamente a substituição z = y^(1−n) nos casos gerais.
 * @param spec coeficientes P e Q, expoente n e variáveis
 * @return família verificada quando a prova fecha; ResourceLimit quando a redução é válida mas o resíduo não fecha; NotSupported para expoente não racional.
 */
SYMMATH_API SymbolicOdeResult ode_solve_bernoulli(const OdeBernoulliSpec& spec);

// ===== OAF-004 — SOLUCAO POR SERIES DE POTENCIAS LOCAIS ==============================
// Classe declarada (estrita e mensuravel): Σ_{k=0..m} p_k·y^(k) = 0 com TODOS p_k ∈ Q e p_m ≠ 0,
// expandida em torno de um ponto ORDINARIO racional x₀. Os dados iniciais sao os m valores
// y^(j)(x₀), j = 0..m−1, fornecidos pelo chamador (atomos simbolicos ou racionais exatos).
// A recorrencia e a propria EDO avaliada em x₀:
//   y^(k)(x₀) = −(Σ_{j<m} p_j·y^(j)(x₀)) / p_m ,   k ≥ m,
// e o corpo publicado e a soma Σ_{k<N} y^(k)(x₀)/k!·(x−x₀)^k — truncamento VISIVEL: `truncated_at`
// diz ate que grau o polinomio vai (limite exclusivo, mesma semantica do O(x)^n da casa) e
// `recurrence_verified` e verdade somente quando cada valor derivado com k >= m foi
// INDEPENDENTEMENTE conferido diferenciando o corpo publicado k vezes e avaliando em x₀.
struct OdePowerSeriesSpec {
  std::vector<Expression> coefficients;   // p_0..p_m multiplicando y^(k); todos RACIONAIS
  Expression variable;                    // nula => symbol("x")
  Expression expansion_point;             // ponto ordinal x₀ racional (nula => number(0))
  long long terms = 6;                    // quantos termos publicar (teto declarado abaixo)
  std::vector<Expression> initial_data;   // y^(j)(x₀) para j = 0..m−1 (EXATAMENTE m entradas)
};

struct SymbolicSeriesSolution {
  Expression series;                       // corpo polinomial truncado (null sob ausencia)
  long long order = 0;                     // ordem da EDO (grau do maior termo)
  long long terms = 0;                     // termos efetivamente publicados
  long long truncated_at = 0;              // primeiro expoente OMITIDO (limite exclusivo)
  std::vector<Expression> derivative_values;   // y^(k)(x₀) usados na construcao, k = 0..terms−1
  bool recurrence_verified = false;        // true ⇔ >=1 derivada >= ordem foi re-conferida E todas o foram; terms <= ordem é vazio por construção (nenhuma derivada >= ordem a re-conferir) => false com failure=None, nunca um `true` vácuo
  Assumptions conditions;                  // dominios que viajam (hoje: apenas o proprio corpo)
  FailureKind failure = FailureKind::None;
};

// Teto declarado de termos por chamada: acima disso o trabalho de diferenciacao cresce de forma
// quadratica e a recusa e nomeada em vez de travar (precedente de tetos locais da casa).
inline constexpr long long kOdePowerSeriesMaxTerms = 32;

/**
 * @details Resolve uma EDO linear de coeficientes racionais constantes por série de potências locais em torno de um ponto ordinário racional, publicando o polinômio truncado com o grau omitido visível.
 * @param spec coeficientes, ponto de expansão, número de termos e dados iniciais de derivadas
 * @return série truncada com valores de derivadas usados e flag de verificação por recorrência; InvalidArgument para entrada malformada e NotSupported para coeficiente não racional, líder nulo ou ponto não racional.
 */
SYMMATH_API SymbolicSeriesSolution ode_solve_power_series(const OdePowerSeriesSpec& spec);

/**
 * @details Resolve um IVP linear de coeficientes constantes por ordem 1 ou 2 pela transformada de Laplace. Ordem 1: y' + a·y = f(x), y(0)=y0 (a, y0 racionais; f na tabela de `laplace_transform`). Ordem 2: a2·y'' + a1·y' + a0·y = f(x), y(0)=y0, y'(0)=y1 (a0, a1, a2, y0, y1 racionais; `spec.kind` ConstantCoefficients com `coeffs` = {a0, a1, a2} e `qx` = f, nulo para forçante zero), via L{y''} = s^2·Y(s) − s·y0 − y1. Em ambas: transforma ambos os lados, inverte Y(s) por frações parciais exatas e verifica por diferenciação + condições iniciais; sem prova, nada é publicado.
 * @param spec especificação estruturada da EDO (FirstOrderLinear com px/qx, ou ConstantCoefficients de ordem 2 com coeffs/qx)
 * @param conditions ordem 1: exatamente uma condição y(0) = y0; ordem 2: exatamente y(0) = y0 e y'(0) = y1
 * @return solução determinada quando a inversão e a verificação fecham; InvalidArgument para entrada malformada, NotSupported para forma fora da fatia (ordem ≥ 3, coeficiente não-constante/não-racional, condição fora de x=0 ou não-racional, forçante fora da tabela de Laplace) e ResourceLimit quando a prova não fecha.
 * @note Nunca devolve valor não provado.
 */
SYMMATH_API SymbolicIvResult ode_solve_ivp_laplace(const OdeSpec& spec,
                                                   const std::vector<OdeInitialValue>& conditions);

// ===== ODO-LOGISTIC — LOGISTICA y' = r·y·(1−y/K) =====================================
// Prioridade P1 da enumeracao ampliada. A equacao e AUTONOMA e SEPARAVEL: a rota herda as provas
// do nucleo (Autonomous ⇒ Separable com fator-x unitario, EDO-006.2). O valor próprio da face sao
// TRES-acrescentos honestos sobre a rota genérica:
//   (1) FORMA CANONICA explicita y = K/(1+C·e^(−r·x)) publicada SOMENTE quando a substituicao
//       direta fecha o residuo no oraculo da casa (d/dx[F(x)] − r·F(x)·(1−F(x)/K) ≡ 0 em x);
//       sem prova, a relacao implicita verificada do nucleo é entregue intacta (ausencia ≠ palpite);
//   (2) EQUILIBRIOS perdidos pela divisao por y·(K−y) — y=0 e y=K — publicados em `singular`
//       APENAS apos verificacao por substituicao direta (precedente [OAD-102]; nunca verificável
//       ⇒ OMITIDO, jamais publicado não-verificado). y=K costuma ja viver na família geral;
//       y=0 só é limite — fica em `singular` sempre que provável.
//   (3) CONDIÇÃO de domínio Nonzero(K): a forma canônica divide por K.
// Ausencias: rate/carrying_capacity ausentes ou K≡0 ⇒ InvalidArgument (família indefinida);
// primitivas impossíveis ⇒ espelham o failure do oráculo do nucleo.
struct OdeLogisticSpec {
  Expression rate;              // r (constante em x; racional ou simbólico)
  Expression carrying_capacity; // K ≠ 0 (racional ou simbólico; K≡0 ⇒ InvalidArgument)
  Expression variable;          // variavel independente (nula => symbol("x"))
  Expression dependent;         // dependente (nula => symbol("y"))
};

/**
 * @details Resolve a EDO logística y' = r·y·(1 − y/K) publicando a forma canônica explícita somente com resíduo provado, e os equilíbrios perdidos pela divisão apenas após verificação por substituição.
 * @param spec taxa r, capacidade K e variáveis
 * @return família verificada, com equilíbrios verificados em singular quando aplicável; InvalidArgument quando r ou K estão ausentes ou K é identicamente zero.
 */
SYMMATH_API SymbolicOdeResult ode_solve_logistic(const OdeLogisticSpec& spec);

}  // namespace symmath