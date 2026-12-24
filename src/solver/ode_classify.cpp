// Classificacao de EDO por EQUACAO (migrada do adaptador: classify_deq_equation +
// helpers de monomio/Leibniz — P0/ode). Ver include/symmath/solver/ode_exact.hpp.
//
// Escopo preservado byte-a-byte do adaptador: SO as formas lineares ligadas por
// sintaxe que o classificador historico reconhecia (direct, constcoef, Cauchy-Euler,
// Hermite, Airy/SpecialODE, Airy parametrico, ParametricCoefficients, FirstOrderLinear).
// Separable/Exact/Homogeneous/Bernoulli NAO sao detectadas a partir de equacao aqui:
// continuam faces declaradas por nome no REPL (OdeSpec/ode_families.hpp), sem chute.
//
// Convenções de publicacao absorvidas pela lib (antes free_side_of/deq_nonzero_or_null
// no adaptador): o spec devolvido ja esta PRONTO para ode_solve_exact — o lado livre
// da equacao (soma + free_part = 0) entra NEGADO (fx/qx), e nas classes homogeneas
// (constcoef/Euler/Hermite/Special/parametric) um qx nulo-de-fato vira AUSENCIA
// (Expression nula), nunca number(0). FirstOrderLinear NAO faz essa conversao: seu
// qx segue o lado livre negado mesmo quando zero (precedente do adaptador).
// `cond_nonzero` (lider simbolico constante-em-x da rota direct) viaja no resultado
// e o adaptador o injeta em result.conditions como nonzero(...), como antes.
#include "internal/ast_args.hpp"
#include "symmath/solver/ode_exact.hpp"

#include <climits>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"  // substitute (valor de a_k em x=2)
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/integer.hpp"

