// [FACADE — dono canônico de número operável] ver docs/api_map.md.
// Integer/Rational/Numeric são [PAYLOAD]: comece AQUI para cálculo/promoção com recusas nomeadas.
//
// numeric_facade.hpp — a CLASSE NumericValue e suas operações, SEM dependência da AST: existe em
// header próprio porque o Node passou a guardar NumericValue na sua união ([F6]), e expression.hpp
// não pode incluir um header que o inclua de volta. numeric_core.hpp continua sendo o guarda-chuva
// público (classe + bordas AST). Arbitragens do dono em docs/numeric_architecture_adaptation.md:
// SEM BigInt (native long long/double); promoção cruzada autorizada com rótulo honesto; promoção
// exata preserva Q via canon_rat_*; approx→exact não existe (ausência nomeada).
#pragma once

#include "symmath/core/rational_value.hpp"

#include <optional>
#include <variant>

namespace symmath {

enum class NumericKind {
  Integer,      // long long exato (denominador unitário do armazenamento interno)
  Rational,     // p/q normalizado, ambos os lados cabem no contrato da facade
  MachineReal   // double nativo; TODO resultado derivado dele é APROXIMADO por construção
};

SYMMATH_API const char* numeric_kind_name(NumericKind kind);   // diagnostico

/* Armazenamento UNIFICADO por std::variant (arbitragem do dono: "use resources do C++"):
 * exatamente UM domínio por valor — Rational cobre Integer e Rational exatos (den==1 é a forma
 * normalizada de inteiro), double cobre o mundo aproximado. Sem campos paralelos, sem ciclo de
 * vida manual: variant trata. CONVERSÕES IMPLÍCITAS são permitidas nos dois mundos exatos e no
 * aproximado — a tabela de promoção autoriza; o kind() resultante carrega sempre o rótulo honesto
 * do destino. [F6] Este header NÃO depende da AST: o Node guarda NumericValue na sua união. */
class NumericValue {
 public:
  SYMMATH_API NumericValue() = default;                       // zero exato (identidade canônica)
  // Construções IMPLÍCITAS (ad-hoc, uma etapa de conversão estándar cada):
  SYMMATH_API NumericValue(int value);       // sobrecarga EXATA: sem ela, int→(long long|double)
                                             // ambigua as duas conversões no mesmo rank
  SYMMATH_API NumericValue(long long value);                  // mundo exato, domínio Integer
  SYMMATH_API NumericValue(Rational value);                   // mundo exato (Integer quando den==1)
  SYMMATH_API NumericValue(double value);                     // mundo aproximado (MachineReal)

  // Fábricas explícitas mantidas como vocabulário estável dos pins (delegam às constr.).
  SYMMATH_API static NumericValue integer(long long value);
  SYMMATH_API static NumericValue rational(Rational value);
  SYMMATH_API static NumericValue machine(double value);

  SYMMATH_API NumericKind kind() const;
  // [BUG-fix] is_machine deriva do VARIANT (holds_alternative) — quando ainda lia o campo morto
  // kind_ sempre Integer, toda operação mista caía no caminho exato com ponteiro nulo (assert).
  SYMMATH_API bool is_machine() const { return std::holds_alternative<double>(storage_); }
  SYMMATH_API bool is_exact() const { return !is_machine(); }

  // Acesso ao mundo exato: PRESENTE somente para Integer/Rational. Em MachineReal é AUSÊNCIA
  // nomeada — não existe caminho silencioso de volta à exatidão (disciplina D29/[B2]).
  SYMMATH_API std::optional<Rational> to_rational() const;
  // Conversão EXPLÍCITA para double a partir de qualquer mundo (borda declarationada):
  // nullopt quando o par p/q está fora do alcance de double.
  SYMMATH_API std::optional<double> to_double() const;

