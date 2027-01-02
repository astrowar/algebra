/* normalize.cpp - canonizacao de entrada (normalize_basic) e dobramento
 * numerico de subarvores (fold_*), movidos do adaptador do REPL
 * (ui/adapter/adapter_convert.cpp e adapter_expr_ops.cpp) em 2027-01-02.
 * Codigo verbatim das versoes de adaptador, com duas adaptacoes: a cota
 * de erro propagado viaja por ponteiro de saida (antes, global
 * thread_local do adaptador) e a checagem de simbolos livres usa
 * free_symbols_of da lib. */
#include "symmath/algebra/normalize.hpp"
#include <algorithm>
#include <functional>
#include <vector>
#include "symmath/algebra/expand.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/core/free_symbols.hpp"
#include "symmath/numeric/transcendent.hpp"
namespace symmath {
Expression normalize_basic(const Expression& e) {
  if (e.is_null()) return e;
  std::vector<Expression> kids;
  kids.reserve(e.args().size());
  for (const Expression& c : e.args()) kids.push_back(normalize_basic(c));
  const auto rat_mul = [](const Rational& a, const Rational& b) {
    return Rational(a.numerator() * b.numerator(), a.denominator() * b.denominator());
  };
  const auto rat_add = [](const Rational& a, const Rational& b) {
    return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                    a.denominator() * b.denominator());
  };
  const auto rat_expr = [](const Rational& r) { return rational(r.numerator(), r.denominator()); };
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    /* achata Muls aninhados (recursivo). Fundem-se SO racionais nao-unitarios
     * (|r| != 1): 1/2*2*x -> x*(...); -1*2*x fica -sin*2 (ordem do golden);
     * 2*3*x -> 6*x. Unidades (+-1) e fatores nao-racionais mantem posicao. */
    std::vector<Expression> flat;
    const auto collect_mul = [&](const Expression& k, auto&& self) -> void {
      if (k.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (const Expression& sub : k.args()) self(sub, self);
      } else flat.push_back(k);
    };
    for (const Expression& k : kids) collect_mul(k, collect_mul);
    std::vector<Rational> nonunit;
    for (const Expression& f : flat) {
      if (const auto r = f.try_rational()) if (*r != Rational(1) && *r != Rational(-1)) nonunit.push_back(*r);
    }
    Rational merged_prod(1);
    if (nonunit.size() >= 2u) for (const Rational& x : nonunit) merged_prod = rat_mul(merged_prod, x);
    std::vector<Expression> out;
    bool inserted = false;
    for (const Expression& f : flat) {
      if (const auto r = f.try_rational()) {
        if (*r != Rational(1) && *r != Rational(-1)) {
          if (!inserted) {
            if (nonunit.size() >= 2u) {
              if (merged_prod == Rational(0)) return rat_expr(merged_prod);
              if (merged_prod != Rational(1)) out.push_back(rat_expr(merged_prod));
            } else out.push_back(f);
            inserted = true;
          }
        } else out.push_back(f);
      } else out.push_back(f);
    }
    if (out.empty()) return rat_expr(merged_prod);
    if (out.size() == 1u) return out[0];
    return make_mul(out);
  }
  if (e.type() == identity_of(AlgebraicNodeType::Add)) {
    /* achata Adds aninhados, preservando a ordem; racionais na primeira
     * posicao racional (soma se >=2, unico se 1); zeros dropados. */
    std::vector<Expression> flat;
    const auto collect_add = [&](const Expression& k, auto&& self) -> void {
      if (k.type() == identity_of(AlgebraicNodeType::Add)) {
        for (const Expression& sub : k.args()) self(sub, self);
      } else flat.push_back(k);
    };
    for (const Expression& k : kids) collect_add(k, collect_add);
    std::vector<Rational> rats;
    for (const Expression& f : flat) if (const auto r = f.try_rational()) rats.push_back(*r);
    std::vector<Expression> out;
    bool inserted = false;
    for (const Expression& f : flat) {
      if (const auto r = f.try_rational()) {
        if (!inserted) {
          if (rats.size() >= 2u) {
            Rational sum(0);
            for (const Rational& x : rats) sum = rat_add(sum, x);
            out.push_back(rat_expr(sum));
          } else if (*r != Rational(0)) out.push_back(f);
          inserted = true;
        }
      } else out.push_back(f);
    }
    if (out.size() == 1u) return out[0];
    return make_add(out);
  }
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && kids.size() == 2u) {
    const std::optional<Rational> base = kids[0].try_rational();
    const std::optional<Rational> exp = kids[1].try_rational();
    if (base && exp && exp->is_integer() && exp->numerator().fits_long_long()) {
      const long long n = exp->numerator().to_long_long();
      if (n >= -1000 && n <= 1000) {
        if (n == 0) return rat_expr(Rational(1));
        /* 0^(-k) é singular: Rational(den, 0) aborta via reject. Deixa o Pow
         * intacto (medido: diff((((x*x)/(x-x))^3), x) dobrava x-x em 0 e
         * construía Pow(0, -1) -> SIGABRT). */
        if (base->is_zero() && n < 0) return e;
        Rational result(1);
        Rational factor = *base;
        if (n < 0) factor = Rational(base->denominator(), base->numerator());
        for (long long i = 0; i < (n > 0 ? n : -n); ++i) result = rat_mul(result, factor);
        return rat_expr(result);
      }
    }
  }
  return e;
}