namespace symmath {

const char* ode_classification_reason_name(OdeClassificationReason reason) {
  switch (reason) {
    case OdeClassificationReason::Direct: return "direct";
    case OdeClassificationReason::ConstantCoefficients: return "constcoef";
    case OdeClassificationReason::CauchyEuler: return "cauchy-euler";
    case OdeClassificationReason::HermiteEigenfunction: return "hermite-eigenfunction";
    case OdeClassificationReason::SpecialODE: return "special-ode";
    case OdeClassificationReason::AiryParametric: return "airy-parametric";
    case OdeClassificationReason::ParametricCoefficients: return "parametric-coefficients";
    case OdeClassificationReason::FirstOrderLinear: return "linear";
    case OdeClassificationReason::NonconstantFactorUnderDerivative:
      return "nonconstant_factor_under_derivative";
    case OdeClassificationReason::NoDerivativeTerms: return "no_derivative_terms";
    case OdeClassificationReason::NonlinearDependentTerm: return "nonlinear_dependent_term";
    case OdeClassificationReason::OrderOrTermUnsupported: return "order_or_term_unsupported";
    case OdeClassificationReason::CoefficientUnsupportedForm: return "coefficient_unsupported_form";
  }
  return "?";
}

namespace {

struct OdeClassifyTerm {
  bool is_derivative = false;   /* false => o proprio y (grau 0 da familia) */
  long long order = 0;
  Expression coefficient;
};

// ode_classify_contains_symbol: versão única mentions_symbol() em internal/ast_args.hpp.

// Ex-free_side_of: lado direito tal como as classes o consomem — negativo da parcela
// livre de eq (eq = parte-com-dependente + free_part = 0).
Expression ode_classify_negated_free_side(const Expression& free_part) {
  if (free_part.is_null()) return number(0);
  return expand(make_mul({number(-1), free_part}));
}

// Ex-deq_nonzero_or_null: zero normalizado vira AUSENCIA declarada (spec.qx nulo), nao
// number(0) — a lib distingue homogenea de nao-homogenea por qx.is_null().
Expression ode_classify_nonzero_or_null(const Expression& value) {
  if (value.is_null()) return Expression();
  const auto rat = expand(value).try_rational();
  if (rat && rat->is_zero()) return Expression();
  return value;
}

Expression ode_classify_fold(const Expression& e) {
  return e.is_null() ? Expression() : expand(e);
}

Expression ode_classify_add(const Expression& a, const Expression& b) {
  if (a.is_null()) return b;
  if (b.is_null()) return a;
  return ode_classify_fold(make_add({a, b}));
}

bool ode_classify_is_dependent(const Expression& e, const Expression& dependent) {
  return e.type() == NodeType::Symbol && dependent.type() == NodeType::Symbol &&
         e.symbol_identity() == dependent.symbol_identity();
}

/* Achatar produtos aninhados ANTES de classificar fatores. Medido: 'dsolve(D(y,x,2)==4*y,y)' guardava
 * mul(-1,mul(4,y)) e o laço via UM fator (o Mul interno), que contém a dependente — caía em
 * nonlinear_dependent_term sem razão. Achatar é identidade algébrica (associação), não decisão nova. */
std::vector<Expression> ode_classify_collect_factors(const Expression& node) {
  if (node.is_null()) return {};
  if (node.type() == NodeType::Mul) {
    std::vector<Expression> out;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
      auto sub = ode_classify_collect_factors(ast_arg_at(node, ast_arg_i));
      out.insert(out.end(), sub.begin(), sub.end());
    }
    return out;
  }
  return {node};
}

/* [DSOLVE/D-COEF] Reconhecimento ESTRUTURAL do monômio c·y^(m) com cadeias D-aninhadas e coeficientes
 * dobrados NAS bases. Dois modos, medida pelo lote 180–185 do dono:
 *  • constants_only=true (sob base de Derivative): fatores livres-de-y NÃO podem depender da
 *    independente — d/dx(c(x)·y') ≠ c·y'' sem regra do produto. Ausência de expansão ⇒ recusa
 *    nomeada ('nonconstant_factor_under_derivative'), jamais família espúria (medido antes:
 *    D(x*D(y,x),x)+1==0 publicava '-x + C1' — a família da equação trocada).
 *  • constants_only=false (nível de termo): coeficientes livres-de-y quaisquer são legítimos —
 *    Cauchy-Euler x^k·y^(k) e afins permanecem IDÊNTICOS (sem derivação envolvida não há produto).
 * Ordens somam nos níveis (d/dx·dⁿ = d^(1+n)); overflow-checked → recusa. Base não-monomial
 * (sin(y), y*y, soma com y…) ⇒ false — o chamador publica a recusa nomeada existente.
 * Limite honesto do formato (registrado no lote anterior): o nó Derivative não guarda a variável
 * independente; o reconhecimento usa a `variable` declarada da Equação — mesmo contrato de D(y,x,n). */
std::optional<std::pair<Expression, long long>> ode_classify_monomial(
    const Expression& node, const Expression& dependent, const Expression& variable,
    bool constants_only) {
  if (node.is_null()) return std::nullopt;
  if (!mentions_symbol(node, dependent)) {
    if (constants_only && mentions_symbol(node, variable)) return std::nullopt;
    return std::make_pair(node, 0);
  }
  if (node.type() == NodeType::Symbol) { /* == dependente */
    return std::make_pair(number(1), 0);
  }
  if (is_derivative(node)) {
    if (ast_arg_count(node) != 2u) return std::nullopt;
    const Expression orders = ast_arg_at(node, 1);
    if (!is_list(orders) || ast_arg_count(orders) == 0) return std::nullopt;
    const auto k = ast_arg_at(orders, 0).try_rational();
    if (!k || !k->is_integer() || !k->numerator().fits_long_long()) return std::nullopt;
    const long long kk = k->numerator().to_long_long();
    if (kk < 0) return std::nullopt;
    const auto head = ode_classify_monomial(ast_arg_at(node, 0), dependent, variable, constants_only);
    if (!head) return std::nullopt;
    if (head->second > LLONG_MAX - kk) return std::nullopt; /* overflow adversarial ⇒ recusa nomeada */
    return std::make_pair(head->first, head->second + kk);
  }
  if (node.type() == NodeType::Mul) {
    const auto factors = ode_classify_collect_factors(node);
    Expression acc;
    long long total = 0;
    int cores = 0;
    for (const Expression& factor : factors) {
      const auto part = ode_classify_monomial(factor, dependent, variable, constants_only);
      if (!part) return std::nullopt;
      const Expression& fc = part->first;
      const long long fo = part->second;
      const bool touches = fo > 0 ||
                           (factor.type() == NodeType::Symbol &&
                            factor.symbol_identity() == dependent.symbol_identity());
      if (touches) ++cores;
      total += fo;
      if (!fc.is_null()) acc = acc.is_null() ? fc : ode_classify_fold(make_mul({acc, fc}));
    }
    if (cores != 1) return std::nullopt; /* y², sin(y)·y'…: não-monomial em y ⇒ recusa */
    return std::make_pair(acc.is_null() ? number(1) : acc, total);
  }
  return std::nullopt;
}

/* Termo derivado com coeficiente transportado: o nó TOPO é um Derivative e a base é reconhecida
 * em MODO ESTRICTO (coeficiente sob D precisa ser constante em x — ver ode_classify_monomial). */
std::optional<std::pair<Expression, long long>> ode_classify_derivative_term(
    const Expression& term, const Expression& dependent, const Expression& variable) {
  if (!is_derivative(term)) return std::nullopt;
  return ode_classify_monomial(term, dependent, variable, true);
}

/* [DECL-FIRST/cadeia] CONSTRUÇÃO formal de d^extra/dx^extra sobre expressões compostas

/* =================== [DSOLVE/PRE-EXPANSAO] regra do produto sob D (lote 188–190 do dono) ===================
 * Medida: 'D(D(y,x)*x,x)' recusava <nonconstant_factor_under_derivative> — correto COMO LIMITE DE
 * FORMA, mas o dono ordenou que a recusa estrutural só ocorra quando NÃO HÁ CAMINHO REAL: expandir
 * pela regra do produto ANTES de classificar. Leibniz generalizado:
 *   d^k(c·g) = Σ_{j=0..k} C(k,j)·(d^j c)·(d^{k-j} g),
 * onde c é o fator suave livre-de-y (derivado pela MESMA face da lib — differentiate — provando
 * constância em x quando for símbolo: diff(k,x)=0 é a convenção da casa, precedente dos detectores
 * Euler/paramétricos) e g é a cadeia de derivação da dependente. O disparo é CIRÚRGICO: só nós
 * Derivative cujos rasts falham no modo estrito MAS dobram monômio no permissivo com fator
 * dependente de x; qualquer outra forma (soma não-monomial, sin(y), y²…) segue na recusa nomeada
 * antiga — anti-scope: nada de novo motror além do produto com um núcleo de derivação.
 * Overflow/cotacota: k ≤ 64 e diferenciações iteradas com ausência tipada → aborta a expansão e
 * mantém a recusa antiga (anti-bloqueio). */
long long ode_classify_binomial_small(long long n, long long k) {
  /* C(n,k) por recorrência multiplicativa exata (cada prefixo divide inteiro); n ≤ 64 garantido
   * pelo chamador — sem overflow medida (C(64,32) < 2^63). */
  if (k < 0 || k > n) return 0;
  long long r = 1;
  for (long long i = 1; i <= k; ++i) {
    r = r * (n - k + i) / i;
  }
  return r;
}

/* Expande d^k(base) pela decomposição (fatores suaves livres-de-y) × (cadeia da dependente) —
 * Leibniz generalizado. Retorna false quando não há decomposição legítima (mantém a recusa antiga). */
std::optional<Expression> ode_classify_expand_from_base(const Expression& base, long long k,
                                                       const Expression& dependent,
                                                       const Expression& variable) {
  const auto factors = ode_classify_collect_factors(base);
  Expression core;
  std::vector<Expression> smooth;
  for (const Expression& f : factors) {
    if (mentions_symbol(f, dependent)) {
      if (!core.is_null()) return std::nullopt; /* dois núcleos: fora do desenho */
      core = f;
    } else {
      smooth.push_back(f);
    }
  }
  if (core.is_null()) return std::nullopt;
  /* Peel da cadeia: cur desce até o símbolo dependente; ordens somam (m = altura do núcleo,
   * possivelmente 0 quando o núcleo É o próprio símbolo). */
  Expression cur = core;
  long long m = 0;
  while (is_derivative(cur)) {
    if (ast_arg_count(cur) != 2u || !is_list(ast_arg_at(cur, 1)) ||
        ast_arg_count(ast_arg_at(cur, 1)) == 0)
      return std::nullopt;
    const auto ki = ast_arg_at(ast_arg_at(cur, 1), 0).try_rational();
    if (!ki || !ki->is_integer() || !ki->numerator().fits_long_long()) return std::nullopt;
    const long long vi = ki->numerator().to_long_long();
    if (vi < 0 || m > LLONG_MAX - vi) return std::nullopt;
    m += vi;
    cur = ast_arg_at(cur, 0);
  }
  if (!(cur.type() == NodeType::Symbol &&
        cur.symbol_identity() == dependent.symbol_identity())) {
    return std::nullopt; /* núcleo não cala no símbolo dependente (sin(y), y²…) */
  }
  Expression c;
  for (const Expression& f : smooth) {
    c = c.is_null() ? f : ode_classify_fold(make_mul({c, f}));
  }
  if (c.is_null()) c = number(1);
  /* Leibniz: Σ_j C(k,j)·(d^j c)·y^(m+k−j); cada d^j pela face pública differentiate. */
  std::vector<Expression> terms;
  for (long long j = 0; j <= k; ++j) {
    Expression dc = c;
    for (long long t = 0; t < j; ++t) {
      dc = full_simplify(differentiate(dc, variable));
      if (dc.is_null()) return std::nullopt; /* ausência tipada: aborta e mantém a recusa antiga */
    }
    const long long binom = ode_classify_binomial_small(k, j);
    Expression ypart = derivative_term(cur, {m + k - j}); /* ordem 0 cai no próprio cur */
    terms.push_back(ode_classify_fold(make_mul({number(binom), dc, ypart})));
  }
  return ode_classify_fold(make_add(terms));
}

/* Tenta-expandir UM nó Derivative cujos rasts falham no modo estrito. Bases MUL decompõem direto;
 * bases ADD distribuem pela linearidade (d^k(a+b)=d^k a+d^k b) — medido no triplamente-aninhado
 * 'D(D(D(y,x)*x,x),x)': o filho interno já expandido vira soma no base do externo. Qualquer forma
 * sem decomposição legítima retorna false e segue na recusa nomeada antiga. */
std::optional<Expression> ode_classify_expand_deriv_node(const Expression& node,
                                                        const Expression& dependent,
                                                        const Expression& variable) {
  if (!is_derivative(node)) return std::nullopt;
  if (ast_arg_count(node) != 2u) return std::nullopt;
  const Expression orders = ast_arg_at(node, 1);
  if (!is_list(orders) || ast_arg_count(orders) == 0) return std::nullopt;
  const auto ko = ast_arg_at(orders, 0).try_rational();
  if (!ko || !ko->is_integer() || !ko->numerator().fits_long_long()) return std::nullopt;
  const long long k = ko->numerator().to_long_long();
  if (k < 1 || k > 64) return std::nullopt;
  /* Gate cirúrgico: nó que JÁ classifica limpo nunca é tocado (goldens byte-a-byte por construção). */
  if (ode_classify_monomial(node, dependent, variable, true)) return std::nullopt;
  const Expression base = ast_arg_at(node, 0);
  if (base.type() == NodeType::Add) {
    /* distributividade: cada parcela expansível individualmente; qualquer uma irrecuperável
     * aborta tudo (ausência ≠ meio-caminho publicado). */
    std::vector<Expression> pieces;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(base); ++ast_arg_i) {
      const auto p = ode_classify_expand_from_base(ast_arg_at(base, ast_arg_i), k, dependent, variable);
      if (!p) return std::nullopt;
      pieces.push_back(*p);
    }
    return ode_classify_fold(make_add(pieces));
  }
  return ode_classify_expand_from_base(base, k, dependent, variable);
}

