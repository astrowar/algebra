// special_values.cpp — ver special_values.hpp.
#include "internal/special_values.hpp"

#include "internal/ast_args.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/notable_angles.hpp"
#include "internal/poly_canon.hpp"

#include <climits>

#include "symmath/core/constants.hpp"

namespace symmath {
// is_number/flatten_*: versões únicas em ast_args.hpp/poly_canon.hpp.

bool canonically_is(const Expression& expr, long long value) {
  CanonBudget budget{256};
  const auto poly = canon_polynomial(expr, Assumptions{}, budget);
  if (!poly) return false;
  if (poly->empty()) return value == 0;  /* polinômio zero: nenhum termo */
  if (poly->size() != 1) return false;
  const auto& only = *poly->begin();
  return only.first.empty() && only.second == Rational{value};
}

// Valores especiais EXATOS e incondicionais em ARGUMENTO NUMÉRICO (literal ou canonicamente
// provado — exp(0*x) ≡ 1, sin(x-x) ≡ 0). Os múltiplos racionais de π
// (π/2, π, π/4…) vivem em pi_special_value_rule mais abaixo (TRG-03): ali o átomo pi() é
// reconhecido estruturalmente, sem valor numérico no nó.
// Números de Bernoulli exatos (Akiyama–Tanigawa sobre Rational). B_0=1, B_1=-1/2,
// B_{2m+1}=0 (m>=1). Cap |n|<=20 no chamador: a tabela é computada sob demanda,
// sem tabela estática duplicada.
Rational bernoulli_number(long long n) {
  std::vector<Rational> a(static_cast<std::size_t>(n) + 1);
  for (long long m = 0; m <= n; ++m) {
    a[static_cast<std::size_t>(m)] = Rational(1, m + 1);
    for (long long j = m; j >= 1; --j)
      a[static_cast<std::size_t>(j - 1)] = canon_rat_mul(
          Rational(j), canon_rat_sub(a[static_cast<std::size_t>(j - 1)], a[static_cast<std::size_t>(j)]));
  }
  return a[0];
}

// zeta(s) em inteiro s, s!=1 (polo: ausência honesta). ORÇAMENTO (decisão do
// dono): teto para regras que precisam de Bernoulli — não é limite da função.
// Subido de 20 para 50 após medição: Akiyama–Tanigawa até B_50 custa ~32 ms
// (caminho raro, sob demanda — SEM tabela estática, logo ROM não é o custo) e
// intermediários têm ≤ 89 bits. Pares negativos viram 0 SEM consultar Bernoulli
// (vale p/ qualquer magnitude); demais inteiros além de |s|<=50 preservam o átomo.
std::optional<Expression> zeta_integer_value(const Rational& s) {
  if (!s.is_integer() || !s.numerator().fits_long_long()) return std::nullopt;
  const long long value = s.numerator().to_long_long();
  if (value == 1) return std::nullopt;
  if (value < 0 && value % 2 == 0) return number(0);  // zero trivial, sem Bernoulli
  if (value < -50 || value > 50) return std::nullopt;
  if (value == 0) return canon_rat_expr(Rational(-1, 2));
  if (value < 0) {
    const long long n = -value;
    const Rational numerator = canon_rat_neg(bernoulli_number(n + 1));
    const auto quotient = canon_rat_div(numerator, Rational(n + 1));
    return quotient ? std::optional<Expression>(canon_rat_expr(*quotient)) : std::nullopt;
  }
  if (value % 2 != 0) return std::nullopt;
  const long long m = value / 2;
  Rational factorial(1);
  for (long long k = 2; k <= value; ++k) factorial = canon_rat_mul(factorial, Rational(k));
  Rational two_pow(1);
  for (long long k = 0; k < value; ++k) two_pow = canon_rat_mul(two_pow, Rational(2));  // 2^{2m}
  const auto coeff = canon_rat_div(canon_rat_mul(bernoulli_number(value), two_pow),
                                    canon_rat_mul(Rational(2), factorial));
  if (!coeff) return std::nullopt;
  const Rational signed_coeff = (m % 2 == 1) ? *coeff : canon_rat_neg(*coeff);  // (-1)^{m+1}
  return make_mul({canon_rat_expr(signed_coeff), pow(pi(), number(value))});
}

// Fatorial exato em Rational (n >= 0; cap de orçamento no chamador).
Rational factorial_rat(long long n) {
  Rational result(1);
  for (long long k = 2; k <= n; ++k) result = canon_rat_mul(result, Rational(k));
  return result;
}

// gamma em racional: inteiro n >= 1 → (n-1)!; meia-inteiro k+1/2 (k >= 0) →
// (2k)!/(4^k·k!)·√π. Polo (inteiro <= 0) e demais racionais: átomo preservado.
// Orçamento provisório 20 (mesmo padrão de Bernoulli — fatorial é barato, mas o
// teto segue a política de dobra até medição de ROM).
std::optional<Expression> gamma_rational_value(const Rational& arg) {
  if (!arg.numerator().fits_long_long() || !arg.denominator().fits_long_long()) return std::nullopt;
  const long long num = arg.numerator().to_long_long();
  const long long den = arg.denominator().to_long_long();
  if (den == 1) {
    if (num < 1 || num > 20) return std::nullopt;  // polo em num <= 0
    return canon_rat_expr(factorial_rat(num - 1));
  }
  if (den == 2 && num >= 1 && num % 2 == 1 && num <= 41) {  // k+1/2, k = (num-1)/2 <= 20
    const long long k = (num - 1) / 2;
    Rational four_pow(1);
    for (long long i = 0; i < k; ++i) four_pow = canon_rat_mul(four_pow, Rational(4));
    const auto coeff = canon_rat_div(factorial_rat(2 * k),
                                     canon_rat_mul(four_pow, factorial_rat(k)));
    if (!coeff) return std::nullopt;
    return make_mul({canon_rat_expr(*coeff), pow(pi(), rational(1, 2))});
  }
  return std::nullopt;
}

// beta(m, n): inteiros positivos → (m-1)!(n-1)!/(m+n-1)!; um argumento 1/2 e o
// outro inteiro n >= 1 → racional puro (√π cancela); Beta(1/2,1/2) = π.
// Demais racionais/polos: átomo preservado. Orçamento provisório: argumentos <= 20.
std::optional<Expression> beta_rational_value(const Rational& a, const Rational& b) {
  if (!a.numerator().fits_long_long() || !a.denominator().fits_long_long() ||
      !b.numerator().fits_long_long() || !b.denominator().fits_long_long())
    return std::nullopt;
  const auto is_pos_int = [](const Rational& r, long long& out) {
    if (!r.is_integer() || r.numerator().to_long_long() < 1 || r.numerator().to_long_long() > 20)
      return false;
    out = r.numerator().to_long_long();
    return true;
  };
  const auto is_half = [](const Rational& r) {
    return r.denominator().to_long_long() == 2 && r.numerator().to_long_long() % 2 == 1 &&
           r.numerator().to_long_long() >= 1 && r.numerator().to_long_long() <= 41;
  };
  if (a == Rational(1, 2) && b == Rational(1, 2)) return pi();  // Beta(1/2, 1/2) = π
  long long ma = 0, mb = 0;
  if (is_pos_int(a, ma) && is_pos_int(b, mb)) {
    const auto value = canon_rat_div(canon_rat_mul(factorial_rat(ma - 1), factorial_rat(mb - 1)),
                                     factorial_rat(ma + mb - 1));
    return value ? std::optional<Expression>(canon_rat_expr(*value)) : std::nullopt;
  }
  long long n = 0;
  long long k = -1;  // meia-inteiro k+1/2 no outro argumento
  if (is_half(a) && is_pos_int(b, n)) k = (a.numerator().to_long_long() - 1) / 2;
  else if (is_half(b) && is_pos_int(a, n)) k = (b.numerator().to_long_long() - 1) / 2;
  if (k < 0) return std::nullopt;
  // Beta(k+1/2, n) = (2k)!·4^n·(n+k)!·(n-1)! / (4^k·k!·(2n+2k)!) — RACIONAL:
  // os √π de Γ(k+1/2) e Γ(n+k+1/2) se cancelam (medido: Beta(1/2,2)=4/3).
  // Razão das potências de 4: 4^(n+k)/4^k = 4^n (não 4^(n-k) — medido).
  Rational four_pow(1);
  for (long long i = 0; i < n; ++i) four_pow = canon_rat_mul(four_pow, Rational(4));
  const auto coeff = canon_rat_div(
      canon_rat_mul(canon_rat_mul(factorial_rat(2 * k), factorial_rat(n + k)), factorial_rat(n - 1)),
      canon_rat_mul(factorial_rat(2 * n + 2 * k), factorial_rat(k)));
  if (!coeff) return std::nullopt;
  return canon_rat_expr(canon_rat_mul(*coeff, four_pow));
}

// digamma ψ(z) = Γ′(z)/Γ(z) em racional positivo: inteiro n >= 1 → H(n-1) − γ;
// meia-inteiro k+1/2 → Σ_{j=1}^{k} 2/(2j-1) − γ − 2·ln 2. Polos (inteiro <= 0) e
// demais racionais: átomo preservado. Orçamento provisório 20.
std::optional<Expression> digamma_rational_value(const Rational& arg) {
  if (!arg.numerator().fits_long_long() || !arg.denominator().fits_long_long() ||
      arg.numerator().to_long_long() < 1)
    return std::nullopt;
  const long long num = arg.numerator().to_long_long();
  const long long den = arg.denominator().to_long_long();
  std::vector<Expression> terms;
  if (den == 1) {
    if (num > 20) return std::nullopt;
    Rational harmonic(0);
    for (long long k = 1; k < num; ++k) harmonic = canon_rat_add(harmonic, Rational(1, k));
    if (!harmonic.is_zero()) terms.push_back(canon_rat_expr(harmonic));
  } else if (den == 2 && num % 2 == 1 && (num - 1) / 2 <= 20) {
    const long long k = (num - 1) / 2;
    Rational odd_sum(0);
    for (long long j = 1; j <= k; ++j) odd_sum = canon_rat_add(odd_sum, Rational(2, 2 * j - 1));
    if (!odd_sum.is_zero()) terms.push_back(canon_rat_expr(odd_sum));
    terms.push_back(make_mul({number(-2), log(number(2))}));
  } else {
    return std::nullopt;
  }
  terms.push_back(make_mul({number(-1), constant("gamma")}));
  return make_add(terms);
}

std::optional<Expression> special_value_rule(const Expression& node) {
  // [CAT-C] valores notáveis VIA CATÁLOGO (TRA-11 ≡ TRA-43 fundidos em fn_catalog): o dado
  // (Zero/One em 0, log_at_one) tem UM dono; a lógica de matching permanece aqui uma só vez.
  if (node.fn_kind() == FnKind::ZetaDeriv && ast_arg_count(node) == 2) {
    // ζ'(0) = -½·ln(2π); ζ'(-2n) = (-1)^n (2n)!/(2·(2π)^{2n}) · ζ(2n+1)
    // (derivada da equação funcional; só o termo do seno sobrevive).
    const auto order = ast_arg_at(node, 0).try_rational();
    const auto s_lit = ast_arg_at(node, 1).try_rational();
    if (order && s_lit && order->is_integer() && order->numerator().fits_long_long() &&
        order->numerator().to_long_long() == 1 && s_lit->is_integer() &&
        s_lit->numerator().fits_long_long()) {
      const long long sv = s_lit->numerator().to_long_long();
      if (sv == 0) return make_mul({canon_rat_expr(Rational(-1, 2)), log(make_mul({number(2), pi()}))});
      if (sv < 0 && sv % 2 == 0 && sv >= -50) {
        const long long n = -sv / 2;  // s = -2n, n>=1
        Rational factorial(1);
        for (long long k = 2; k <= 2 * n; ++k) factorial = canon_rat_mul(factorial, Rational(k));
        Rational two_pow(1);
        for (long long k = 0; k < 2 * n; ++k) two_pow = canon_rat_mul(two_pow, Rational(2));
        const auto coeff = canon_rat_div(factorial, canon_rat_mul(two_pow, Rational(2)));
        if (coeff) {
          const Rational signed_coeff = (n % 2 == 1) ? canon_rat_neg(*coeff) : *coeff;  // (-1)^n
          return make_mul({canon_rat_expr(signed_coeff), pow(pi(), number(-2 * n)),
                           make_fn(FnKind::Zeta, {number(2 * n + 1)})});
        }
      }
    }
    return std::nullopt;
  }
  if (node.fn_kind() == FnKind::PolyGamma && ast_arg_count(node) == 2) {
    const auto order = ast_arg_at(node, 0).try_rational();
    const auto z_lit = ast_arg_at(node, 1).try_rational();
    if (order && z_lit && order->is_integer() && order->numerator().fits_long_long() &&
        order->numerator().to_long_long() == 0)
      if (const auto folded = digamma_rational_value(*z_lit)) return folded;
    return std::nullopt;
  }
  if (node.fn_kind() == FnKind::Binomial && ast_arg_count(node) == 2) {
    // C(n,k) exato para inteiros 0<=k<=n (orçamento n<=2000, espelho do teto do
    // fn_double_2arg): produto multiplicativo com redução por gcd a cada passo,
    // intermediário sempre inteiro. Fora: k<0, k>n ou n>n-teto => átomo preservado.
    const auto n_lit = ast_arg_at(node, 0).try_rational();
    const auto k_lit = ast_arg_at(node, 1).try_rational();
    if (n_lit && k_lit && n_lit->is_integer() && k_lit->is_integer() &&
        n_lit->numerator().fits_long_long() && k_lit->numerator().fits_long_long()) {
      const long long n = n_lit->numerator().to_long_long();
      const long long k0 = k_lit->numerator().to_long_long();
      if (n >= 0 && k0 >= 0 && k0 <= n && n <= 2000) {
        const long long k = std::min(k0, n - k0);
        Rational acc(1);
        for (long long i = 1; i <= k; ++i) {
          const auto step = canon_rat_div(canon_rat_mul(acc, Rational(n - k + i)), Rational(i));
          if (!step) return std::nullopt;
          acc = *step;  // divisão exata a cada passo: C(n-k+i, i) inteiro
        }
        return canon_rat_expr(acc);
      }
    }
    return std::nullopt;
  }
  if (node.fn_kind() == FnKind::Beta && ast_arg_count(node) == 2) {
    const auto a_lit = ast_arg_at(node, 0).try_rational();
    const auto b_lit = ast_arg_at(node, 1).try_rational();
    if (a_lit && b_lit)
      if (const auto folded = beta_rational_value(*a_lit, *b_lit)) return folded;
    return std::nullopt;
  }
  if (ast_arg_count(node) != 1) return std::nullopt;
  const Expression arg = ast_arg_at(node, 0);
  // zeta/gamma não vivem no catálogo (fn_spec ausente): regras próprias.
  if (node.fn_kind() == FnKind::Gamma) {
    if (const auto literal = arg.try_rational())
      if (const auto folded = gamma_rational_value(*literal)) return folded;
    return std::nullopt;
  }
  if (node.fn_kind() == FnKind::HarmonicNumber && ast_arg_count(node) == 1) {
    // H(n) inteiro: Σ 1/k exato (orçamento 20). H(k+1/2) = Σ_{j=1}^{k+1} 2/(2j-1) − 2·ln 2.
    if (const auto literal = arg.try_rational()) {
      if (literal->is_integer() && literal->numerator().fits_long_long()) {
        const long long n = literal->numerator().to_long_long();
        if (n >= 0 && n <= 20) {
          Rational sum(0);
          for (long long k = 1; k <= n; ++k) sum = canon_rat_add(sum, Rational(1, k));
          return canon_rat_expr(sum);
        }
        return std::nullopt;
      }
      if (literal->denominator().fits_long_long() && literal->numerator().fits_long_long() &&
          literal->denominator().to_long_long() == 2) {
        const long long num = literal->numerator().to_long_long();
        if (num >= 1 && num % 2 == 1 && (num - 1) / 2 <= 20) {
          const long long k = (num - 1) / 2;
          Rational sum(0);
          for (long long j = 1; j <= k + 1; ++j) sum = canon_rat_add(sum, Rational(2, 2 * j - 1));
          return make_add({canon_rat_expr(sum), make_mul({number(-2), log(number(2))})});
        }
      }
    }
    return std::nullopt;
  }
  if (node.fn_kind() == FnKind::Zeta) {
    if (const auto literal = arg.try_rational()) {
      if (const auto folded = zeta_integer_value(*literal)) return folded;
    }
    return std::nullopt;
  }
  const auto spec = internal::fn_spec(node.fn_kind());
  if (!spec) return std::nullopt;
  if (spec->at_zero != internal::NotableAtZero::Absent &&
      (is_number(arg, 0) || canonically_is(arg, 0)))
    return number(spec->at_zero == internal::NotableAtZero::Zero ? 0 : 1);
  if (node.fn_kind() == FnKind::Exp && is_number(arg, 1)) return euler();  /* exp(1) = e */
  if (node.fn_kind() == FnKind::Log) {
    if (spec->log_at_one && (is_number(arg, 1) || canonically_is(arg, 1))) return number(0);
    if (is_constant_named(arg, "e")) return number(1);
  }
  return std::nullopt;
}

// --- TRG-03: constante opaca π — tabela estrutural de valores especiais ---------------------
// Reconhece ângulo = u·π com u∈ℚ COLETADO da estrutura achatada (qualquer agrupamento de
// racionais em volta do átomo pi()); a forma expandida (Add de termos π-puros) soma os
// coeficientes racionais exatos. O que o canon polinomial JÁ colapsa não é reimplementado
// (somas top-level caem em fold_operates/trig_id_equal); aqui só se lê localmente o que falta
// para a tabela, sem inferência além da aritmética racional exata (ausência ≠ palpite).
// Pilha: iteração rasa, sem recursão própria (diretriz docs/size_ledger.md §8).
// Potencia racional exata de base racional por expoente inteiro pequeno (pi * 2^(-1),
// pi * 4^(-1) — a forma que o parser produz para pi/2, pi/4). Expoente fora de [-32, 32]
// ou base zero com expoente negativo => ausencia (sem overflow de bits).
std::optional<Rational> rational_integer_power(const Rational& base, const Rational& exponent) {
  if (!exponent.is_integer() || !exponent.numerator().fits_long_long()) return std::nullopt;
  const long long e = exponent.numerator().to_long_long();
  if (e < -32 || e > 32 || (base.is_zero() && e < 0)) return std::nullopt;
  Rational result(1);
  const Rational step = e >= 0 ? base : Rational(base.denominator(), base.numerator());
  for (long long k = 0; k < (e >= 0 ? e : -e); ++k) result = canon_rat_mul(result, step);
  return result;
}

std::optional<Rational> pi_coefficient(const Expression& angle) {
  std::vector<Expression> parts;
  if (angle.type() == NodeType::Add) parts = flatten_add(angle);
  else parts.push_back(angle);
  Rational total(0);
  for (const Expression& part : parts) {
    Rational factor(1);
    bool saw_pi = false;
    for (const Expression& piece : flatten_mul(part)) {
      const auto literal = piece.try_rational();
      if (literal) {
        factor = canon_rat_mul(factor, *literal);
      } else if (is_constant_named(piece, "pi")) {
        saw_pi = true;
      } else if (piece.type() == NodeType::Pow && ast_arg_count(piece) == 2) {
        const auto base = ast_arg_at(piece, 0).try_rational();
        const auto exponent = ast_arg_at(piece, 1).try_rational();
        if (base && exponent && rational_integer_power(*base, *exponent))
          factor = canon_rat_mul(factor, *rational_integer_power(*base, *exponent));
        else if (is_constant_named(ast_arg_at(piece, 0), "pi")) {
          if (exponent && exponent->is_integer() && exponent->numerator().to_long_long() == 1)
            saw_pi = true;
          else
            return std::nullopt;
        } else
          return std::nullopt;
      } else {
        return std::nullopt;   // símbolo livre ou outra folha: fora do domínio
      }
    }
    if (!saw_pi || factor.is_zero()) return std::nullopt;   // zero segue na tabela numérica
    total = canon_rat_add(total, factor);
  }
  return total.is_zero() ? std::nullopt : std::optional<Rational>(total);
}

// Resíduo EXATO mod período em [0, período): overflow guardado → ausência honesta.
// value mod P com value = n/d: (n mod d·P)/d — numerador reduzido pelo módulo escalado,
// denominador permanece d (Rational normaliza por gcd na fábrica).
std::optional<Rational> periodic_residue(const Rational& value, int period) {
  // Guarda ANTES de qualquer to_long_long() (denominador fora de long long trapa em
  // reject_overflow — mesmo bug que analysis::residue_mod tinha).
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
    return std::nullopt;
  const long long denominator = value.denominator().to_long_long();
  if (denominator > LLONG_MAX / period) return std::nullopt;
  const long long scale = denominator * period;
  long long rem = value.numerator().to_long_long() % scale;
  if (rem < 0) rem += scale;
  return Rational(rem, denominator);
}

// Tabela fecha em múltiplos racionais de π com valor RACIONAL (sem double no caminho simbólico,
// sem promotion Estimated→Rigorous). Períodos em unidades de π: sen/cos 2, tan 1.
// [GAP-AX/SHC-088] Camada DELEGANTE: as MARCAS e os valores inteiros têm dona-única em
// internal/notable_angles.cpp (compartilhada com calculus/calc_detail.cpp); aqui permanece o
// leitor do ângulo + resíduo. Polos (tan ≡ ½ mod 1) e k fora das marcas = ausência
// (nunca palpite, nunca infinito fabricado). Zero superfície pública.
std::optional<Expression> pi_special_value_rule(const Expression& node) {
  if (ast_arg_count(node) != 1) return std::nullopt;
  const auto coefficient = pi_coefficient(ast_arg_at(node, 0));  // ângulo = u·π, u ∈ ℚ
  if (!coefficient) return std::nullopt;
  const FnKind kind = node.fn_kind();
  const auto residue = periodic_residue(*coefficient, kind == FnKind::Tan ? 1 : 2);
  if (!residue) return std::nullopt;                         // fora do domínio Q: ausência
  return internal::pi_special_at(kind, *residue);            // [GAP-AX/SHC-088] marcas/valores: dona única
}

// pi_scaled: versão única em special_values.hpp.

// Inversas trigonométricas em pontos notáveis: DADOS dona-única em
// internal/notable_angles (kMagRows/kRawRows); aqui só a política de ramo — flip de sinal
// nas funções ímpares (arcsin/arctan); arccos NÃO é ímpar, usa linhas cruas explícitas.
std::optional<Expression> inverse_value_rule(const Expression& node) {
  if (node.type() != NodeType::Fn || ast_arg_count(node) != 1) return std::nullopt;
  const FnKind kind = node.fn_kind();
  if (kind != FnKind::ArcSin && kind != FnKind::ArcCos && kind != FnKind::ArcTan)
    return std::nullopt;
  const Expression arg = ast_arg_at(node, 0);
  if (const auto raw = internal::inverse_raw_row(kind, arg)) return pi_scaled(raw->first, raw->second);
  bool flip = false;
  Expression magnitude = arg;
  if (kind != FnKind::ArcCos && arg.type() == NodeType::Rational) {
    const Rational value = arg.rational_value();
    if (value.is_negative()) {
      flip = true;
      magnitude = canon_rat_expr(Rational(value.numerator().abs(), value.denominator()));
    }
  }
  const auto row = internal::inverse_mag_row(kind, magnitude);
  if (!row) return std::nullopt;
  return pi_scaled(flip ? -row->first : row->first, row->second);
}

// Infinito (Extended) em Fn: exp(+inf)=+inf, exp(-inf)=0, log(+inf)=+inf. log(-inf) e
// sin/cos/tan(inf) sao INDEFINIDOS — ausencia (nunca fabricar valor). Somente esses tres.
std::optional<Expression> extended_fn_value(FnKind kind, ExtendedKind infinity) {
  switch (infinity) {
    case ExtendedKind::PosInfinity:
      if (kind == FnKind::Exp || kind == FnKind::Log || kind == FnKind::Ei ||
          kind == FnKind::Abs || kind == FnKind::Sinh || kind == FnKind::Cosh)
        return positive_infinity();
      if (kind == FnKind::Erf) return number(1);
      if (kind == FnKind::Si) return pi_scaled(1, 2);
      return std::nullopt;
    case ExtendedKind::NegInfinity:
      if (kind == FnKind::Exp || kind == FnKind::Ei) return number(0);
      if (kind == FnKind::Erf) return number(-1);
      if (kind == FnKind::Si) return pi_scaled(-1, 2);
      if (kind == FnKind::Abs || kind == FnKind::Cosh) return positive_infinity();
      if (kind == FnKind::Sinh) return negative_infinity();
      return std::nullopt;   // log(-∞) e sqrt(-∞): fora do domínio real, intactos
    default:
      return std::nullopt;
  }
}

std::optional<Expression> extended_pow_value(ExtendedKind base, const Rational& exponent) {
  if (exponent.is_negative()) return number(0);   // (±∞)^k, k<0 -> 0
  if (exponent.is_integer() && exponent.numerator().fits_long_long()) {
    if (base == ExtendedKind::PosInfinity) return positive_infinity();
    return exponent.numerator().to_long_long() % 2 == 0 ? positive_infinity()
                                                        : negative_infinity();
  }
  if (exponent.sign() > 0 && base == ExtendedKind::PosInfinity) return positive_infinity();
  return std::nullopt;   // k>=0 fracionário em -∞: resultado complexo, intacto
}

std::optional<Expression> extended_value_rule(const Expression& node) {
  if (node.type() != NodeType::Fn || ast_arg_count(node) != 1) return std::nullopt;
  Expression arg = ast_arg_at(node, 0);
  /* -infinity na borda chega como Mul(-1, +infinity): normaliza para o nó Extended. */
  if (arg.type() == NodeType::Mul && ast_arg_count(arg) == 2) {
    const auto first = ast_arg_at(arg, 0).try_rational();
    if (first && first->is_integer() && first->numerator() == Integer{-1} &&
        ast_arg_at(arg, 1).type() == NodeType::Extended &&
        extended_kind_of(ast_arg_at(arg, 1)) == ExtendedKind::PosInfinity)
      arg = negative_infinity();
  }
  if (!is_extended(arg)) return std::nullopt;
  return extended_fn_value(node.fn_kind(), extended_kind_of(arg));
}

// tan(arctan x) = x vale em todo R (arctan tem imagem em (−π/2, π/2)); a composição inversa
// função∘inversa NÃO é segura (ramos) e fica de fora propositalmente.
std::optional<Expression> inverse_rule(const Expression& node) {
  if (node.fn_kind() != FnKind::Tan) return std::nullopt;
  if (ast_arg_count(node) != 1 || ast_arg_at(node, 0).type() != NodeType::Fn) return std::nullopt;
  const Expression inner = ast_arg_at(node, 0);
  if (inner.fn_kind() != FnKind::ArcTan || ast_arg_count(inner) != 1) return std::nullopt;
  return ast_arg_at(inner, 0);
}



// --- corpos inline extraídos do header (declarações ficam no .hpp) ---

Expression pi_scaled(long long num, long long den) {
  if (num == 0) return number(0);
  if (num == den) return pi();
  const Expression coeff = den == 1 ? number(num) : rational(num, den);
  return make_mul({coeff, pi()});
}

}  // namespace symmath
