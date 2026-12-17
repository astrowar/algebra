// numeric_core.hpp — facade NUMERIC_CORE da especificação do dono (dez/2026): uma única face de
// [FACADE — dono canônico de número operável] ver docs/api_map.md: Integer/Rational/Numeric
// são [PAYLOAD]; comece AQUI para cálculo/promoção com recusas nomeadas.
// valor numérico com domínios NATIVOS e promoção explícita. Arbitragens registradas em
// docs/numeric_architecture_adaptation.md:
//   * SEM BigInt nesta camada: inteiros são `long long`; o mundo exato-grande continua na API
//     Integer/Rational existente (a facade delega fora do seu domínio, ausência NOMEADA, nunca
//     truncamento silencioso);
//   * mundo aproximado = double (sem módulo BigFloat);
//   * Rational + MachineReal → MachineReal AUTORIZADO pelo dono — mas o resultado carrega kind
//     MachineReal e todo consumidor de publicação rotula [aproximado];
//   * promoção DENTRO do mundo exato preserva exatidão (canon_rat_*); nunca há conversão
//     automática de volta approx→exact (to_rational() em MachineReal é ausência nomeada).
#pragma once

#include "symmath/core/rational_value.hpp"
#include "symmath/core/expression.hpp"

#include <optional>

namespace symmath {

enum class NumericKind {
  Integer,      // long long exato (denominador unitário do armazenamento interno)
  Rational,     // p/q normalizado, ambos os lados cabem no contrato da facade
  MachineReal   // double nativo; TODO resultado derivado dele é APROXIMADO por construção
};

const char* numeric_kind_name(NumericKind kind);   // diagnostico

/* Armazenamento único: o mundo exato vive como Rational normalizado (Integer ≡ den==1), o mundo
 * aproximado como double discriminado por tag. Um campo por valor — disciplina NODE-UNION. */
class NumericValue {
 public:
  SYMMATH_API NumericValue() = default;                       // zero exato (identidade canônica)
  SYMMATH_API static NumericValue integer(long long value);
  SYMMATH_API static NumericValue rational(Rational value);
  SYMMATH_API static NumericValue machine(double value);

  SYMMATH_API NumericKind kind() const;
  SYMMATH_API bool is_machine() const { return kind_ == NumericKind::MachineReal; }
  SYMMATH_API bool is_exact() const { return !is_machine(); }

  // Acesso ao mundo exato: PRESENTE somente para Integer/Rational. Em MachineReal é AUSÊNCIA
  // nomeada — não existe caminho silencioso de volta à exatidão (disciplina D29/[B2]).
  SYMMATH_API std::optional<Rational> to_rational() const;
  // Conversão EXPLÍCITA para double a partir de qualquer mundo (borda declarationada):
  // nullopt quando o par p/q está fora do alcance de double.
  SYMMATH_API std::optional<double> to_double() const;

 private:
  // Amizade cirúrgica: apenas as operações da facade leem o armazenamento discriminado.
  friend NumericValue numeric_add(const NumericValue& left, const NumericValue& right);
  friend NumericValue numeric_sub(const NumericValue& left, const NumericValue& right);
  friend NumericValue numeric_mul(const NumericValue& left, const NumericValue& right);
  friend std::optional<NumericValue> numeric_div(const NumericValue& left,
                                                 const NumericValue& right);
  friend NumericValue numeric_neg(const NumericValue& value);

  NumericKind kind_ = NumericKind::Integer;
  Rational exact_;      // válido quando kind_ != MachineReal
  double approximate_ = 0.0;   // válido quando kind_ == MachineReal
};

// ===== Promoção e operações (tabela da spec §10) =========================================
// add/sub/mul nunca falham entre si; div recusa denominador zero com AUSÊNCIA (nullopt), jamais
// inf/NaN disfarcado de número (§6 da spec: Extended não se confunde com IEEE). pow com expoente
// negativo inteiro cai na mesma recusa. Resultados seguem a tabela:
//   Integer+Integer → Integer | *_+Rational → Rational | qualquer+MachineReal → MachineReal.
SYMMATH_API NumericValue numeric_add(const NumericValue& left, const NumericValue& right);
SYMMATH_API NumericValue numeric_sub(const NumericValue& left, const NumericValue& right);
SYMMATH_API NumericValue numeric_mul(const NumericValue& left, const NumericValue& right);
SYMMATH_API std::optional<NumericValue> numeric_div(const NumericValue& left,
                                                    const NumericValue& right);
SYMMATH_API NumericValue numeric_neg(const NumericValue& value);

// Borda facade↔API exata-grande: Integer arbitrário fora do alcance de long long NÃO entra aqui
// (ausência nomeada); use a API Rational/Integer existente para ele.
struct NumericFacadeBoundary {
  bool accepted = false;
  const char* refusal = nullptr;   // motivo nomeado ("inteiro_fora_de_long_long", ...) ou nullptr
};
SYMMATH_API NumericFacadeBoundary numeric_accepts(const Rational& exact);

/* [F1/ROLLOUT] Borda AST↔facade nas DUAS direções, com recusa NOMEADA em cada ausência:
 *   * Expressão → facade: só nós Racional (dentro de long long) e Numeric entram; símbolo,
 *     constante (pi/e/i), estendido e qualquer forma composta são RECUSADOS com motivo —
 *     coerente com numv(pi) recusar hoje: constante simbólica NÃO dobra em número sem prova;
 *   * facade → Expressão: Integer/Rational voltam por number()/rational() (exatos); MachineReal
 *     volta rotulado ~ via approximate() (D29); racional fora de long long é recusa nomeada,
 *     jamais truncamento. */
enum class NumericRefusal {
  Accepted,
  NaoNumerico,          // símbolo/forma composta/constante simbólica — não é literal numérico
  ForaDeLongLong,       // magnitude exata além do contrato nativo da facade
  Estendido             // ±∞/indeterminado: nunca disfarcado em double (§6 da spec)
};

SYMMATH_API const char* numeric_refusal_name(NumericRefusal refusal);

struct NumericFromExpression {
  std::optional<NumericValue> value;
  NumericRefusal refusal = NumericRefusal::NaoNumerico;
};

SYMMATH_API NumericFromExpression numeric_from_expression(const Expression& expression);

// Direção inversa: nullopt somente quando o mundo exato não cabe no contrato da facade
// (MachineReal sempre volta, rotulado ~).
SYMMATH_API std::optional<Expression> expression_from_numeric(const NumericValue& value);

}  // namespace symmath