/* Percorre a árvore reescrevendo os nós Derivative expansíveis (bottom-up nos contêineres que
 * aparecem em equações: Add/Mul). Formas fora disso seguem INTACTAS — a pré-expansão nunca muda
 * uma equação que já classifica (goldens byte-a-bytes por construção). */
std::pair<Expression, bool> ode_classify_preexpand_tree(const Expression& in,
                                                       const Expression& dependent,
                                                       const Expression& variable) {
  if (in.is_null()) return std::make_pair(in, false);
  switch (in.type()) {
    case NodeType::Add:
    case NodeType::Mul: {
      bool changed = false;
      std::vector<Expression> kids;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(in); ++ast_arg_i) {
        const auto [c, kid_changed] =
            ode_classify_preexpand_tree(ast_arg_at(in, ast_arg_i), dependent, variable);
        changed = changed || kid_changed;
        kids.push_back(c);
      }
      return std::make_pair((in.type() == NodeType::Add) ? make_add(kids) : make_mul(kids),
                            changed);
    }
    case NodeType::Derivative: {
      /* BOTTOM-UP primeiro: filhos são processados ANTES da tentativa de expansão deste nó —
       * medido no triplamente-aninhado: o filho interno expandido vira SOMA no base do externo,
       * que então distribui pela linearidade (ode_classify_expand_deriv_node, ramo Add). */
      if (ast_arg_count(in) != 2u || !is_list(ast_arg_at(in, 1)))
        return std::make_pair(in, false);
      const auto [head, head_changed] =
          ode_classify_preexpand_tree(ast_arg_at(in, 0), dependent, variable);
      bool changed = head_changed;
      std::vector<long long> orders;
      const Expression order_list = ast_arg_at(in, 1);
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(order_list); ++ast_arg_i) {
        const Expression o = ast_arg_at(order_list, ast_arg_i);
        const auto q = o.try_rational();
        if (!q || !q->is_integer() || !q->numerator().fits_long_long())
          return std::make_pair(in, changed);
        orders.push_back(q->numerator().to_long_long());
      }
      const Expression cand = derivative_term(head, orders);
      if (const auto expanded = ode_classify_expand_deriv_node(cand, dependent, variable))
        return std::make_pair(*expanded, true);
      return std::make_pair(cand, changed);
    }
    default:
      return std::make_pair(in, false);
  }
}

