// num_detail.hpp — helpers privados do módulo numeric-solver (FASE 5b).
//
// NÃO é API pública: vive sob src/numeric/ e pertence à linha numeric-solver do manifesto.
// Concentra a mecânica que value/roots/integrate/sum/ode/optimize compartilham, sem segunda verdade:
//   * aritmética exata de racionais → internal/poly_canon (canon_rat_*);
//   * PONTOS NOTÁVEIS ÚNICOS → fn_notable_value() abaixo, consumida TAMBÉM por calculus
//     (calc_detail::notable_fn_value e limit_detail::fn_exact_value delegam para cá): pontos em
//     ZERO têm dona-única em internal/fn_catalog.cpp; valores fora-de-zero em ângulos notáveis
//     (TRG-03 + inversas) têm dona-única em internal/notable_angles.cpp ([GAP-AX/SHC-088]);
//     ambos os lados são camadas delegantes — nenhuma tabela é duplicada;
//   * avaliação EXATA em ponto racional (trajetória determinística: racionais, potências inteiras,
//     pontos notáveis) e amostragem double separada (método numérico vê AMOSTRAS, nunca provas).
//
// Dobra numérica na trajetória exata: proibida. O que não reduz exatamente devolve nullopt —
// ausência honesta, nunca palpite. A amostragem double serve métodos adaptativos cujas cotas são
// Estimated/Unknown por construção (D10/D29).
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/gaussian_value.hpp"   // [P1-a] trajetória Q(i): dona única do par
#include "symmath/numeric/value.hpp"         // NumericOptions (effective_digits)
#include "symmath/core/identifier.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace num_detail {

// DIGITIZAÇÃO DOUBLE ÚNICA de FnKind(kind) em arg (cmath + série de Taylor de Si):
// o núcleo que n_evaluate (fold_fn_trans) e numv_eval (transcendent) partilham — antes
// só o primeiro tinha tabela e o segundo recusava todo nó Fn. Tri-estado: Value (valor
// finito), Unsupported (Ei/PolyGamma/relacionais: fora da tabela), DomainError
// (log<=0, |arg|>1 em arcsin/arccos, resultado não-finito).
struct FnDigitization {
  enum class Status { Value, Unsupported, DomainError } status = Status::Unsupported;
  double value = 0.0;
};
FnDigitization fn_double(FnKind kind, double arg);

// DIGITIZAÇÃO DOUBLE bivariada (Beta via Γ·Γ/Γ e Binomial inteiro): mesmo
// tri-estado de fn_double. DomainError em polo/argumento fora do domínio
// (Beta com Γ em polo; Binomial não-inteiro, k<0 ou k>n, ou |n| além do teto).
FnDigitization fn_double_2arg(FnKind kind, double a, double b);

// ψ(z) = Γ′(z)/Γ(z) para z real finito fora dos polos (inteiros ≤ 0 ⇒ nullopt):
// assintótica + recorrência ψ(z+1) = ψ(z) + 1/z (dona única, num_detail.cpp).
// Consumida pela cota de Lipschitz de Γ em numv (derivada = ψ·Γ).
std::optional<double> digamma_real(double z);

// ψ₁(z) = Γ″(z)/Γ(z) − ψ(z)² (trigamma) para z real fora dos polos:
// recorrência ψ₁(z) = ψ₁(z+1) + 1/z² até z>=8 e assintótica. Consumida pela
// cota de Lipschitz de polygamma(0, z) em numv.
std::optional<double> trigamma_real(double z);

// PONTO NOTÁVEIS ÚNICO do projeto: valor EXATO e RACIONAL de FnKind(kind) em argument quando o par
// está no catálogo demonstrável {sen/tan/sinh/tanh/arcsen/arctan/abs/piso em 0 = 0; cos/cosh/exp em
// 0 = 1; log em 1 = 0}. Fora do catálogo => nullopt (arccos(0)=pi/2 não é racional: fica de fora).
std::optional<Rational> fn_notable_value(FnKind kind, const Rational& argument);

// Avaliação EXATA de expr em var=ponto: só aritmética racional determinística + pontos notáveis.
// Symbols livres, constantes (pi), Numeric (ilha opt-in), expoentes fracos e formas fora da
// aritmética devolvem nullopt — quem chama decide o fallback honesto.
std::optional<Rational> eval_exact(const Expression& expr, const Expression& var,
                                   const Rational& point);

// Amostragem DOUBLE da mesma árvore em ponto racional (-ilha- das funções elementares via cmath).
// Retorna o valor mesmo quando não-finito (inf/NaN de polos é SINAL para os métodos, não erro);
// nullopt apenas quando a forma não é amostrável. Quem usa trata não-finito como singularidade.
std::optional<double> sample_double(const Expression& expr, const Expression& var,
                                    const Rational& point);