Expression fold_if_pure_numeric(const Expression& e) {
  if (e.is_null()) return e;
  if (!free_symbols_of(e).empty()) return e; /* forma simbólica: composição preservada (sem reorder) */
  const Expression folded = full_simplify(e);
  return folded.is_null() ? e : folded;
}

/* [REPL-EVAL/FOLD] Linha avulsa/eval(...) devolvia a composição CRUA ('1+1' -> '1 + 1'):
 * op_eval só fazia parse + redução de desigualdade e imprimia. Dobramento recursivo de
 * SUBÁRVORES puramente numéricas (folhas Rational/Numeric/Constant sob Add/Mul/Pow/Complex,
 * sem Symbol e sem Fn) via full_simplify — mesmo portão de fold_if_pure_numeric, agora
 * bottom-up: '1+1' -> 2, '(1+1)*x' -> 2*x, 'x+1+1' -> x+2, enquanto 'x+1', 'sin(1)',
 * 'pi+1' e relações ficam byte-a-byte (nada simbólico é reordenado nem avaliado). */
bool subtree_is_closed_numeric(const Expression& e) {
    if (is_kind(e.type(), NumericNodeType::Rational) || is_kind(e.type(), NumericNodeType::Approximate) || is_kind(e.type(), AtomicNodeType::Constant) || is_kind(e.type(), NumericNodeType::Extended)) {
      return true; /* literal fechado (Extended: ±∞ não tem símbolo livre) */
  } else if (is_kind(e.type(), AlgebraicNodeType::Add) || is_kind(e.type(), AlgebraicNodeType::Mul) || is_kind(e.type(), AlgebraicNodeType::Pow) || is_kind(e.type(), NumericNodeType::Complex) || is_kind(e.type(), FunctionalNodeType::Fn)) {
      /* Fn de argumentos fechados numericos (sin(0), exp(-inf), ...): dobra via
       * full_simplify (pontos notaveis / estendidos). Sem isto, eval(Fn(0)) ficava
       * sin(0) em vez de 0, divergindo de simplify. */
      if (e.args().empty()) return false;
      for (const Expression& child : e.args())
        if (!subtree_is_closed_numeric(child)) return false;
      return true;
  } else {
      return false; /* Symbol, List, Derivative, relações, ...: nunca dobra aqui */
  }

}

/* Disciplina funcional: NUNCA muta um nó — a entrada é só lida; filhos dobrados viram
 * handles novos e o resultado é montado por make_add/make_mul/make_pow/list/make_fn. */
