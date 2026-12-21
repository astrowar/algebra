// Transformações trigonométricas REAIS: expansão de argumentos soma (fórmulas de adição),
// redução de potências pares (ângulo duplo) e conversões exponenciais nos dois sentidos
// (definições de Euler / hiperbólicas). Tudo puro e determinístico (C1); formas fora do
// alcance das fórmulas permanecem FIÉIS à entrada (ausência honesta, D3).
#include "internal/ast_args.hpp"
#include "symmath/algebra/trigonometric.hpp"

#include "internal/poly_canon.hpp"
#include "internal/fn_catalog.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/constants.hpp"

#include <algorithm>
#include <climits>
#include <optional>
#include <string>
#include <vector>

#include "algebra/expand_factor_detail.hpp"
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

// Teto de orçamento da recomposição pós-redução (trig_reduce): contido, puro e determinístico.
constexpr std::size_t kRecombineBudget = 4096;

// Substitui filhos preservando o payload do nó (fn_identity incluído).
Expression rebuild_with(const Expression& expr, const std::vector<Expression>& children) {
  Node copy = *expr.node();
  copy.args.clear();
  for (const Expression& child : children) copy.args.push_back(child.node());
  return Expression(symmath::IntrusivePtr<symmath::Node>::make(std::move(copy)));
}

bool is_two_term_sum(const Expression& arg, Expression& left, Expression& right) {
  if (arg.type() != NodeType::Add || ast_arg_count(arg) != 2) return false;
  left = ast_arg_at(arg, 0);
  right = ast_arg_at(arg, 1);
  return true;
}

// tan(a+b)=(tan a+tan b)/(1−tan a·tan b); tanh troca o sinal do produto. Declarada antes
// de addition_formula (usada no caso default).
std::optional<Expression> quotient_formula(FnKind kind, const Expression& fa,
                                           const Expression& fb) {
  const Expression cross = make_mul({fa, fb});
  const Expression denominator =
      kind == FnKind::Tan ? make_add({number(1), make_mul({number(-1), cross})})
                          : make_add({number(1), cross});
  return make_mul({make_add({fa, fb}), make_pow(denominator, number(-1))});
}

// Fórmulas de adição por par (a,b): identidades EXATAS do catálogo clássico (T01 da matriz
// old: sin(x+y)=sin x cos y+cos x sin y, e análogas hiperbólicas).
std::optional<Expression> addition_formula(FnKind kind, const Expression& a,
                                           const Expression& b) {
  const Expression fa = make_fn(kind, {a});
  const Expression fb = make_fn(kind, {b});
  switch (kind) {
    case FnKind::Sin:
      return make_add({make_mul({fa, make_fn(FnKind::Cos, {b})}),
                       make_mul({make_fn(FnKind::Cos, {a}), fb})});
    case FnKind::Cos:
      return make_add({make_mul({fa, make_fn(FnKind::Cos, {b})}),
                       make_mul({number(-1), make_fn(FnKind::Sin, {a}),
                                 make_fn(FnKind::Sin, {b})})});
    case FnKind::Sinh:
      return make_add({make_mul({fa, make_fn(FnKind::Cosh, {b})}),
                       make_mul({make_fn(FnKind::Cosh, {a}), fb})});
    case FnKind::Cosh:
      return make_add({make_mul({fa, make_fn(FnKind::Cosh, {b})}),
                       make_mul({make_fn(FnKind::Sinh, {a}), make_fn(FnKind::Sinh, {b})})});
    default:
      return quotient_formula(kind, fa, fb);   // Tan e Tanh
  }
}

