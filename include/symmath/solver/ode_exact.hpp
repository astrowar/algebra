// Resolucao SIMBOLICA de EDOs — analogo restrito do DSolve (EDO-006).
//
// Divergencia deliberada da API conceitual do Wolfram (`DSolve[eq, y[x], x]` com lambdas): o
// modelo da casa e Expression simbolico tipado + FailureKind + ausencia estruturada. Em vez de
// uma equacao-opaca pasada por parser, cada CLASSE de EDO tem uma forma estruturada propria em
// OdeSpec; a dispatch automatica cobre apenas as formas inequivocas. Lambdas de `double` nao
// existem aqui (esse mundo eh numeric/ode.hpp); esta superficie e o eixo EXATO.
//
// ARQUITETURA DE VERIFICACAO (contrato central): toda familia publicada passou pelo oraculo de
// substituicao — a familia e diferenciada e o residuo da EDO original eh canonicamente ZERO
// (full_simplify + igualdade estrutural). Sem prova de residuo zero nao ha publicacao: a saida
// vira ausencia tipada (FailureKind::ResourceLimit = "nao provei dentro do orcamento").
//
// STATUS: SolveStatus::Complete so quando a cobertura da família vem de contagem construtiva
// (lição SOLV-002). O default conservador e Generic: vale no espaco generico de parametros.
// Condicoes de dominio (x!=0, ramos) solucoes singulares perdidas por divisao VIAJAM aqui.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/core/proof_origin.hpp"   // [SPRINT-2/F1] ProofOrigin append-only
#include "symmath/solver/solve.hpp"   // SolveStatus reusado: mesma taxonomia de completude