/* [EVAL/INDETERMINADO] Canal estendido da casa para formas indeterminadas:
 * ±∞ somados com sinal oposto (∞−∞) e 0·∞ são indeterminados — publicam-se
 * como indeterminate() (ExtendedKind::Indeterminate), nunca como a forma
 * crua add/mul nem como um valor inventado. A detecção é só de eval:
 * simplify() permanece como estava (o canal de recusa lá é outro). */
bool expr_is_extended_kind(const Expression& f, ExtendedKind kind) {
  return f.type() == identity_of(NumericNodeType::Extended) && extended_kind_of(f) == kind;
}
bool expr_is_infinity_factor(const Expression& f) {
  if (expr_is_extended_kind(f, ExtendedKind::PosInfinity) ||
      expr_is_extended_kind(f, ExtendedKind::NegInfinity))
    return true;
  /* Mul(-1, +∞) é a forma de sinal de -∞ antes da dobra dos filhos. */
  if (f.type() == identity_of(AlgebraicNodeType::Mul) && f.args().size() == 2u) {
    const auto is_minus_one = [](const Expression& g) {
      return g.type() == identity_of(NumericNodeType::Rational) && g.try_rational().has_value() &&
             *g.try_rational() == Rational{-1};
    };
    return (is_minus_one(f.args()[0]) && expr_is_extended_kind(f.args()[1], ExtendedKind::PosInfinity)) ||
           (is_minus_one(f.args()[1]) && expr_is_extended_kind(f.args()[0], ExtendedKind::PosInfinity));
  }
  return false;
}
bool expr_is_pos_infinity_factor(const Expression& f) {
  return expr_is_extended_kind(f, ExtendedKind::PosInfinity);
}
bool expr_is_neg_infinity_factor(const Expression& f) {
  if (expr_is_extended_kind(f, ExtendedKind::NegInfinity)) return true;
  if (f.type() == identity_of(AlgebraicNodeType::Mul) && f.args().size() == 2u) {
    const auto is_minus_one = [](const Expression& g) {
      return g.type() == identity_of(NumericNodeType::Rational) && g.try_rational().has_value() &&
             *g.try_rational() == Rational{-1};
    };
    return (is_minus_one(f.args()[0]) && expr_is_extended_kind(f.args()[1], ExtendedKind::PosInfinity)) ||
           (is_minus_one(f.args()[1]) && expr_is_extended_kind(f.args()[0], ExtendedKind::PosInfinity));
  }
  return false;
}
bool children_have_infinity_pattern(const Expression& e, const std::vector<Expression>& children) {
  if (e.type() == identity_of(AlgebraicNodeType::Add)) {
    bool pos = false, neg = false;
    for (const Expression& child : children) {
      pos = pos || expr_is_pos_infinity_factor(child);
      neg = neg || expr_is_neg_infinity_factor(child);
    }
    return pos && neg;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    bool zero = false, infinity = false;
    for (const Expression& child : children) {
      zero = zero || (child.type() == identity_of(NumericNodeType::Rational) &&
                      child.try_rational().has_value() && child.try_rational()->is_zero());
      infinity = infinity || expr_is_infinity_factor(child);
    }
    return zero && infinity;
  }
  return false;
}
bool subtree_has_infinity_pattern(const Expression& e) {
  if (e.type() == identity_of(EvaluationNodeType::Hold) ||
      e.type() == identity_of(EvaluationNodeType::Inactive))
    return false;
  if (children_have_infinity_pattern(e, e.args())) return true;
  for (const Expression& child : e.args())
    if (subtree_has_infinity_pattern(child)) return true;
  return false;
}