std::optional<Expression> addition_rule(const Expression& node) {
  if (node.type() != NodeType::Fn || ast_arg_count(node) != 1) return std::nullopt;
  const FnKind kind = node.fn_kind();
  // [CAT-C] porta de família via CATÁLOGO (TRA-04): trig6 = kTrigExpansionMates, declarado UMA
  // vez em src/internal/fn_catalog.cpp — mesma lista do gate antigo e da duplicata trig_family().
  if (!internal::fn_in_family(kind, internal::kTrigExpansionMates)) return std::nullopt;
  Expression left;
  Expression right;
  if (!is_two_term_sum(ast_arg_at(node, 0), left, right)) return std::nullopt;
  return addition_formula(kind, left, right);
}

Expression expand_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = expand_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  if (auto hit = addition_rule(base)) return *hit;
  return base;
}

// --- redução de potências pares (ângulo duplo) ----------------------------------

std::optional<long long> even_exponent_at_least_two(const Expression& expr) {
  if (expr.type() != NodeType::Pow || ast_arg_count(expr) != 2) return std::nullopt;
  const auto exponent = ast_arg_at(expr, 1).try_rational();
  if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
    return std::nullopt;
  const long long value = exponent->numerator().to_long_long();
  if (value < 2 || value % 2 != 0) return std::nullopt;
  return value;
}

// Redução clássica: sin²t=(1−cos2t)/2, cos²t=(1+cos2t)/2, sinh²t=(cosh2t−1)/2,
// cosh²t=(cosh2t+1)/2; potência par n eleva a forma-base a n/2 (sem展开 binomial).
std::optional<Expression> half_angle_power(const Expression& node, long long exponent) {
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != NodeType::Fn ||
      ast_arg_count(ast_arg_at(node, 0)) != 1)
    return std::nullopt;
  const Expression base_fn = ast_arg_at(node, 0);
  const Expression doubled = make_mul({number(2), ast_arg_at(base_fn, 0)});
  FnKind inner = FnKind::Cos;
  int sign = 1;
  switch (base_fn.fn_kind()) {
    case FnKind::Sin:  inner = FnKind::Cos;  sign = -1; break;   // sin²t =(1−cos2t)/2
    case FnKind::Cos:  inner = FnKind::Cos;  sign = 1;  break;
    case FnKind::Sinh: inner = FnKind::Cosh; sign = -1; break;   // sinh²t=(cosh2t−1)/2
    case FnKind::Cosh: inner = FnKind::Cosh; sign = 1;  break;
    default: return std::nullopt;
  }
  const Expression core = make_fn(inner, {doubled});
  // sinh² é o único par cuja forma canônica é (cosh2t − 1)/2: termo núcleo primeiro.
  const Expression summand =
      base_fn.fn_kind() == FnKind::Sinh ? make_add({core, number(-1)})
                                        : make_add({number(1), number(sign) * core});
  const Expression base = make_mul({rational(1, 2), summand});
  const long long half = exponent / 2;
  return half == 1 ? base : make_pow(base, number(half));
}

Expression reduce_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  if (const auto exponent = even_exponent_at_least_two(expr)) {
    if (auto hit = half_angle_power(expr, *exponent)) return *hit;
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = reduce_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  return changed ? rebuild_with(expr, children) : expr;
}

// --- Recomposição de somas pós-redução -----------------------------------------------------
// Após reduzir potências pares, somas como sen²x+cos²x ficam em ½(1−cos2x)+½(1+cos2x).
// A recomposição trata cada átomo transcendental (cos2x...) como CONSTANTE OPACA e normaliza
// como polinômio sobre esses átomos — aritmética racional exata funde os termos semelhantes.
// Adoção somente quando o nó COUNT cai ESTITRITAMENTE (princípio candidata-menor do simplify):
// empates mantêm a forma reduziída original, então pins individuais (sen²x isolado) não mudam.
std::optional<Expression> recombine_sums(const Expression& reduced) {
  if (reduced.type() != NodeType::Add) return std::nullopt;   // só somas recompoem
  CanonAtoms registry;
  CanonBudget budget{kRecombineBudget};
  const auto poly = canon_polynomial(reduced, Assumptions{}, budget, &registry);
  if (!poly) return std::nullopt;
  const auto rendered = canon_render(*poly, registry, CanonRenderOrder::DegreeDesc);
  if (!rendered || rendered->is_null()) return std::nullopt;
  if (count_nodes(*rendered) >= count_nodes(reduced)) return std::nullopt;
  return *rendered;
}

