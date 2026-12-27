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
  /**
   * @details Cria o zero exato em Q(i), (0, 0).
   */
  GaussianValue() = default;                    // zero exato (0, 0)
  /**
   * @details Destrói o valor gaussiano.
   */
  SYMMATH_API ~GaussianValue();
  /**
   * @details Copia um valor gaussiano.
   * @param other Valor copiado.
   */
  SYMMATH_API GaussianValue(const GaussianValue&);
  /**
   * @details Move um valor gaussiano.
   * @param other Valor movido.
   */
  SYMMATH_API GaussianValue(GaussianValue&&) noexcept;
  /**
   * @details Atribui uma cópia de um valor gaussiano.
   * @param other Valor copiado.
   * @return Referência ao destino.
   */
  SYMMATH_API GaussianValue& operator=(const GaussianValue&);
  /**
   * @details Atribui por movimento.
   * @param other Valor movido.
   * @return Referência ao destino.
   */
  SYMMATH_API GaussianValue& operator=(GaussianValue&&) noexcept;

  /**
   * @details Retorna a parte real.
   * @return Racional real.
   */
  const Rational& real_part() const { return real_; }
  /**
   * @details Retorna a parte imaginária.
   * @return Racional imaginário.
   */
  const Rational& imaginary_part() const { return imaginary_; }

  /**
   * @details Testa igualdade estrutural campo a campo em Q(i).
   * @param left Primeiro valor.
   * @param right Segundo valor.
   * @return true quando as partes reais e imaginárias coincidem.
   */
  SYMMATH_API friend bool operator==(const GaussianValue& left, const GaussianValue& right);

  /**
   * @details Testa se o valor é o zero exato.
   * @return true quando re e im são zero.
   */
  SYMMATH_API bool is_zero() const;

 private:
  /**
   * @details Cria um valor gaussiano a partir das partes.
   * @param real_part Parte real.
   * @param imaginary_part Parte imaginária.
   */
  SYMMATH_API GaussianValue(Rational real_part, Rational imaginary_part);
  /**
   * @details Fábrica de valor gaussiano usada internamente.
   * @param real_part Parte real.
   * @param imaginary_part Parte imaginária.
   */
  friend SYMMATH_API GaussianValue gaussian_value(Rational real_part, Rational imaginary_part);

  Rational real_{};
  Rational imaginary_{};
};

/**
 * @details Cria um valor gaussiano a partir das partes reais.
 * @param real_part Parte real.
 * @param imaginary_part Parte imaginária.
 * @return Valor em Q(i).
 */
SYMMATH_API GaussianValue gaussian_value(Rational real_part, Rational imaginary_part);

/**
 * @details Nega um valor gaussiano.
 * @param value Valor negado.
 * @return Valor oposto em Q(i).
 */
SYMMATH_API GaussianValue gaussian_neg(const GaussianValue& value);
/**
 * @details Soma dois valores gaussianos.
 * @param left Primeiro somando.
 * @param right Segundo somando.
 * @return Soma em Q(i).
 */
SYMMATH_API GaussianValue gaussian_add(const GaussianValue& left, const GaussianValue& right);
/**
 * @details Subtrai dois valores gaussianos.
 * @param left Minuendo.
 * @param right Subtraendo.
 * @return Diferença em Q(i).
 */
SYMMATH_API GaussianValue gaussian_sub(const GaussianValue& left, const GaussianValue& right);
/**
 * @details Multiplica dois valores gaussianos.
 * @param left Primeiro fator.
 * @param right Segundo fator.
 * @return Produto em Q(i).
 */
SYMMATH_API GaussianValue gaussian_mul(const GaussianValue& left, const GaussianValue& right);
/**
 * @details Divide dois valores gaussianos por racionalização exata.
 * @param numerator Numerador.
 * @param denominator Divisor.
 * @return Quociente; nullopt quando o divisor é zero.
 */
SYMMATH_API std::optional<GaussianValue> gaussian_div(const GaussianValue& numerator,
                                                      const GaussianValue& denominator);
/**
 * @details Eleva um valor gaussiano a potência inteira.
 * @param base Base.
 * @param exponent Expoente.
 * @return Potência; nullopt quando base zero com expoente negativo.
 */
SYMMATH_API std::optional<GaussianValue> gaussian_pow(const GaussianValue& base,
                                                      unsigned long long exponent);
/**
 * @details Eleva um valor gaussiano a potência inteira com expoente assinado [D-04].
 * @param base Base.
 * @param exponent Expoente assinado.
 * @return Potência; nullopt quando base zero com expoente negativo (0^negativo).
 * @note Face irmã de `gaussian_pow` (expoente unsigned): nome distinto evita a ambiguidade
 * de sobrecarga com literal inteiro. Expoente não negativo delega a `gaussian_pow`;
 * negativo recíproca por `gauss_inv` (magnitude tratada em unsigned, segura p/ LLONG_MIN).
 */
SYMMATH_API std::optional<GaussianValue> gaussian_pow_signed(const GaussianValue& base,
                                                              long long exponent);

/**
 * @details Colapsa um valor gaussiano para Rational quando a parte imaginária é zero.
 * @param value Valor examinado.
 * @return Racional quando im == 0; nullopt caso contrário.
 */
SYMMATH_API std::optional<Rational> gaussian_collapsed_rational(const GaussianValue& value);
/**
 * @details Converte um valor gaussiano para double quando colapsa para Rational em alcance.
 * @param value Valor examinado.
 * @return Valor double; nullopt quando im != 0 ou fora do alcance.
 */
SYMMATH_API std::optional<double> gaussian_to_double(const GaussianValue& value);

}  // namespace symmath