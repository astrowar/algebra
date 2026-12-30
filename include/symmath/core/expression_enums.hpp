// Enumeradores do nucleo e predicados por familia — CAMADA LEVE.
//
// Extraido de expression.hpp: quem so precisa de FnKind / ExtendedKind /
// NodeCategory / RelationKind (ou dos predicados is_numeric/is_atomic/...)
// inclui ESTE header em vez de expression.hpp (Node completo, 1600+ linhas).
// So depende de api.hpp + node_identity_fwd (NodeIdentity completo, sem
// payload) — nunca de Node/Expression. `is_kind`/`is_any_of` NAO moram aqui:
// precisam das 11 familias de nos (identity_of) e ficam em expression.hpp.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace symmath {

// Predicados por família (só a família, sem subtipo): para cadeias que
// agrupam a família inteira, sem enumerar subtipos.
constexpr bool is_numeric(NodeIdentity identity) { return identity.family == NodeFamily::Numeric; }
/// True somente quando a família de `identity` é Atomic.
constexpr bool is_atomic(NodeIdentity identity) { return identity.family == NodeFamily::Atomic; }
/// True somente quando a família de `identity` é Algebraic.
constexpr bool is_algebraic(NodeIdentity identity) { return identity.family == NodeFamily::Algebraic; }
/// True somente quando a família de `identity` é Functional.
constexpr bool is_functional(NodeIdentity identity) { return identity.family == NodeFamily::Functional; }
/// True somente quando a família de `identity` é Evaluation.
constexpr bool is_evaluation(NodeIdentity identity) { return identity.family == NodeFamily::Evaluation; }
/// True somente quando a família de `identity` é Structural.
constexpr bool is_structural(NodeIdentity identity) { return identity.family == NodeFamily::Structural; }
/// True somente quando a família de `identity` é Calculus.
constexpr bool is_calculus(NodeIdentity identity) { return identity.family == NodeFamily::Calculus; }
/// True somente quando a família de `identity` é LinearAlgebra.
constexpr bool is_linear_algebra(NodeIdentity identity) {
  return identity.family == NodeFamily::LinearAlgebra;
}
/// True somente quando a família de `identity` é Logic.
constexpr bool is_logic(NodeIdentity identity) { return identity.family == NodeFamily::Logic; }

// Valores que um racional nao representa. Vivem FORA de Rational: ∞ e Indeterminate nao
// sao numeros, sao resultados de limites/integrais impróprias.
enum class ExtendedKind { PosInfinity, NegInfinity, ComplexInfinity, Indeterminate };

/**
 * @details Retorna o nome diagnóstico de um ExtendedKind.
 * @param kind Espécie consultada.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* extended_kind_name(ExtendedKind kind);

// Segunda camada sobre NodeIdentity (camada 1, estrutural): agrupa identidades
// em categorias de tratamento, para switches que já agrupavam os mesmos
// conjuntos. Atom = folha sem estrutura (Rational, Symbol, Constant, Complex,
// Approximate, Extended); Algebraic = Add/Mul/Pow/RootOf; Function =
// Fn/Lambda/Apply; Structure = List/Derivative/Piecewise; Wrapper =
// Hold/Inactive (formas que preservam/inerizam o conteúdo).
enum class NodeCategory { Atom, Algebraic, Function, Structure, Wrapper };

/**
 * @details Classifica uma identidade na sua categoria de tratamento (segunda camada).
 * @param identity Identidade consultada.
 * @return Categoria correspondente.
 */
SYMMATH_API NodeCategory node_category(NodeIdentity identity);