// --- trig_to_exp: definições exponenciais ----------------------------------------
// sinh/cosh/tanh pelas DEFINIÇÕES; sen/cos/tan por EULER com i COMO CONSTANT SIMBÓLICA
// (token opaco — sem máquina complexa aqui; senh(ix)=i·sin x completa fica como gap).

Expression negated_argument(const Expression& angle) { return make_mul({number(-1), angle}); }

Expression exp_pair(const Expression& angle, bool alternating) {
  const Expression first = make_fn(FnKind::Exp, {angle});
  const Expression second = make_fn(FnKind::Exp, {negated_argument(angle)});
  return alternating ? make_add({first, make_mul({number(-1), second})})
                   : make_add({first, second});
}

Expression imaginary_inverse() { return pow(constant("i"), number(-1)); }

std::optional<Expression> euler_form(FnKind kind, const Expression& angle) {
  const Expression scaled = make_mul({constant("i"), angle});
  if (kind == FnKind::Sin)
    return make_mul({make_mul({rational(1, 2), imaginary_inverse()}), exp_pair(scaled, true)});
  return make_mul({rational(1, 2), exp_pair(scaled, false)});   // Cos
}

std::optional<Expression> tangent_euler(const Expression& angle) {
  const auto sine = euler_form(FnKind::Sin, angle);
  const auto cosine = euler_form(FnKind::Cos, angle);
  if (!sine || !cosine) return std::nullopt;
  return make_mul({*sine, make_pow(*cosine, number(-1))});
}

std::optional<Expression> exponential_conversion(const Expression& node) {
  if (node.type() != NodeType::Fn || ast_arg_count(node) != 1) return std::nullopt;
  const Expression angle = ast_arg_at(node, 0);
  switch (node.fn_kind()) {
    case FnKind::Sin: return euler_form(FnKind::Sin, angle);
    case FnKind::Cos: return euler_form(FnKind::Cos, angle);
    case FnKind::Tan: return tangent_euler(angle);
    case FnKind::Sinh: return make_mul({rational(1, 2), exp_pair(angle, true)});
    case FnKind::Cosh: return make_mul({rational(1, 2), exp_pair(angle, false)});
    case FnKind::Tanh:
      return make_mul({exp_pair(angle, true), make_pow(exp_pair(angle, false), number(-1))});
    default: return std::nullopt;
  }
}

Expression to_exp_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = to_exp_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  if (auto hit = exponential_conversion(base)) return *hit;
  return base;
}

// --- exp_to_trig: reconhecimento CONSERVADOR da imagem de trig_to_exp ------------
// Aceita exatamente os formatos gerados acima: (e^u±e^(−u))/2 → cosh/sinh(u); com fator
// 1/(2i) e expoente contendo o token i: (e^{iu}∓e^{−iu}) forms → sin/cos(ângulo sem i).
// Qualquer desvio devolve a entrada intacta (ausência honesta).

struct EulerShape {
  Rational coefficient;
  bool inverted_i = false;
  bool circular = false;
  bool alternating = false;
  Expression angle;
  // Escalar RACIONAL literal raspado do expoente circular i·k·u (SHC-GAP-S): guarda k separado
  // do coeficiente externo — foldé-los fazia sin(k·x) chegar com coef k/2 ≠ 1/2 e cair em recusa
  // assimétrica vs hiperbólicos (que não passam por strip_imaginary). k volta AO ÂNGULO na montagem.
  Rational scale{1};
};

