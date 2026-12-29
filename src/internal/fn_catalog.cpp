// fn_catalog.cpp — tabela CANÔNICA de famílias transcendentes (dono único dos dados).
//
// Cada linha é a soma dos dados relacionais que antes viviam dispersos em switches por kind
// (IDs TRA-nn do inventário docs/reference/inventario_especializacoes.md): DERIVAÇÃO sai do
// template switch de diff_detail.cpp:267-281; PRIMITIVAS de integrate.cpp:97-109; par/sinais de
// redução de integrate.cpp:992-1011; pertinências de trigonometric.cpp:82/integ_closure.cpp:41/
// solve.cpp:514; notáveis de num_detail.cpp:13 e trig_identities.cpp:64.
// Adicionar/remover uma família = EDITAR UMA LINHA AQUI + o enum/fábrica legítimos da fronteira
// (TRA-01/02, fora do catálogo por decisão registrada). Ver testes/modules/internal_fn_catalog_test.cpp.
#include "internal/fn_catalog.hpp"

namespace symmath {
namespace internal {

namespace {

// (kNone removido: sem uso — o catálogo só indexa FnKinds reais.)

const FnSpec kTable[] = {
    // kind            family              deriv             sign partner   primitiva/target/outer/sign  redução/partner/first/tail      at_zero log@1
    {FnKind::Sin,     kCircularTrig,      DerivShape::PartnerFirst,       +1, FnKind::Cos,  true,  FnKind::Cos,  PrimitiveOuter::None, -1, true,  FnKind::Cos,  -1, +1, NotableAtZero::Zero, false},
    {FnKind::Cos,     kCircularTrig,      DerivShape::PartnerFirst,       -1, FnKind::Sin,  true,  FnKind::Sin,  PrimitiveOuter::None, +1, true,  FnKind::Sin,  +1, +1, NotableAtZero::One,  false},
    {FnKind::Tan,     kCircularTrig,      DerivShape::InnerInvSquare,     +1, FnKind::Cos,  true,  FnKind::Cos,  PrimitiveOuter::Log,  -1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    {FnKind::ArcSin,  kInverseCircular,   DerivShape::InvSqrtSigned,      +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    {FnKind::ArcCos,  kInverseCircular,   DerivShape::InvSqrtSigned,      -1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, false},
    {FnKind::ArcTan,  kInverseTangent,    DerivShape::ReciprocalOnePlusSq, +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    {FnKind::Sinh,    kHyperbolicTrig,    DerivShape::PartnerFirst,       +1, FnKind::Cosh, true,  FnKind::Cosh, PrimitiveOuter::None, +1, true,  FnKind::Cosh, +1, -1, NotableAtZero::Zero, false},
    {FnKind::Cosh,    kHyperbolicTrig,    DerivShape::PartnerFirst,       +1, FnKind::Sinh, true,  FnKind::Sinh, PrimitiveOuter::None, +1, true,  FnKind::Sinh, +1, +1, NotableAtZero::One,  false},
    {FnKind::Tanh,    kHyperbolicTrig,    DerivShape::InnerInvSquare,     +1, FnKind::Cosh, true,  FnKind::Cosh, PrimitiveOuter::Log,  +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    {FnKind::Exp,     kExponential,       DerivShape::PartnerFirst,       +1, FnKind::Exp,  true,  FnKind::Exp,  PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::One,  false},
    {FnKind::Log,     kLogarithmic,       DerivShape::ReciprocalU,        +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, true},
    /* [ERF] porta de catálogo da gaussiana: d/dx erf(u) = (2/√π)·e^(−u²)·u' (forma própria no
     * builder paramétrico); sem família (não pertence a trig/exp/log — gates existentes não a veem);
     * primitiva NÃO declarada aqui (a linha ∫e^(−x²)=(√π/2)erf vive em integrate.cpp e é confirmada
     * pelo oráculo); erf(0)=0 via NotableAtZero ativa fold/numérico automaticamente. */
    {FnKind::Erf,     kFamilyNone,        DerivShape::GaussianExp,        +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    /* [SI/EI] integrais especiais de 1-argumento: derivadas próprias (sin u/u, e^u/u);
     * sem família (gates trig/exp/log não as veem); Si(0)=0 via NotableAtZero; Ei(0) ausente
     * (singularidade logarítmica: Absent). Beta é bivariada: sem derivada nesta fatia. */
    {FnKind::Si,      kFamilyNone,        DerivShape::SinOverU,           +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    /* [CI] Ci'(u) = (cos u / u)·u' (forma própria CosOverU no builder); Ci(0+) singular
     * logarítmica: NotableAtZero::Absent; Ci(+∞) = 0 (special_values). */
    {FnKind::Ci,      kFamilyNone,        DerivShape::CosOverU,           +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, false},
    {FnKind::Ei,      kFamilyNone,        DerivShape::ExpOverU,           +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, false},
    /* [ERFI] erfi′(u) = (2/√π)·e^{u²}·u′ (DerivShape::ImaginaryGaussianExp); erfi(0)=0. */
    {FnKind::Erfi,    kFamilyNone,        DerivShape::ImaginaryGaussianExp, +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    {FnKind::Beta,    kFamilyNone,        DerivShape::None,               +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, false},
    /* [LAMBERT] W principal (ramo W_0): W·e^W = x, W(0)=0 via NotableAtZero; derivada própria
     * W(u)/(u(1+W(u)))·u' (DerivShape::LambertW). Sem família/primitiva nesta fatia. */
    {FnKind::LambertW, kFamilyNone,       DerivShape::LambertW,           +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    /* [LAMBERT] W_−1 (segundo ramo real): mesma derivada de W_0; W_−1(0−) → −∞
     * (singularidade: NotableAtZero::Absent). */
    {FnKind::LambertWm1, kFamilyNone,     DerivShape::LambertW,           +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, false},
    /* [ZETA-DERIV] ζ e sua derivada: derivada sobe a ordem (ζ -> zeta_deriv(1,·),
     * zeta_deriv(k,·) -> zeta_deriv(k+1,·)). Sem primitiva/zero notável nesta fatia. */
    {FnKind::Zeta,       kFamilyNone,     DerivShape::ZetaDeriv,          +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, false},
    {FnKind::ZetaDeriv,  kFamilyNone,     DerivShape::ZetaDeriv,          +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, false},
    /* [ARCSINH] arcsinh′(u) = u′/√(1+u²) (ReciprocalSqrtOnePlusSq); arcsinh(0)=0 via
     * NotableAtZero. Sem família/primitiva nesta fatia (a primitiva de arcsinh(xⁿ)
     * vive em integrate.cpp: row_arcsinh_xn). */
    {FnKind::ArcSinh,    kFamilyNone,     DerivShape::ReciprocalSqrtOnePlusSq, +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
    /* [ARCCOSH] arccosh′(u) = u′/√(u²−1) (ReciprocalSqrtSqMinusOne); arccosh(0)
     * fora do domínio real (≥1): NotableAtZero::Absent. */
    {FnKind::ArcCosh,    kFamilyNone,     DerivShape::ReciprocalSqrtSqMinusOne, +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Absent, false},
    /* [ARCTANH] arctanh′(u) = u′/(1−u²) (ReciprocalOneMinusSq); arctanh(0)=0 via
     * NotableAtZero::Zero; domínio real |x| < 1 (singularidades em ±1). */
    {FnKind::ArcTanh,    kFamilyNone,     DerivShape::ReciprocalOneMinusSq, +1, FnKind::None, false, FnKind::None, PrimitiveOuter::None, +1, false, FnKind::None, +1, +1, NotableAtZero::Zero, false},
};

}  // namespace

/**
 * @details Busca a especificação canônica de um tipo de função no catálogo.
 * @param kind Tipo de função buscado.
 * @return Especificação do tipo, ou std::nullopt quando o tipo está fora do catálogo.
 */
std::optional<FnSpec> fn_spec(FnKind kind) {
  for (const FnSpec& spec : kTable)
    if (spec.kind == kind) return spec;
  return std::nullopt;
}

/**
 * @details Testa a pertinência de um tipo de função a uma máscara de famílias.
 * @param kind Tipo de função testado.
 * @param mask Máscara de famílias (FamilyClass).
 * @return Verdadeiro quando o tipo pertence a alguma família da máscara.
 */
bool fn_in_family(FnKind kind, std::uint8_t mask) {
  const auto spec = fn_spec(kind);
  return spec && (spec->family & mask) != 0;
}

/**
 * @details Testa se um tipo de função pertence à superfície de identidades.
 * @param kind Tipo de função testado.
 * @return Verdadeiro quando o tipo está em kIdentitySurface.
 */
bool covered_kind(FnKind kind) { return fn_in_family(kind, kIdentitySurface); }

}  // namespace internal
}  // namespace symmath