// Funcoes elementares conhecidas pelo nucleo (identidade, nao implementacao).
// BigO existe para o termo residual de series: O(x)^k e parte da arvore tipada,
// nunca uma string solta. As demais cobrem o que Limit/Derivative/Integrate usam nos
// exemplos basicos (arco-tangentes, hiperbolicas, erro, piso e sinal).
enum class FnKind {
  None,
  Sin, Cos, Tan,
  ArcSin, ArcCos, ArcTan,
  Sinh, Cosh, Tanh,
  Exp, Log, Gamma, Abs,
  Erf, Floor, Sign,
  BigO,
  // [MIGRAÇÃO docs/nodes.md] Relacionais/lógicos nível expressão saíram de FnKind (Ev*)
  // para nós próprios: Logic::Relation / Logic::LogicalOp (cond_* em nodes.cpp).
  // Sum/Product saíram de FnKind para nós próprios: Calculus::Sum / Calculus::Product
  // (make_sum/make_product). Integral indefinida virou Calculus::Integral (integral_term).
  // Binomial segue como átomo tipado de FnKind.
  Binomial,
  // [HARMONIC] APPEND-ONLY: HarmonicNumber(x) = Σ_{k=1}^{x} 1/k; HarmonicNumber(x, p) =
  // Σ_{k=1}^{x} 1/k^p (generalizado) — forma fechada de p-séries de limites simbólicos.
  HarmonicNumber,
  // [ZETA] APPEND-ONLY: Zeta(p) = Σ_{k=1}^{∞} 1/k^p (p > 1) — forma fechada das
  // p-séries ímpares (as pares já fecham em potências de π via zeta_even).
  Zeta,
  // [POLYGAMMA] APPEND-ONLY: PolyGamma(n, z) — função poligama; n == 0 é o digamma
  // ψ(z). Forma fechada de somas racionais de polos simples (Σ c/(k+a) e
  // quadráticas irredutíveis sobre ℚ, via ℚ(i)).
  PolyGamma,
  // [BETA] APPEND-ONLY: Beta(a, b) = Γ(a)Γ(b)/Γ(a+b) — forma fechada de
  // ∫₀¹ x^{a−1}(1−x)^{b−1} dx (G&R 3.381). Bivariada: sem derivada simbólica
  // nesta fatia (DerivShape::None); numérico via Gamma (n_value).
  Beta,
  // [SI] APPEND-ONLY: Si(x) = ∫₀^x sin(t)/t dt — primitiva do sinc (G&R 2.11x).
  // Derivada sin(u)/u·u' (DerivShape::SinOverU); Si(±∞) = ±π/2 (Dirichlet).
  Si,
  // [EI] APPEND-ONLY: Ei(x) = −∫_{−x}^{∞} e^{−t}/t dt (x<0: −∫_x^0 e^t/t dt).
  // Derivada e^u/u·u' (DerivShape::ExpOverU); primitiva de e^{−x}/x e de
  // log(x)·e^{−x} (Ei(1−x)). Numérico fora desta fatia (ausência honesta).
  Ei,
  // [ERFI] APPEND-ONLY: Erfi(x) = (2/√π)·∫₀^x e^{t²} dt — primitiva de
  // e^{+ax²} (G&R 2.15x). Derivada (2/√π)·e^{u²}·u' (DerivShape::ImaginaryGaussianExp).
  Erfi,
  // [LAMBERT] APPEND-ONLY: W(x) = função de Lambert principal (ramo W_0: W·e^W = x).
  // Derivada W(u)/(u(1+W(u)))·u' (DerivShape::LambertW). Fecha log(A)==afim e
  // exp(A)==afim em solve (ramo principal; demais ramos ficam fora — status Unknown).
  LambertW,
  // [LAMBERT] APPEND-ONLY: Wm1(x) = função de Lambert segundo ramo real (W_−1:
  // W·e^W = x, domínio [−1/e, 0), W_−1(−1/e) = −1, W_−1 → −∞ em 0−). Mesma
  // derivada de W_0 (DerivShape::LambertW); numérico via Newton-Raphson em fn_double.
  LambertWm1,
  // [ZETA-DERIV] APPEND-ONLY: zeta_deriv(k, s) = d^k/ds^k ζ(s), k inteiro >= 0.
  // Representação canônica da derivada (differentiate(zeta(u)) produz
  // zeta_deriv(1, u)·u'); k=0 dobra para zeta(s) na fábrica. Numérico: k=1 via
  // derivada da Euler–Maclaurin (fn_double_2arg); k>=2 fora da fatia.
  ZetaDeriv,
  // [CEILING] APPEND-ONLY: Ceiling(x) — teto de x (par simétrico de Floor).
  // Dobra de literais racionais no mesmo sítio de Floor (simplify_candidate).
  Ceiling,
  // [BESSEL] APPEND-ONLY: BesselJ(nu, x) / BesselY(nu, x) — funções de Bessel de
  // primeira e segunda espécie (2 args: ordem, argumento). Sem derivada simbólica
  // nesta fatia (fail-closed no fn_catalog: derivar via special_function/EDO);
  // numérico via série de potências em fn_double_2arg (num_detail) com tetos
  // nomeados (|x| <= 15, ordem inteira |nu| <= 20 ou nu não-inteiro); numv_eval
  // herda a digitização. J(0,0)=1, J(nu>0,0)=0; Y definido só para x > 0 real.
  BesselJ,
  BesselY,
  // [CONJ] APPEND-ONLY: Conj(x) — conjugado complexo inerte. Dobra de Q(i) literais /
  // formas distribuíveis via complex_expand/complex_conjugate; Conj(Conj(x)) involui;
  // fora disso permanece inerte (nunca palpite). Sem entrada no fn_catalog (sem derivada).
  Conj,
  // [CI] APPEND-ONLY: Ci(x) = -∫_x^∞ cos(t)/t dt — primitiva de cos(u)/u (G&R 2.11x,
  // par de Si). Derivada cos(u)/u·u' (DerivShape::CosOverU); Ci(0+) singular
  // (logarítmica: NotableAtZero::Absent), Ci(+∞) = 0. Numérico por série
  // γ + ln x + Σ (-1)^k x^{2k}/(2k·(2k)!) para 0 < x ≤ 10 (num_detail::ci_series).
  Ci,
  // [HYPERGEOMETRIC] APPEND-ONLY: Hypergeometric2F1(a, b; c; z) — função
  // hipergeométrica de Gauss (4 args: a, b, c, z). Sem derivada simbólica
  // nesta fatia (fail-closed: sem linha em fn_catalog — a derivada em z é
  // (a*b/c)*2F1(a+1,b+1;c+1;z), residual); sem entrada numérica de 4 args
  // (num_detail só despacha 1/2 args). `hyperexpand` (calculus/sum_product)
  // expande só a série TERMINANTE (a ou b inteiro <= 0, polinômio em z).
  Hypergeometric2F1,
  // [INDEF-INTEGRAL] Integral indefinida não avaliada virou nó Calculus::Integral
  // (integral_term, 2 args: integrando, variável) — ver nodes.cpp.
  // [ARCSINH-ARCCOSH] APPEND-ONLY (D-19: FnKind não é nó novo): ArcSinh(x) =
  // ln(x+√(x²+1)), derivada 1/√(1+u²) (DerivShape::ReciprocalSqrtOnePlusSq);
  // ArcCosh(x) = ln(x+√(x²−1)), derivada 1/√(u²−1) (DerivShape::ReciprocalSqrtSqMinusOne).
  // Aridade 1 (fábricas arcsinh/arccosh); numérico via std::asinh/std::acosh.
  ArcSinh,
  ArcCosh,
  // [ARCTANH] APPEND-ONLY (D-19): ArcTanh(x) = (1/2)*ln((1+x)/(1-x)),
  // derivada 1/(1-u^2) (DerivShape::ReciprocalOneMinusSq); domínio real |x| < 1.
  ArcTanh,
};

// Espécie de um nó Logic::Relation (comparações) e Logic::LogicalOp (And/Or/Not).
// inequalities::Relation é a mesma família para desigualdades (Equal, ...).
// And/Or/Not vivem aqui porque LogicalOp compartilha o payload `relation` do nó.
enum class RelationKind { Equal, NotEqual, Less, Greater, GreaterEq, LessEq, And, Or, Not };

/**
 * @details Converte um nome externo no enumerador do catálogo de funções.
 * @param name Nome externo.
 * @return Enumerador correspondente; FnKind::None quando fora do catálogo.
 */
SYMMATH_API FnKind fn_kind_of(std::string_view name);
/**
 * @details Retorna o nome ASCII de um enumerador de função.
 * @param kind Enumerador consultado.
 * @return Nome ASCII; "?" para valor fora do catálogo.
 */
SYMMATH_API std::string_view fn_kind_name(FnKind kind);
/**
 * @details Retorna os nomes de todas as funções nativas do catálogo.
 * @return Vetor de nomes ASCII, sem None.
 */
SYMMATH_API std::vector<std::string_view> catalog_fn_names();

}  // namespace symmath