// Termo ±Exp(u): raspa fatores racionais (sinal) e exige um único núcleo Exp.
bool peel_exp_term(const Expression& term, int& sign, Expression& exponent) {
  sign = 1;
  std::vector<Expression> factors;
  canon_flatten(term, NodeType::Mul, factors);
  for (const Expression& factor : factors) {
    const auto literal = factor.try_rational();
    if (literal) {
      if (literal->is_negative()) sign = -sign;
      continue;
    }
    if (factor.type() == NodeType::Fn && factor.fn_kind() == FnKind::Exp &&
        ast_arg_count(factor) == 1) {
      exponent = ast_arg_at(factor, 0);
      return true;
    }
    return false;
  }
  return false;
}

std::vector<Expression> flatten_factors(const Expression& expr);   // fwd

// Presença do token i no expoente (critério circular×hiperbólica).
bool contains_imaginary(const Expression& exponent) {
  for (const Expression& factor : flatten_factors(exponent))
    if (is_constant_named(factor, "i")) return true;
  return false;
}

// Remove o token i de mul(c,i,t): devolve t em `exponent` e reporta o escalar literal raspado
// em `scale` — SEM fundi-lo no coeficiente externo (SHC-GAP-S: o coef externo tem de continuar
// sendo exatamente 1/2 para a identidade de Euler fechar; k volta ao ângulo na montagem).
// Mal-formado (i sem resto) -> false (ausência honesta).
bool strip_imaginary(Expression& exponent, Rational& scale) {
  std::vector<Expression> rest;
  Rational multiplier(1);
  for (const Expression& factor : flatten_factors(exponent)) {
    if (is_constant_named(factor, "i")) continue;
    const auto literal = factor.try_rational();
    if (literal) multiplier = canon_rat_mul(multiplier, *literal);
    else rest.push_back(factor);
  }
  scale = multiplier;   // k fica SEPARADO do coeficiente externo (que permanece o fator literal 1/2)
  if (rest.empty()) return false;
  exponent = rest.size() == 1 ? rest[0] : make_mul(rest);
  return true;
}

std::vector<Expression> flatten_factors(const Expression& expr) {
  std::vector<Expression> factors;
  canon_flatten(expr, NodeType::Mul, factors);
  return factors;
}

// Espelho estrutural exato das imagens de exp_pair: segundo expoente = -(primeiro); o sinal
// dos termos separa sen×cos de sinh×cosh; a presença de i escolhe circular×hiperbólica.
bool peel_summand(const Expression& sum, EulerShape& shape) {
  std::vector<Expression> terms;
  canon_flatten(sum, NodeType::Add, terms);
  if (terms.size() != 2) return false;
  int first_sign = 0;
  int second_sign = 0;
  Expression first_exponent;
  Expression second_exponent;
  if (!peel_exp_term(terms[0], first_sign, first_exponent)) return false;
  if (!peel_exp_term(terms[1], second_sign, second_exponent)) return false;
  if (!expr_equal(second_exponent, negated_argument(first_exponent))) return false;
  shape.alternating = second_sign != first_sign;
  shape.circular = contains_imaginary(first_exponent);
  if (shape.circular && !strip_imaginary(first_exponent, shape.scale)) return false;
  shape.angle = first_exponent;
  return true;
}

std::optional<EulerShape> parse_euler(const Expression& node) {
  std::vector<Expression> factors;
  canon_flatten(node, NodeType::Mul, factors);
  EulerShape shape;
  shape.coefficient = Rational(1);
  const Expression* summand = nullptr;
  for (const Expression& factor : factors) {
    const auto literal = factor.try_rational();
    if (literal) {
      shape.coefficient = canon_rat_mul(shape.coefficient, *literal);
    } else if (expr_equal(factor, imaginary_inverse())) {
      shape.inverted_i = true;
    } else if (factor.type() == NodeType::Add && !summand) {
      summand = &factor;
    } else {
      return std::nullopt;
    }
  }
  if (!summand || !peel_summand(*summand, shape)) return std::nullopt;
  return shape;
}