namespace symmath {

enum class OdeClass {
  Unspecified,            // deteccao automatica entre as formas suportadas
  DirectIntegrate,        // y^(n) = f(x)  — n primitivas sucessivas          (EDO-006.1)
  Separable,              // y' = f(x)·g(y)                                   (EDO-006.2)
  FirstOrderLinear,       // y' + p(x)·y = q(x) — fator integrante            (EDO-006.3)
  ConstantCoefficients,   // soma p_k·y^(k) = q(x), p_k ∈ Q                   (EDO-006.4/.5/.6)
  SpecialODE,             // Σ c_k(x)·y^(k) = 0 casada com função especial DEFINIDA por EDO (EDO-008):
                          //   coeffs[] passa a ser função c_k(x) (Expression arbitrário, não R);
                          //   `parameter` carrega a ordem da família (ex.: ν de Bessel); homogênea.
                          //
                          // FAMÍLIAS-ALVO DO CATÁLOGO (EDO-010 — ver docs/odo_familias.md):
  CauchyEuler,            // Σ a_k·x^k·y^(k) = 0, a_k ∈ Q — equação INDICIAL via y=x^r (EDO-010)
  Clairaut,               // y = x·p + f(p), p=y' — família geral y=C·x+f(C#1) (EDO-010)
  Riccati,                // y' = q0+q1·y+q2·y² COM solução particular verificada (EDO-010)
  Autonomous,             // y' = g(y) — Separable com fator-x unitário (EDO-010)
  Lagrange,               // y = x·φ(p)+ψ(p) — paramétrica: SEM face publicada ainda (recusa nomeada)
  OrderReduction,         // F(y,y',y'')=0 sem y explícita — redução p(y): SEM face (recusa nomeada)
  GreenFunction,          // kernel resolvente/Delta: SEM face publicada ainda (recusa nomeada)
  // quântico-1d (ordem do dono) — ADITIVO no fim do enumerador (valores existentes não mudam):
  ParametricCoefficients, // y''+c·y=0 homogênea de segunda ordem com c SIMBÓLICO constante em x
                          // (parâmetro livre, ex. k², sin(k), 2k+1): raízes da característica em
                          // forma paramétrica; família canônica cos/sin ou exponencial conforme a
                          // forma de c; condição nonzero(...) append-only viaja com o resultado.
  HermiteEigenfunction,   // y''+(2n+1−x²)·y=0 com n∈ℕ₀ pequeno: publica o MEMBRO AUTOVALORADO
                          // H_n(x)·e^(−x²/2) via recorrência de Hermite (aritmética exacta).
                          // NÃO é o espaço-solução completo: é a subfamília quantizada,
                          // rotulada pela classe (ausência da segunda solução nunca fingida).
  // --- append-only: detecção automática de primeira ordem a partir de equação ---
  Bernoulli,              // y' + P(x)·y = Q(x)·y^n (px/qx + bernoulli_exponent) — OAF-003
  HomogeneousFirstOrder,  // y' = F(y/x) (homogeneous_ratio = F em v) — OAF-002
  ExactDifferential       // M(x,y)·dx + N(x,y)·dy = 0 (exact_mx/exact_nx) — OAF-001
};

/**
 * @details Devolve o literal ASCII canônico de uma classe de EDO.
 * @param kind classe a nomear
 * @return literal ASCII da classe; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_class_name(OdeClass kind);

// Descricao ESTRUTURADA da EDO. Campos inexistentes na classe pedida sao ignorados; campos
// obrigatorios ausentes viram failure=InvalidArgument (ausencia tipada, nunca lancamento).
// `variable` nulo significa "x"; `unknown` nulo significa "y" (apenas para Separable).
struct OdeSpec {
  OdeClass kind = OdeClass::Unspecified;
  long long order = 1;             // ordem da derivada mais alta (DirectIntegrate)
  Expression fx;                   // f(x): rhs de DirectIntegrate; fator-x de Separable
  Expression gy;                   // g(y): fator-y de Separable
  Expression px;                   // p(x): coeficiente de y em FirstOrderLinear
  Expression qx;                   // q(x): forcante (FirstOrderLinear / ConstantCoefficients)
  std::vector<Expression> coeffs;  // p_0..p_n multiplicando y^(k): Racionais (ConstantCoefficients)
                                   // ou funções c_k(x) (SpecialODE — EDO-008)
  Expression variable;             // variavel independente (nula => symbol("x"))
  Expression unknown;              // simbolo dependente (nulo => symbol("y"))
  Expression parameter;            // EDO-008 (SpecialODE): parâmetro da família (ordem ν de Bessel).
                                   // Ignorado pelas demais classes; obrigatório em SpecialODE.
  Expression particular;           // EDO-010 (Riccati): solução PARTICULAR yp(x) da própria Riccati,
                                   // verificada por substituição ANTES de reduzir z=y−yp, w=1/z para
                                   // FirstOrderLinear (ausência honesta se o resíduo não fechar).
                                   // Ignorado pelas demais classes.
  // --- append-only: campos das famílias de primeira ordem detectadas por equação ---
  Expression bernoulli_exponent;   // Bernoulli: expoente n (racional) de Q(x)·y^n; px/qx carregam P/Q.
  Expression homogeneous_ratio;    // HomogeneousFirstOrder: F(v) com v = y/x (árvore em v).
  Expression exact_mx;             // ExactDifferential: M(x,y), coeficiente de dx.
  Expression exact_nx;             // ExactDifferential: N(x,y), coeficiente de dy.
  // --- append-only: base deslocada de Cauchy-Euler ---
  Expression euler_base;           // CauchyEuler deslocado: base U = α·variable + β
                                   // (α,β racionais, α ≠ 0); nula ⇒ base é a própria
                                   // variável (Euler clássico). coeffs/qx seguem
                                   // normalizados pela razão a_k = p_k/p_n · U^(n−k)
                                   // (a_n ≡ 1); qx é polinômio na variável.
};

// ===== Classificação por EQUAÇÃO (P0/ode — migrada do adaptador) ==============================
// `classify_ode_equation(eq, dependent, variable)` é a detecção AUTOMÁTICA da lib: recebe a
// equação já montada como soma (o adaptador monta eq = lhs + (-1)*rhs a partir de `lhs==rhs`)
// e devolve um `OdeSpec` PRONTO para `ode_solve_exact` — sem chute de classe: fora das formas
// reconhecidas `ok` é false e `reason` é tipado. Além das formas lineares (direct/constcoef/
// Cauchy-Euler/Hermite/Airy/SpecialODE/paramétrico/FirstOrderLinear), a detecção de primeira
// ordem cobre separável, homogênea y'=F(y/x), Bernoulli y'+P·y=Q·y^n e exata M·dx+N·dy=0
// (exatidão provada por derivação antes de rotular), com os dados extras no `OdeSpec`
// append-only (bernoulli_exponent/homogeneous_ratio/exact_mx/exact_nx). Laplace segue sem
// facility (recusa nomeada no adaptador).
//
// Convenções absorvidas pela lib (antes free_side_of/deq_nonzero_or_null no adaptador): o
// `spec` já carrega o lado livre NEGADO (eq = parte-com-dependente + free_part = 0, logo
// fx/qx = -free_part) e, nas classes homogêneas (constcoef/Euler/Hermite/Special/paramétrico),
// um qx nulo-de-fato vira AUSÊNCIA (Expression nula, nunca number(0)). FirstOrderLinear NÃO faz
// essa conversão: qx segue negado mesmo quando zero. `cond_nonzero` (não-nulo só na rota direct
// com líder simbólico constante-em-x provado por derivação) viaja separado do spec porque
// OdeSpec não tem canal para ele: o chamador injeta `nonzero(cond_nonzero)` nas condições.
// Em recusa (`ok==false`) `spec` não é significativo (só `spec.variable` é preenchido).
enum class OdeClassificationReason {
  Direct,                              // "direct"
  ConstantCoefficients,                // "constcoef"
  CauchyEuler,                         // "cauchy-euler"
  HermiteEigenfunction,                // "hermite-eigenfunction"
  SpecialODE,                          // "special-ode" (Airy ±x)
  AiryParametric,                      // "airy-parametric" (P ≡ K·x, K constante-em-x)
  ParametricCoefficients,              // "parametric-coefficients"
  FirstOrderLinear,                    // "linear"
  Separable,                           // "separable" (detecção de primeira ordem)
  HomogeneousFirstOrder,               // "homogeneous" (y' = F(y/x))
  Bernoulli,                           // "bernoulli" (y' + P·y = Q·y^n)
  ExactDifferential,                   // "exact" (M·dx + N·dy = 0, exatidão provada)
  NonconstantFactorUnderDerivative,    // "nonconstant_factor_under_derivative"
  NoDerivativeTerms,                   // "no_derivative_terms"
  NonlinearDependentTerm,              // "nonlinear_dependent_term"
  OrderOrTermUnsupported,              // "order_or_term_unsupported"
  CoefficientUnsupportedForm           // "coefficient_unsupported_form"
};

/**
 * @details Devolve o literal ASCII canônico de um motivo de classificação de EDO por equação.
 * @param reason motivo a nomear
 * @return literal ASCII do motivo; "?" para valor fora da tabela.
 */
SYMMATH_API const char* ode_classification_reason_name(OdeClassificationReason reason);

struct OdeClassificationResult {
  bool ok = false;
  OdeClassificationReason reason = OdeClassificationReason::NoDerivativeTerms;
  OdeSpec spec;            // pronto para ode_solve_exact quando ok==true
  Expression cond_nonzero; // nulo salvo na rota direct com líder simbólico (ver acima)
};

/**
 * @details Detecta automaticamente a classe de uma EDO a partir de sua equação, devolvendo uma especificação pronta para resolução exata.
 * @param eq equação montada como soma lhs + (-rhs)
 * @param dependent função dependente da equação
 * @param variable variável independente
 * @return classificação com especificação quando a forma é reconhecida; em recusa, ok falso com motivo tipado e somente a variável preenchida.
 */
SYMMATH_API OdeClassificationResult classify_ode_equation(const Expression& eq,
                                                          const Expression& dependent,
                                                          const Expression& variable);

// S-06 — decisão de classificação como VALOR, sem flag `ok` armazenada:
// `accepted()` é derivado de spec.kind (todo detector que aceita põe um
// kind concreto; recusa deixa Unspecified), logo `ok` e `reason` não podem
// divergir. Face ADITIVA sobre classify_ode_equation: mesma ordem de
// detectores, mesma spec; a face legada (OdeClassificationResult) permanece.
struct ClassificationDecision {
  OdeClassificationReason reason = OdeClassificationReason::NoDerivativeTerms;
  OdeSpec spec;            // pronto para ode_solve_exact quando accepted()
  Expression cond_nonzero; // nulo salvo na rota direct com líder simbólico
  bool accepted() const { return spec.kind != OdeClass::Unspecified; }
};

/**
 * @details Detecta automaticamente a classe de uma EDO a partir de sua equação, devolvendo a decisão como valor (aceitação derivada de spec.kind).
 * @param eq equação montada como soma lhs + (-rhs)
 * @param dependent função dependente da equação
 * @param variable variável independente
 * @return decisão com especificação quando a forma é reconhecida; em recusa, accepted() falso com motivo tipado.
 */
SYMMATH_API ClassificationDecision classify_ode_equation_decision(
    const Expression& eq, const Expression& dependent, const Expression& variable);

// Resultado da family-general. Quando `implicit_form` é true, `family` é cond_equal(G_y, F_x+C):
// relacao implicita declarada como tal, sem fingir explicitabilidade (ex.: y'=-x/y).
struct SymbolicOdeResult {
  Expression family;                    // y(x) = family(x, C#1, ...) ou a equacao implicita
  bool implicit_form = false;           // family é cond_equal(...), não atribuição direta
  std::vector<Identifier> constants;    // constantes arbitrárias na ordem de aparecimento
  std::vector<Expression> singular;     // soluções extras perdidas por divisão (nunca silenciosas)
  SolveStatus status = SolveStatus::Unknown;
  Assumptions conditions;               // domínio onde a família vale (viaja com o resultado)
  FailureKind failure = FailureKind::None;
  bool residual_verified = false;       // true ⇔ substituição exata deu identicamente zero
  ProofOrigin origin = ProofOrigin::Unverified;   // [SPRINT-2/F1] append-only; resíduo exato fecha VerificationBySubstitution (pecinha citada pela missão F1)
};

// Condição inicial: y^(order)(point) = value (pontos/valores qualquer Expression; o sistema
// linear resultante só fecha com coeficientes racionais — fora disso, ausência tipada).
struct OdeInitialValue {
  long long order = 0;
  Expression point;
  Expression value;
};

// Resultado do IVP sobre a família geral verificada. CANAIS DISTINTOS DE AUSÊNCIA:
//   inconsistent    ⇒ sistema PROVADAMENTE sem solução (fato matemático, não silêncio);
//   !determined     ⇒ busca parcial (ex.: sub-determinado — `general` é preservado íntegro);
//   failure ≠ None  ⇒ recusa estruturada (entrada inválida / prova não fechou).
struct SymbolicIvResult {
  Expression solution;              // família com constantes resolvidas; null quando não única
  Expression general;               // família geral verificada herdada (contexto/parcial)
  bool determined = false;          // solução única EXATA (sistema consistente + núcleo vazio)
  bool inconsistent = false;        // sem solução — determinado por linear_solve, nunca chutado
  Assumptions conditions;           // domínio da família geral viaja com o resultado
  FailureKind failure = FailureKind::None;
};

// ===== fix_constants: fixação POST-HOC das constantes de uma família já calculada =====
// `fix_constants(general_solution, variable, conditions)` é a contraparte fora do
// `ode_solve_ivp` para o fluxo do REPL `dsolve(eq, y)` seguido de `fix(_, x0, y0, ...)`: recebe a
// FAMÍLIA GERAL já publicada (sem re-resolver a EDO) e fixa suas constantes arbitrárias pelas
// condições iniciais, avaliando a família e suas derivadas em cada ponto (ordem = índice da
// derivada) e resolvendo o sistema linear EXATO em Q obtido. Aceita as constantes nas duas
// grafias da casa: `C#k` (Symbol gerado por `ode_solve_exact`) e `C<k>` (Symbol de usuário na
// apresentação do REPL e nó `constant("C<k>")`), indistintamente.
//
// Veredicto APPEND-ONLY (`FixConstantsVerdict`, valores novos só no fim):
//   Determined     ⇒ sistema consistente com núcleo vazio: `solution` é a família fixada;
//   Inconsistent   ⇒ sistema PROVADAMENTE sem solução (linha 0 = não-zero na RREF exata);
//   Underdetermined ⇒ núcleo não-vazio: `solution` é null e `general` é preservado ÍNTEGRO
//                     (disciplina de `ode_solve_ivp`: não-único nunca vira chute);
//                     `remaining_constants` lista as constantes fora do conjunto-pivô.
// `verdict` só é significativo quando `failure == FailureKind::None`. Em recusa,
// `refusal` (append-only, `FixConstantsRefusal`) nomeia a causa; `reason` é a
// projeção literal dela via `fix_constants_refusal_name()`: "nonlinear_constant"
// (dependência não-linear num constante, ex. C1^2 ou C1*C2 — nunca um palpite),
// "zero_pow_zero" (DEC-13: 0^0 nunca é dobrado), "derivative_absent" /
// "evaluation_absent" (derivação/avaliação não fechou), "condition_contains_constant",
// "condition_undecided", "non_rational_coefficient" (coeficiente fora de Q no
// sistema avaliado) ou "substitution_absent".

// ===== EDO-008 — funções especiais DEFINIDAS pela própria EDO ======================
// Uma função especial aqui NÃO tem corpo elementar: ela É "a solução da EDO canônica com
// certo comportamento em 0". O registro é DADO CONSTANTE (descritor por família: regra de
// derivada + recorrência de ordem + domínio); o termo Z(ν,x) é um Fn custom de arity 2
// ([ordem, argumento]) — a MESMA construção de abstract_function/custom_function, agora COM
// propriedades. Sem o descritor o verificador de resíduo não audita nada simbolicamente:
// a regra de derivada é o campo que faz a prova fechar.
// quântico-1d (ITEM-2a) — ADITIVO no fim do enumerador: funções AIRY definidas pela EDO y''=x·y
// (Ai) e a parceira linearmente independente Bi. Aridade 1 (sem ordem): construídas por
// airy_function(), NUNCA por special_function().
// [L-QUANTICO, fatia contida] — append-only no fim: PARABÓLICAS CILÍNDRICAS D_ν (Weber),
// aridade 2 (ordem ν, argumento z) via special_function(), NUNCA via airy_function().
// Convenção fixada (DLMF, argumento real): D_ν satisfaz y''+(ν+½−z²/4)y=0, com âncoras
// elementares D_0(z)=e^(−z²/4), D_1(z)=z·e^(−z²/4) e recorrência D_{ν+1}=z·D_ν−ν·D_{ν−1}.
// Regra de derivação publicada por special_derivative, na janela própria {D_ν, D_{ν+1}}:
//   D'_ν(z) = (z/2)·D_ν(z) − D_{ν+1}(z)     [equivalente a ν·D_{ν−1}(z) − (z/2)·D_ν(z)]
// Fábrica + regra de derivação, mais a camada de casamento/verificação de
// match_parabolic_cylindrical_ode / verify_parabolic_cylindrical_equation
// (ver abaixo). Publicação em ode_solve_exact (SpecialODE) para ν inteiro ≥ 0
// concreto: C₁·D_ν(x) + C₂·D_{−ν−1}(I·x) — D_{−ν−1} com argumento I·x é a
// segunda solução (D_{−ν−1}(x) sozinha satisfaz a EDO com −ν−1/2, não ν+1/2);
// cada termo é provado por resíduo zero na EDO original antes de publicar.
// Na forma padrão (B = 1/4) ν também pode ser um SÍMBOLO LIVRE: a mesma
// família é publicada mantendo ν simbólico, provando cada termo pela
// recorrência/regra de derivação em alpha simbólico. ν não-racional
// não-simbólico (ex. sqrt(2)) e ν negativo decidível seguem recusa nomeada.
// Avaliação numérica: parabolic_cylindrical_value (recorrência, |x| ≤ 10).
enum class SpecialFunction { None, BesselJ, BesselY, ModifiedBesselI, ModifiedBesselK,
                            AiryAi, AiryBi, ParabolicCylindrical };

/**
 * @details Devolve o literal ASCII canônico de uma família de função especial.
 * @param kind família a nomear
 * @return literal ASCII da família; "?" para valor fora da tabela.
 */
SYMMATH_API const char* special_function_name(SpecialFunction kind);

/**
 * @details Constrói o termo Z(ν, x) de uma função especial definida por EDO, como nó de função custom com ordem e argumento.
 * @param kind família da função especial
 * @param order ordem da família
 * @param argument argumento da função
 * @return expressão do termo Z(ν, x).
 */
SYMMATH_API Expression special_function(SpecialFunction kind, const Expression& order,
                                        const Expression& argument);

/**
 * @details Constrói uma função de Airy de aridade um, Ai ou Bi, como nó custom de sua EDO canônica.
 * @param kind Ai ou Bi
 * @param argument argumento da função
 * @return expressão da função de Airy; expressão nula para qualquer outra família.
 * @note Sem face de avaliação numérica: nenhum valor numérico é publicado.
 */
SYMMATH_API Expression airy_function(SpecialFunction kind, const Expression& argument);
/**
 * @details Indica se uma expressão é um termo de função especial registrada.
 * @param expression expressão a testar
 * @return true quando a expressão é um nó de função especial.
 */
SYMMATH_API bool is_special_function(const Expression& expression);
/**
 * @details Identifica a família de função especial de uma expressão, quando ela é um termo de função especial.
 * @param expression expressão a identificar
 * @return família identificada, ou None quando a expressão não é função especial.
 */
SYMMATH_API SpecialFunction special_function_kind(const Expression& expression);

/**
 * @details Deriva uma expressão contendo funções especiais aplicando a regra de derivada do descritor de cada família, com regra da cadeia no argumento.
 * @param expression expressão a derivar
 * @param variable variável de diferenciação
 * @return derivada quando todas as formas se encaixam no descritor; nullopt para forma fora do descritor.
 */
SYMMATH_API std::optional<Expression> special_derivative(const Expression& expression,
                                                          const Expression& variable);

// --- L-QUANTICO: casamento parametrico de D_nu (ligado a SpecialODE) ---
// A equacao y'' + (nu + 1/2 - x^2/4)·y = 0 tem o sinal QUADRATICO INVERTIDO em
// relacao ao padrao de Bessel: o coeficiente de x^2 em Q deve ser negativo
// (positivo seria a familia modificada, nao D_nu). A camada abaixo
// CONFERE o padrao de coeficientes (Laurent em x: P vazio, Q com suporte
// {0,2}) e, para o caso padrao B = 1/4 (coeficiente -1/4, constante =
// nu + 1/2), verifica que a regra de derivacao D'_nu = (x/2)·D_nu - D_{nu+1}
// fecha na equacao apos a recorrencia D_{nu+2} = x·D_{nu+1} - (nu+1)·D_nu.
// FORMA ESCALADA (fatia L-QUANTICO): y'' + (A - B·x^2)·y = 0 com B
// racional > 0 e A qualquer expressao independente de x. Com
// u = (4B)^{1/4}·x, d^2/dx^2 = sqrt(4B)·d^2/du^2 e a equacao vira
// d^2y/du^2 + (nu + 1/2 - u^2/4)·y = 0 com nu = A/sqrt(4B) - 1/2;
// publica-se D_nu((4B)^{1/4}·x) e D_{-nu-1}(I·(4B)^{1/4}·x), cada termo
// provado por residuo zero na EDO original. Com A e sqrt(4B) racionais,
// nu e racional >= 0 (prova por recorrencia em alpha racional); caso
// contrario nu fica SIMBOLICO/IRracional como expressao A/sqrt(4B) - 1/2
// (A simbolo, constante construida de um simbolo nu, ou sqrt(4B)
// irracional) e a prova e pela recorrencia/regra em alpha simbolico,
// mantendo nu verbatim. B = 1/4 preserva a fatia padrao (nu inteiro >= 0,
// ou nu um simbolo livre, na publicacao). B <= 0, B nao racional, A
// dependente de x, ou suporte de Q fora de {0,2} (ex.: termo em x) recusam
// (NotSupported); nu racional negativo na forma escalada e nu
// nao-racional nao-simbolico na forma padrao recusam (InvalidArgument).
// match_parabolic_cylindrical_ode e verify_parabolic_cylindrical_equation sao
// as portas independentes.
struct ParabolicCylindricalMatch {
  bool matched = false;                 // padrao (A - B·x^2) conferido em Q exato
  Expression nu;                        // nu extraido: A/sqrt(4B) - 1/2 (B=1/4: constante - 1/2)
  Expression variable;                  // variavel independente da especificacao
  FailureKind failure = FailureKind::None;   // InvalidArgument estrutural / NotSupported de padrao
  Expression scale;                     // (4B)^{1/4}: 1 quando B=1/4; racional quando
                                        // sqrt(4B) tambem e quadrado perfeito; pow(sqrt(4B), 1/2)
                                        // quando sqrt(4B) e racional; pow(4B, 1/4) caso contrario
  bool scaled = false;                  // B != 1/4 (forma escalada)
};

/**
 * @details Confere se a especificacao de segunda ordem homogenea coeffs={c0, c1, c2}
 * (c2 = 1) tem a forma de D_nu: c1 = 0 e c0 = A - B·x^2 em Laurent exato,
 * com B racional > 0 (B = 1/4 e a forma padrao; B != 1/4, a escalada, com
 * A independente de x e nu = A/sqrt(4B) - 1/2 extraido — racional
 * quando A e sqrt(4B) sao racionais, simbolico/irracional caso contrario).
 * @param spec especificacao com coeffs, opcionalmente parameter (= nu) e variable
 * @return casamento com nu extraido, ou recusa tipada (sem literal: canal Solver).
 */
SYMMATH_API ParabolicCylindricalMatch match_parabolic_cylindrical_ode(const OdeSpec& spec);

struct ParabolicCylindricalVerification {
  bool verified = false;                // residuo (apos recorrencia) provado zero
  Expression residual;                   // residuo reduzido (deve ser 0 quando verified)
  FailureKind failure = FailureKind::None;
};

/**
 * @details Verifica, para nu inteiro >= 0 concreto ou nu um símbolo livre, que duas
 * derivadas pela regra de D_nu fecham na equacao y'' + (nu + 1/2 - x^2/4)·y = 0
 * apos reduzir D_{nu+2} pela recorrencia (em alpha racional ou simbólico).
 * nu não inteiro/negativo (decidível) ou derivacao fora da regra: recusa tipada.
 * @param nu ordem concreta (racional inteiro >= 0) ou símbolo livre
 * @param variable variavel independente
 * @return residuo reduzido e veredito.
 */
SYMMATH_API ParabolicCylindricalVerification verify_parabolic_cylindrical_equation(
    const Expression& nu, const Expression& variable);

/**
 * @details Avalia D_nu(x) numericamente (double) por recorrência a partir das
 * âncoras D_0(x) = exp(-x^2/4) e D_1(x) = x*exp(-x^2/4), com
 * D_{k+1}(x) = x*D_k(x) - k*D_{k-1}(x).
 * @param nu ordem inteira >= 0
 * @param x argumento real com |x| <= 10
 * @return valor quando nu e x estão dentro dos limites; nullopt caso contrário
 * (nu negativo, |x| > 10, x não-finito ou resultado não-finito).
 */
SYMMATH_API std::optional<double> parabolic_cylindrical_value(long long nu, double x);

/**
 * @details Resolve uma EDO exata da classe pedida, detectando a classe quando ela não é especificada, publicando a família somente com resíduo provadamente zero.
 * @param spec especificação estruturada da EDO
 * @return família verificada quando a prova fecha; ausência nomeada em qualquer outra saída.
 */
SYMMATH_API SymbolicOdeResult ode_solve_exact(const OdeSpec& spec);

/**
 * @details Resolve um problema de valor inicial fixando as constantes da família geral por um sistema linear exato, preservando a família geral quando a solução não é única.
 * @param spec especificação da EDO
 * @param conditions condições iniciais y^(ordem)(ponto) = valor
 * @return solução determinada quando o sistema é consistente e com núcleo vazio; inconsistência, busca parcial ou recusa estruturada nos canais próprios.
 * @note Sobre famílias de função especial a resposta é NotSupported: fixar constantes exigiria avaliar a função especial.
 */
SYMMATH_API SymbolicIvResult ode_solve_ivp(const OdeSpec& spec,
                                           const std::vector<OdeInitialValue>& conditions);

// Veredicto da fixação post-hoc de constantes — append-only (valores novos só no fim).
enum class FixConstantsVerdict {
  Determined,      // solução única exata (sistema consistente + núcleo vazio)
  Inconsistent,    // sem solução — provado pela RREF exata do sistema avaliado
  Underdetermined  // núcleo não-vazio: `general` preservado, `remaining_constants` viaja
};

/**
 * @details Devolve o literal ASCII canônico de um veredicto de `fix_constants`.
 * @param verdict veredicto a nomear
 * @return literal ASCII do veredicto; "?" para valor fora da tabela.
 */
SYMMATH_API const char* fix_constants_verdict_name(FixConstantsVerdict verdict);

// Motivo tipado da recusa de `fix_constants` (E-02: exemplar `ode_exact` — só esta
// face; os demais `const char* reason` do repo seguem na fila). APPEND-ONLY:
// valores novos só no fim; os literais são os mesmos de antes, agora nomeados
// uma única vez em `fix_constants_refusal_name()`.
//   None — sem recusa (sucesso, Inconsistent ou Underdetermined).
enum class FixConstantsRefusal {
  None,
  ConditionContainsConstant,  // "condition_contains_constant"
  DerivativeAbsent,            // "derivative_absent"
  EvaluationAbsent,            // "evaluation_absent"
  ZeroPowZero,                 // "zero_pow_zero" (DEC-13: 0^0 nunca é dobrado)
  NonlinearConstant,           // "nonlinear_constant"
  ConditionUndecided,          // "condition_undecided"
  NonRationalCoefficient,      // "non_rational_coefficient"
  SubstitutionAbsent           // "substitution_absent"
};

/**
 * @details Devolve o literal ASCII canônico de um motivo de recusa de `fix_constants`.
 * @param refusal motivo a nomear
 * @return literal ASCII do motivo; nullptr para None (sem recusa); "?" para valor fora da tabela.
 */
SYMMATH_API const char* fix_constants_refusal_name(FixConstantsRefusal refusal);

// Resultado de `fix_constants`: ver canais acima. `general` é sempre a família de
// entrada recebida (nunca a normalização interna); `solution` só existe em Determined.
struct FixConstantsResult {
  Expression solution;                          // família fixada; null salvo em Determined
  Expression general;                           // família geral de entrada, preservada
  std::vector<Identifier> constants;             // constantes livres encontradas (1ª ocorrência)
  std::vector<Identifier> remaining_constants;   // não-pivôs em Underdetermined (demais: vazio)
  FixConstantsVerdict verdict = FixConstantsVerdict::Underdetermined;  // válido só se failure==None
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;                  // PROJEÇÃO de `refusal` (literal via fix_constants_refusal_name)
  FixConstantsRefusal refusal = FixConstantsRefusal::None;  // APPEND-ONLY no fim; fonte tipada de `reason`
};

/**
 * @details Fixa as constantes arbitrárias de uma família geral já calculada avaliando-a e suas derivadas nas condições iniciais, resolvendo o sistema linear exato resultante.
 * @param general_solution família geral com constantes C#k / C<k> (Symbol ou nó constant)
 * @param variable variável independente (Symbol)
 * @param conditions condições iniciais y^(ordem)(ponto) = valor (`OdeInitialValue`)
 * @return solução fixada quando única; veredicto Inconsistent/Underdetermined, ou recusa nomeada (`failure`/`refusal`, com `reason` como projeção) quando a avaliação não fecha ou a dependência nas constantes é não-linear.
 */
SYMMATH_API FixConstantsResult fix_constants(const Expression& general_solution,
                                              const Expression& variable,
                                              const std::vector<OdeInitialValue>& conditions);

}  // namespace symmath