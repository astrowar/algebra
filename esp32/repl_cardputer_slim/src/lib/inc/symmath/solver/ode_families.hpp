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
  LaplaceInitialValue,      // IVP via transformada de Laplace (OAF-005 — facility AUSENTE)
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

SYMMATH_API const char* ode_solution_method_name(OdeSolutionMethod method);
SYMMATH_API const char* ode_problem_type_name(OdeProblemType type);
SYMMATH_API const char* ode_support_status_name(OdeSupportStatus status);

// Capacidade DECLARADA por família (tabela estática medida contra o estado real das rotas —
// nunca derivada de reconhecimento). Evolui junto com a implementação: quando uma família ganha
// rota publicada, o valor dela aqui sobe (e o pin correspondente acompanha, documentado).
SYMMATH_API OdeSupportStatus ode_family_support_status(OdeFamily family);

// Medição INDIVIDUAL de uma chamada: deriva o status real a partir do resultado devolvido.
//   failure==None + familia publicada  ⇒ residual_verified ? Solved : Solvable
//   ResourceLimit                      ⇒ Recognized ("nao provei dentro do orcamento")
//   NotSupported                       ⇒ Recognized se a classe pedida tem forma reconhecida
//                                        (capacidade ausente nesta chamada — ex.: Riccati sem yp)
//   InvalidArgument                    ⇒ Unsupported (entrada malformada: nem a forma foi aceita)
// Exemplo-canônico da regra de ouro: Riccati SEM particular ⇒ Recognized + canal NotSupported.
SYMMATH_API OdeSupportStatus ode_support_status(const OdeSpec& spec,
                                                const SymbolicOdeResult& result);

// EQUIVALÊNCIAS documentadas entre os dois enumeradores (migração da spec sem quebrar API):
//   LinearFirstOrder ⇔ OdeClass::FirstOrderLinear · Separable ⇔ OdeClass::Separable
//   (e OdeClass::Autonomous roteia por Separable com fator-x unitário) · ConstantCoefficients /
//   CauchyEuler / Riccati / Clairaut / Lagrange mantêm o MESMO nome nas duas superfícies.
// Famílias sem contraparte em OdeClass (ExactDifferential, HomogeneousFirstOrder, Bernoulli,
// Logistic, PowerSeriesLocal, LaplaceInitialValue, VariableCoefficients, LinearHigherOrder) têm
// face própria ou rotas internas — mapeiam para Unspecified aqui (ausência declarada, não chute).
SYMMATH_API OdeFamily ode_family_of_class(OdeClass kind);


// Nome ASCII estavel da familia (diagnostico/log). `Unspecified` devolve literal proprio: nesta
// superficie NAO ha deteccao automatica — cada face pede sua forma explicitamente em vez de
// adivinhar a classe (ausencia declarada > chute de dispatch).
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

// Contrato: publica F = C SOMENTE com exatidao provada e ambos os lados de F verificados.
// Ausencia: campo ausente ⇒ InvalidArgument; NAO-exata ⇒ NotSupported (fator integrante esta fora
// do escopo declarado — follow-up registrado, nunca improvisado); primitiva que o oraculo nao fecha
// ⇒ espelha o failure do integrador; prova que nao fecha ⇒ ResourceLimit.
// Exemplo: (2x+y)·dx + (x−2y)·dy = 0 ⇒ x² + x·y − y² = C#1 (residuo provado nos dois lados).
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
  Expression variable;        // variavel independente (nula => symbol("x"))
  Expression dependent;       // dependente (nula => symbol("y")); usada so na relacao publicada
};

