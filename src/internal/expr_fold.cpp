// internal/expr_fold.cpp — folds Q-exatos de linalg: dona unica das duas familias.
// LEAF (matrix): so no Rational (identidade/zero e racionais puros combinam EXATOS).
// DEEP (vector_geometry): leitura racional recursiva (rational_tree_value) + colapso
// POW-POW; usada onde a forma publicada precisa dobrar (norm/project_onto/cross).
// As politicas sao DIFERENTES de proposito (dot publico = composicao pura; geometria
// interna exige fold) — unificar o MECANISMO, nao a politica. Ver
// docs/audit_duplicidade_unificacao.md, §1.2.
#include "internal/expr_fold.hpp"

#include <functional>
#include <vector>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"  // canon_rat_* (aritmetica Rational compartilhada)

namespace symmath::internal {

std::optional<Rational> leaf_rational(const Expression& expr) {
  if (!expr.is_null() && expr.type() == NodeType::Rational) return expr.rational_value();
  return std::nullopt;
}

// Produto binário: lado zero anula, lado um desaparece, dois racionais combinam.
Expression fold_product_leaf(const Expression& left_factor, const Expression& right_factor) {
  const auto lv = leaf_rational(left_factor);
  const auto rv = leaf_rational(right_factor);
  if ((lv && lv->is_zero()) || (rv && rv->is_zero())) return number(0);
  if (!lv && !rv) return make_mul({left_factor, right_factor});
  Rational coeff(1);
  if (lv) coeff = *lv;
  if (rv) coeff = canon_rat_mul(coeff, *rv);
  const bool folded_unit = coeff.is_one();
  if (!lv) return folded_unit ? left_factor : make_mul({left_factor, canon_rat_expr(coeff)});
  if (!rv) return folded_unit ? right_factor : make_mul({canon_rat_expr(coeff), right_factor});
  return canon_rat_expr(coeff);
}

// Soma com fold: termos zero são descartados pelo chamador; racionais acumulam EXATOS.
Expression accumulate_folded_leaf(const Expression& accumulator, const Expression& term) {   // [CONSTREF] só lê o acumulado
  if (accumulator.is_null()) return term;
  const auto av = leaf_rational(accumulator);
  const auto tv = leaf_rational(term);
  if (av && tv) return canon_rat_expr(canon_rat_add(*av, *tv));
  return add({accumulator, term});
}

Expression fold_sum_leaf(const Expression& left_term, const Expression& right_term) {
  const auto lv = leaf_rational(left_term);
  const auto rv = leaf_rational(right_term);
  if (lv && lv->is_zero()) return right_term;
  if (rv && rv->is_zero()) return left_term;
  return accumulate_folded_leaf(left_term, right_term);
}

// Inversao aditiva de UMA entrada: racionais negam EXATOS; simbolicos usam o operator- canonico.
Expression negate_entry_leaf(const Expression& entry) {
  const auto value = leaf_rational(entry);
  if (value) return canon_rat_expr(canon_rat_neg(*value));
  return -entry;
}

// Binarya elementar sobre formas JA validadas iguais; forma vazia curta-circita para forma vazia.

std::optional<Integer> integer_nth_root(const Integer& n, unsigned b) {
  if (b == 0u) return std::nullopt;
  if (n.is_zero()) return Integer(0);
  if (n.is_negative()) return std::nullopt;  // raiz real de ordem par nao existe; impar fica fora do escopo
  if (n == Integer(1)) return Integer(1);
  Integer lo(0), hi(n);
  while (lo <= hi) {
    const Integer mid = (lo + hi) / Integer(2);
    const Integer powered = mid.pow(b);
    if (powered == n) return mid;
    if (powered < n) lo = mid + Integer(1);
    else hi = mid - Integer(1);
  }
  return std::nullopt;
}

std::optional<Rational> rational_tree_value(const Expression& expr) {
  if (expr.is_null()) return std::nullopt;
  switch (expr.type()) {
    case NodeType::Rational:
      return expr.rational_value();
    case NodeType::Add: {
      Rational total;
      const auto terms = expr.args();
      if (terms.empty()) return std::nullopt;
      for (const Expression& term : terms) {
        const auto value = rational_tree_value(term);
        if (!value) return std::nullopt;
        total = canon_rat_add(total, *value);
      }
      return total;
    }
    case NodeType::Mul: {
      Rational product(1);
      const auto factors = expr.args();
      if (factors.empty()) return std::nullopt;
      for (const Expression& factor : factors) {
        const auto value = rational_tree_value(factor);
        if (!value) return std::nullopt;
        product = canon_rat_mul(product, *value);
      }
      return product;
    }
    case NodeType::Pow: {
      const auto args = expr.args();
      if (args.size() != 2u) return std::nullopt;
      const auto exponent = rational_tree_value(args[1]);
      if (!exponent || !exponent->numerator().fits_long_long()) return std::nullopt;
      /* [POW-POW] (a^b)^c = a^(b*c) para a racional > 0 e b,c racionais:
       * colapsa a torre ANTES da avaliacao — (6^(1/2))^(-1) so vira racional
       * apos a segunda potencia; sem o colapso, norm/project_onto de vetores
       * normalizados (1/sqrt(n)) nao dobravam. */
      if (args[0].type() == NodeType::Pow) {
        const auto inner = args[0].args();
        if (inner.size() == 2u && inner[0].type() == NodeType::Rational &&
            inner[0].rational_value().sign() > 0) {
          const auto inner_exp = rational_tree_value(inner[1]);
          if (inner_exp) {
            const Rational merged = canon_rat_mul(*inner_exp, *exponent);
            return rational_tree_value(pow(inner[0], canon_rat_expr(merged)));
          }
        }
      }
      const auto base = rational_tree_value(args[0]);
      if (!base) return std::nullopt;
      if (!exponent->is_integer()) {
        /* expoente racional a/b (forma reduzida): base^a deve ser b-esima
         * potencia perfeita nos dois lados — senao, irracional (nullopt). */
        const long long b = exponent->denominator().to_long_long();
        if (b <= 0 || b > 64) return std::nullopt;
        const long long a = exponent->numerator().to_long_long();
        if (a < -64 || a > 64) return std::nullopt;
        const Integer num_pow = base->numerator().pow(static_cast<unsigned>(a < 0 ? -a : a));
        const Integer den_pow = base->denominator().pow(static_cast<unsigned>(a < 0 ? -a : a));
        const auto num_root = integer_nth_root(num_pow, static_cast<unsigned>(b));
        const auto den_root = integer_nth_root(den_pow, static_cast<unsigned>(b));
        if (!num_root || !den_root) return std::nullopt;
        Rational root(*num_root, *den_root);
        if (a < 0) root = Rational(root.denominator(), root.numerator());
        return root;
      }
      const long long n = exponent->numerator().to_long_long();  /* caminho de expoente inteiro */
      /* Integer::pow preserva o sinal da base nativamente; expoente grande estoura o contrato
       * local — ausência honesta aqui é suficiente (o cap de workload vive na ilha numérica). */
      if (n < -64 || n > 64) return std::nullopt;
      const Integer powered = base->numerator().pow(static_cast<unsigned>(n < 0 ? -n : n));
      const Integer denominator = base->denominator().pow(static_cast<unsigned>(n < 0 ? -n : n));
      if (n < 0) return Rational(denominator, powered);   // 1/(b^|n|) com normalização de sinal
      return Rational(powered, denominator);
    }
    default:
      return std::nullopt;
  }
}

// Troca de sinal de um racional (molde de rat_neg em src/core/equivalence.cpp).
Rational rat_neg(const Rational& a) { return Rational(-a.numerator(), a.denominator()); }

// Produto binário com fold: lado zero anula, lado um desaparece, dois racionais combinam EXATOS
// (mesmo molde de fold_product em matrix.cpp).
Expression fold_product_deep(const Expression& left_factor, const Expression& right_factor) {
  const auto lv = rational_tree_value(left_factor);
  const auto rv = rational_tree_value(right_factor);
  if ((lv && lv->is_zero()) || (rv && rv->is_zero())) return number(0);
  /* [POW-COMBINE] achata os fatores dos dois lados e combina potencias de
   * MESMA base somando expoentes — (1/sqrt(2))*(1/sqrt(2)) vira 2^(-1) exato
   * e o colapso POW-POW de rational_tree_value avalia o quadrado. Sem isto,
   * dot/norm de vetores normalizados ficavam em forma crua e estouravam
   * text_capacity. Combinacao so quando a base e racional > 0 (potencias
   * racionais de base negativa sao ramos complexos — fora do escopo real). */
  {
    /* base de potencia com sinal positivo PROVADO: racional > 0, ou torre
     * Pow de base positiva (potencias de base positiva sao positivas). */
    const std::function<bool(const Expression&)> base_positive =
        [&](const Expression& b) -> bool {
          if (b.type() == NodeType::Rational) return b.rational_value().sign() > 0;
          if (b.type() == NodeType::Pow && b.args().size() == 2u)
            return base_positive(b.args()[0]);
          return false;
        };
    std::vector<Expression> flat;
    std::vector<const Expression*> stack{&left_factor, &right_factor};
    while (!stack.empty()) {
      const Expression& f = *stack.back();
      stack.pop_back();
      if (f.type() == NodeType::Mul) {
        for (const Expression& g : f.args()) stack.push_back(&g);
      } else {
        flat.push_back(f);
      }
    }
    bool combined = false;
    std::vector<Expression> out;
    for (const Expression& f : flat) {
      bool merged = false;
      if (f.type() == NodeType::Pow && f.args().size() == 2u && base_positive(f.args()[0])) {
        for (Expression& o : out) {
          if (o.type() == NodeType::Pow && o.args().size() == 2u &&
              expr_equal(o.args()[0], f.args()[0])) {
            o = pow(o.args()[0], add({o.args()[1], f.args()[1]}));
            merged = true;
            combined = true;
            break;
          }
        }
      }
      if (!merged) out.push_back(f);
    }
    if (combined) {
      const auto cv = rational_tree_value(make_mul(out));
      if (cv) return canon_rat_expr(*cv);
      return out.size() == 1u ? out.front() : make_mul(out);
    }
  }
  if (!lv && !rv) return make_mul({left_factor, right_factor});
  Rational coeff(1);
  if (lv) coeff = *lv;
  if (rv) coeff = canon_rat_mul(coeff, *rv);
  const bool folded_unit = coeff.is_one();
  if (!lv) return folded_unit ? right_factor : make_mul({left_factor, canon_rat_expr(coeff)});
  /* [fold_product] simétrico ao ramo acima: coeficiente 1 some e fica o fator
   * NÃO-racional (antes devolvia left_factor — fold_product(1, 1/sqrt(2)) saía
   * 1, o que corrompia project_onto com pivô normalizado). */
  if (!rv) return folded_unit ? right_factor : make_mul({canon_rat_expr(coeff), right_factor});
  return canon_rat_expr(coeff);
}

// Soma com fold: racionais acumulam EXATOS; resto permanece composição estrutural.
Expression accumulate_folded_deep(Expression accumulator, const Expression& term) {
  if (accumulator.is_null()) return term;
  const auto av = rational_tree_value(accumulator);
  const auto tv = rational_tree_value(term);
  if (av && tv) return canon_rat_expr(canon_rat_add(*av, *tv));
  return add({accumulator, term});
}

// Subtração com fold: termos racionais combinam por soma do troca-sinal exato; zero cai em 0.
Expression combine_sub(Expression left_term, const Expression& right_term) {
  const auto lv = rational_tree_value(left_term);
  const auto rv = rational_tree_value(right_term);
  if (lv && rv) {
    const Rational sum = canon_rat_add(*lv, rat_neg(*rv));
    return sum.is_zero() ? number(0) : canon_rat_expr(sum);
  }
  const auto rv_zero = rv && rv->is_zero();
  if (rv_zero) return left_term;
  const auto lv_zero = lv && lv->is_zero();
  if (lv_zero) return make_mul({number(-1), right_term});
  return add({left_term, make_mul({number(-1), right_term})});
}

// Divisão com fold para os dois lados racionais (Quociente EXATO por aritmética de Integer:
// n1/d2 ÷ (d1/n2) = (n1·d2)/(d1·n2); Rational normaliza sinal internamente). Zero no numerador
// cai em number(0); denominador zero aqui NAO chega (o chamador decide o pivô antes).
Expression fold_quotient(const Expression& numerator, const Expression& denominator) {
  const auto nv = rational_tree_value(numerator);
  const auto dv = rational_tree_value(denominator);
  if (nv && nv->is_zero()) return number(0);   // numerador zero PROVADO anula antes de qualquer forma
  if (nv && dv) {
    const Integer qn = nv->numerator() * dv->denominator();
    const Integer qd = dv->numerator() * nv->denominator();
    if (qn.is_zero()) return number(0);
    return canon_rat_expr(Rational(qn, qd));
  }
  return make_mul({numerator, pow(denominator, number(-1))});
}

// Produto interno com fold (o dot público de matrix.hpp publica composição pura; aqui o consumo
// é interno da geometria e exige o fold que os pins do gabarito medem).
Expression folded_dot(const std::vector<Expression>& a, const std::vector<Expression>& b) {
  Expression acc;
  for (std::size_t i = 0; i < a.size(); ++i) {
    acc = accumulate_folded_deep(acc, fold_product_deep(a[i], b[i]));
  }
  return acc;
}

}  // namespace symmath::internal
