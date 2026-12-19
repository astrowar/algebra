// gaussian_value.hpp — [FACADE] dono canônico de número operável em Q(i) EXATO (Lote 1 da
// plano §5.0 (lotes 0–2 autorizados na sessão; ℂ como cidadão, docs/analise_complex_como_valor.md §4-§5).
//
// POR QUE UMA PORTA IRMÃ EM VEZ DE UM TERCEIRO MUNDO DENTRO DE NumericValue ([F6]):
// o contrato [CONTRACT-NODE-BUDGET] pina sizeof(Node) <= 88 B e o nó da AST guarda NumericValue
// na sua união — qualquer alternativa nova de variant cobraria TODOS os nós da floresta (medição:
// o pin node_budget_union reprova com par gaussiano dentro do variant). O precedente interno já
// existia: numeric/value.hpp mantém ComplexApproximation como IRMÃO rastreado de Approximation,
// sem fundir tipos. Esta é a mesma decisão para o mundo exato: Q(i) entra pela SUA porta, não por
// mutação da porta vizinha. A regra do api_map (#1: tipo novo só entra pela fachada) é honrada pelo
// espírito: GaussianValue É uma fachada — recusas nomeadas, rótulos honestos, conversões explícitas.
//
// Regras que mantêm a disciplina da casa:
//   * TODA aritmética vive em internal/gauss_detail.hpp sobre canon_rat_* — aqui só há a borda;
//   * ausência ≠ palpite: divisão por zero gaussiano devolve nullopt (canal optional tipado);
//   * SEM ordenação matemática: ℂ não tem ordem total (precedente compare_values/NotComparable);
//     igualdade é estrutural campo-a-campo (par normalizado por construção da fábrica de Rational);
//   * approx→exact não existe (D29/[B2]): este tipo NÃO conversa com double exceto pela borda
//     declarationada gaussian_to_double(), que exige parte imaginária zero.
#pragma once

#include "symmath/core/api.hpp"

#include <optional>

#include "symmath/core/rational_value.hpp"

namespace symmath {

// Valor imutável em Q(i): ambos os lados são Rationals NORMALIZADOS (a fábrica de Rational garante
// gcd=1 e sinal no numerador — o par armazenado nunca precisa de re-normalização posterior).
class GaussianValue {
 public:
  GaussianValue() = default;                    // zero exato (0, 0)
  // Membros especiais fora de linha (padrão ROM-PAS-6 do agregado público).
  SYMMATH_API ~GaussianValue();
  SYMMATH_API GaussianValue(const GaussianValue&);
  SYMMATH_API GaussianValue(GaussianValue&&) noexcept;
  SYMMATH_API GaussianValue& operator=(const GaussianValue&);
  SYMMATH_API GaussianValue& operator=(GaussianValue&&) noexcept;

  const Rational& real_part() const { return real_; }
  const Rational& imaginary_part() const { return imaginary_; }

  // Igualdade ESTRUTURAL field-a-field: dois pares canônicos iguais são o MESMO número — sem
  // epsilon porque não há aproximação neste tipo (espírito de expr_equal no mundo Q(i)).
  SYMMATH_API friend bool operator==(const GaussianValue& left, const GaussianValue& right);

  // zero exato: re==0 && im==0 (sem epsilon — não há aproximação neste tipo).
  SYMMATH_API bool is_zero() const;

 private:
  SYMMATH_API GaussianValue(Rational real_part, Rational imaginary_part);   // via fábrica abaixo
  friend SYMMATH_API GaussianValue gaussian_value(Rational real_part, Rational imaginary_part);

  Rational real_{};
  Rational imaginary_{};
};

// Fábrica ÚNICA (porta de entrada do valor; validação/trapping vivem no core, não no header).
SYMMATH_API GaussianValue gaussian_value(Rational real_part, Rational imaginary_part);

// Operações fechadas em Q(i) — donas aritméticas em internal/gauss_detail.hpp (sem segunda verdade).
SYMMATH_API GaussianValue gaussian_neg(const GaussianValue& value);
SYMMATH_API GaussianValue gaussian_add(const GaussianValue& left, const GaussianValue& right);
SYMMATH_API GaussianValue gaussian_sub(const GaussianValue& left, const GaussianValue& right);
SYMMATH_API GaussianValue gaussian_mul(const GaussianValue& left, const GaussianValue& right);
// Divisão por racionalização exata conj(z)/|z|²; divisor zero ⇒ AUSÊNCIA tipada (nullopt),
// jamais inf/NaN disfarçado (§6 da spec: ausência ≠ palpite).
SYMMATH_API std::optional<GaussianValue> gaussian_div(const GaussianValue& numerator,
                                                      const GaussianValue& denominator);
// Potência inteira por expoente binário determinístico; expoente negativo exige inverso exato
// (base zero ⇒ nullopt).
SYMMATH_API std::optional<GaussianValue> gaussian_pow(const GaussianValue& base,
                                                      unsigned long long exponent);

// ===== Bordas declarationadas ============================================================
// Colapso REP01: PRESENTE somente quando im == 0 — um colapsado É um Rational (mesmo mundo
// canônico da facade rational); im != 0 ⇒ nullopt (ausência nomeada, nunca re disfarçado).
SYMMATH_API std::optional<Rational> gaussian_collapsed_rational(const GaussianValue& value);
// Conversão EXPLÍCITA para double: exige im == 0 E o par dentro do alcance de double
// (reusa a borda de to_double do mundo Rational); caso contrário nullopt.
SYMMATH_API std::optional<double> gaussian_to_double(const GaussianValue& value);

}  // namespace symmath