Expression fold_numeric_subtrees(const Expression& e, bool in_add, double* propagated_error) {
  if (e.is_null() || e.args().empty()) return e;
  /* Forma de SINAL: Mul(-1, u) e Pow(u, -1) sao representacao de sinal/inverso do parser
   * (impressos '- u' / 'u^(-1)'); dobrar vira '+ -1' / '1/2' e muda goldens por ruido. */
  /* Bloqueia Mul(-1, ·) como forma de sinal ('- u'): dobrar dentro de Add imprimiria
   * 'x + -5' em vez de 'x - (2 + 3)'. Fora de Add, Mul(-1, composto) ('-(2+3)', '-2^2')
   * DOBRA: full_simplify fecha em -5/-4. Mul(-1, folha) nunca dobra (sinal puro). */
  if (e.type() == identity_of(AlgebraicNodeType::Mul) && e.args().size() == 2u) {
    const auto is_minus_one = [](const Expression& f) {
      return f.type() == identity_of(NumericNodeType::Rational) && f.try_rational().has_value() && *f.try_rational() == Rational{-1};
    };
    const auto is_leaf = [](const Expression& f) {
      return f.type() == identity_of(NumericNodeType::Rational) || f.type() == identity_of(NumericNodeType::Approximate) || f.type() == identity_of(AtomicNodeType::Constant);
    };
    /* Só a FORMA DE SINAL com -1 é bloqueada (dentro de Add, dobrar imprimiria
     * 'x + -5' em vez de 'x - (2 + 3)'). O `|| in_add` solto bloqueava TODO Mul de
     * 2 argumentos dentro de Add — (x+0)*1+0 nunca dobrava (medido). */
    if ((is_minus_one(e.args()[0]) && is_leaf(e.args()[1])) ||
        (is_minus_one(e.args()[1]) && is_leaf(e.args()[0])) ||
        (in_add && (is_minus_one(e.args()[0]) || is_minus_one(e.args()[1]))))
      return e;
  }
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && e.args().size() == 2u &&
      e.args()[1].type() == identity_of(NumericNodeType::Rational) && e.args()[1].try_rational().has_value() &&
      *e.args()[1].try_rational() == Rational{-1})
    return e;
  if (subtree_is_closed_numeric(e) && !subtree_has_infinity_pattern(e)) {
    /* [APPROX-PROPAGACAO] Subarvore com Approximate: full_simplify nao dobra
     * aritmetica sobre a ilha aproximada (pow(~a,2) ficava cru). numv_eval
     * propaga o valor numericamente e devolve Approximate — a ilha permanece
     * aproximada, nunca promovida a exata. Sem Approximate, full_simplify. */
    bool has_approx = false;
    {
      std::function<bool(const Expression&)> scan = [&](const Expression& f) -> bool {
        if (f.type() == identity_of(NumericNodeType::Approximate)) return true;
        for (const Expression& c : f.args())
          if (scan(c)) return true;
        return false;
      };
      has_approx = scan(e);
    }
    if (has_approx) {
      const NumvEvaluated numv = numv_eval(e, 16);
      if (numv.available && !numv.is_complex) {
        /* [APPROX-PROP] cota de erro propagada (R5): registrada para o op_eval
         * publicar nas condicoes — o valor dobrado e' o mesmo, a incerteza
         * agora viaja junto em vez de evaporar no fold. */
        if (propagated_error != nullptr && numv.absolute_error_bound > *propagated_error) {
          *propagated_error = numv.absolute_error_bound;
        }
        /* Cota propagada vai no no (approximate->machine_with_error aplica o
         * piso de ulp): a linha principal passa a mostrar o erro REAL. */
        return approximate(numv.value.to_double().value_or(0.0),
                                   numv.absolute_error_bound);
      }
    }
    const Expression folded = full_simplify(e);
    return folded.is_null() ? e : folded;
  }
  std::vector<Expression> rebuilt;
  bool changed = false;
  for (const Expression& arg : e.args()) {
    const Expression child = fold_numeric_subtrees(arg, e.type() == identity_of(AlgebraicNodeType::Add));
    if (!child.is_null() && !expr_equal(child, arg)) changed = true;
    rebuilt.push_back(child.is_null() ? arg : child);
  }
  /* [REPL-EVAL/COLLAPSE] Colapso de IDENTIDADE/ZERO após dobrar os filhos — distinto de
   * canonizar: só remove fatores/termos neutros e absorve zero (1*k -> k, 0*k -> 0,
   * 1+0*x -> 1, x+0 -> x). Guardas DEC-13/D04: 0 * x^(-1) e 0 * infinito NÃO colapsam
   * (indeterminado como função); sinal -1 preservado (Mul(-1, u) imprime '-u'). */
  auto is_zero_rat = [](const Expression& f) {
    return f.type() == identity_of(NumericNodeType::Rational) && f.try_rational().has_value() &&
           f.try_rational()->is_zero();
  };
  auto is_one_rat = [](const Expression& f) {
    return f.type() == identity_of(NumericNodeType::Rational) && f.try_rational().has_value() &&
           f.try_rational()->is_one();
  };
  std::function<bool(const Expression&)> has_unsafe_zero_factor = [&](const Expression& f) -> bool {
    if (f.type() == identity_of(NumericNodeType::Extended)) return true;
    if (f.type() == identity_of(AlgebraicNodeType::Pow) && f.args().size() == 2u && f.args()[1].try_rational().has_value() &&
        f.args()[1].try_rational()->is_negative())
      return true;
    for (const Expression& child : f.args())
      if (has_unsafe_zero_factor(child)) return true;
    return false;
  };
    if (is_kind(e.type(), AlgebraicNodeType::Add)) {
  {
      if (std::any_of(rebuilt.begin(), rebuilt.end(),
                      [](const Expression& term) { return expr_is_extended_kind(term, ExtendedKind::Indeterminate); }) ||
          children_have_infinity_pattern(e, rebuilt))
        return indeterminate();
      std::vector<Expression> keep;
      for (const Expression& term : rebuilt) {
        if (is_zero_rat(term)) continue;
        if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
          /* args() devolve POR VALOR: bind uma vez (duas chamadas gerariam temporários
           * distintos — UAF que derrubava eval(1+0*x)). */
          const std::vector<Expression> term_args = term.args();
          if (std::any_of(term_args.begin(), term_args.end(), is_zero_rat) &&
              !std::any_of(term_args.begin(), term_args.end(), has_unsafe_zero_factor))
            continue; /* termo inteiro é zero (ex.: Mul(-1, 0)) */
        }
        keep.push_back(term);
      }
      if (keep.empty()) return number(0);
      if (keep.size() == rebuilt.size() && !changed) return e; /* nada colapsado: forma original */
      return keep.size() == 1u ? keep.front() : make_add(keep);
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
  {
      if (std::any_of(rebuilt.begin(), rebuilt.end(),
                      [](const Expression& factor) { return expr_is_extended_kind(factor, ExtendedKind::Indeterminate); }) ||
          children_have_infinity_pattern(e, rebuilt))
        return indeterminate();
      if (std::any_of(rebuilt.begin(), rebuilt.end(), is_zero_rat) &&
          !std::any_of(rebuilt.begin(), rebuilt.end(), has_unsafe_zero_factor))
        return number(0); /* absorção por zero (guarda D04 acima) */
      std::vector<Expression> keep;
      for (const Expression& factor : rebuilt) {
        /* Fator 1^(-1) (forma de x/1): vale 1, cai no colapso de identidade. */
        if (factor.type() == identity_of(AlgebraicNodeType::Pow) && factor.args().size() == 2u &&
            is_one_rat(factor.args()[0]) && factor.args()[1].try_rational().has_value() &&
            factor.args()[1].try_rational()->is_negative())
          continue;
        if (!is_one_rat(factor)) keep.push_back(factor);
      }
      if (keep.empty()) return number(1);
      if (keep.size() == rebuilt.size() && !changed) return e; /* nada colapsado: forma original */
      return keep.size() == 1u ? keep.front() : make_mul(keep);
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
  {
      if (rebuilt.size() != 2u) return e;
      if (expr_is_extended_kind(rebuilt[0], ExtendedKind::Indeterminate))
        return indeterminate();
      const auto exp_rat = rebuilt[1].try_rational();
      const auto base_rat = rebuilt[0].try_rational();
      // REVIEW(defect)[LIKELY]: infinity^0 -> 1 (guard excludes only a literal zero base, not an Extended/infinite base); expected indeterminate for infinite bases (currently masked by full_simplify, which also returns 1).
      if (exp_rat && exp_rat->is_zero() && !(base_rat && base_rat->is_zero()))
        return number(1); /* a^0 -> 1 (base não-literal-zero; 0^0 fica intacto) */
      if (exp_rat && exp_rat->is_one()) return rebuilt[0]; /* u^1 -> u */
      if (base_rat && base_rat->is_one() && exp_rat) return number(1); /* 1^n -> 1 (n racional) */
      if (!changed) return e;
      return make_pow(rebuilt[0], rebuilt[1]);
    }
  } else if (is_kind(e.type(), StructuralNodeType::List)) {
      if (!changed) return e;
      return list(rebuilt);
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
  {
      // Fn sobre literal estendido (exp(-inf), erf(inf), ...): full_simplify dobra via
      // extended_value_rule (exp(±∞)/log(+∞)). Checa ANTES do early-return !changed:
      // o filho pode já ser -inf literal (sem mudança) e ainda assim dobrar.
      if (rebuilt.size() == 1u && expr_is_extended_kind(rebuilt.front(), ExtendedKind::Indeterminate))
        return indeterminate();
      if (rebuilt.size() == 1u && rebuilt.front().type() == identity_of(NumericNodeType::Extended)) {
        const Expression folded = full_simplify(make_fn(e.fn_kind(), rebuilt));
        if (!folded.is_null()) return folded;
      }
      if (!changed) return e;
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
    }
  } else {
   return e; /* tipos exóticos: poda incompleta é segura; cabeça perdida não é */
  }

}

