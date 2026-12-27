// Aritmetica complexa LITERAL em Q(i): fechamento de expressoes explicitamente construidas
// via complex_number/constant("I"), conjugado e modulo absolutos.
// Design completo e gaps justificados em §CPL (missao frente D).
//
// Politicas:
//   * so fecha operandos LITERAIS com partes racionais (Constant "I" conta como (0,1));
//     distribuicao com simbolos ((x+i)(x-i)=x^2+1) exige poly_canon em Q(i) — GAP D-complex-6;
//   * usa a aritmética canônica compartilhada (canon_rat_*, internal/poly_canon.hpp), sem segunda
//     verdade aritmetica — mesmo precedente de core/equivalence.cpp;
//   * saida na CONVENCAO DE PARTES: im != 0 vira complex_number(re, im) com im o COEFICIENTE
//     (o formatador acrescenta o 'i'; solver/solve_detail.cpp usa a mesma forma para k*i);
//   * Zero exceções: divisão por zero complexo e entrada inválida viram reject() (D8/D17).
#include "internal/ast_args.hpp"
#include "symmath/algebra/complex.hpp"

#include "internal/gauss_detail.hpp"   // DONA ÚNICA da aritmética Q(i) (Lote 1/§5.0)
#include "internal/sqrt_detail.hpp"   // [REUSE] detail::exact_sqrt — raiz exata compartilhada
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/trap.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace symmath {

namespace {

// Orçamento determinístico do percurso (mesma política de CanonBudget: esgotado = não reescreve).
// [COR-02] `truncated` registra que o percurso foi INTERROMPIDO por orçamento/profundidade: nesse
// caso a forma devolvida é PARCIAL e o contrato público reporta ausência em vez dela.
struct WalkCtx {
  std::size_t budget = 2048;
  int depth = 0;
  bool truncated = false;
};

// Par literal em Q x Q: agora um ALIAS da dona compartilhada (detail::Gauss, internal/gauss_detail).
// As operações add/mul/inv/pow vivem LÁ — este TU mantém só o reconhecimento literal e a convenção
// de saída (lit_of_depth/canonical_c), sem segunda verdade aritmetica (precedente audit Tabela 2).
using LitC = detail::Gauss;

/**
 * @details Extrai o valor racional de uma expressão de nó racional.
 * @param value Expressão consultada.
 * @return Valor racional quando o nó é Rational; nullopt caso contrário.
 */
std::optional<Rational> rat_rational_atom(const Expression& value) {
  if (value.type() == identity_of(NumericNodeType::Rational)) return value.rational_value();
  return std::nullopt;
}

/**
 * @details Obtém a parte real achatada de um literal racional ou Complex com parte imaginária zero.
 * @param value Expressão consultada.
 * @return Parte real quando racional ou Complex com imaginária literal zero; nullopt caso contrário.
 */
std::optional<Rational> flat_real(const Expression& value) {
  if (auto direct = rat_rational_atom(value)) return direct;
  if (!is_complex_number(value)) return std::nullopt;
  const auto im = rat_rational_atom(ast_arg_at(value, 1));
  if (im && im->is_zero()) return rat_rational_atom(ast_arg_at(value, 0));
  return std::nullopt;
}


/**
 * @details Soma dois pares literais em Q(i) na representação compartilhada.
 * @return Soma dos pares complexos.
 */
LitC add_c(const LitC& a, const LitC& b) { return detail::gauss_add(a, b); }

/**
 * @details Multiplica dois pares literais em Q(i) na representação compartilhada.
 * @return Produto dos pares complexos.
 */
LitC mul_c(const LitC& a, const LitC& b) { return detail::gauss_mul(a, b); }

/**
 * @details Declara o reconhecimento de pares literais em Q(i) com limite de profundidade.
 * @param value Expressão reconhecida.
 * @param depth Profundidade atual.
 * @return Par literal quando a forma é constante I, racional, Complex achatável ou combinação literal de Add/Mul; nullopt caso contrário.
 */
std::optional<LitC> lit_of_depth(const Expression& value, int depth);

/**
 * @details Avalia um produto de fatores como par literal em Q(i) dentro do limite de profundidade.
 * @param factors Fatores do produto.
 * @param depth Profundidade atual do reconhecimento.
 * @return Par literal quando todos os fatores são literais; nullopt fora do alcance ou do limite.
 */
std::optional<LitC> mul_lit(const std::vector<Expression>& factors, int depth) {
  if (factors.empty() || depth >= 8) return std::nullopt;
  std::optional<LitC> acc{LitC{Rational{1}, Rational{}}};
  for (const Expression& factor : factors) {
    const auto part = lit_of_depth(factor, depth + 1);
    if (!part) return std::nullopt;
    acc = mul_c(*acc, *part);
  }
  return acc;
}

/**
 * @details Avalia uma soma de termos como par literal em Q(i) dentro do limite de profundidade.
 * @param terms Termos da soma.
 * @param depth Profundidade atual do reconhecimento.
 * @return Par literal quando todos os termos são literais; nullopt fora do alcance ou do limite.
 */
std::optional<LitC> add_lit(const std::vector<Expression>& terms, int depth) {
  if (terms.empty() || depth >= 8) return std::nullopt;
  std::optional<LitC> acc;
  for (const Expression& term : terms) {
    const auto part = lit_of_depth(term, depth + 1);
    if (!part) return std::nullopt;
    acc = acc ? std::optional<LitC>{add_c(*acc, *part)} : part;
  }
  return acc;
}

/**
 * @details Reconhece uma expressão como par literal em Q(i) dentro do limite de profundidade.
 * @param value Expressão reconhecida.
 * @param depth Profundidade atual do reconhecimento.
 * @return Par literal quando a forma é constante i, racional, Complex achatável ou combinação literal de Add/Mul; nullopt caso contrário.
 */
std::optional<LitC> lit_of_depth(const Expression& value, int depth) {
  if (is_constant_named(value, "I")) return LitC{Rational{}, Rational{1}};
  if (auto real = rat_rational_atom(value)) return LitC{*real, Rational{}};
  if (depth >= 8) return std::nullopt;
  if (value.type() == identity_of(AlgebraicNodeType::Mul)) return mul_lit(value.args(), depth);
  if (value.type() == identity_of(AlgebraicNodeType::Add)) return add_lit(value.args(), depth);
  if (!is_complex_number(value)) return std::nullopt;
  const auto re = flat_real(ast_arg_at(value, 0));
  const auto im = flat_real(ast_arg_at(value, 1));
  if (!re || !im) return std::nullopt;
  return LitC{*re, *im};
}

/**
 * @details Reconhece uma expressão como par literal em Q(i) a partir da profundidade inicial.
 * @param value Expressão reconhecida.
 * @return Par literal quando a forma é reconhecível; nullopt caso contrário.
 */
std::optional<LitC> lit_of(const Expression& value) { return lit_of_depth(value, 0); }

/**
 * @details Calcula o inverso exato de um par literal em Q(i).
 * @param z Par literal invertido.
 * @return Inverso conj(z)/|z|² na representação compartilhada.
 */
std::optional<LitC> inv_c(const LitC& z) { return detail::gauss_inv(z); }

/**
 * @details Renderiza um par literal em Q(i) na forma canônica de saída.
 * @param value Par literal renderizado.
 * @return Racional quando imaginária é zero, ±I quando pura, ou complex_number(re, im) caso contrário.
 */
Expression canonical_c(const LitC& value) {
  if (value.im.is_zero()) return canon_rat_expr(value.re);
  if (value.re.is_zero() && value.im == Rational{1}) return constant("I");
  if (value.re.is_zero() && value.im == Rational{-1}) return -constant("I");
  return complex_number(canon_rat_expr(value.re), canon_rat_expr(value.im));
}

/**
 * @details Eleva um par literal em Q(i) a um expoente inteiro não negativo.
 * @param base Base literal.
 * @param exponent Expoente inteiro não negativo.
 * @return Forma canônica da potência; nullopt quando a potência não é computável.
 */
std::optional<Expression> pow_c_expression(LitC base, unsigned long long exponent) {
  const auto powered = detail::gauss_pow(base, exponent);
  if (!powered) return std::nullopt;
  return canonical_c(*powered);
}

// --- Fechadores de nó ------------------------------------------------------

/**
 * @details Fecha um nó Add cujos termos são todos literais em Q(i).
 * @param node Nó Add a fechar.
 * @return Forma canônica da soma quando todos os termos são literais; nullopt caso contrário.
 */
std::optional<Expression> fold_add(const Expression& node) {
  if (ast_arg_count(node) == 0) return std::nullopt;
  std::optional<LitC> acc;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    const Expression term = ast_arg_at(node, i);
    const auto part = lit_of(term);
    if (!part) return std::nullopt;
    acc = acc ? std::optional<LitC>{add_c(*acc, *part)} : part;
  }
  return canonical_c(*acc);
}

/**
 * @details Fecha um nó Mul cujos fatores são todos literais em Q(i).
 * @param node Nó Mul a fechar.
 * @return Forma canônica do produto quando todos os fatores são literais; nullopt caso contrário.
 */
std::optional<Expression> fold_mul(const Expression& node) {
  if (ast_arg_count(node) == 0) return std::nullopt;
  std::optional<LitC> acc{LitC{Rational{1}, Rational{}}};
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    const Expression factor = ast_arg_at(node, i);
    const auto part = lit_of(factor);
    if (!part) return std::nullopt;
    acc = mul_c(*acc, *part);
  }
  return canonical_c(*acc);
}

