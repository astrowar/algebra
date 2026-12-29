// fn_catalog.hpp — CATÁLOGO CANÔNICO de famílias transcendentes (dono único dos dados).
//
// Pedido do dono (docs/reference/inventario_especializacoes.md, COB-09): "adicionar ou remover
// uma função especial deve tornar-se trivial — uma entrada de tabela — em vez de uma busca por
// todo o código". Este arquivo é a ÚNICA dona dos dados relacionais por FnKind: pertinência de
// família, par relacional (parceiro), sinais de redução, template derivacional, primitiva
// elementar e valor notável em zero. Consumidores (diff_detail, integrate, trigonometric,
// integ_closure, solve, integ_detail, num_detail, trig_identities) CONSULTAM esta tabela em vez
// de manter switches/cadeias de if próprios por kind.
//
// NÃO é API pública: vive em src/internal/ (precedente internal/text.*, internal/walk.*).
// Autocontido quanto a dependências (apenas core: Expression/FnKind), como poly_canon.hpp.
//
// FAIL-CLOSED PRESERVADO: kinds fora da tabela devolvem std::nullopt/predicados falsos — exatamente
// a semântica dos `default: return nullopt` que os switches especializados tinham. Um kind novo
// no enum não quebra build em consumidor algum; ele simplesmente permanece sem regras até
// receber UMA entrada aqui (teste de trivalidez: tests/internal_fn_catalog_test.cpp).
#pragma once

#include <cstdint>
#include <optional>

#include "symmath/core/expression.hpp"