/* [W5] Coeficiente numérico de um Mul achatado: '3 * 2 * y' -> '6 * y'. Passa
 * primeiro pelo fold de subárvores fechadas e depois combina os fatores
 * puramente numéricos de cada Mul (2+ fatores) num único fator via
 * full_simplify. Só nas faces de cálculo (grad/jac/hess/curl/...): o fold
 * global de op_eval preserva a forma '2 * cos(t) * -1 * sin(t)' pinada. */
Expression combine_mul_coeffs(const Expression& e) {
  if (e.is_null() || e.args().empty()) return e;
  std::vector<Expression> rebuilt;
  for (const Expression& arg : e.args()) rebuilt.push_back(combine_mul_coeffs(arg));
  if (e.type() == identity_of(AlgebraicNodeType::Mul) && rebuilt.size() >= 2u) {
    /* fatores numericos recursivos (achata SO para contar/dobrar) */
    std::vector<Expression> numeric, other;
    for (const Expression& f : rebuilt) {
      if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (const Expression& g : f.args())
          (subtree_is_closed_numeric(g) ? numeric : other).push_back(g);
      } else {
        (subtree_is_closed_numeric(f) ? numeric : other).push_back(f);
      }
    }
    if (numeric.size() >= 2u) {
      const Expression coeff = full_simplify(make_mul(numeric));
      /* produto ±1: preservar a forma de sinal aninhada ('w - (-1 * w)') em
       * vez de achatar para 'w + 1 * w' — só dobra coeficiente 'de verdade'. */
      const bool coeff_is_pm1 =
          coeff.type() == identity_of(NumericNodeType::Rational) && coeff.try_rational().has_value() &&
          (*coeff.try_rational() == Rational{1} || *coeff.try_rational() == Rational{-1});
      if (!coeff.is_null() && !coeff_is_pm1) {
        std::vector<Expression> out;
        out.push_back(coeff);
        for (const Expression& f : other) out.push_back(f);
        return out.size() == 1u ? out.front() : make_mul(out);
      }
    }
  }
    if (is_kind(e.type(), AlgebraicNodeType::Add)) {
  return rebuilt.size() == 1u ? rebuilt.front() : make_add(rebuilt);
  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
  return rebuilt.size() == 1u ? rebuilt.front() : make_mul(rebuilt);
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
      return rebuilt.size() == 2u ? make_pow(rebuilt[0], rebuilt[1]) : e;
  } else if (is_kind(e.type(), StructuralNodeType::List)) {
  return list(rebuilt);
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
  } else {
   return e;
  }

}
Expression fold_coeffs(const Expression& e, double* propagated_error) {
  return combine_mul_coeffs(fold_numeric_subtrees(e, false, propagated_error));
}

