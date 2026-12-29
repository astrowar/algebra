// integ_detail.hpp — mecânica das técnicas de integração L7/L8/L9 (unidade privada interna).
//
// NÃO é API pública: vive sob src/calculus/ e pertence à linha calculus-integral-series do
// manifesto. Concentra o PLANEJAMENTO algébrico que integrate.cpp consome; toda primitiva
// publicada continua passando pelo oráculo oficial (calc_detail::confirms_antiderivative):
// estas funções PROPÕEM estrutura, nunca fecham resultado sozinhas.
//   * L9 (G&R 2.101): divisão imprópria — separa a parte inteira E(x) do resto próprio;
//   * L8 (G&R 2.102/2.103): frações parciais sobre Q — fatoração por raízes racionais
//     (teorema das raízes racionais + Ruffini, técnica espelhada do solver SEM editar
//     solver/solve_detail.cpp, cujas primitivas são reutilizadas read-only) e método do
//     "cover-up" para os coeficientes; quadrática irreduzível fecha por 2.103-5 (rama atan);
//   * L7 (G&R 2.322–2.323, 2.72x): классificação LIATE determinística dos fatores de um
//     produto para a escolha única de u na integração por partes;
//   * F4 (§BUG): condições de polo publicáveis pelas hipóteses
//     EXISTENTES (nonzero(x − raiz)) — canal observável hoje, sem header público novo.
// Ausência honesta em tudo que não dobra exatamente: nullopt, jamais palpite.
#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/calculus/integrate.hpp"   // [ABSTRACT-S2B] IteratedRange (tipo do contrato)