/**
 * @details Fecha um nó Pow de base literal em Q(i) com expoente inteiro limitado.
 * @param node Nó Pow a fechar.
 * @return Forma canônica quando base é literal e |k| ≤ 4096; nullopt fora do limite.
 */
std::optional<Expression> fold_pow(const Expression& node) {
  if (ast_arg_count(node) != 2) return std::nullopt;
  const auto base = lit_of(ast_arg_at(node, 0));
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!base || !exponent || !exponent->is_integer()) return std::nullopt;
  const Integer& count = exponent->numerator();
  if (!count.fits_long_long()) return std::nullopt;
  const long long k = count.to_long_long();   // seguro: fits_long_long foi provado acima
  if (k < -4096 || k > 4096) return std::nullopt;
  if (k >= 0) return pow_c_expression(*base, static_cast<unsigned long long>(k));
  const auto powered_negative = detail::gauss_pow(*base, static_cast<unsigned long long>(-k));
  if (!powered_negative) return std::nullopt;
  const auto inverted = inv_c(*powered_negative);
  if (!inverted) return std::nullopt;
  return canonical_c(*inverted);
}

/**
 * @details Colapsa um Complex com parte imaginária literal zero para sua parte real.
 * @param node Nó Complex consultado.
 * @return Parte real quando imaginária é literal zero; nullopt caso contrário.
 */