Expression drop_zero_terms(const Expression& e) {
  if (e.is_null()) return e;
  /* [DSOLVE-ZERO/CABECA] Medido: y''−2y=0 publicava add(mul(<fn-sem-cabecalho>,C1),...) — esta poda
   * recursiva RECONSTRUÍA todo nó não-Add com make_fn(FnKind::None), apagando o cabeçalho do exp()
   * dentro de mul(C#k, exp(...)) (o comentário antigo dizia "inalcançável"; o ramo Mul torna o caso
   * REAL assim que qualquer descendente muda). Agora cada tipo se reconstrói pelo próprio construtor;
   * tipos exóticos voltam INTACTOS (poda incompleta é segura; cabeça perdida não é). */
  std::vector<Expression> rebuilt;
  bool changed = false;
  for (const auto& arg : e.args()) {
    const Expression child = drop_zero_terms(arg);
    if (!child.is_null() && !expr_equal(child, arg)) changed = true;
    rebuilt.push_back(child.is_null() ? arg : child);
  }
    if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
  {
      if (!changed || rebuilt.empty()) return e;
      /* PROVENIÊNCIA restrita ([DSOLVE-FOLD-ZERO/MUL]): fatores iguais a UM só são podados quando
       * ALGUM filho ORIGINAL era a exponencial degenerada foldada abaixo (exp(0·t)→1). Goldens sem
       * esse fold permanecem BYTE-A-BYTE — medido: o caso 66 ('x + 1 * (-x + C1)^(-1)') tem '1 *'
       * direto do motor e sobrevive intacto (a poda genérica o alterava por ruído da reconstrução
       * do Add). Identidade multiplicativa é apresentação, nunca decisão. */
      bool folded_from_exp = false;
      for (const Expression& original : e.args()) {
        if (original.type() != identity_of(FunctionalNodeType::Fn) || original.fn_kind() != FnKind::Exp) continue;
        const std::vector<Expression> exponent_arg = original.args();
        if (exponent_arg.size() != 1u) continue;
        const auto rat = expand(exponent_arg[0]).try_rational();
        if (rat.has_value() && rat->is_zero()) folded_from_exp = true;
      }
      if (!folded_from_exp) {
        /* Sem fold na vizinhança: CAMINHO LEGADA intacta (make_mul sobre os filhos recursados) —
         * goldens byte-a-byte preservados (medido: o corpus 39 dependia da reconstrução canônica
         * daqui para a ordem publicada do somatório interno). */
        return make_mul(rebuilt);
      }
      std::vector<Expression> keep_factors;
      for (Expression& factor : rebuilt) {
        const auto rat = expand(factor).try_rational();
        if (rat.has_value() && *rat == Rational{1}) continue;   // identidade multiplicativa
        keep_factors.push_back(std::move(factor));
      }
      if (keep_factors.empty()) return number(1);
      if (keep_factors.size() == 1u) return keep_factors.front();   // nada de lista de tamanho um
      return make_mul(keep_factors);
    }
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
      if (!changed || rebuilt.size() != 2u) return e;
      return make_pow(rebuilt[0], rebuilt[1]);
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
  {
      /* [DSOLVE-FOLD-ZERO/EXP — item (a) do dono] Fold do expoente degenerado: exp(0·t)→1.
       * Medido antes: y''+0·x·y==0 publicava 'exp(0 * x) * C1 + exp(0 * x) * C2 * x' pela rota
       * <constcoef>; exp(0)=1 é identidade (zero como segunda verdade via expand+try_rational —
       * aritmética canon existente), e a família dobrada C1 + C2*x é a MESMA que o GT Wolfram
       * confirma (C[1]+x·C[2]). O fold roda ANTES do early-return !changed: medido — exp(0*x)
       * nao muda nenhum descendente na recursao (mul(0,x) intacto), logo `changed` ficava
       * false e o fold nunca disparava (dsolve(D(y,x)+D(y,x,2)==0,y) publicava 'exp(0 * x) * C2'). */
      if (e.fn_kind() == FnKind::Exp && rebuilt.size() == 1u) {
        const auto rat = expand(rebuilt[0]).try_rational();
        if (rat.has_value() && rat->is_zero()) return number(1);
      }
      if (!changed) return e;
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
    }
  } else if (is_kind(e.type(), StructuralNodeType::List)) {
      if (!changed) return e;
      return list(rebuilt);
  } else if (is_kind(e.type(), AlgebraicNodeType::Add)) {
      /* poda de parcelas nulas abaixo: cai no código comum após a cadeia */
  } else {
      return e;   /* Derivative/Hold/etc.: intacto — ausência de poda é seguro */
  }

  std::vector<Expression> keep;
  for (const auto& arg : rebuilt) {
    const auto rat = expand(arg).try_rational();
    if (rat && rat->is_zero()) continue;   /* parcela nula: identidade removível */
    keep.push_back(arg);
  }
  if (keep.empty()) return number(0);
  /* Normalizar depois de podar: refazer a soma manualmente deixa aninhamento que a gramática da linha
   * não relê, e a apresentação caía em verbatim canônico (medido). expand() devolve a forma única. */
  return expand(make_add(keep));
}

