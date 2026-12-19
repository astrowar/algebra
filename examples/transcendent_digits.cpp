// transcendent_digits — DIGITIZAÇÃO HONESTA de pi e e SEM aproximar com double.
//
// [CONTEXO] Este exemplo é um exercicio AUTO-CONTIDO de aritmetica exata e permanece valido apos
// a missão [TRANSCENDENTES] (passo 3 do roadmap): a lib passou a guardar a digitização de pi/e
// BRUTOS em include/symmath/numeric/transcendent.hpp (aproximacao double rotulada Machine-
// Approximation, cotas rigorosas — ver docs/transcendentes_digitados.md). A recusahistorica
// <transcendent_not_digitized> sobrevive apenas nas formas COMPOSTAS ([ADIADO] documentado).
// Aqui os digitos sao calculados com aritmética EXATA de inteiros (Integer/gcd da API pública)
// via séries truncadas cuja causa de parada é o PRÓPRIO termo omitido — erro ACOTADO por teorema,
// nunca palpite:
//
//   pi = 16*arctan(1/5) - 4*arctan(1/239)          (Machin, 1706)
//        arctan(1/x) = soma_k (-1)^k / ((2k+1)*x^(2k+1))
//        serie ALTERNANTE => erro da truncagem < primeiro termo nao somado (critério de Leibniz).
//   e  = soma_k 1/k!   => resto < 2 * proximo termo (majorado pela geométrica de razão <= 1/(k+2)).
//
// Paramos quando o próximo termo é < 10^-(DIGITOS+8): cada dígito publicado carrega folga de 8
// casas contra arraste do erro de truncamento. Autovalidação: os dígitos calculados são comparados
// contra as constantes de referência canônicas (convenção já usada no corpus/REPL).
//
// Compilar: g++ -std=c++23 -O2 -Iinclude examples/transcendent_digits.cpp build/libsymmath.a -o evidence/transcendent_digits.exe
// Executar: evidence/transcendent_digits.exe
#include <symmath/symmath.hpp>

#include <cstdio>
#include <string>

using symmath::Integer;

namespace {

constexpr unsigned kDigits = 30;      // dígitos decimais publicados após a vírgula
constexpr long long kGuardPow = 8;    // folga de 8 casas além dos published digits

// Fração p/q com q > 0 sempre normalizada (gcd aplicado; sinal mora no numerador).
struct Frac {
  Integer num{0};
  Integer den{1};
};

Frac make_frac(Integer num, Integer den) {
  const Integer g = symmath::igcd(num.abs(), den);   // gcd(0,x)=x; den > 0 por construção das séries
  if (!g.is_zero()) { num = num / g; den = den / g; }
  return Frac{num, den};
}

Frac add_frac(const Frac& a, const Frac& b) {
  return make_frac(a.num * b.den + b.num * a.den, a.den * b.den);
}

Frac sub_frac(const Frac& a, const Frac& b) {
  return make_frac(a.num * b.den - b.num * a.den, a.den * b.den);
}

bool below_eps(const Frac& term, unsigned extra) {
  // |term| < 1/10^(kDigits+extra)  <=>  |num| * 10^(kDigits+extra) < den
  const Integer scale = Integer(10).pow(kDigits + extra);
  return term.num.abs() * scale < term.den;
}

// Serie alternante de Leibniz para arctan(1/x); erros: teto = proximo termo NAO somado (< eps).
Frac arctan_inverse(long long x, unsigned extra_guard) {
  const Integer base(x);
  Frac acc;
  for (unsigned k = 0;; ++k) {
    
    const Frac term{Integer(1), Integer(static_cast<long long>(2 * k + 1)) * base.pow(static_cast<unsigned>(2 * k + 1))};
    if (below_eps(term, extra_guard)) break;   // termo omitido < eps: erro total < eps
    acc = (k % 2 == 0) ? add_frac(acc, term) : sub_frac(acc, term);
  }
  return acc;
}

// e = soma 1/k!: mantem o fatorial corrente e para quando 1/k! < eps.
Frac e_series(unsigned extra_guard) {
  Frac acc;            // 0
  Frac term{Integer(1), Integer(1)};   // 1/0!
  Integer factorial{1};
  for (unsigned k = 0;; ++k) {
    if (below_eps(term, extra_guard)) break;
    acc = add_frac(acc, term);
    factorial = factorial * Integer(static_cast<long long>(k + 1));
    term = make_frac(Integer(1), factorial);
  }
  return acc;
}

// Extrai os kDigits primeiros dígitos decimais de |frac| por divisao longa EXATA de inteiros.
std::string decimal_digits(const Frac& frac) {
  const Integer quotient = frac.num / frac.den;              // parte inteira (pi: 3, e: 2)
  Integer remainder = frac.num % frac.den;                   // >= 0 (num > 0 nos nossos casos)
  std::string out = quotient.to_decimal();
  out += ".";
  for (unsigned i = 0; i < kDigits; ++i) {
    const symmath::IntegerDivision step = (remainder * Integer(10)).divmod(frac.den);
    out += static_cast<char>('0' + step.quotient.to_long_long());   // digito 0..9 coube em long long
    remainder = step.remainder;
  }
  return out;
}

}  // namespace

int main() {
  std::printf("digitizacao por series TRUNCADAS com erro acotado pelo proximo termo\n");
  std::printf("(aritmetica exata de inteiros; sem double no caminho; guard = %d casas)\n\n",
              static_cast<int>(kGuardPow));

  // pi = 16*arctan(1/5) - 4*arctan(1/239)  (Machin). Cada arctan: erro < 10^-(30+8).
  Frac a5 = arctan_inverse(5, kGuardPow);
  Frac a239 = arctan_inverse(239, kGuardPow);
  const Frac pi = make_frac(Integer(16) * a5.num * a239.den - Integer(4) * a239.num * a5.den,
                            a5.den * a239.den);
  const Frac e = e_series(kGuardPow);

  const std::string pi_s = decimal_digits(pi);
  const std::string e_s = decimal_digits(e);

  // AUTVALIDACAO contra as constantes canonicas (mesma convencao dos goldens do corpus REPL):
  // pi = 3.141592653589793238462643383279...
  // e  = 2.718281828459045235360287471352...
  const char* const pi_ref = "3.141592653589793238462643383279";
  const char* const e_ref = "2.718281828459045235360287471352";
  const bool pi_ok = pi_s.compare(0, 32, pi_ref) == 0;
  const bool e_ok = e_s.compare(0, 32, e_ref) == 0;

  std::printf("pi ~ %s   [%s vs referencia: %s]\n", pi_s.c_str(), pi_ok ? "CONFERE" : "DIVERGE",
              pi_ok ? "ok" : "FALHA");
  std::printf("e  ~ %s   [%s vs referencia: %s]\n", e_s.c_str(), e_ok ? "CONFERE" : "DIVERGE",
              e_ok ? "ok" : "FALHA");
  std::printf("\naviso: isto e aproximacao COMPUTADA (erro demonstravel < proximo termo),\n"
              "nao digitizacao embutida na lib — a recusa <transcendent_not_digitized> do REPL\n"
              "permanece honesta ate haver face oficial de digitizacao (docs/machine_precision.md).\n");
  return (pi_ok && e_ok) ? 0 : 1;
}