// [SPRINT-2/L2] Amostragem com coordenas PARCIALMENTE vinculadas: cada par resolve um símbolo do
// integrando que NÃO é a variável corrente (integração iterada: coordenadas externas já amostradas
// alimentam o painel interno). Sem bindings o caminho é idêntico ao de sample_double.
std::optional<double> sample_double_with(const Expression& expr, const Expression& var,
                                         const Rational& point,
                                         const std::vector<std::pair<Expression, Rational>>& bindings);

// Representante RACIONAL de um double com `digits` casas decimais (teto DERIVADO da config de
// precisão da máquina — binary64: teto 15 dígitos/magnitude 1e12; docs/machine_precision.md).
// O denominador 10^digits mantém a perda de precisão VISÍVEL (D7) em vez de silenciosa. nullopt
// para não-finito ou magnitude >= 1e12 (explosão de representação, ausência honesta).
std::optional<Rational> rational_of_double(double value, long long digits);

// Rational -> double quando numerador/denominador cabem em long long; além da ilha, a conversão
// segue pela divisão exata de Integer (parte inteira + fração binária truncada em 60 bits,
// erro <2^-60 dominado pela unidade decimal declarada — só amostragem jamais prova); nullopt
// apenas fora do alcance útil de double. Conversão de leitura para métodos que amostram em
// ponto flutuante (nunca entra em prova).
std::optional<double> rational_to_double(const Rational& value);

// Potência inteira exata |n| <= 64 de base racional (negativa exige base != 0); nullopt fora disso.
// [SHC-046] Teto de word-size na BASE: componente com bit_length > 4096 (mesmo precedente
// canônico de integer_root) devolve nullopt — ausência de recursos declarada, nunca bigint sem cota.
// [CONSTREF] base por const&: o corpo só LÊ a base (numerator()/denominator() já devolvem cópias
// controladas); por valor, cada chamada com lvalue pagava uma cópia de Rational — com limbs além
// do inline (>64 bits) isso alocava heap par por chamada nos laços quentes de eval/roots.
std::optional<Rational> exact_power(const Rational& base, long long exponent);

// Potência RACIONAL exata (b)^(m/n) com raiz EXATA de base racional: a raiz n-ésima de numerador
// e denominador deve ser inteiro exato (base negativa só admite índice ímpar — único ramo real).
// Auto-conferido elevando o candidato de volta a n. Teto simétrico ao inteiro: |m|,n <= 64.
// Ausência honesta quando a raiz não é exata (√2 fica estrutural, jamais aproximado).
std::optional<Rational> exact_rational_power(const Rational& base, const Rational& exponent);

// EvEqual(l,r) entra como l-r; expressão solta entra como f=0 pressuposto. Nulo => nullopt;
// lados != 2 em igualdade também. Consumido por roots.find_root e solver/numeric.bracketed_root
// (uma única leitura do contrato "equação ou função" entre os módulos numéricos).
std::optional<Expression> equation_as_function(const Expression& entry);

// Identificadores dos nós Symbol DISTINTOS da árvore (percorrido pré-ordem determinístico,
// sem duplicatas). Vazio = nenhuma variável livre visível (constantes não são Symbol).
std::vector<Identifier> free_symbol_ids(const Expression& expression);

// [P1-a] Trajetória GAUSSIANA EXATA: reconhece apenas LITERAIS puros em Q(i) — constant("I"),
// racionais, Complex com partes achatáveis e combinações Add/Mul/Pow-inteiro até profundidade 8
// (mesma política de reconhecimento do lit_of_depth de algebra/complex.cpp; símbolos livres,
// transcendententes e formas fora ficam FORA => nullopt, ausência honesta).
// A ARITMÉTICA é a dona única (core/gaussian_value.hpp sobre internal/gauss_detail.hpp —
// canon_rat_*): nada de segunda verdade aqui. Consumido por numeric/value.cpp (n_value_complex).
std::optional<GaussianValue> eval_gauss(const Expression& expression);

// Dígitos efetivos de uma NumericOptions: accuracy_digits quando declarado, senão
// working_digits; piso 1 e teto machine_working_digits() (binary64 → 15 histórico).
// Versão ÚNICA — antes vivia como cópia idêntica em numeric/{integrate,roots,optimize}.cpp
// (e como node_digits em ode.cpp); roots/optimize ignoravam accuracy_digits, o que a
// unificação corrige. OdeOptions herda NumericOptions, logo serve para os dois.
long long effective_digits(const NumericOptions& options);

// 10^-digits como Rational exato (unidade decimal de digitalização de bordas).
// Antes vivia como cópia idêntica em numeric/{integrate,ode,optimize,roots}.cpp.
Rational decimal_unit(long long digits);

}  // namespace num_detail
}  // namespace symmath