/* Ilhas do mundo aproximado (Numeric) ou estendido (Extended): a rota paramétrica exige símbolo
 * livre; promoção silenciosa entre mundos é proibida — este guard mantém os casos aproximados na
 * recusa antiga nomeada. */
bool ode_classify_contains_approximation(const Expression& node) {
  if (!node) return false;
  if (node.type() == NodeType::Numeric || node.type() == NodeType::Extended) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    if (ode_classify_contains_approximation(ast_arg_at(node, ast_arg_i))) return true;
  }
  return false;
}

}  // namespace

/* Classificação das classes ligadas por sintaxe. NÃO é detecção universal: fora daqui devolve
 * ok=false com motivo tipado (OdeClassificationReason), em vez de chutar classe e publicar família errada.
 * 'variable' é a independente da Equação: entra só para a detecção Cauchy-Euler (coeficientes a_k·x^k). */
struct OdeTermCollection {
  std::vector<OdeClassifyTerm> terms;
  Expression free_part;
  bool unrecognized = false;
  bool product_rule_gap = false;
};

/* [R6] Fase 1 — COLETA: achata a soma em termos (derivadas, y, parcelas livres) e poda
 * termos de coeficiente zero. Não decide classe: só registra o que a sintaxe diz. */
OdeTermCollection collect_ode_terms(const Expression& eq, const Expression& dependent,
                                    const Expression& variable) {
  OdeTermCollection collection;
  /* [DSOLVE/PRE-EXPANSAO] regra do produto sob D ANTES de classificar (lote 188–190 do dono):
   * 'D(D(y,x)*x,x)' vira x·y''+y' structuralmente; o que NÃO expande segue na recusa antiga —
   * equações já limpas são reescritas IDENTICAS por construção (goldens byte-a-byte). */
  const Expression eq_norm = ode_classify_preexpand_tree(eq, dependent, variable).first;
    std::vector<Expression> stack;
    std::vector<Expression> flat;
    stack.push_back(eq_norm.is_null() ? eq : eq_norm);
    while (!stack.empty()) {
      const Expression node = stack.back();
      stack.pop_back();
      if (node.is_null()) continue;
      if (node.type() == NodeType::Add) {
        for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i)
          stack.push_back(ast_arg_at(node, ast_arg_i));
        continue;
      }
      flat.push_back(node);
    }

  
  
  
    collection.product_rule_gap = false; /* termo derivado com fator NÃO-constante sob D: recusa nomeada própria */

    for (const Expression& term : flat) {
      if (const auto part = ode_classify_derivative_term(term, dependent, variable)) {
        collection.terms.push_back(OdeClassifyTerm{true, part->second,
                                        part->first.is_null() ? number(1) : part->first});
        continue;
      }
      if (ode_classify_is_dependent(term, dependent)) {
        collection.terms.push_back(OdeClassifyTerm{false, -1, number(1)});
        continue;
      }
      if (term.type() == NodeType::Mul) {
        const auto factors = ode_classify_collect_factors(term);
        Expression coefficient;
        bool kind_set = false;
        long long factor_order = 0;
        bool factor_is_y = false;
        bool factor_ok = true;
        Expression deriv_coeff; /* coeficiente que viajava DENTRO do fator derivado (lote 180–185) */
        for (const Expression& factor : factors) {
          if (const auto part = ode_classify_derivative_term(factor, dependent, variable)) {
            if (kind_set) { factor_ok = false; break; }
            kind_set = true; factor_order = part->second; factor_is_y = false;
            deriv_coeff = part->first;
            continue;
          }
          if (ode_classify_is_dependent(factor, dependent)) {
            if (kind_set) { factor_ok = false; break; }
            kind_set = true; factor_order = -1; factor_is_y = true;
            continue;
          }
          if (mentions_symbol(factor, dependent)) { factor_ok = false; break; }
          coefficient = coefficient.is_null() ? factor : ode_classify_fold(make_mul({coefficient, factor}));
        }
        if (factor_ok && kind_set) {
          OdeClassifyTerm t;
          t.is_derivative = !factor_is_y;
          t.order = factor_order;
          t.coefficient = coefficient.is_null() ? number(1) : coefficient;
          /* COEFICIENTE DO FATOR DERIVADO entra no líder: 'D(1.1*y,x)*3' é 3.3·y', não y'.
           * Unidade exata é no-op por construção (goldens das formas sem coef intactas). */
          if (!deriv_coeff.is_null()) {
            const auto rr = full_simplify(deriv_coeff).try_rational();
            const bool unit = rr.has_value() && *rr == Rational{1};
            if (!unit) {
              t.coefficient =
                  t.coefficient.is_null() ? deriv_coeff : ode_classify_fold(make_mul({t.coefficient, deriv_coeff}));
            }
          }
          collection.terms.push_back(t);
          continue;
        }
        if (factor_ok) {                 /* produto sem dependente: parcela livre */
          collection.free_part = ode_classify_add(collection.free_part, term);
          continue;
        }
        collection.unrecognized = true;
        continue;
      }
      if (mentions_symbol(term, dependent)) {
        /* [DSOLVE/D-COEF/RECUSA] distinguindo a CAUSA: um termo derivado que SERIA monômio solto
         * (reconhecido no modo permissivo) mas falha no modo estrito carrega fator NÃO-constante sob D —
         * a regra do produto não está expandida; dizer 'nonlinear' ali seria FALSO (é linear!). */
        if (is_derivative(term) &&
            ode_classify_monomial(term, dependent, variable, false)) {
          collection.product_rule_gap = true;
        }
        collection.unrecognized = true;             /* dependente fora de forma linear reconhecida (sin(y), y^2…) */
        continue;
      }
      collection.free_part = ode_classify_add(collection.free_part, term);
    }

    /* [DSOLVE-FOLD-ZERO/CLASSIFICAÇÃO — item (a) do dono, precedente EDO-2A] Descarte de termos de
     * coeficiente ZERO ANTES da classificação: y''+0·x·y==0 É y''==0 — um termo multiplicado por zero
     * não contribui nada (identidade algébrica; a verificação usa expand+full_simplify com try_rational,
     * aritmética canon existente e o MESMO zero como segunda verdade). Medido antes: os degenerados
     * '+0*x*y', '+0*y' e '+0*x·D(y,x,1)' caíam em <constcoef> publicando o ruído exp(0*x)*C;
     * após a poda chegam à rota <direct> como y''=0 ⇒ C1 + C2*x (a MESMA família já provada de
     * 'dsolve(D(y,x,2)==0,y)', corpus 38/113). Sem termos remanescentes a ausência segue nomeada
     * (no_derivative_terms — equação sem derivada não tem família de y). */
    {
      std::vector<OdeClassifyTerm> kept;
      for (const OdeClassifyTerm& term : collection.terms) {
        const Expression simplified = full_simplify(term.coefficient);
        const auto rat = simplified.try_rational();
        if (rat.has_value() && rat->is_zero()) continue;   // parcela nula: identidade removível
        kept.push_back(term);
      }
      collection.terms.swap(kept);
    }
  return collection;
}

