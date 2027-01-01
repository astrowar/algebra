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

/* Armazenamento UNIFICADO por std::variant (arbitragem do dono: "use resources do C++"):
 * exatamente UM domínio por valor — Rational cobre Integer e Rational exatos (den==1 é a forma
 * normalizada de inteiro), double cobre o mundo aproximado. Sem campos paralelos, sem ciclo de
 * vida manual: variant trata. CONVERSÕES IMPLÍCITAS são permitidas nos dois mundos exatos e no
 * aproximado — a tabela de promoção autoriza; o kind() resultante carrega sempre o rótulo honesto
 * do destino. [F6] Este header NÃO depende da AST: o Node guarda NumericValue na sua união. */
class NumericValue {
 public:
  struct MachineWithError {
    double value;
    double error;
  };
  /**
   * @details Cria o zero exato como identidade canônica.
   */
  SYMMATH_API NumericValue() = default;                       // zero exato (identidade canônica)
  /**
   * @details Cria um valor exato a partir de um int.
   * @param value Valor inteiro.
   */
  SYMMATH_API NumericValue(int value);       // sobrecarga EXATA: sem ela, int→(long long|double)
  /**
   * @details Cria um valor exato a partir de um long long.
   * @param value Valor inteiro.
   */
  SYMMATH_API NumericValue(long long value);                  // mundo exato, domínio Integer
  /**
   * @details Cria um valor exato a partir de um Rational.
   * @param value Racional exato.
   */
  SYMMATH_API NumericValue(Rational value);                   // mundo exato (Integer quando den==1)
  /**
   * @details Cria um valor aproximado a partir de um double.
   * @param value Valor aproximado.
   */
  SYMMATH_API NumericValue(double value);                     // mundo aproximado (MachineReal)
  SYMMATH_API NumericValue(MachineWithError value);

  /**
   * @details Fábrica explícita de valor exato inteiro.
   * @param value Valor inteiro.
   * @return NumericValue exato.
   */
  SYMMATH_API static NumericValue integer(long long value);
  /**
   * @details Fábrica explícita de valor exato racional.
   * @param value Racional exato.
   * @return NumericValue exato.
   */
  SYMMATH_API static NumericValue rational(Rational value);
  /**
   * @details Fábrica explícita de valor aproximado.
   * @param value Valor double.
   * @return NumericValue MachineReal.
   */
  SYMMATH_API static NumericValue machine(double value);

  /**
   * @details Retorna a espécie derivada do armazenamento.
   * @return Integer, Rational ou MachineReal.
   */
  SYMMATH_API NumericKind kind() const;
  /**
   * @details Testa se o valor é aproximado.
   * @return true quando o armazenamento é double.
   */
  SYMMATH_API bool is_machine() const {
    return std::holds_alternative<double>(storage_) ||
           std::holds_alternative<MachineWithError>(storage_);
  }
  /**
   * @details Fábrica de MachineReal com cota de erro explícita (incerteza).
   * @param value Valor central.
   * @param error Cota absoluta (deve ser > 0; 0 cai para machine()).
   * @return MachineWithError.
   */
  SYMMATH_API static NumericValue machine_with_error(double value, double error);
  /**
   * @details Testa se o valor é exato.
   * @return true quando não é aproximado.
   */
  SYMMATH_API bool is_exact() const { return !is_machine(); }

  /**
   * @details Retorna o racional somente quando o valor é exato.
   * @return Racional presente; nullopt para MachineReal.
   */
  SYMMATH_API std::optional<Rational> to_rational() const;
  /**
   * @details Converte explicitamente o valor para double.
   * @return Valor double; nullopt quando fora do alcance de double.
   */
  SYMMATH_API std::optional<double> to_double() const;

  /**
   * @details Cota de erro absoluta registrada (0.0 = nenhuma; só MachineReal
   * com erro explícito carrega valor).
   */
  SYMMATH_API double error() const;

 private:
  std::variant<Rational, double, MachineWithError> storage_ = Rational{};  // Rational{0} == zero exato
};

/**
 * @details Soma dois valores promovendo para o mundo aproximado quando necessário.
 * @param left Primeiro somando.
 * @param right Segundo somando.
 * @return Soma; nullopt quando promoção mista está fora do alcance de double.
 */
SYMMATH_API std::optional<NumericValue> numeric_add(const NumericValue& left,
                                                    const NumericValue& right);
/**
 * @details Subtrai dois valores promovendo para o mundo aproximado quando necessário.
 * @param left Minuendo.
 * @param right Subtraendo.
 * @return Diferença; nullopt quando promoção mista está fora do alcance de double.
 */
SYMMATH_API std::optional<NumericValue> numeric_sub(const NumericValue& left,
                                                    const NumericValue& right);
/**
 * @details Multiplica dois valores promovendo para o mundo aproximado quando necessário.
 * @param left Primeiro fator.
 * @param right Segundo fator.
 * @return Produto; nullopt quando promoção mista está fora do alcance de double.
 */
SYMMATH_API std::optional<NumericValue> numeric_mul(const NumericValue& left,
                                                    const NumericValue& right);
/**
 * @details Divide dois valores promovendo para o mundo aproximado quando necessário.
 * @param left Dividendo.
 * @param right Divisor.
 * @return Quociente; nullopt para divisor zero ou promoção fora do alcance de double.
 */
SYMMATH_API std::optional<NumericValue> numeric_div(const NumericValue& left,
                                                    const NumericValue& right);
/**
 * @details Nega um valor.
 * @param value Valor negado.
 * @return Valor oposto; nullopt quando a conversão para double falha.
 */
SYMMATH_API std::optional<NumericValue> numeric_neg(const NumericValue& value);

// Borda facade↔API exata-grande: Integer arbitrário fora do alcance de long long NÃO entra aqui
// (ausência nomeada); use a API Rational/Integer existente para ele.
struct NumericFacadeBoundary {
  bool accepted = false;
  const char* refusal = nullptr;   // motivo nomeado ("inteiro_fora_de_long_long", ...) ou nullptr
};
/**
 * @details Testa se um racional exato cabe no contrato nativo da facade.
 * @param exact Racional examinado.
 * @return Aceitação e motivo nomeado quando numerador ou denominador excedem long long.
 */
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

/**
 * @details Reconhece o melhor representante racional de um valor dentro de tolerância.
 * @param value Valor aproximado.
 * @param tolerance Tolerância aceita.
 * @param max_denominator Limite de denominador.
 * @return Representante quando há convergente dentro da tolerância; ausência nomeada caso contrário.
 */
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

/**
 * @details Deriva a origem do domínio armazenado do valor.
 * @param value Valor examinado.
 * @return Exact quando exato; MachineApproximation quando aproximado.
 */
SYMMATH_API NumericOrigin numeric_origin_of(const NumericValue& value);

}  // namespace symmath
