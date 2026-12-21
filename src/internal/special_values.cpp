// special_values.cpp — ver special_values.hpp.
#include "internal/special_values.hpp"

#include "internal/fn_catalog.hpp"
#include "internal/notable_angles.hpp"
#include "internal/poly_canon.hpp"

#include "symmath/core/constants.hpp"

namespace symmath {
namespace {

bool is_number(const Expression& expr, long long value) {
  return expr_equal(expr, number(value));
}

std::vector<Expression> flatten_mul(const Expression& expr) {
  std::vector<Expression> factors;
  canon_flatten(expr, NodeType::Mul, factors);
  return factors;
}

std::vector<Expression> flatten_add(const Expression& expr) {
  std::vector<Expression> terms;
  canon_flatten(expr, NodeType::Add, terms);
  return terms;
}

}  // namespace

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
std::optional<Expression> special_value_rule(const Expression& node) {
  const auto args = node.args();
  // [CAT-C] valores notáveis VIA CATÁLOGO (TRA-11 ≡ TRA-43 fundidos em fn_catalog): o dado
  // (Zero/One em 0, log_at_one) tem UM dono; a lógica de matching permanece aqui uma só vez.
  const auto* spec = internal::fn_spec(node.fn_kind());
  if (args.size() != 1 || !spec) return std::nullopt;
  if (spec->at_zero != internal::NotableAtZero::Absent &&
      (is_number(args[0], 0) || canonically_is(args[0], 0)))
    return number(spec->at_zero == internal::NotableAtZero::Zero ? 0 : 1);
  if (node.fn_kind() == FnKind::Exp && is_number(args[0], 1)) return euler();  /* exp(1) = e */
  if (node.fn_kind() == FnKind::Log) {
    if (spec->log_at_one && (is_number(args[0], 1) || canonically_is(args[0], 1))) return number(0);
    if (is_constant_named(args[0], "e")) return number(1);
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
      } else if (piece.type() == NodeType::Pow && piece.args().size() == 2) {
        const auto base = piece.args()[0].try_rational();
        const auto exponent = piece.args()[1].try_rational();
        if (base && exponent && rational_integer_power(*base, *exponent))
          factor = canon_rat_mul(factor, *rational_integer_power(*base, *exponent));
        else if (is_constant_named(piece.args()[0], "pi")) {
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
  const long long denominator = value.denominator().to_long_long();
  if (!value.numerator().fits_long_long() || denominator > LLONG_MAX / period)
    return std::nullopt;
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
  const auto args = node.args();
  if (args.size() != 1) return std::nullopt;
  const auto coefficient = pi_coefficient(args[0]);          // ângulo = u·π, u ∈ ℚ
  if (!coefficient) return std::nullopt;
  const FnKind kind = node.fn_kind();
  const auto residue = periodic_residue(*coefficient, kind == FnKind::Tan ? 1 : 2);
  if (!residue) return std::nullopt;                         // fora do domínio Q: ausência
  return internal::pi_special_at(kind, *residue);            // [GAP-AX/SHC-088] marcas/valores: dona única
}

// (num/den)·π na forma canônica da casa (zero vira numeral; num==den vira pi() nu).
Expression pi_scaled(long long num, long long den) {
  if (num == 0) return number(0);
  if (num == den) return pi();
  const Expression coeff = den == 1 ? number(num) : rational(num, den);
  return make_mul({coeff, pi()});
}

// Inversas trigonométricas em pontos notáveis: DADOS dona-única em
// internal/notable_angles (kMagRows/kRawRows); aqui só a política de ramo — flip de sinal
// nas funções ímpares (arcsin/arctan); arccos NÃO é ímpar, usa linhas cruas explícitas.
std::optional<Expression> inverse_value_rule(const Expression& node) {
  if (node.type() != NodeType::Fn || node.args().size() != 1) return std::nullopt;
  const FnKind kind = node.fn_kind();
  if (kind != FnKind::ArcSin && kind != FnKind::ArcCos && kind != FnKind::ArcTan)
    return std::nullopt;
  // Vetor nomeado: referencia a args() temporario morreria ao fim da expressao (UAF medido no Debug).
  const std::vector<Expression> args = node.args();
  const Expression& arg = args[0];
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
std::optional<Expression> extended_value_rule(const Expression& node) {
  if (node.type() != NodeType::Fn || node.args().size() != 1) return std::nullopt;
  Expression arg = node.args()[0];
  /* -infinity na borda chega como Mul(-1, +infinity): normaliza para o nó Extended. */
  if (arg.type() == NodeType::Mul && arg.args().size() == 2) {
    const auto first = arg.args()[0].try_rational();
    if (first && first->is_integer() && first->numerator() == Integer{-1} &&
        arg.args()[1].type() == NodeType::Extended &&
        extended_kind_of(arg.args()[1]) == ExtendedKind::PosInfinity)
      arg = negative_infinity();
  }
  if (!is_extended(arg)) return std::nullopt;
  switch (extended_kind_of(arg)) {
    case ExtendedKind::PosInfinity:
      if (node.fn_kind() == FnKind::Exp || node.fn_kind() == FnKind::Log)
        return positive_infinity();
      return std::nullopt;
    case ExtendedKind::NegInfinity:
      if (node.fn_kind() == FnKind::Exp) return number(0);
      return std::nullopt;
    default:
      return std::nullopt;
  }
}

// tan(arctan x) = x vale em todo R (arctan tem imagem em (−π/2, π/2)); a composição inversa
// função∘inversa NÃO é segura (ramos) e fica de fora propositalmente.
std::optional<Expression> inverse_rule(const Expression& node) {
  if (node.fn_kind() != FnKind::Tan) return std::nullopt;
  const auto args = node.args();
  if (args.size() != 1 || args[0].type() != NodeType::Fn) return std::nullopt;
  if (args[0].fn_kind() != FnKind::ArcTan || args[0].args().size() != 1) return std::nullopt;
  return args[0].args()[0];
}


}  // namespace symmath