/* [R6] Fase 2 — DECISÃO: sobre os termos coletados, escolhe a classe na ordem registrada
 * (Direct > ConstantCoefficients > Cauchy-Euler > Hermite/Airy/Paramétrico >
 * FirstOrderLinear). A ordem é o contrato: não reordenar sem re-medir os pins. */
void decide_ode_class(OdeClassificationResult& out, const OdeTermCollection& collection,
                      const Expression& variable) {
    if (collection.product_rule_gap) {
      /* Recusa nomeada PRÓPRIA (apêndice do vocabulário): d/dx(c(x)·y^(n)) exige a regra do produto,
       * que esta camada não expande — ausência ≠ palpite; publicar x·y^(n) aqui publicaria a família
       * da equação ERRADA (medido no lote 184). ANTES de collection.terms.empty(): o termo problemático não vira
       * OdeClassifyTerm, então esvazia terms e mascararia a causa verdadeira (medido: saía no_derivative_terms). */
      out.reason = OdeClassificationReason::NonconstantFactorUnderDerivative;
      return;
    }
    if (collection.terms.empty()) {
      out.reason = OdeClassificationReason::NoDerivativeTerms;
      return;
    }
    if (collection.unrecognized) {
      out.reason = OdeClassificationReason::NonlinearDependentTerm;
      return;
    }

    long long max_order = 0;
    for (const OdeClassifyTerm& t : collection.terms) {
      const long long o = t.is_derivative ? t.order : 0;
      if (o > max_order) max_order = o;
    }

    /* Coeficientes acumulados EM ESPAÇO DE EXPRESSÃO: Rational não expõe aritmética pública (só
     * comparações), então a soma passa pela camada de normalização e o resultado é conferido como
     * racional antes de virar dado da classe. */
    bool all_rational = true;
    std::vector<Expression> coeff_by_order(static_cast<size_t>(max_order) + 1u, number(0));
    for (const OdeClassifyTerm& t : collection.terms) {
      const long long o = t.is_derivative ? t.order : 0;
      const Expression folded = ode_classify_fold(t.coefficient);
      coeff_by_order[static_cast<size_t>(o)] = ode_classify_add(coeff_by_order[static_cast<size_t>(o)], folded);
      if (!ode_classify_fold(coeff_by_order[static_cast<size_t>(o)]).try_rational()) all_rational = false;
    }

    /* y^(n) = f(x): um único termo derivado e nenhuma parcela com a dependente. Preferido sobre
     * ConstantCoefficients MEDIDO: 'dsolve(D(y,x,2)==sin(x), y)' pela rota de coeficientes publicava uma
     * família com termos exp(0*x) e '+x' espúrios, enquanto a integração direta dá −sin(x)+C1·x+C2 — a
     * mesma resposta com o ruído que a linha não precisa carregar. */
    if (collection.terms.size() == 1u && collection.terms.front().is_derivative) {
      /* [DSOLVE/DIRECT-LÍDER] Medido no lote 185: a rota integrava fx SEM dividir pelo líder —
       * '2*D(y,x,2)==4' publicava a família de y''=4 (2x²) e 'k*D(y,x,2)+1==0' a de y''=-1 SEM
       * nonzero(k): dois silêncios errados sob [exato]. Correção:
       *  • líder RACIONAL ≠0: divisão exata por racional ≠0 é identidade do corpo (precedente já
       *    citado neste arquivo: "Coeficiente monizado P = c0/a — divisão por racional ≠ 0 é exata"
       *    no detector Hermite); c·y^(n)=f ⟺ y^(n)=f/c, líder 1 segue no-op (goldens intactos);
       *  • líder NÃO-racional (simbólico k…): fora da rota honesta de integração direta — cai nos
       *    detectores seguintes (paramétrico/homogêneo com condição nonzero ou recusa nomeada).
       *    Jamais descartar o coeficiente em silêncio. */
      const Expression lead = ode_classify_fold(collection.terms.front().coefficient);
      const auto lead_rat = lead.try_rational();
      if (lead_rat.has_value() && !lead_rat->is_zero()) {
        out.ok = true;
        out.reason = OdeClassificationReason::Direct;
        out.spec.kind = OdeClass::DirectIntegrate;
        out.spec.order = collection.terms.front().order;
        Expression rhs = collection.free_part.is_null() ? number(0) : collection.free_part;
        if (*lead_rat != Rational{1}) {
          rhs = ode_classify_fold(make_mul({rhs, make_pow(lead, number(-1))}));
        }
        out.spec.fx = ode_classify_negated_free_side(rhs);
        return;
      }
      /* [DSOLVE/D-COEF-SIMBOLICO — lote 188 do dono] Líder SIMBÓLICO provadamente CONSTANTE EM X:
       * k·y''+f=0 ⟺ y''=−f/k com a condição nonzero(k) VIAGEM VISÍVEL com a família (canal
       * condicoes:, precedente airy-parametric caso 112). A constância-em-x é PROVADA por derivação
       * (d/dk... isto é d/dx(lead)==0), jamais assumida — MESMA técnica dos detectores Euler e
       * paramétrico deste arquivo. Medido de viabilidade: o motor já integra símbolo livre
       * ('dsolve(D(y,x,2)==-1/k,y)' → '-1/2*k^(-1)*x^2 + C1+C2*x'). Ilhas aproximadas ficam FORA
       * (promotion proibida); líder não-constante (ex.: x) continua na recusa antiga. */
      if (!lead.is_null() && !ode_classify_contains_approximation(lead)) {
        const Expression lead_deriv = full_simplify(differentiate(lead, variable));
        const auto lz = lead_deriv.try_rational();
        if (lz.has_value() && lz->is_zero()) {
          out.ok = true;
          out.reason = OdeClassificationReason::Direct;
          out.spec.kind = OdeClass::DirectIntegrate;
          out.spec.order = collection.terms.front().order;
          Expression rhs = collection.free_part.is_null() ? number(0) : collection.free_part;
          out.spec.fx = ode_classify_negated_free_side(
              ode_classify_fold(make_mul({rhs, make_pow(lead, number(-1))})));
          out.cond_nonzero = lead;
          return;
        }
      }
      /* líder simbólico não-constante/aproximado: segue adiante (recusa nomeada honesta) */
    }

    if (all_rational) {
      out.ok = true;
      out.reason = OdeClassificationReason::ConstantCoefficients;
      out.spec.kind = OdeClass::ConstantCoefficients;
      out.spec.order = max_order;
      out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
      out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
      return;
    }

    /* [DSOLVE/EULER] Família Cauchy-Euler Σ a_k·x^k·y^(k)=0, a_k∈Q, HOMOGÊNEA (EDO-010 na lib:
     * solve_cauchy_euler publica equação indicial + base real/complexa com resíduo provado).
     * MEDIDO antes deste bloco: 'dsolve(x^2*D(y,x,2)+3*x*D(y,x,1)-y==0,y)' caía na recusa final com
     * <coefficient_depends_on_y> — nome incorreto (os coeficientes dependem de X, não de y) e, pior,
     * chegava ANTES da família ter chance. Detecção STRUCTURAL, não chute: cada coeficiente da ordem k
     * tem de ser exatamente a_k·x^k com a_k racional — conferir dividindo por x^k (full_simplify fecha
     * x^2/x^2=1, 3x/x=3). Parcela livre presente ⇒ fora da fatia homogênea (lib recusa qx≠null); o
     * gate cai para as rotas abaixo e a ausência permanece nomeada.
     * ORDEM: depois de ConstantCoefficients (coef racionais PURA seguem a rota já provada do núcleo)
     * e antes de FirstOrderLinear — sem sobreposição possível: EDO de 1ª ordem unitária com p(x)
     * racional é constcoef; p(x)=c/x falha no teste de potência (c/x ≠ racional) e segue linear.
     * HOMOGÊNEA mede ZERO TAMBÉM: '...==0' chega como parcela livre NULA-DE-FATO (nó 0 da
     * normalização), não como ausência — o mesmo nó zero que constcoef já aceita e a lib exige nulo
     * para qx (ode_classify_nonzero_or_null na rota faz essa conversão).
     * TESTE ESTRUTURAL MEDIDO (evidence/probe_euler.cpp): o normalizador da casa NÃO dobra potências de
     * produto (x^2*x^-2 permanece literal — lacuna registrada do núcleo, fora desta borda). O que FECHA
     * é derivação: d/dx(coef·x^-k) simplifica a zero ⇔ coef·x^-k é CONSTANTE em x ⇔ coef = a_k·x^k com
     * a_k fixo; o valor de a_k sai por substituição num ponto (x=2 ≠ 0 ≠ dependente): função de derivada
     * zero é constante em todo domínio conectado, logo o ponto representa o valor — sem aproximação. */
    bool homogeneous = collection.free_part.is_null();
    if (!homogeneous) {
      const auto fr = ode_classify_fold(collection.free_part).try_rational();
      homogeneous = fr.has_value() && fr->is_zero();
    }
    if (homogeneous && max_order >= 1) {
      std::vector<Expression> euler_coeffs;
      bool is_euler = true;
      for (long long k = 0; k <= max_order && is_euler; ++k) {
        const Expression coeff = ode_classify_fold(coeff_by_order[static_cast<size_t>(k)]);
        Expression scaled = coeff;
        if (k > 0) {
          scaled = expand(make_mul({coeff, make_pow(variable, number(-k))}));
        }
        /* derivada do quociente tem de canonicalizar em zero (constância provada por derivação) */
        const Expression deriv = full_simplify(differentiate(scaled, variable));
        const auto dz = deriv.try_rational();
        if (!dz.has_value() || !dz->is_zero()) {
          is_euler = false;
          break;
        }
        /* a_k = valor da constante: substituição em x=2 (ponto neutro para Log/pow e distinto da
         * dependente); se não dobrar em racional, a forma não é EULER de coeficiente racional. */
        Expression at_point = full_simplify(substitute(scaled, {{variable, number(2)}}));
        const auto rat = at_point.try_rational();
        if (!rat) {
          is_euler = false;
          break;
        }
        euler_coeffs.push_back(rational(rat->numerator(), rat->denominator()));
      }
      if (is_euler) {
        out.ok = true;
        out.reason = OdeClassificationReason::CauchyEuler;
        out.spec.kind = OdeClass::CauchyEuler;
        out.spec.order = max_order;
        out.spec.coeffs.assign(euler_coeffs.begin(), euler_coeffs.end());
        out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
        return;
      }
    }

    /* [QUÂNTICO-1D/CLASSIFICAÇÃO] Segunda ordem HOMOGÊNEA com coeficientes NÃO racionais. Três
     * detector estruturais disjuntos (o de x-dependência separa uns dos outros por construção):
     *   HermiteEigenfunction : P ≡ A−x² com A=2n+1, n∈[0,64] — autoestados do oscilador quântico;
     *   SpecialODE (Airy)    : P ≡ ±x — base AiryAi/AiryBi sem parâmetro ν;
     *   ParametricCoefficients: P constante em x PROVADA por derivação (parâmetro livre: k², sin(k),
     *     2k+1). O mundo aproximado (Numeric/Extended) fica FORA por construção — promotion
     *     silenciosa entre mundos é proibida; esses casos seguem a recusa antiga.
     * Cada detector SÓ rotula: a PUBLICação continua gateada pela prova de resíduo da lib sobre os
     * coeficientes ORIGINAIS; classificador errado vira recusa nomeada, jamais família espúria. */
    if (homogeneous && max_order == 2 && coeff_by_order.size() >= 3u) {
      const Expression middle = ode_classify_fold(coeff_by_order[1]);
      const auto middle_zero = full_simplify(middle).try_rational();
      const auto lead_value = ode_classify_fold(coeff_by_order[2]).try_rational();
      const bool ok_lead = lead_value.has_value() && !lead_value->is_zero();
      const bool ok_middle = middle_zero.has_value() && middle_zero->is_zero();
      if (ok_lead && ok_middle) {
        const Expression c0 = ode_classify_fold(coeff_by_order[0]);
        // Coeficiente monizado P = c0/a (divisão por racional ≠ 0 é exata; o resíduo final é provado
        // sobre os coeficientes originais — isto é só proposta de classe).
        const Expression monic = expand(make_mul({c0, make_pow(coeff_by_order[2], number(-1))}));
        /* HERMITE: P + x² ≡ A ∈ Q ⇒ candidato A−x²; n=(A−1)/2 inteiro em [0, teto] e a identidade
         * completa P ≡ (2n+1)−x² é REPROVADA uma única vez (canonicalização da diferença — não
         * basta casamento pontual). */
        const Expression hermite_a_expr = full_simplify(make_add({monic, make_pow(variable, number(2))}));
        const auto hermite_a = hermite_a_expr.try_rational();
        if (hermite_a.has_value()) {
          const Integer numerator = hermite_a->numerator() - hermite_a->denominator();
          const Integer denominator_2 = hermite_a->denominator() * Integer{2};
          const bool divides = (numerator % denominator_2).is_zero() && numerator.fits_long_long();
          if (divides) {
            const long long order_n = (numerator / denominator_2).to_long_long();
            if (order_n >= 0 && order_n <= 64) {
              const Expression target =
                  make_add({number(2 * order_n + 1),
                            make_mul({number(-1), make_pow(variable, number(2))})});
              const Expression difference =
                  full_simplify(make_add({monic, make_mul({number(-1), target})}));
              const auto zero_check = difference.try_rational();
              if (zero_check.has_value() && zero_check->is_zero()) {
                out.ok = true;
                out.reason = OdeClassificationReason::HermiteEigenfunction;
                out.spec.kind = OdeClass::HermiteEigenfunction;
                out.spec.order = max_order;
                out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
                out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
                return;
              }
            }
          }
        }
        /* AIRY: P ≡ −x (y''−xy=0 ⇒ Ai(x),Bi(x)) ou P ≡ +x (y''+xy=0 ⇒ Ai(−x),Bi(−x)). Sem
         * parâmetro ν: a lib tenta a camada Airy e, fora da forma, mantém o contrato antigo. */
        const Expression airy_negative = full_simplify(make_add({monic, variable}));
        const Expression airy_positive =
            full_simplify(make_add({monic, make_mul({number(-1), variable})}));
        const auto airy_negative_zero = airy_negative.try_rational();
        const auto airy_positive_zero = airy_positive.try_rational();
        const bool is_airy = (airy_negative_zero.has_value() && airy_negative_zero->is_zero()) ||
                             (airy_positive_zero.has_value() && airy_positive_zero->is_zero());
        if (is_airy) {
          out.ok = true;
          out.reason = OdeClassificationReason::SpecialODE;
          out.spec.kind = OdeClass::SpecialODE;
          out.spec.order = max_order;
          out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
          out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
          return;
        }
        /* AIRY-PARAMETRICO (roadmap passo 4 — aprovação do dono): P ≡ K·x com K SIMBÓLICO constante
         * em x PROVADA por derivação (mesma técnica do detector ParametricCoefficients; as formas
         * literais ±x já foram capturadas acima pela rota Airy). Rotula SOMENTE: a publicação continua
         * gateada pela prova de resíduo da lib sobre os coeficientes ORIGINAIS, e a condição
         * nonzero(K) append-only viaja com ela. Mundo aproximado fica FORA por construção (promotion
         * proibida — esses casos seguem a recusa antiga). */
        const auto c0_scaling_rat = full_simplify(c0).try_rational();
        const bool scaling_symbolic =
            !c0.try_rational().has_value() && !c0_scaling_rat.has_value();
        if (scaling_symbolic && !ode_classify_contains_approximation(c0)) {
          // P/x: se a derivada é PROVADAMENTE nula, P é proporcional a x com fator constante em x.
          const Expression scaling_ratio =
              expand(make_mul({monic, make_pow(variable, number(-1))}));
          const Expression scaling_derivative =
              full_simplify(differentiate(scaling_ratio, variable));
          const auto scaling_zero = scaling_derivative.try_rational();
          if (scaling_zero.has_value() && scaling_zero->is_zero()) {
            out.ok = true;
            out.reason = OdeClassificationReason::AiryParametric;
            out.spec.kind = OdeClass::SpecialODE;
            out.spec.order = max_order;
            out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
            out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
            return;
          }
        }
        /* PARAMÉTRICO: P constante em x PROVADA por derivação (derivada identicamente nula ⇔
         * constante no domínio conectado — mesma técnica da detecção Cauchy-Euler acima); simbólico
         * (não racional) e sem ilhas aproximadas Numeric/Extended (promotion proibida — esses casos
         * seguem a recusa antiga <coefficient_unsupported_form>). */
        const auto c0_rational = full_simplify(c0).try_rational();
        const bool symbolic_coefficient =
            !c0.try_rational().has_value() && !c0_rational.has_value();
        const Expression derivative = full_simplify(differentiate(c0, variable));
        const auto derivative_zero = derivative.try_rational();
        if (symbolic_coefficient && derivative_zero.has_value() && derivative_zero->is_zero() &&
            !ode_classify_contains_approximation(c0)) {
          out.ok = true;
          out.reason = OdeClassificationReason::ParametricCoefficients;
          out.spec.kind = OdeClass::ParametricCoefficients;
          out.spec.order = max_order;
          out.spec.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
          out.spec.qx = ode_classify_nonzero_or_null(ode_classify_negated_free_side(collection.free_part));
          return;
        }
      }
    }

    /* y' + p(x)*y = q(x): ordem máxima 1, coeficiente de y' unitário racional e p(x) não-racional. */
    bool lead_unit = false;
    Expression px;
    for (const OdeClassifyTerm& t : collection.terms) {
      const auto rat = ode_classify_fold(t.coefficient).try_rational();
      if (t.is_derivative && t.order == 1) {
        if (rat && *rat == Rational{1}) lead_unit = true;
      } else if (!t.is_derivative) {
        px = t.coefficient;
      }
    }
    if (max_order == 1 && lead_unit && !px.is_null()) {
      out.ok = true;
      out.reason = OdeClassificationReason::FirstOrderLinear;
      out.spec.kind = OdeClass::FirstOrderLinear;
      out.spec.px = px;
      out.spec.qx = ode_classify_negated_free_side(collection.free_part);
      return;
    }

    out.reason = all_rational ? OdeClassificationReason::OrderOrTermUnsupported
                              : OdeClassificationReason::CoefficientUnsupportedForm;
    return;
}

/* Classificação das classes ligadas por sintaxe. NÃO é detecção universal: fora daqui devolve
 * ok=false com motivo tipado (OdeClassificationReason), em vez de chutar classe e publicar família errada.
 * 'variable' é a independente da Equação: entra só para a detecção Cauchy-Euler (coeficientes a_k·x^k).
 * [R6] Orquestração fina: coleta (collect_ode_terms) + decisão (decide_ode_class) — a lógica
 * mora nas duas fases; esta função só liga uma à outra. */
OdeClassificationResult classify_ode_equation(const Expression& eq, const Expression& dependent,
                                       const Expression& variable) {
  OdeClassificationResult out;
  out.spec.variable = variable;
  const OdeTermCollection collection = collect_ode_terms(eq, dependent, variable);
  decide_ode_class(out, collection, variable);
  return out;
}
}  // namespace symmath