/* Valor exato em Q(i): racional puro, I puro, multiplo racional de I,
 * soma de parcelas racionais/imaginarias, ou no Complex com partes racionais. */
bool is_gaussian_rational_expr(const Expression& v) {
  if (v.is_null()) return false;
  if (v.try_rational()) return true;
  if (is_complex_number(v)) {
    const auto re = complex_real_part(v);
    const auto im = complex_imaginary_part(v);
    return re && im && re->try_rational() && im->try_rational();
  }
  if (expr_equal(v, imaginary_unit())) return true;
  if (v.type() == identity_of(AlgebraicNodeType::Mul)) {
    bool saw_i = false;
    for (const Expression& factor : v.args()) {
      if (factor.type() == identity_of(AlgebraicNodeType::Mul)) {
        if (!is_gaussian_rational_expr(factor)) return false;
        continue;
      }
      if (expr_equal(factor, imaginary_unit())) {
        if (saw_i) return false;
        saw_i = true;
      } else if (!factor.try_rational()) {
        return false;
      }
    }
    return saw_i;
  }
  if (v.type() == identity_of(AlgebraicNodeType::Add)) {
    bool any = false;
    for (const Expression& term : v.args()) {
      if (term.type() == identity_of(AlgebraicNodeType::Add)) {
        if (!is_gaussian_rational_expr(term)) return false;
        any = true;
        continue;
      }
      if (term.try_rational() || expr_equal(term, imaginary_unit()) ||
          (term.type() == identity_of(AlgebraicNodeType::Mul) &&
           is_gaussian_rational_expr(term))) {
        any = true;
        continue;
      }
      return false;
    }
    return any;
  }
  return false;
}

/* A entrada menciona a unidade imaginaria 'I' (no Constant, nao Symbol)? */
bool mentions_imaginary_unit(const Expression& e) {
  if (e.is_null()) return false;
  if (expr_equal(e, imaginary_unit())) return true;
  if (is_complex_number(e)) {
    const auto im = complex_imaginary_part(e);
    if (im && !im->try_rational().value_or(Rational{0}).is_zero()) return true;
  }
  for (const Expression& child : e.args())
    if (mentions_imaginary_unit(child)) return true;
  return false;
}
}  // namespace symmath