// Contract: publica a relacao implicita em (x,y) com residual_verified=true somente quando a
// derivada total fecha; caso contrario ausencia ResourceLimit ("nao provei"). Dominio que VIAJA:
// x ≠ 0 (a separacao divide por x) e F(v) − v ≠ 0 no ramo escolhido. Solucoes perdidas pela divisao
// (raizes racionais v₀ de F(v) − v = 0 ⇒ y = v₀·x) entram em `singular` APENAS quando cada uma e
// verificada por SUBSTITUIÇÃO DIRETA na EDO original: d/dx(y_candidate) − F(y_candidate/x) tem de
// canonicalizar a zero ([OAD-102]; o teste antigo de derivada total sobre R(x,y)=0 só aceitaria
// tautologias para retas). Never verifiable today => OMITTED, never published unverified
// (honest absence; precedent: DSolve prefers omission over false claims). A linha perdida é sempre
// y = v₀·x — dependente vezes a INDEPENDENTE; jamais "y = v₀·y".
// Ausencia: F(v) ausente ou contaminada com x/y ⇒ InvalidArgument; primitiva impossivel ⇒ espelho
// do oraculo; raiz irracional de F(v)−v fica de fora (mesmo gap declarado do nucleo EDO-006.2).
// Exemplo: F(v) = 1 + v  (y' = 1 + y/x) ⇒ y/x − log(x) = C#1.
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

// Exemplo (regime delegado): y' + y = y (n=1) cai em y' + 0·y = 0 e publica a familia do nucleo.
// Exemplo (regime geral): y' + y = x·y² tem z resolvido COM prova, mas o residuo de y = 1/z nao
// fecha no oraculo atual ⇒ saida e ausencia ResourceLimit, registrada como follow-up OAF-003b.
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
  bool recurrence_verified = false;        // true ⇔ toda derivada >= ordem foi re-conferida
  Assumptions conditions;                  // dominios que viajam (hoje: apenas o proprio corpo)
  FailureKind failure = FailureKind::None;
};

// Teto declarado de termos por chamada: acima disso o trabalho de diferenciacao cresce de forma
// quadratica e a recusa e nomeada em vez de travar (precedente de tetos locais da casa).
inline constexpr long long kOdePowerSeriesMaxTerms = 32;

// Ausencia: coefficients vazio/menor que 2 ⇒ InvalidArgument; coeficiente nao-racional ou lider
// nulo ⇒ NotSupported (fora da classe declarada); point nao-racional ⇒ NotSupported; terms fora
// de [1, kOdePowerSeriesMaxTerms] ⇒ InvalidArgument; initial_data com tamanho ≠ ordem ⇒
// InvalidArgument (dados insuficientes nao sao inventados).
// Exemplo: y'' + y = 0 com y(0)=A, y'(0)=B ⇒ A − B·x − A·x²/2! + B·x³/3! + … (recorrencia provada).
SYMMATH_API SymbolicSeriesSolution ode_solve_power_series(const OdePowerSeriesSpec& spec);

// ===== OAF-005 — IVP VIA TRANSFORMADA DE LAPLACE (face DECLARADA, facility AUSENTE) ====
// O caminho de `docs/catalog_edos_classicas.md` §2.2 e `docs/roadmap_edo.txt` §3 pede a rota de
// Laplace para problemas de valor inicial. MEDIDO NA TRIAGEM: a casa NAO possui transformada de
// Laplace — grep por "laplace" em include/ e src/ nao acha nenhuma facility (a unica ocorrencia e
// o comentario do determinante por cofatores em ode_exact.cpp). Esta face existe para tornar essa
// lacuna PARTE DA SUPERFICIE PUBLICA, com recusa nomeada — em vez de simular a rota e devolver um
// valor nao provado. A validacao de forma acontece ANTES da recusa, entao os dois canais sao
// distinguiveis: entrada malformada ⇒ InvalidArgument; forma valida ⇒ NotSupported (capacidade
// ausente), nunca InvalidArgument disfarcado. Follow-up registrado no doc da suite.
// Assinatura paralela a do nucleo (mesma equacao estruturada, mesmas condicoes).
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

SYMMATH_API SymbolicOdeResult ode_solve_logistic(const OdeLogisticSpec& spec);

}  // namespace symmath