namespace symmath {
namespace calc_integ {

using IntegrationTrail = std::vector<Expression>;   // integrandos já vistos no caminho da recurse

/**
 * @details Log primitivo centralizado das primitivas indefinidas: log(f) quando
 * `prove(f, Positive, assumptions)` e True; log(-f) quando provado negativo;
 * log(|f|) caso contrario (Unknown = nao provado, nunca negativo). Unico
 * construtor de log primitivo das linhas de integracao (a convencao log|.| do
 * livro, com a remocao do Abs so sob prova). Guardas/condicoes dos chamadores
 * sao preservadas — este helper so escolhe a forma do log.
 */
Expression make_log_abs(const Expression& f, const Assumptions& assumptions);

/**
 * @details true quando `e` já consta do trilha (deteccção de ciclo da integração por partes).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool on_trail(const IntegrationTrail& trail, const Expression& e);

// --- L9: divisão imprópria ---------------------------------------------------------------
// grau(num) >= grau(den) >= 1 (ambos univariados em `var`): devolve {E(x), resto} com
// num = E*den + resto (resto pode ser zero => divisão exata). nullopt fora dessa forma.
struct ImproperSplit {
  Expression quotient;      // parte inteira E(x) (polinômio renderizado)
  Expression remainder;     // phi(x) — pode ser o número zero
};
/**
 * @details Divide numerador e denominador univariados em parte inteira e resto próprio, para grau do numerador maior ou igual ao do denominador.
 * @param numerator numerador polinomial em var.
 * @param denominator denominador polinomial em var.
 * @param var variável.
 * @return Quociente e resto com num = E·den + resto, ou nullopt fora dessa forma.
 */
std::optional<ImproperSplit> split_improper(const Expression& numerator,
                                            const Expression& denominator,
                                            const Expression& var);

// --- L8: frações parciais sobre Q ----------------------------------------------------------
// Plano de um quociente PRÓPRIO phi/den: termos elementares A/(x−a)^j prontos para recursão
// e os termos quadráticos pendentes (Mx+N)/(Ax²+Bx+C), UM ou VÁRIOS (INT-02).
// FRONTIER DO DOMÍNIO (INT-02 — documented boundary): a decomposição multi-fator cobre
// denominadores com resíduo FATORÁVEL sobre Q após a extração das raízes racionais.
//   * termos ímpares / quarticas gerais sem raiz racional: COBERTOS por [DEC-63/GAP-AO] via
//     dono único solver_detail::rational_quartic_q_factors + PROVA LOCAL dense_mul no consumidor
//     (parciais (Mx+N)/(Ax²+Bx+C)); cada parcela fecha EM PRIMITIVA somente se 4AC−B² tem sqrt
//     RACIONAL EXATO — caso contrário o plano inteiro volta a ausência estruturada (ex.: √3 barra
//     a primitiva de 1/(x⁴+x²+1); fold-a-radical-simbólico = capacidade NOVA pendente de
//     arbitragem — gatilho-de-abertura registrado na card GAP-AO);
//   * raiz repetida em u ⇒ fator quadrático com POTÊNCIA p≥2 — [INT-03: FECHADO para p=2 via
//     square_quadratic_factor + recorrência de U_k; p≥3 exige raíz exata de índice p — gap];
//   * fatorização incompleta em Q (irredutíveis/Galois; Eisenstein-like segue nullopt —
//     GAP-AI/GAP-AK permanecem FECHADOS) ⇒ Cardano/galois, fora.
// O fechamento EM PRIMITIVA de cada parcela segue o domínio de quadratic_antiderivative abaixo.
struct QuadraticPiece {
  std::vector<Rational> quad;   // quadrática em grau CRESCENTE [C, B, A] (size == 3)
  Rational m_coeff;             // M de Mx+N
  Rational n_coeff;             // N de Mx+N
  int power = 1;                // expoente de q: [INT-03] p≥2 usa a recorrência U_k/V_p (G&R 2.173)
};

struct ProperPlan {
  std::vector<Expression> terms;      // frações lineares elementares (cada uma casa numa linha)
  bool quadratic = false;             // há ≥1 termo quadrático pendente
  std::vector<QuadraticPiece> quad_pieces;   // lista ORDENADA e determinística (INT-02)
};
/**
 * @details Planeja a decomposição em frações parciais de um quociente próprio, separando termos lineares elementares e parcelas quadráticas pendentes.
 * @param numerator numerador polinomial em var.
 * @param denominator denominador polinomial em var.
 * @param var variável.
 * @return Plano com termos elementares e parcelas quadráticas, ou nullopt quando a fatoração exata não fecha.
 */
std::optional<ProperPlan> plan_proper_rational(const Expression& numerator,
                                               const Expression& denominator,
                                               const Expression& var);

/**
 * @details Primitiva da SOMA das parcelas quadráticas: cada (Mx+N)/(Ax²+Bx+C) fecha pela fórmula G&R 2.103-5 (rama arctan, exige AC > B²/4 com sqrt racional EXATO); qualquer parcela fora da dobra faz o TODO o plano devolver nullopt (ausência honesta, jamais aproximação).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> quadratic_antiderivative(const ProperPlan& plan, const Expression& var,
                                                   const Assumptions& assumptions);

// --- L7: classificação LIATE ---------------------------------------------------------------
// Posto determinístico da categoria do fator (menor = escolhido como u):
// 0 Log, 1 InvoTrig, 2 Algebraic, 3 Radicate, 4 Trig, 5 Exponential.
// Args dos Fn devem ser afins em `var`; o posto Radicate cobre potências racionais NÃO-inteiras
// de qualquer base ([INT-01/SR-86]: antes √(base) caía em nullopt e abortava a seleção).
// O posto só ORDENA fatores para a escolha de u; a primitiva de v sai pelas linhas existentes.
// nullopt apenas quando o fator não é classificável (ausência honesta preservada).
enum PartsRank { Log = 0, InverseTrig = 1, Algebraic = 2, Radicate = 3, Trig = 4, Exponential = 5 };
/**
 * @details Classifica um fator pela ordem LIATE (Log, InvoTrig, Algebraic, Radicate, Trig, Exponential) para a escolha determinística de u em integração por partes.
 * @param factor fator a classificar.
 * @param var variável.
 * @return Posto menor-igual; nullopt apenas quando o fator não é classificável.
 */
std::optional<int> liate_rank(const Expression& factor, const Expression& var);

/**
 * @details Raízes RACIONAIS dos denominadores (nós Powexpo-negative) do integrando, publicadas como hipóteses nonzero(x − raiz) — o canal existente de Assumptions (needs_conditions() observa).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note [DEC-11=A, docs/archive/questionario_decisoes.md, §DEC-11 / CAL-003] Generalizado: também coleta as FONTES de polo
 * das funções com domínio restrito em qualquer profundidade da AST — tan(u)→nonzero(cos u),
 * recíprocros 1/sin·1/cos(=sec)·1/sinh→nonzero(base), cot-family (tan^{-1})→nonzero(u),
 * log(u)→nonzero(u). Critério é a decomposição definicional, não lista de casos prontos.
 * Canal informacional (finding F4): propagação downstream plena segue GAP documentado.
 */
std::optional<Assumptions> pole_conditions(const Expression& integrand, const Expression& var);

/**
 * @details GATE da FTC definida (regressão CAL-001, auditoria soundness @47e1016 S1): singularidade GENUÍNA em [lower, upper] INCLUSIVO — raiz racional r de alguma base de expoente negativo tal que o integrando NÃO dobra exatamente em x=r (aval_at deixa pow(0,−k) simbólico).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Polos removíveis (cancelamento tipo x²/x) dobram em valor finito e NÃO disparam: ausência > palpite nos dois sentidos — Divergent exige prova constructiva de explosão.
 */
bool has_interior_pole(const Expression& integrand, const Expression& var,
                       const Rational& lower, const Rational& upper);

// [DEF-INF] Gate da SEMI-RETA [edge, +∞) para integrais impróprias com borda infinita:
// Pole ⇒ existe polo genuíno de expoente negativo INTEIRO r ≥ edge (divergência provada —
// f ~ c/(x−r)^k, k∈ℕ ao redor de r); FractionalPole ⇒ só há blow-up de expoente NÃO-inteiro
// (convergência possível, ex. x^(−1/2): ausência honesta, jamais Divergent sem prova);
// Clear ⇒ nenhum blow-up na semi-reta sob o critério racional herdado de has_interior_pole.
enum class RayPoleStatus { Clear, Pole, FractionalPole, Undecidable };
/**
 * @details `below=false` (histórico): semi-reta [edge, +∞) — polos com root >= edge.
 * @return RayPoleStatus produzido pela operação.
 * @note `below=true`: semi-reta (−∞, edge] — polos com root <= edge (porta −∞).
 */
RayPoleStatus ray_pole_status(const Expression& integrand, const Expression& var,
                              const Rational& edge, bool below = false);
/**
 * @details Semi-reta [coeff·π, +∞): compara raízes racionais com coeff·π via enclausura exata (pi_scaled_side).
 * @return RayPoleStatus produzido pela operação.
 * @note Pole só quando root > coeff·π é PROVADO; raiz na janela [lo, hi] da enclausura ⇒ Undecidable (fail-closed: nunca Divergent sem prova).
 */
RayPoleStatus ray_pole_status_pi(const Expression& integrand, const Expression& var,
                                 const Rational& coeff);

// [XDO-07 / QV2 item 6] Auditoria de polos para a rota de VALOR PRINCIPAL DE CAUCHY:
// classifica cada singularidade genuína do intervalo FECHADO em BORDA (lower/upper inclusivos)
// ou INTERIOR com multiplicidade total (soma dos expoentes negativos das bases que anilham em r).
// Expoente negativo NÃO-inteiro marca interior com sentinel k_exponente_nao_inteiro (-1): nunca
// é "simples" e jamais ativa PV (ordem par/fractional permanece Divergent — ausência > palpite).
struct PoleAudit {
  bool boundary = false;
  std::vector<std::pair<Rational, long long>> interior;   // (raiz, ordem total; -1 = não-inteira)
};
/**
 * @details Audita singularidades genuínas de um integrando no intervalo fechado, separando polos de borda e polos interiores com multiplicidade total.
 * @param integrand integrando.
 * @param var variável.
 * @param lower limite inferior.
 * @param upper limite superior.
 * @return Auditoria com flag de borda e pares (raiz, ordem total; -1 para expoente não-inteiro).
 */
PoleAudit audit_poles(const Expression& integrand, const Expression& var,
                      const Rational& lower, const Rational& upper);

/**
 * @details Rota MECÂNICA do PV para a fatia recíproca-linear c/(a·x+b) com UM polo simples INTERIOR.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Retorna o valor nulo (ausência honesta) fora da classe: sem auditoria elegível (polo na borda,
 * ordem != 1, mais de um polo), base não-linear ou numerator não-constante — tudo isso segue
 * o caminho CAL-001 (Divergent). A demonstração da fórmula vive no comentário da implementação
 * (argumento anti-SOLV-003 versionado: regra genérica sobre FACTORES, nunca tabela de casos).
 */
std::optional<Expression> principal_value_form(const Expression& integrand, const Expression& var,
                                               const Rational& lower, const Rational& upper,
                                               const PoleAudit& audit);

// --- [DEC-FUT-01 etapa 3] Rota PV opt-in (canal largo do valor principal de Cauchy) ------------
// ACIONADA somente quando options.opts.principal_value == true (pedido explícito do chamador;
// default false mantém byte-a-byte o caminho antigo — política B/C documentada em integrate.cpp).
// PROVA DE CONVERGÊNCIA (mesma demonstração telescópica da fatia recíproca-linear acima):
// decompondo o integrando racional sobre Q (split_improper + plan_proper_rational/cover-up),
// cada parcela elementar A·(x−r)^(-j) contribute ao PV com exclusion LOCAL simétrica em r:
//   * j = 1 e r interno       => os termos ±log(e) de cada lado CANCELAM; contribui
//                                A·log(|hi−r| / |lo−r|) (forma exata, aritmética Rational pura);
//   * j = 1 e r externo        => FTC direta; MESMA fórmula de valor (bases de mesmo sinal);
//   * [OAD-101] interior pole of ODD order j >= 3 => CONVERGES: the symmetric exclusion cancels
//                                the divergent fragment exactly ((−e)^(1−j) = e^(1−j) when 1−j is
//                                even); the route publishes the EXACT value G(hi) − G(lo) of the
//                                antiderivative difference (WL-measured witnesses: PV ∫₋₁² x⁻³ = 3/8;
//                                PV ∫₋₁¹ x⁻⁵ = 0);
//   * EVEN j >= 2 interior or r on an EDGE => genuine divergence even under the PV (with 1−j odd
//                                the divergent term does NOT cancel: G(r−e) − G(r+e) =
//                                2·e^(1−j)/(1−j));
//   * cauda quadrática irredutível sobre Q => GAP registrado (v1): sem localização/valor de polos
//                                irracionais nem primitiva L8 ampla => Unsupported nomeado.
// VEREDITO: Closed publica o valor EXATO (status PrincipalValueOnly no consumidor); Divergent
// afirma divergência mesmo-PV (prova construtiva por parcela); Unsupported é ausência honesta
// (recusa tipada NotSupported — família calculus é CANAL TIPADO, regra 4 da matriz normativa:
// zero literais novos, o nome 'pv_exact_form_unsupported' vive em docs/pins/tracing).
enum class PvVerdict { Closed, Divergent, Unsupported };
struct PvRouteOutcome {
  PvVerdict verdict = PvVerdict::Unsupported;
  Expression value;   // preenchido somente quando verdict == Closed
};
/**
 * @details Decide a rota de valor principal de Cauchy para integral definida racional, publicando valor exato, divergência mesmo sob PV ou ausência nomeada.
 * @param integrand integrando racional.
 * @param var variável.
 * @param lower limite inferior.
 * @param upper limite superior.
 * @return Veredito Closed (com valor), Divergent ou Unsupported.
 */
PvRouteOutcome pv_definite_route(const Expression& integrand, const Expression& var,
                                 const Rational& lower, const Rational& upper);

// --- camada paramétrica: polinômio em `var` com coeficientes Expressão arbitrárias --------------
// Acionada quando o caminho canônico de átomo único recusa (outros átomos = parâmetros livres).
// Coeficientes são Expressões LIVRES de var; vetor vazio == identicamente zero. Nada de segunda
// verdade: construção só pelas fábricas do núcleo + fold_exact; toda divisão é PROVADA por
// expand(q·den + r ≡ num) antes de ser aceita (ausência honesta fora da dobra exata).
using ExprPoly = std::vector<Expression>;

/**
 * @details Lê `e` como polinômio em `var` (expoentes inteiros >= 0 de x; parâmetros viram coeficientes).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<ExprPoly> expr_poly_read(const Expression& e, const Expression& var);

/**
 * @details Reconstrói a Expressão soma_k coef_k·var^k (zeros omitidos; lista vazia => número zero).
 * @return Expression produzido pela operação.
 */
Expression expr_poly_render(const ExprPoly& coeffs, const Expression& var);

/**
 * @details Divisão euclidiana sobre ExprPoly: num = q·den + r com a identidade PROVADA via expand.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Resto sem grau menor que den (coeficiente dominante não invertível) => nullopt honesto.
 */
std::optional<ImproperSplit> param_divide(const ExprPoly& numerator,
                                          const ExprPoly& denominator,
                                          const Expression& var);

// --- [DEC-FUT-01] Deflacao de raizes RACIONAIS (consumida pelo gate de polos da FTC) ------------
// CONTRATO: extrai TODAS as raizes racionais de um polinomio sobre Q por teorema das raizes
// racionais + Ruffini (as mesmas primitivas READ-ONLY de solver_detail e o mesmo sondador interno
// desta unidade — dono unico, sem segunda verdade). Convencao DENSE CRESCENTE (a de solver_detail).
// AUSENCIA: se o teto de sondagens estoura antes de esgotar os candidatos, `budget_hit` afirma que
// o COFATOR restante pode ainda ter raiz racional nao encontrada — nada se prova sobre ele (nem
// "sem raiz", nem "com raiz"); quem consome decide fail-closed. Zero ponto-flutuante em tudo.
// EXEMPLO: x^4-3x^2+2 -> roots = {(1, 1), (-1, 1)}, residual = {1, 0, 1} (= x^2+1, sem raiz real);
//          x^2-2      -> roots vazio, residual = o proprio polinomio (irredutivel sobre Q).
struct RationalRootDeflation {
  std::vector<std::pair<Rational, long long>> roots;   // (raiz, multiplicidade) ordem deterministica
  std::vector<Rational> residual;                      // co-fator apos a extracao (grau crescente)
  bool budget_hit = false;                            // teto de sondagens cortou a busca
};
/**
 * @details Extrai todas as raízes racionais de um polinômio denso sobre Q por teorema das raízes racionais e deflação, reportando o cofator residual.
 * @param poly coeficientes densos em ordem crescente.
 * @return Raízes com multiplicidade, residual e flag de orçamento esgotado.
 */
RationalRootDeflation deflate_rational_roots(const std::vector<Rational>& poly);

/**
 * @details Raiz quadrada SIMBÓLICA estrutural: devolve E com E² ≡ radicand (PROVADO por expand) para os padrões c·∏u_i^{2n} (c racional quadrado perfeito; expoentes pares).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Senão nullopt — nunca aproximação float.
 */
std::optional<Expression> symbolic_square_root(const Expression& radicand);

// Quadrática paramétrica A·x²+B·x+C (coeficientes livres de var) cujo discriminante B²−4AC é um
// quadrado estrutural E²: raízes r± = (−B±E)/(2A) prontas para parciais/log-form.
struct ParamQuadratic {
  ExprPoly coeffs;        // [C, B, A] crescente, size == 3
  Expression root_plus;   // (−B + E)/(2A)
  Expression root_minus;  // (−B − E)/(2A)
  bool parameterized;     // true quando algum coeficiente NÃO é literal racional
};
/**
 * @details Lê uma base quadrática com coeficientes livres de `var` cujo discriminante é um quadrado estrutural, expondo suas duas raízes paramétricas.
 * @param base expressão quadrática em var.
 * @param var variável.
 * @return Coeficientes e raízes (−B±E)/(2A), ou nullopt quando o discriminante não é quadrado estrutural.
 */
std::optional<ParamQuadratic> read_param_quadratic(const Expression& base, const Expression& var);

/**
 * @details Quociente EXATO de duas Expressões-polinômio nos parâmetros (camada canônica compartilhada): devolve q com numer = q·denom provado (resto vazio) ou nullopt — usado para limpar os coeficientes de parciais (ex.: 2a²/(2a) = a) sem aproximação.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> reduce_param_quotient(const Expression& numerator,
                                               const Expression& denominator);

/**
 * @details [ABSTRACT-S2B] ∫₋ₐᵃ f = 0 sob hipótese odd(f) DECLARADA: fecha por simetria estrutural sem primitiva; bordas simétricas por aritmética racional exata (ℚ); fora da dobra → nullopt honesto.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note O chamador publica as hypotheses consumidas em result.conditions (carrier pré-existente).
 */
std::optional<Expression> symmetric_odd_value(const Expression& integrand,
                                             const IteratedRange& range,
                                             const Assumptions& hypotheses);

// --- [DEC-55 / SHC-078 fatia-i] Guard fail-closed da FTC: rede de polos TRANSCENDENTAIS --------
// A varredura racional (has_interior_pole) só enxerga nós Pow com base de raízes RACIONAIS; os
// zeros das primitivas do catálogo (∫tan = −log cos ⇒ polo em π/2+kπ; 1/cos, 1/sin, cot-family)
// são TRANSCENDENTAIS e lhe eram invisíveis — S1 medido pelo AUDITOR ciclo-12 (T01: ∫₀²tan saía
// Closed atravessando π/2). DEC-55 vincula: a FTC só publica Closed com continuidade-no-fechado
// PROVADA; a rede vem da CATALOGAÇÃO (famílias kCircularTrig de internal/fn_catalog, dono único),
// com comparação EXATA contra enclausuramento racional de π (zero ponto-flutuante, zero
// amostragem — amostragem-probabilística-publicando-Closed está VETADA pela decisão).
enum class TransPoleVerdict {
  Clear,      // continuidade no fechado PROVADA: nenhum ponto da rede intersecta [lower, upper]
  Pole,       // interseção PROVADA com ordem de polo INTEIRA: divergência imprópria demonstrada
  Uncertain,  // interseção/não-interseção NÃO decidível nos limites declarados ⇒ chamador recusa
};
/**
 * @details Veredicto da rede-de-polos transcendental do integrando sobre o intervalo RACIONAL FECHADO.
 * @return TransPoleVerdict produzido pela operação.
 */
TransPoleVerdict transcendental_pole_verdict(const Expression& integrand, const Expression& var,
                                             const Rational& lower, const Rational& upper);

// --- [OAD-104] PARITY of the catalog pole ORDER — capacity channel separated from divergence channel
// CONTRACT: when the caller explicitly requests the Cauchy principal value, the relevant question is no
// longer "is there a pole?" but "can symmetric exclusion cancel the logarithmic term?". The local
// expansion of tan at pi/2 contains only ODD powers of 1/(x−pi/2) (tan(pi/2+t) = −cot t), so the PV
// exists; for an EVEN order (tan^2, sec^2, the product tan·sec) the even −2-order term survives and
// the PV genuinely DIVERGES — there `Divergent` remains a TRUE claim and must not be downgraded to a
// capability refusal.
// AGGREGATION: orders are summed PER lattice family (zeros of cos {pi/2+k*pi} versus zeros of sin/tan
// {k*pi}); the parity of each family's TOTAL decides, independently - a pole lies on exactly one lattice
// and faces singular on the other are regular there, so families are never XOR-ed together (csc*sec is
// order 1 on each lattice, hence OddOrderPole, not even). Any hitting family with even total order forces
// EvenOrderPole. A fractional order or an undecidable enclosure yields Undecided (fail-closed: the
// consumer refuses, never asserts).
enum class TransPoleParity {
  Clear,          // no lattice point of the mesh intersects the interval (same proof as TransPoleVerdict::Clear)
  OddOrderPole,   // PROVEN pole with ODD total order: the principal value exists mathematically (coverage is a separate matter)
  EvenOrderPole,  // PROVEN pole with EVEN total order: the principal value itself diverges => genuine divergence proven
  Undecided,      // intersection/order not decidable => the consumer refuses (fail-closed)
};
/**
 * @details Same mesh and exact coverage as transcendental_pole_verdict, refined by the parity of the order.
 * @return TransPoleParity produzido pela operação.
 */
TransPoleParity transcendental_pole_parity(const Expression& integrand, const Expression& var,
                                           const Rational& lower, const Rational& upper);
/**
 * @details Presença estrutural de nó-de-risco da catalogação (para rotas de borda SIMBÓLICA, onde a auditoria de intervalo não existe: qualquer presença ⇒ continuidade não provável ⇒ recusa).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool has_catalog_pole_risk(const Expression& integrand);

}  // namespace calc_integ
}  // namespace symmath