std::optional<Expression> collapse_zero_im(const Expression& node) {
  const auto im = flat_real(ast_arg_at(node, 1));
  if (!im || !im->is_zero()) return std::nullopt;
  const auto re = flat_real(ast_arg_at(node, 0));
  if (!re) return std::nullopt;
  return canon_rat_expr(*re);
}

/**
 * @details Testa se um nó pertence a uma das cabeças percorridas pela expansão complexa.
 * @param node Nó consultado.
 * @return true para Add, Mul, Pow, Complex, Fn e List; false para formas inertes como Hold e Lambda.
 */
bool walks_into(const Expression& node) {
  
    
  if (is_any_of(node.type(), AlgebraicNodeType::Add, AlgebraicNodeType::Mul,
                AlgebraicNodeType::Pow, FunctionalNodeType::Fn, NumericNodeType::Complex,
                StructuralNodeType::List)) {
      return true;
  }
  return false;  // Hold/Inactive/Lambda/Apply etc.: formas inertes/intencionais não se tocam
}

/**
 * @details Tenta fechar um nó Add, Mul, Pow ou Complex de operandos literais.
 * @param node Nó a fechar.
 * @return Forma fechada quando o fechamento é possível; nullopt caso contrário.
 */
std::optional<Expression> reduce_node(const Expression& node) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (node.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(node.type().subtype)) {
        case NumericNodeType::Complex:
          return collapse_zero_im(node);
          break;
        case NumericNodeType::Rational:
          return std::nullopt;
          break;
        case NumericNodeType::Approximate:
          return std::nullopt;
          break;
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(node.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(node.type().subtype)) {
        case AlgebraicNodeType::Add:
          return fold_add(node);
          break;
        case AlgebraicNodeType::Mul:
          return fold_mul(node);
          break;
        case AlgebraicNodeType::Pow:
          return fold_pow(node);
          break;
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(node.type().subtype)) {
        case FunctionalNodeType::Fn:
          // [R13] Conj(arg): fold via complex_conjugate (Q(i) literal/distributable, involution);
          // nullopt keeps the inert Conj node built by walk() (symbolic argument, no guess).
          if (node.fn_kind() == FnKind::Conj && ast_arg_count(node) == 1)
            return complex_conjugate(ast_arg_at(node, 0));
          break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(node.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(node.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(node.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(node.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(node.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(node.type().subtype)) {
        case QuantumNodeType::Commutator:
        case QuantumNodeType::AntiCommutator:
        case QuantumNodeType::Adjoint:
        case QuantumNodeType::TensorProduct:
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return std::nullopt;  return std::nullopt;
}

/**
 * @details Percorre uma expressão em pós-ordem dobrando nós literais em Q(i).
 * @param expression Expressão percorrida.
 * @param ctx Contexto de orçamento e profundidade.
 * @return Expressão com nós literais fechados; entrada local preservada ao estourar orçamento ou profundidade.
 */
Expression walk(const Expression& expression, WalkCtx& ctx);

/**
 * @details Reconstrói um nó após expandir recursivamente todos os seus filhos.
 * @param expression Nó reconstruído.
 * @param ctx Contexto de orçamento e profundidade do percurso.
 * @return Nó com os filhos já processados.
 */
Expression grow_children(const Expression& expression, WalkCtx& ctx) {
  ++ctx.depth;
  std::vector<Expression> children;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    children.push_back(walk(ast_arg_at(expression, i), ctx));
  --ctx.depth;
  return Expression(rebuild_node(expression, children, "complex_expand"));
}

/**
 * @details Percorre uma expressão em pós-ordem dobrando nós literais em Q(i) dentro do orçamento.
 * @param expression Expressão percorrida.
 * @param ctx Contexto de orçamento e profundidade, marcado como truncado ao estourar.
 * @return Expressão com os nós literais fechados; entrada local preservada quando o orçamento ou a profundidade é estourado.
 */
Expression walk(const Expression& expression, WalkCtx& ctx) {
  if (expression.is_null()) return expression;
  // Interromper por orçamento/profundidade NÃO pode publicar a subárvore ainda não normalizada:
  // marca truncamento e devolve a entrada local; o topo converte isso em ausência.
  if (ctx.budget-- == 0 || ctx.depth >= 128) {
    ctx.truncated = true;
    return expression;
  }
  if (!walks_into(expression)) return expression;
  const Expression grown = grow_children(expression, ctx);
  if (auto folded = reduce_node(grown)) return *folded;
  return grown;
}

/**
 * @details Nega uma parte imaginária literal ou simbólica.
 * @param part Parte negada.
 * @return Negativo racional dobrado quando literal; unary minus canônica caso contrário.
 */
Expression negated_part(const Expression& part) {
  if (auto value = rat_rational_atom(part)) return canon_rat_expr(canon_rat_neg(*value));
  return -part;
}

/**
 * @details Testa se um expoente é um número inteiro racional.
 * @param exponent Expressão do expoente.
 * @return true quando o valor racional existe e é inteiro.
 */
bool integer_exponent(const Expression& exponent) {
  const auto value = exponent.try_rational();
  return value && value->is_integer();
}

/**
 * @details Distribui o conjugado sobre um contêiner n-ário exigindo todos os operandos redutíveis.
 * @param value Contêiner conjugado.
 * @param rebuild Reconstrutor dos operandos conjugados.
 * @return Contêiner reconstruído quando todos os operandos conjugam; nullopt se qualquer um falha.
 */
template <typename Rebuild>
std::optional<Expression> distribute_conjugate(const Expression& value, Rebuild rebuild) {
  std::vector<Expression> operands;
  for (std::size_t i = 0; i < ast_arg_count(value); ++i) {
    const auto conj = complex_conjugate(ast_arg_at(value, i));
    if (!conj) return std::nullopt;   // ausência contamina o todo (honesta, sem forma parcial)
    operands.push_back(*conj);
  }
  return rebuild(operands);
}

}  // namespace

/**
 * @details Expande uma expressão tratando os componentes como complexos exatos em Q(i).
 * @param expression Expressão expandida.
 * @return Forma expandida em Q(i); Expression nulo quando o percurso é truncado por orçamento ou profundidade.
 */
Expression complex_expand(const Expression& expression) {
  WalkCtx ctx{};
  const Expression expanded = walk(expression, ctx);
  return ctx.truncated ? Expression() : expanded;   // [COR-02] truncado => ausência, nunca parcial
}

/**
 * @details Expande uma expressão como complexo exato em Q(i) sob hipóteses.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses aceitas por compatibilidade; hoje não alteram o resultado.
 * @return Forma expandida em Q(i); Expression nulo quando o percurso é truncado.
 */
Expression complex_expand(const Expression& expression, const Assumptions&) {
  WalkCtx ctx{};
  const Expression expanded = walk(expression, ctx);
  return ctx.truncated ? Expression() : expanded;
}

/**
 * @details Conjuga um valor literal ou distribuível em Q(i).
 * @param value Valor conjugado.
 * @return Conjugado quando literal ou distribuível sobre soma, produto ou potência inteira; nullopt fora do alcance.
 */
std::optional<Expression> complex_conjugate(const Expression& value) {
  if (value.is_null()) return std::nullopt;
  // [R13] Conj(x) involui: conj(Conj(x)) = x.
  if (value.type() == identity_of(FunctionalNodeType::Fn) && value.fn_kind() == FnKind::Conj &&
      ast_arg_count(value) == 1) return ast_arg_at(value, 0);
  if (auto literal = lit_of(value))
    return canonical_c(LitC{literal->re, canon_rat_neg(literal->im)});
  if (is_complex_number(value)) {
    if (ast_arg_count(value) != 2) return std::nullopt;
    return complex_number(ast_arg_at(value, 0), negated_part(ast_arg_at(value, 1)));
  }
  if (value.type() == identity_of(AlgebraicNodeType::Add))
    return distribute_conjugate(value, [](std::vector<Expression> terms) {
      return make_add(terms);
    });
  if (value.type() == identity_of(AlgebraicNodeType::Mul))
    return distribute_conjugate(value, [](std::vector<Expression> factors) {
      return make_mul(factors);
    });
  if (value.type() == identity_of(AlgebraicNodeType::Pow) && integer_exponent(ast_arg_at(value, 1))) {
    const auto base = complex_conjugate(ast_arg_at(value, 0));
    if (!base) return std::nullopt;
    return make_pow(*base, ast_arg_at(value, 1));
  }
  return std::nullopt;   // ausência honesta: símbolo livre segue sem redução (a representação inerte é conj(), não uma redução de complex_conjugate)
}

/**
 * @details Relata o conjugado com canal estruturado de recusa.
 * @param value Valor conjugado.
 * @return FrontierReport com o conjugado em sucesso; InvalidArgument "null_expression" para entrada nula e NotSupported fora do alcance.
 */
FrontierReport complex_conjugate_report(const Expression& value) {
  if (value.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const auto result = complex_conjugate(value);
  if (!result) return FrontierReport{value, FailureKind::NotSupported, nullptr};
  return FrontierReport{*result, FailureKind::None, nullptr};
}

/**
 * @details Calcula o módulo de um valor em Q(i) ou racional.
 * @param value Valor cujo módulo é calculado.
 * @return Módulo exato quando literal, forma sqrt(re²+im²) para Complex, ou valor absoluto para racional; nullopt fora do alcance.
 */
std::optional<Expression> complex_abs(const Expression& value) {
  if (value.is_null()) return std::nullopt;
  if (auto literal = lit_of(value)) {
    const Rational norm_sq =
        canon_rat_add(canon_rat_mul(literal->re, literal->re),
                      canon_rat_mul(literal->im, literal->im));
    if (auto exact = detail::exact_sqrt(norm_sq)) return canon_rat_expr(*exact);
    return sqrt(canon_rat_expr(norm_sq));   // |1+i| = sqrt(2): exato, sem aproximação (D29)
  }
  if (is_complex_number(value)) {
    if (ast_arg_count(value) != 2) return std::nullopt;
    return sqrt(make_add({make_pow(ast_arg_at(value, 0), number(2)),
                          make_pow(ast_arg_at(value, 1), number(2))}));
  }
  if (auto real = rat_rational_atom(value))
    return canon_rat_expr(real->is_negative() ? canon_rat_neg(*real) : *real);
  return std::nullopt;   // fora do alcance reconhecido: ausencia, nunca palpite
}

/**
 * @details Relata o módulo com canal estruturado de recusa.
 * @param value Valor cujo módulo é calculado.
 * @return FrontierReport com o módulo em sucesso; InvalidArgument "null_expression" para entrada nula e NotSupported fora do alcance.
 */
FrontierReport complex_abs_report(const Expression& value) {
  if (value.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const auto result = complex_abs(value);
  if (!result) return FrontierReport{value, FailureKind::NotSupported, nullptr};
  return FrontierReport{*result, FailureKind::None, nullptr};
}

}  // namespace symmath