 private:
  std::variant<Rational, double> storage_ = Rational{};   // Rational{0} == zero exato
};


// ===== Promoção e operações (tabela da spec §10) =========================================
// Todas devolvem `std::optional<NumericValue>`: AUSÊNCIA (nullopt) é o único canal de recusa —
// jamais um zero silencioso (o valor `NumericValue{}` é um número legítimo, não um erro) e
// jamais inf/NaN disfarcado de número (§6 da spec: Extended não se confunde com IEEE).
// Recusas: (1) denominador zero em div (exato ou MachineReal); (2) promoção mista em que algum
// operando exato está fora do alcance de double (`to_double()` ausente — magnitude não
// representável no mundo aproximado). exato+exato NUNCA é nullopt (canon_rat_* é infalível).
// Resultados seguem a tabela:
//   Integer+Integer → Integer | *_+Rational → Rational | qualquer+MachineReal → MachineReal.
// [BREAKING — audit P0 #1/#2, docs/fix_numeric_facade_optional.md] add/sub/mul/neg passaram
// de `NumericValue` para `std::optional<NumericValue>`, unificando-se com numeric_div (e com
// gaussian_*/RationalInterval): antes, promoção mista fora de double devolvia zero exato
// silencioso e numeric_div dereferenciava nullopt quando o operando ESQUERDO era MachineReal.
SYMMATH_API std::optional<NumericValue> numeric_add(const NumericValue& left,
                                                    const NumericValue& right);
SYMMATH_API std::optional<NumericValue> numeric_sub(const NumericValue& left,
                                                    const NumericValue& right);
SYMMATH_API std::optional<NumericValue> numeric_mul(const NumericValue& left,
                                                    const NumericValue& right);
SYMMATH_API std::optional<NumericValue> numeric_div(const NumericValue& left,
                                                    const NumericValue& right);
SYMMATH_API std::optional<NumericValue> numeric_neg(const NumericValue& value);

// Borda facade↔API exata-grande: Integer arbitrário fora do alcance de long long NÃO entra aqui
// (ausência nomeada); use a API Rational/Integer existente para ele.
struct NumericFacadeBoundary {
  bool accepted = false;
  const char* refusal = nullptr;   // motivo nomeado ("inteiro_fora_de_long_long", ...) ou nullptr
};
SYMMATH_API NumericFacadeBoundary numeric_accepts(const Rational& exact);

// ===== Reconhecimento de forma em Q ([reconhecer-racional]) =================================
// Dá a um valor aproximado seu MELHOR representante racional canônico dentro de uma tolerância
// nomeada. Algoritmo: CONVERGANTES DE FRÇÃO CONTÍNUA — o teorema clássico garante que a última
// convergente com denominador ≤ max_denominator é a melhor aproximação entre TODOS os racionais
// daquele bound; a fábrica Rational normaliza (gcd=1, sinal no numerador) — "racional normalizado"
// do contrato é literalmente o que sai daqui.
// HONESTIDADE (§princípio 4 da spec): o veredicto compara EM FLOATING POINT — portanto o retorno
// carrega SEMÂNTICA ESTIMADA (o chamador rotula ~); reconhecer NÃO promove a [exato]: um
// representante aceito aqui continua sendo payload aproximado até uma prova simbólica separada.
// nullopt = nenhum representante dentro da tolerância (ausência nomeada, jamais palpite).
struct RationalRecognition {
  std::optional<Rational> representative;   // presente ⇔ |value−representative| ≤ tolerance
  double achieved_error = 0.0;              // |value−representative| — alimenta witness [c±err] (F5)
  // [PRECISAO-MAQUINA] Proveniência do veredicto (docs/machine_precision.md):
  //   * machine_mantissa_bits: precisão da máquina usada quando HOUVE aceite (witness rotulado);
  //   * machine_resolution_floor: quando > 0, a AUSÊNCIA é nomeada — a tolerância pedida está
  //     abaixo da resolução efetiva da config (machine_eps()) e reconhecer aqui seria fingir.
  unsigned machine_mantissa_bits = 0;
  double machine_resolution_floor = 0.0;
};

SYMMATH_API RationalRecognition recognize_rational(double value, double tolerance,
                                                   long long max_denominator);

// ===== ORIGEM do número ([TRANSCENDENTES], passo 3 do roadmap docs/arbitragem_rodada_consolidacao.md) =====
// Rótulo canônico público: toda saída aproximada precisa dizer DE ONDE VEIO. APPEND-ONLY — os
// ordinais abaixo são contrato para pins externos; membros novos só entram no FIM.
//   Exact                 — mundo exato (Integer/Rational da facade; trajetória Rigorous erro zero);
//   MachineApproximation  — double da config corrente de máquina (numv(pi)/numv(e), ilha Numeric);
//   ArbitraryApproximation— RESERVADO (apêndice): digitização em precisão arbitrária acima da
//                           máquina ainda não é emitida por nenhuma rota; entra quando existir.
enum class NumericOrigin {
  Exact = 0,
  MachineApproximation = 1,
  ArbitraryApproximation = 2
};

SYMMATH_API const char* numeric_origin_name(NumericOrigin origin);   // nomes canônicos ASCII
// Derivação OBRIGATÓRIA (sem segunda verdade): o rótulo DECIDE do domínio armazenado —
// exact ⇔ !is_machine(). REGRA INEGOCIÁVEL do dono permanece: aproximação jamais se promove a
// exato silenciosamente (to_rational() segue nullopt sob MachineReal).
SYMMATH_API NumericOrigin numeric_origin_of(const NumericValue& value);

}  // namespace symmath