// Ângulo escalado circular sin/cos(k·u): (e^{iku}∓e^{-iku})/(2i) ≡ sen/cos(k·u) vale
// INCONDICIONALMENTE em ℂ (identidade de Euler pura — sem ramo nem periodicidade ambígua).
// k precisa ser INTEIRO LITERAL ≠ 0: k fracionário/simbólico ou escala zero caem em AUSÊNCIA
// nomeada (direção segura da casa — recusa sobre chute; nullopt vira forma exp intacta).
std::optional<Expression> scaled_circular_angle(const EulerShape& shape) {
  const Rational& k = shape.scale;
  if (!k.is_integer() || k.is_zero()) return std::nullopt;
  if (k.is_one()) return shape.angle;   // borda k=1: ângulo estruturalmente idêntico ao PRE
  return make_mul({canon_rat_expr(k), shape.angle});
}

std::optional<Expression> assemble_trig(const EulerShape& shape) {
  const Rational expected_half = Rational(1, 2);
  if (shape.coefficient != expected_half) return std::nullopt;   // só a forma canônica exata
  // Consistência do fator 1/i com a espécie: só sen(o circular alternante) usa 1/(2i).
  const bool consistent = shape.inverted_i == (shape.circular && shape.alternating);
  if (!consistent) return std::nullopt;
  if (shape.circular) {
    const auto angle = scaled_circular_angle(shape);
    if (!angle) return std::nullopt;
    return make_fn(shape.alternating ? FnKind::Sin : FnKind::Cos, {*angle});
  }
  return make_fn(shape.alternating ? FnKind::Sinh : FnKind::Cosh, {shape.angle});
}

Expression to_trig_tree(const Expression& expr) {
  if (expr.is_null()) return expr;
  const auto shape = parse_euler(expr);
  if (shape && assemble_trig(*shape)) return *assemble_trig(*shape);
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = to_trig_tree(arg);
    changed = changed || next != arg;
    children.push_back(next);
  }
  return changed ? rebuild_with(expr, children) : expr;
}

}  // namespace

Expression trig_expand(const Expression& expression) { return expand_tree(expression); }