namespace symmath {
namespace internal {

// Classificação canônica por família — UM critério para as QUATRO noções hardcoded que existiam
// (trig6/trigonometric.cpp, exp-family7/integ_closure.cpp, solver-trig3/solve.cpp,
// identities10/trig_identities.cpp; TRA-04/09/10/33/42 do inventário).
enum FamilyClass : std::uint8_t {
  kFamilyNone       = 0,
  kCircularTrig     = 1u << 0,   // Sin, Cos, Tan
  kHyperbolicTrig   = 1u << 1,   // Sinh, Cosh, Tanh
  kExponential      = 1u << 2,   // Exp
  kLogarithmic      = 1u << 3,   // Log
  kInverseCircular  = 1u << 4,   // ArcSin, ArcCos
  kInverseTangent   = 1u << 5,   // ArcTan
};

// Conjuntos MEMBROS nomeados: cada um substitui UM gate hardcoded específico (ID TRA citeado
// no ponto de consumo). Os conjuntos são semanticamente DIFERENTES de propósito — a unificação
// é ter UM critério consultável, não colapsar perguntas distintas em uma só.
constexpr std::uint8_t kTrigExpansionMates =
    kCircularTrig | kHyperbolicTrig;   // TRA-04/09: porta de expansão algébrica (trig6)
constexpr std::uint8_t kTranscendentalSurface =
    kCircularTrig | kHyperbolicTrig | kExponential;   // TRA-33: superfície p/ closure (exp-family7)
constexpr std::uint8_t kCircularOnly = kCircularTrig;   // TRA-42: termo-principal do solver trig
constexpr std::uint8_t kIdentitySurface =
    kCircularTrig | kHyperbolicTrig | kInverseCircular | kInverseTangent | kExponential |
    kLogarithmic;   // TRA-10: superfície do motor de identidades (identities10)

// Template derivacional (TRA-30): a FORMA da derivada é dado; quem monta a árvore é o consumidor
// (diff_detail) uma única vez. Formas novas exigem um case NO BUILDER paramétrico — adicionar uma
// família que reuse forma existente não toca lógica nenhuma.
enum class DerivShape : std::uint8_t {
  None = 0,                     // sem regra simbólica (fail-closed idêntico ao default atual)
  PartnerFirst,                 // f′(u) = ±P(u)·u′         (Sin→Cos+, Sinh→Cosh+, Cosh→Sinh+)
  InnerInvSquare,               // f′(u) = u′·P(u)⁻²        (Tan+, Tanh+; P=Cos/Cosh)
  InvSqrtSigned,                // f′(u) = ±u′·u^(−1/2)     (ArcSin+, ArcCos−)
  ReciprocalU,                  // f′(u) = u′·u⁻¹           (Log+)
  ReciprocalOnePlusSq,          // f′(u) = u′·(1+u²)⁻¹      (ArcTan+)
  GaussianExp,                   // f′(u) = c·e^(−u²)·u′     (Erf+: c = 2/√π — APPEND-ONLY no fim)
  SinOverU,                      // f′(u) = (sin u / u)·u′    (Si+: primitiva do sinc)
  ExpOverU,                      // f′(u) = (e^u / u)·u′      (Ei+)
  LambertW,                      // f′(u) = (W(u) / (u(1+W(u))))·u′  (W+)
  ZetaDeriv,                     // ζ′(u) = zeta_deriv(1, u)·u′; zeta_deriv(k,u) sobe k -> k+1
  ImaginaryGaussianExp,          // f′(u) = c·e^(+u²)·u′     (Erfi+: c = 2/√π — APPEND-ONLY)
  CosOverU,                      // f′(u) = (cos u / u)·u′     (Ci+: primitiva de cos(u)/u)
  ReciprocalSqrtOnePlusSq,       // f′(u) = u′·(1+u²)^(−1/2) (ArcSinh+ — APPEND-ONLY no fim)
  ReciprocalSqrtSqMinusOne,      // f′(u) = u′·(u²−1)^(−1/2) (ArcCosh+ — APPEND-ONLY no fim)
  ReciprocalOneMinusSq,          // f′(u) = u′·(1−u²)^(−1)    (ArcTanh+ — APPEND-ONLY no fim)
};

// Outer wrapper da primitiva elementar (TRA-17): ∫tan = −log(cos), ∫tanh = +log(cosh).
enum class PrimitiveOuter : std::uint8_t { None = 0, Log };

// Valor notável EXATO em zero (TRA-11 ≡ TRA-43: dois donos fundidos em um).
enum class NotableAtZero : std::uint8_t { Absent = 0, Zero, One };

struct FnSpec {
  FnKind kind;                       // chave (espelho do enum; conferido por teste de consistência)
  std::uint8_t family;               // máscara de FamilyClass
  DerivShape derivative;             // template derivacional (TRA-30)
  int8_t deriv_sign;                 // +1/−1 aplicado à forma (Cos: −1; ArcCos: −1)
  FnKind deriv_partner;              // kind do fator parceiro (== kind ⇒ próprio: Exp)
  bool has_primitive;                // linha de primitiva elementar (TRA-17)
  FnKind prim_target;                // kind do argumento da primitiva (== kind ⇒ próprio: Exp)
  PrimitiveOuter prim_outer;         // None | Log
  int8_t prim_sign;                  // ∫tan tem sinal −1
  bool has_reduction_pair;           // par relacional p/ fórmula de redução (TRA-20)
  FnKind reduction_partner;          // Sin↔Cos, Sinh↔Cosh
  int8_t reduction_first_sign;       // termo-líder: Sen tem −1
  int8_t reduction_tail_sign;        // cauda: Sinh tem −1
  NotableAtZero at_zero;             // f(0): Zero | One | Absent (TRA-11/43)
  bool log_at_one;                   // Log(1) = 0 (único caso além de zero)
};

/**
 * @details Busca a especificação canônica de um tipo de função no catálogo.
 * @param kind Tipo de função buscado.
 * @return Especificação do tipo, ou std::nullopt quando o tipo está fora do catálogo.
 */
std::optional<FnSpec> fn_spec(FnKind kind);

/**
 * @details Testa a pertinência de um tipo de função a uma máscara de famílias.
 * @param kind Tipo de função testado.
 * @param mask Máscara de famílias (FamilyClass).
 * @return Verdadeiro quando o tipo pertence a alguma família da máscara.
 */
bool fn_in_family(FnKind kind, std::uint8_t mask);

/**
 * @details Testa se um tipo de função pertence à superfície de identidades.
 * @param kind Tipo de função testado.
 * @return Verdadeiro quando o tipo está em kIdentitySurface.
 */
bool covered_kind(FnKind kind);

}  // namespace internal
}  // namespace symmath