// --- TRG-04: trig_factor (fatoração de anel sobre átomos trigonométricos) -------------
// INTERPRETAÇÃO DE CONTRATO (conservadora, arbitrada): trig_factor é FATORAÇÃO ALGÉBRICA pura —
// a expressão entra como polinômio sobre ÁTOMOS opacos {sin t, cos t, tan t, sinh t, cosh t,
// tanh t} e sai fatorada pelo pipeline canônico compartilhado (conteúdo de Gauss, try-division
// por raízes racionais e diferença de quadrados multivariada — ef::factorize de factor.cpp) MAIS
// extração do GCD de monômios (fator comum entre termos, ex.: s·c+s² -> s·(c+s)).
// COLAPSAR ÂNGULO-DUPLO (cos²x−sin²x -> −cos 2x; 1−cos 2x -> 2sen²x) NÃO pertence a esta porta:
// essas identidades já têm porta estabelecida em simplify/trig_reduce/refine (trig_identities);
// criar uma segunda porta para a MESMA identidade seria drift futuro (fila: extensão aditiva
// reservada, decisão registrada com o orquestrador). Soundness INCONDICIONAL: todas as regras são
// identidades de anel — nenhuma exige hipótese de domínio (DEC-04/DEC-09 não participam).
// Entrada não-trig ou fora do domínio polinomial permanece FIEL (D3, ausência honesta).
namespace {

bool trig_family(FnKind kind) {
  // [CAT-C] duplicata literal do gate de addition_rule fundida no CATÁLOGO (TRA-04 ≡ TRA-09):
  // UM critério consultável, mesmo conjunto {Sen,cos,tan,sinh,cosh,tanh} de antes.
  return internal::fn_in_family(kind, internal::kTrigExpansionMates);
}

// Superfície trigonométrica em qualquer profundidade (gate conservador compartilhado com
// function_expand: sem fn da família trig/hiperbólica a transformação fica fiel à entrada).
bool has_trig_surface(const Expression& expression) {
  if (expression.is_null()) return false;
  if (expression.type() == NodeType::Fn && trig_family(expression.fn_kind())) return true;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    if (has_trig_surface(ast_arg_at(expression, i))) return true;
  return false;
}

// Conteúdo monomial: expoente mínimo coordenada a coordenada por chave-átomo (gcd dos termos).
// A AUSÊNCIA de uma chave num monômio vale expoente ZERO — omiti-la era o bug que fatorava
// errado (mínimo precisa varrer o UNIVERSO de chaves contra TODOS os monômios).
MonoKey monomial_content(const CanonPoly& poly) {
  // [ALLOC-R1] o universo de chaves agora e uma lista de AtomIds ordenada pela ordem Lexica
  // do CONTEUDO das chaves (atom_key_less reproduz o operador< historico das strings):
  // mesma ordem, sem construir/copiar nenhuma string.
  std::vector<AtomId> keys;
  for (const auto& entry : poly)
    for (const auto& pair : entry.first) keys.push_back(pair.first);
  std::sort(keys.begin(), keys.end(),
            [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  MonoKey gcd;
  for (const AtomId key : keys) {
    long long minimum = INT_MAX;
    for (const auto& entry : poly) {
      long long exponent = 0;
      for (const auto& pair : entry.first)
        if (pair.first == key) exponent = pair.second;   // igualdade de id (univoca na tabela)
      minimum = std::min(minimum, exponent);
    }
    if (minimum > 0)
      gcd.emplace_back(key, static_cast<std::uint32_t>(minimum));
  }
  return gcd;
}

// Divide cada monômio pelo conteúdo (subtração coordenada; o resto é sempre >= 0 porque o
// conteúdo é o mínimo por chave). Exato e puro — sem orçamento extra além do já gasto.
CanonPoly strip_monomial(const CanonPoly& poly, const MonoKey& common) {
  CanonPoly quotient;
  for (const auto& entry : poly) {
    MonoKey rest;
    for (const auto& pair : entry.first) {
      long long removed = 0;
      for (const auto& factor : common)
        if (factor.first == pair.first) removed = factor.second;   // [ALLOC-R1] igualdade de id
      // Expoente em largo: conteudo e sempre minimo por chave, resto >= 0 (invariante local).
      if (static_cast<long long>(pair.second) - removed > 0)
        rest.emplace_back(pair.first,
                          static_cast<std::uint32_t>(pair.second - removed));
    }
    quotient[rest] = entry.second;
  }
  return quotient;
}

void push_factored_pieces(std::vector<Expression>& parts, const std::vector<ef::FactorPiece>& pieces,
                          const CanonAtoms& atoms) {
  for (const ef::FactorPiece& piece : pieces) {
    const Expression base = ef::rebuild(piece.poly, atoms);
    if (base.is_null() || base == number(1)) continue;   // unidade: não aparece no produto
    parts.push_back(piece.exponent > 1 ? make_pow(base, number(piece.exponent)) : base);
  }
}

// Monta o produto final na ordem determinística: conteúdo racional -> gcd monomial -> peças.
void collect_trig_factors(std::vector<Expression>& parts, const ef::FactorResult& factored,
                          const MonoKey& common, const CanonAtoms& atoms) {
  const Rational unit(static_cast<long long>(1));
  if (!(factored.content == unit)) parts.push_back(canon_rat_expr(factored.content));
  if (!common.empty())
    parts.push_back(ef::rebuild(CanonPoly{{common, unit}}, atoms));
  push_factored_pieces(parts, factored.pieces, atoms);
}

// [B4/DES12-F] VERSÃO ROTULADA do pipeline: MESMA aritmética e MESMA ordem de checagens, agora com
// o motivo canônico em cada sítio. `value` carrega SEMPRE o que a face pública devolve hoje
// (identidade fiel quando não há forma montável), logo a API pura continua intacta por construção.
struct TrigFactorResult {
  Expression value;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

TrigFactorResult trig_factor_labeled(const Expression& expression) {
  TrigFactorResult out;
  out.value = expression;                                          // identidade fiel por padrão (D3)
  if (!has_trig_surface(expression)) {                             // não-trig: domínio de factor()
    out.failure = FailureKind::InvalidArgument;
    out.reason = "outside_trig_family";
    return out;
  }
  const auto normalized = ef::normalize(expression, Assumptions{});
  if (!normalized || canon_is_zero(normalized->poly)) {            // ausências honestas
    out.failure = FailureKind::InvalidArgument;
    out.reason = "outside_polynomial_domain";
    return out;
  }
  const MonoKey common = monomial_content(normalized->poly);
  CanonBudget budget{ef::kDefaultBudget};
  const CanonPoly quotient =
      common.empty() ? normalized->poly : strip_monomial(normalized->poly, common);
  const auto factored = ef::factorize(quotient, budget);
  // Varredura interrompida POR ORÇAMENTO nunca se publica como fatoração completa (ALG-BUDGET-PARTIAL).
  if (!factored) {
    out.failure = FailureKind::ResourceLimit;
    out.reason = "scan_interrupted_by_budget";
    return out;
  }
  std::vector<Expression> parts;
  collect_trig_factors(parts, *factored, common, normalized->atoms);
  if (parts.empty()) return out;   // nada a montar => identidade legítima classe-L (NÃO é recusa)
  out.value = parts.size() == 1 ? parts.front() : make_mul(parts);
  return out;
}

}  // namespace

Expression trig_factor(const Expression& expression) {
  return trig_factor_labeled(expression).value;   // fora do domínio/superfície => fiel (D3)
}

// [B4] Canal adjunto: mesmo corpo da face pura (fonte única), só que publicando o motivo.
FrontierReport trig_factor_report(const Expression& expression) {
  const TrigFactorResult result = trig_factor_labeled(expression);
  if (result.reason != nullptr)
    return FrontierReport{expression, result.failure, result.reason};
  return FrontierReport{result.value, FailureKind::None, nullptr};
}

Expression trig_reduce(const Expression& expression) {
  const Expression reduced = reduce_tree(expression);
  if (const auto recomposed = recombine_sums(reduced)) return *recomposed;
  return reduced;   // sem ganho estrito: forma reduzida permanece (ausência honesta)
}

Expression trig_to_exp(const Expression& expression) { return to_exp_tree(expression); }

Expression exp_to_trig(const Expression& expression) { return to_trig_tree(expression); }

// --- T03 (GAP docs/TODO.md): expansao de potencias GUARDADA por hypotheses ----------------
// Politicas sound, sem motor de inferencia: as provas vem direto da colecao Assumptions
// (igualdade estrutural). Sem prova demonstrada a transformacao nao ocorre (ausencia honesta).
namespace {

// Expoente inteiro demonstravel: declarado via Integer(n) ou literal numerico inteiro.
bool integer_proof(const Expression& exponent, const Assumptions& assume) {
  if (assume.has_integer(exponent)) return true;
  const auto value = exponent.try_rational();
  return value && value->is_integer();
}

// (x·y)^n -> x^n·y^n exige todos os fatores Positive OU expoente inteiro demonstravel.
std::optional<Expression> product_power_rule(const Expression& base, const Expression& exponent,
                                             const Assumptions& assume) {
  if (base.type() != NodeType::Mul || ast_arg_count(base) < 2) return std::nullopt;
  bool positive_factors = true;
  for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
    if (!assume.has_positive(ast_arg_at(base, i))) {
      positive_factors = false;
      break;
    }
  }
  if (!positive_factors && !integer_proof(exponent, assume)) return std::nullopt;
  std::vector<Expression> parts;
  for (std::size_t i = 0; i < ast_arg_count(base); ++i)
    parts.push_back(make_pow(ast_arg_at(base, i), exponent));
  return make_mul(parts);
}

// (x^m)^n -> x^(m·n): politica conservadora so com Positive(x) — fora do dominio real
// positivo a identidade falha (raizes de numeros negativos), entao permanece formal.
std::optional<Expression> nested_power_rule(const Expression& node, const Assumptions& assume) {
  if (node.type() != NodeType::Pow || ast_arg_count(node) != 2) return std::nullopt;
  const Expression inner = ast_arg_at(node, 0);
  if (inner.type() != NodeType::Pow || ast_arg_count(inner) != 2) return std::nullopt;
  const Expression root = ast_arg_at(inner, 0);
  if (!assume.has_positive(root)) return std::nullopt;
  const auto m = ast_arg_at(inner, 1).try_rational();
  const auto n = ast_arg_at(node, 1).try_rational();
  if (!m || !n) return std::nullopt;
  return make_pow(root, rational(m->numerator() * n->numerator(),
                                 m->denominator() * n->denominator()));
}

// Aplica as regras nos Filhos primeiro e depois no no atual; nodes fora das guardas
// permanecem FIÉIS entrada (D3, ausencia honesta).
Expression power_tree(const Expression& expr, const Assumptions& assume) {
  if (expr.is_null()) return expr;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression next = power_tree(arg, assume);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression base = changed ? rebuild_with(expr, children) : expr;
  if (base.type() == NodeType::Pow && ast_arg_count(base) == 2) {
    if (auto hit = product_power_rule(ast_arg_at(base, 0), ast_arg_at(base, 1), assume)) return *hit;
    if (auto hit = nested_power_rule(base, assume)) return *hit;
  }
  return base;
}

}  // namespace

// TRG-04: function_expand REAL (contrato do brief): expansão guiada por funções que combina
// (1) as fórmulas de adição profundas do machinery local (expand_tree — mesmo motor de
// trig_expand, identidades clássicas EXATAS) e (2) o motor distributivo compartilhado
// (expand de algebra/expand.hpp, forma canônica única via poly_canon). Proibido tabela de
// respostas: cada passo é regra genérica já provada no repo. Gate conservador documentado:
// só árvores COM superfície trigonométrica são expandidas; especiais (gamma etc.) seguem
// fiéis — sua expansão é decisão futura registrada, não se fabrica aqui. Sem hipóteses de
// domínio envolvidas (identidades incondicionais); formas fora do alcance ficam intactas.
Expression function_expand(const Expression& expression) {
  const Expression angles = expand_tree(expression);            // sen(a+b) -> sen a cos b + ...
  if (!has_trig_surface(angles)) return angles;                 // sem superfície trig: fiel
  return expand(angles);                                       // distribuição sobre a forma nova
}

// Sem hipóteses explícitas a transformacao de potencias permanece formal; so se aplica sob
// guarda demonstrada (Positive&&Positive dos fatores, Integer(n)/expoente inteiro literal,
// ou Positive da base em (x^m)^n). Ausencia de prova ⇒ entrada intacta (ausencia honesta).
Expression power_expand(const Expression& expression, const Assumptions& assumptions) {
  return power_tree(expression, assumptions);
}

// Nao ha canal público de warning para condicionais; allow_conditional=true reusa a MESMA
// guarda desta API. Sem Assumptions nesta variante nenhuma guarda demonstravel existe,
// portanto o resultado e fiel entrada ate existirem hipoteses na forma rica.
Expression power_expand(const Expression& expression, bool allow_conditional) {
  if (!allow_conditional) return expression;
  return power_tree(expression, Assumptions{});
}

}  // namespace symmath