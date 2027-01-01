// Formatador: dump prefixado determinístico. É a única unidade que converte a AST em texto; ele lê
// os campos tipados e nunca o contrário.
//
// Decisão de tamanho (alvo embarcado, ESP32): nada de <sstream>/<ostream> aqui. Antes este arquivo
// construía cada dump num ostringstream, o que arrastava para o firmware buffers de stream, sentinels
// e inicialização estática de iostream — custo fixo desproporcional para escrever "add(x,y)". Agora
// tudo éappend em std::string por ponteiros/contagens, e `operator<<` (se existirem) delega ao mesmo
// caminho. Com SYMMATH_NO_IO nem as sobrecargas são declaradas: quem precisa de saída usa
// format_into(expr, buffer, capacidade), que escreve sem alocação.
#include "internal/ast_args.hpp"
#include "internal/positivity.hpp"  // R3/SC-45: núcleo único de provably_positive
#include "internal/unreachable.hpp"
#include "symmath/algebra/factor.hpp"  /* factor(): raízes afins de nonzero(P) na impressão */
#include "symmath/core/format.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/constants.hpp"   /* is_constant_named: pi/e provadamente positivos */

#include <string>

#include "internal/text.hpp"
#include "symmath/core/assumptions.hpp"   // predicate_kind_name: dono único dos rótulos


namespace symmath {

namespace {

// Acumulador e regras numéricas vieram de internal/text: o formatador descreve ESTRUTURA, não
// formatação. Menos uma cópia da regra "inteiro vira numeral, fração vira n/d".
using text::Buffer;

std::string dump_arguments(const Expression& expression);
std::string dump(const Expression& expression);

/**
 * @details Imprime uma recusa nomeada de aridade excedente para ramos de aridade fixa.
 * @param type Tipo do nó.
 * @param actual Aridade encontrada.
 * @return Texto produzido.
 */
// [L-CORE-DEC / B-10] Escaping de nomes (Decisoes.md §9) delegado ao esquema
// único de internal/text (`text::escape_name`): grammar-safe verbatim, qualquer
// outro texto CITADO com aspas duplas e escapes (\\, \", \n, \t, \r, \xNN),
// nunca emitido cru. Apresentação do dump (DEC-50): não promete que o REPL
// aceite a forma citada. O mesmo esquema é reusado por serialize_expression e
// por format(MatchResult) — este arquivo não mantém cópia da regra.
std::string dump_name(std::string_view name) { return text::escape_name(name); }

std::string view_arity_rejection(NodeIdentity type, std::size_t actual) {
  Buffer out;
  out.character('<');
  out.view(node_subtype_name(type));
  out.view("-fora-de-arity:");
  out.integer(static_cast<long long>(actual));
  out.character('>');
  return out.take();
}

/**
 * @details Imprime chamadas de dois operandos como rótulo(a, b).
 * @param expression Expressão imprimida.
 * @return Texto produzido.
 * @note Aridade maior que 2 vira recusa nomeada.
 */
std::string dump_two_operand_call(const Expression& expression) {
  Buffer out;
  const std::size_t arg_count = ast_arg_count(expression);
  // REVIEW(unhandled)[confirmed]: arity < 2 (malformed Pow/Derivative) prints Pow(x,<null>) here; expected arity rejection like the > 2 case.
  if (arg_count > 2) {   // [DEC-52/SHC-073] excedente: recusa-explícita, nunca descarte silencioso
    out.view(view_arity_rejection(expression.type(), arg_count));
    return out.take();
  }
  // tamanho < 2 (malformado, inatingível pelas fábricas): ast_arg_at devolve nulo e o dump
  // imprime <null>; a recusa DEC-52 acima governa apenas o excedente (> 2).
  out.view(node_subtype_name(expression.type()));
  out.character('(');
  out.view(dump(ast_arg_at(expression, 0)));
  out.character(',');
  out.view(dump(ast_arg_at(expression, 1)));   // Derivative: lista de ordens; RootOf: índice; Pow: expoente
  out.character(')');
  return out.take();
}

/**
 * @details Testa se uma expressão é provadamente positiva por leitura estrutural.
 * @param e Expressão examinada.
 * @return true apenas quando provada; sem inferência.
 */
static bool provably_positive(const Expression& e) { return provably_positive_core(e); }

/**
 * @details Imprime um Mul parentizado para leitura textual.
 * @param expression Expressão impressa.
 * @return Texto produzido.
 */
std::string dump_parenthesized_mul(const Expression& expression) {
  Buffer out;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    out.character('(');
    out.view(dump(expression));
    out.character(')');
  } else {
    out.view(dump(expression));
  }
  return out.take();
}

/**
 * @details Imprime um nó Complex em notação matemática legível.
 * @param expression Expressão Complex.
 * @return Texto produzido.
 * @note Mais de duas partes vira recusa nomeada.
 */
std::string dump_complex_node(const Expression& expression) {
  Buffer out;
  const std::size_t part_count = ast_arg_count(expression);
  if (part_count != 2) {   // [DEC-52/SHC-073] re+im (nem mais, nem menos) é a única forma
                           // legível: aridade ≠ 2 é recusa-nomeada, nunca ast_arg_at nulo
                           // seguido de type() sobre Expression() (trap).
    out.view(view_arity_rejection(expression.type(), part_count));
    return out.take();
  }
  // Notação matemática quando a forma é legível: `3+4i`, `3-4i`, `4i`, `-2`. Só colapsamos com
  // literais conhecidos; inferir zero de expressão genérica exigiria prova (D28).
  const Expression re = ast_arg_at(expression, 0);
  const Expression im = ast_arg_at(expression, 1);
  const bool im_literal_zero = im.type() == identity_of(NumericNodeType::Rational) && im.rational_value().is_zero();
  if (im_literal_zero) {
    out.view(dump(re));
    return out.take();
  }
  if (im.type() == identity_of(AlgebraicNodeType::Mul)) {
    /* Fração comum: re = p/q e im carrega fator Racional r/q (q > 1) — exibe
     * mul(add(p, mul(r, resto, i)), 1/q) em vez de add(p/q, mul(r/q, resto, i))
     * (medido em solve([x*y==1,x+y==1]): (1 - i√3)/2 saía como duas frações). */
    if (const auto re_rat = re.try_rational()) {
      std::vector<Expression> flat0;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(im); ++ast_arg_i) {
        const Expression f = ast_arg_at(im, ast_arg_i);
        if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
          for (std::size_t ast_arg_j = 0; ast_arg_j < ast_arg_count(f); ++ast_arg_j)
            flat0.push_back(ast_arg_at(f, ast_arg_j));
        } else {
          flat0.push_back(f);
        }
      }
      std::optional<Rational> im_rat;
      std::vector<Expression> rest0;
      for (const Expression& f : flat0) {
        if (const auto r = f.try_rational()) {
          im_rat = im_rat
                       ? Rational(im_rat->numerator() * r->numerator(),
                                  im_rat->denominator() * r->denominator())
                       : *r;
        } else {
          rest0.push_back(f);
        }
      }
      if (im_rat && !rest0.empty() && re_rat->denominator() > Integer{1} &&
          im_rat->denominator() == re_rat->denominator()) {
        std::vector<Expression> imag_factors;
        imag_factors.push_back(rational(im_rat->numerator(), Integer{1}));
        imag_factors.insert(imag_factors.end(), rest0.begin(), rest0.end());
        imag_factors.push_back(constant("I"));
        std::vector<Expression> sum_terms;
        sum_terms.push_back(rational(re_rat->numerator(), Integer{1}));
        sum_terms.push_back(make_mul(imag_factors));
        out.view(dump(make_mul({make_add(sum_terms),
                                rational(Integer{1}, re_rat->denominator())})));
        return out.take();
      }
    }
    /* Mul multi-fator (ou sem colapso -1) sai em FORMA DE CHAMADA add(re, mul(im, i)):
     * o pretty textual do REPL só reescreve chamadas; o infix 're+mul(...)i' caía no
     * fallback verbatim (medido em solve(b*x^3-4.1)). Exceção: colapso único -1 com
     * resto ÚNICO provadamente positivo (ex.: -pow(3,1/2)i) segue o caminho infix. */
    std::vector<Expression> flat;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(im); ++ast_arg_i) {
      const Expression f = ast_arg_at(im, ast_arg_i);
      if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t ast_arg_j = 0; ast_arg_j < ast_arg_count(f); ++ast_arg_j)
          flat.push_back(ast_arg_at(f, ast_arg_j));
      } else {
        flat.push_back(f);
      }
    }
    int minus_ones = 0;
    bool rest_positive = true;
    std::vector<Expression> rest;
    for (const Expression& f : flat) {
      if (f.type() == identity_of(NumericNodeType::Rational) && f.rational_value() == Rational{-1}) {
        ++minus_ones;
      } else {
        rest.push_back(f);
        if (!provably_positive(f)) rest_positive = false;
      }
    }
    if (!(minus_ones == 1 && rest_positive && rest.size() == 1u)) {
      if (minus_ones == 1) {
        // Colapsa o -1 num fator RACIONAL da magnitude (ex.: -1 * (3/2 * sqrt(3)) vira
        // (-3/2) * sqrt(3)): sem isto o pretty imprime '-1 * 3^(1/2) * 2^(-1) * i'.
        // Sem fator racional, cai para mul(-1, resto) (forma honesta, sinal explícito).
        // Fator racional negativo PRIMEIRO (pretty só colapsa fator inicial): racional
        // direto vira negativo; pow(r, -1) vira o racional recíproco negado.
        std::vector<Expression> others;
        Expression negative_factor;
        for (Expression f : rest) {
          if (negative_factor.is_null() && f.type() == identity_of(NumericNodeType::Rational)) {
            negative_factor = rational(-f.rational_value().numerator(), f.rational_value().denominator());
          } else if (negative_factor.is_null() && f.type() == identity_of(AlgebraicNodeType::Pow) &&
                     ast_arg_count(f) == 2 && ast_arg_at(f, 0).type() == identity_of(NumericNodeType::Rational) &&
                     ast_arg_at(f, 1).type() == identity_of(NumericNodeType::Rational) &&
                     ast_arg_at(f, 1).rational_value() == Rational{-1}) {
            const Rational base = ast_arg_at(f, 0).rational_value();
            if (!base.is_zero())
              negative_factor = rational(-base.denominator(), base.numerator());
            else
              others.push_back(f);
          } else {
            others.push_back(f);
          }
        }
        std::vector<Expression> signed_with_i;
        if (!negative_factor.is_null()) signed_with_i.push_back(negative_factor);
        else signed_with_i.push_back(number(-1));
        signed_with_i.insert(signed_with_i.end(), others.begin(), others.end());
        signed_with_i.push_back(constant("I"));
        out.view(dump(make_add({re, make_mul(signed_with_i)})));
      } else {
        // Achatamento: im já é Mul — embuti-lo como fator único gerava
        // mul(mul(coef, pow(...)), i) (medido em solve([x*y==1,x+y==1])).
        std::vector<Expression> flat_with_i;
        for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(im); ++ast_arg_i) {
          const Expression f = ast_arg_at(im, ast_arg_i);
          if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
            for (std::size_t ast_arg_j = 0; ast_arg_j < ast_arg_count(f); ++ast_arg_j)
              flat_with_i.push_back(ast_arg_at(f, ast_arg_j));
          } else {
            flat_with_i.push_back(f);
          }
        }
        flat_with_i.push_back(constant("I"));
        out.view(dump(make_add({re, make_mul(flat_with_i)})));
      }
      return out.take();
    }
  }
  out.view(dump(re));
  if (im.type() == identity_of(NumericNodeType::Rational) && im.rational_value().is_negative()) {
    out.character('-');   // imprime a MAGNITUDE, não o nó negativo (`-im` esconderia o escalar)
    out.rational(Rational{-im.rational_value().numerator(), im.rational_value().denominator()});   // [CPL-07 · fix de sonoridade] DENOMINADOR preservado em ℚ exato (antes só o numerador: "−3/4" saía "3", lossy; n/1 renderiza como o caminho histórico)
  } else if (im.type() == identity_of(AlgebraicNodeType::Mul)) {
    /* [G5] im = Mul com ÚNICO fator -1 (achatado recursivo) e resto provadamente
     * positivo: a magnitude é legível por LEITURA do -1 explícito (não inferência
     * de sinal — D28 intacto para símbolos/Fn). Antes caía no '+' e vazava a
     * forma interna: '-1+mul(-1,pow(3,1/2))i' (corpus 80). */
    std::vector<Expression> factors;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(im); ++ast_arg_i) {
      const Expression f = ast_arg_at(im, ast_arg_i);
      if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t ast_arg_j = 0; ast_arg_j < ast_arg_count(f); ++ast_arg_j)
          factors.push_back(ast_arg_at(f, ast_arg_j));
      } else {
        factors.push_back(f);
      }
    }
    int minus_ones = 0;
    bool rest_positive = true;
    for (const Expression& f : factors) {
      if (f.type() == identity_of(NumericNodeType::Rational) && f.rational_value() == Rational{-1}) {
        minus_ones++;
      } else if (!provably_positive(f)) {
        rest_positive = false;
      }
    }
    if (minus_ones == 1 && rest_positive) {
      std::vector<Expression> rest;
      for (const Expression& f : factors) {
        if (!(f.type() == identity_of(NumericNodeType::Rational) && f.rational_value() == Rational{-1})) rest.push_back(f);
      }
      out.character('-');
      if (rest.size() == 1u) {
        out.view(dump(rest[0]));
      } else {
        out.view(dump(make_mul(rest))); /* Mul imprime 'mul(...)' por si */
      }
    } else {
      out.character('+');
      out.view(dump_parenthesized_mul(im));
    }
  } else {
    out.character('+');
    out.view(dump_parenthesized_mul(im));
  }
  out.character('I');  /* unidade imaginaria: grafia canonica I (identidade da constante) */
  return out.take();
}

/**
 * @details Imprime uma expressão como dump prefixado estável.
 * @param expression Expressão impressa.
 * @return Texto produzido.
 * @note Expressão nula imprime "<null>".
 */
std::string dump(const Expression& expression) {
  Buffer out;
  if (expression.is_null()) {
    out.view("<null>");
    return out.take();
  }
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  // Identidade reservada/inválida (default): rótulo pelo nome de subtipo (NI-22).
  switch (expression.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
          out.rational(expression.rational_value());
          break;
        case NumericNodeType::Complex:
          out.view(dump_complex_node(expression));
          break;
        case NumericNodeType::Approximate: {
          // Marca explicitamente que é aproximado: "~" evita confusão com exato.
          std::string digits;
          if (!text::format_fixed(expression.numeric_payload(), kDisplayDecimalPlaces, digits)) digits.clear();
          if (digits.empty()) {
            // Magnitude outside the reach of truthful integer arithmetic (PROFILE POLICY, docs/size_ledger.md
            // §13): label the absence instead of printing a bare "~", which would look like zero.
            out.view("<numeric-fora-de-range>");
            return out.take();
          }
          out.character('~');
          out.view(digits);
          /* [APPROX-UNC] Cota de erro ARMazenada: o dump carrega '+-' + cota
           * (o pretty expande para 'valor +- cota'; sem cota, vale a
           * convencao de uma unidade na ultima casa exibida). */
          if (expression.numeric_error() > 0.0) {
            out.view("+-");
            const double err = expression.numeric_error();
            if (err >= 1e-6) {
              std::string err_text;
              if (text::format_fixed(err, 6, err_text)) out.view(err_text);
            } else {
              char buf[32];
              std::snprintf(buf, sizeof(buf), "%.1e", err);
              out.view(buf);
            }
          }
          break;
        }
        case NumericNodeType::Extended:
          out.view(extended_kind_name(expression.node()->extended_ref()));
          break;
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
          out.view(dump_name(expression.symbol_identity().text()));   // [L-CORE-DEC] grammar-safe verbatim; unsafe quoted/escaped
          break;
        case AtomicNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
          out.view(node_subtype_name(expression.type()));
          out.character('(');
          out.view(dump_arguments(expression));
          break;
        case AlgebraicNodeType::Pow:
          out.view(dump_two_operand_call(expression));
          break;
        case AlgebraicNodeType::RootOf:
          out.view(dump_two_operand_call(expression));
          break;
        case AlgebraicNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          // Função do catálogo imprime o nome tipado; função do usuário imprime sua identidade.
          // [DEC-52/SHC-073] Fn sem NENHUMA das duas fontes era impressa com cabeçalho vazio —
          // "(args)", string-lossy; agora a ausência sai rotulada. Fn bem-formado sempre tem uma.
          if (!is_custom_function(expression) && expression.fn_kind() == FnKind::None) {
            out.view("<fn-sem-cabecalho>");
            return out.take();
          }
          if (is_custom_function(expression)) {
            out.view(dump_name(custom_function_name(expression).text()));  // [L-CORE-DEC] nome de usuário: escaping idem
          } else {
            out.view(std::string_view(fn_kind_name(expression.fn_kind())));
          }
          out.character('(');
          out.view(dump_arguments(expression));
          break;
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
          // Lambda e Apply imprimem o tipo do nó como rótulo (não há nome de usuário aqui).
          out.view(node_subtype_name(expression.type()));
          out.character('(');
          out.view(dump_arguments(expression));
          break;
        case FunctionalNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
          out.view("hold(");
          out.view(dump_arguments(expression));
          break;
        case EvaluationNodeType::Inactive:
          out.view("inactive(");
          out.view(dump_arguments(expression));
          break;
        case EvaluationNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::Piecewise:
          out.view("piecewise(");
          out.view(dump_arguments(expression));
          break;
        case StructuralNodeType::List:
          out.view("list(");
          out.view(dump_arguments(expression));
          break;
        case StructuralNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
          out.view(dump_two_operand_call(expression));
          break;
        case CalculusNodeType::Integral:
          // "intg" é o rótulo canônico do format() (roundtrip testado), não o nome de subtipo.
          out.view("intg");
          out.character('(');
          out.view(dump_arguments(expression));
          break;
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Series:
          out.view(node_subtype_name(expression.type()));
          out.character('(');
          out.view(dump_arguments(expression));
          break;
        case CalculusNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
          out.view(node_subtype_name(expression.type()));
          out.character('(');
          out.view(dump_arguments(expression));
          break;
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp: {
          const auto kind = is_kind(expression.type(), LogicNodeType::Relation)
                                ? relation_kind_of(expression) : logic_op_of(expression);
          if (kind) {
            out.view(kind == RelationKind::Equal ? "==" : kind == RelationKind::NotEqual ? "!="
                        : kind == RelationKind::Less ? "<" : kind == RelationKind::Greater ? ">"
                        : kind == RelationKind::GreaterEq ? ">=" : kind == RelationKind::LessEq ? "<="
                        : kind == RelationKind::And ? "and" : kind == RelationKind::Or ? "or" : "not");
          }
          out.character('(');
          out.view(dump_arguments(expression));
          break;
        }
        case LogicNodeType::Boolean:
          out.view(bool_value_of(expression) ? "true" : "false");
          break;
        case LogicNodeType::Count:
        default:       out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count:
    default:
      // Identidade reservada/inválida construída manualmente: rotula pelo nome
      // de subtipo em vez de imprimir string vazia (NI-22).
      out.view(node_subtype_name(expression.type()));
      out.character('(');
      out.view(dump_arguments(expression));
      break;
  }
  return out.take();
}

/**
 * @details Imprime somente os operandos e o fechamento, assumindo rótulo já escrito.
 * @param expression Expressão impressa.
 * @return Texto produzido.
 */
std::string dump_arguments(const Expression& expression) {
  Buffer out;
  for (std::size_t index = 0; index < ast_arg_count(expression); ++index) {
    if (index) out.character(',');
    out.view(dump(ast_arg_at(expression, index)));
  }
  out.character(')');
  return out.take();
}

/**
 * @details Retorna o rótulo textual de uma espécie de predicado.
 * @param kind Espécie consultada.
 * @return Rótulo ASCII.
 */
const char* predicate_label(PredicateKind kind) { return predicate_kind_name(kind); }

/**
 * @details Imprime o sujeito e o escopo de um predicado de função.
 * @param assumption Hipótese de propriedade de função.
 * @return Texto produzido.
 * @note Injetividade imprime sujeito e escopo; monotonicidade imprime sujeito e limites.
 */
std::string dump_scoped_fn_predicate(const Assumption& assumption) {
  Buffer out;
  out.view(dump(assumption.subject));
  out.character(',');
  out.view(dump(assumption.lhs));
  if (assumption.kind != PredicateKind::Injective) {
    out.character(',');
    out.view(dump(assumption.rhs));
  }
  return out.take();
}

/**
 * @details Imprime os argumentos de uma hipótese conforme sua espécie.
 * @param assumption Hipótese impressa.
 * @return Texto produzido.
 */
std::string dump_assumption_args(const Assumption& assumption) {
  Buffer out;
  switch (assumption.kind) {
    case PredicateKind::Real:
    case PredicateKind::Integer:
    case PredicateKind::Positive:
    case PredicateKind::Nonzero:
    case PredicateKind::Even:   // [ABSTRACT] paridade imprime só o subject
    case PredicateKind::Odd:
    case PredicateKind::Complex:
    case PredicateKind::Imaginary:
    case PredicateKind::Negative:
    case PredicateKind::Nonnegative:
      out.view(dump(assumption.subject));
      break;
    case PredicateKind::Periodic:
    case PredicateKind::FunctionOf:     // function_of(f,var): sujeito + variável no campo lhs
      out.view(dump(assumption.subject));   // [ABSTRACT] periodic(f,T): período no campo lhs
      if (!assumption.lhs.is_null()) { out.character(','); out.view(dump(assumption.lhs)); }
      break;
    case PredicateKind::Injective:       // [DEC-33 O1] escopo obrigatório validado na fábrica:
    case PredicateKind::Increasing:      // subject+escopo(lhs) ou subject+limites(lhs,rhs)
    case PredicateKind::Decreasing:
      out.view(dump_scoped_fn_predicate(assumption));
      break;
    case PredicateKind::Greater:
    case PredicateKind::Less:
    case PredicateKind::Equal:
      out.view(dump(assumption.lhs));
      out.view(assumption.kind == PredicateKind::Equal ? "==" : ",");
      out.view(dump(assumption.rhs));
      break;
  }
  return out.take();
}

}  // namespace

std::string format(const Expression& expression) { return dump(expression); }

namespace {

// `nonzero(P)` é a conjunção das desigualdades das raízes de P: `nonzero(-1 + y)`
// imprime `y != 1` e `nonzero(-y^2 + y)` imprime `y != 0, y != 1`. APRESENTAÇÃO
// apenas — o Assumption interno segue `nonzero(...)` e os portões estruturais
// (has_nonzero) não mudam. Regra: fatorar o sujeito (factor() sobre Q); se todo
// fator não-constante é afim no MESMO símbolo (símbolo, `a*s + b`, ou potência
// racional não-nula de um afim), emitir `s != -b/a` por raiz distinta. Símbolo
// puro e constante pura seguem `nonzero(...)`; fator fora da fatia (sin(x),
// soma de dois símbolos, irredutível) devolve ao dump canônico — nada inventado.
namespace {

/**
 * @details Achatta fatores de um Mul em um vetor de saída.
 * @param e Expressão achatada.
 * @return Fatores achatados.
 */
std::vector<Expression> flat_mul_factors(const Expression& e) {
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    for (std::size_t i = 0; i < ast_arg_count(e); ++i) {
      const std::vector<Expression> child = flat_mul_factors(ast_arg_at(e, i));
      factors.insert(factors.end(), child.begin(), child.end());
    }
    return factors;
  }
  return {e};
}

/**
 * @details Extrai símbolo e raiz de um Add afim a*s + b.
 * @param add Add afim.
 * @param symbol Símbolo extraído.
 * @param root Raiz -b/a.
 * @return true quando o Add é afim em um símbolo.
 */
std::optional<std::pair<Expression, Rational>> affine_add_root(const Expression& add) {
  if (add.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(add) != 2u) return std::nullopt;
  Expression symbol;
  Rational coeff{1};
  Rational constant{0};
  bool saw_symbol = false;
  bool saw_constant = false;
  for (std::size_t i = 0; i < 2u; ++i) {
    const Expression part = ast_arg_at(add, i);
    if (part.type() == identity_of(AtomicNodeType::Symbol)) {
      if (saw_symbol) return std::nullopt;
      saw_symbol = true;
      symbol = part;
      continue;
    }
    if (const auto rat = part.try_rational()) {
      if (saw_constant) return std::nullopt;
      saw_constant = true;
      constant = *rat;
      continue;
    }
    if (part.type() == identity_of(AlgebraicNodeType::Mul)) {
      const std::vector<Expression> factors = flat_mul_factors(part);
      bool this_symbol = false;
      Rational product{1};
      for (const Expression& f : factors) {
        if (f.type() == identity_of(AtomicNodeType::Symbol)) {
          if (this_symbol) return std::nullopt;
          this_symbol = true;
          symbol = f;
        } else if (const auto rat = f.try_rational()) {
          product = Rational{product.numerator() * rat->numerator(),
                             product.denominator() * rat->denominator()};
        } else {
          return std::nullopt;
        }
      }
      if (!this_symbol || saw_symbol) return std::nullopt;
      saw_symbol = true;
      coeff = product;
      continue;
    }
    return std::nullopt;
  }
  if (!saw_symbol || !saw_constant || coeff.is_zero()) return std::nullopt;
  return std::make_pair(symbol, Rational{-constant.numerator() * coeff.denominator(),
                                         constant.denominator() * coeff.numerator()});
}

/**
 * @details Coleta raízes não nulas de um sujeito afim no mesmo símbolo, fatorando quando permitido.
 * @param e Expressão examinada.
 * @param allow_factor Permite fatoração.
 * @param symbol Símbolo comum.
 * @param roots Raízes coletadas.
 * @return true quando todas as partes são afins no mesmo símbolo.
 */
std::optional<std::pair<std::optional<Expression>, std::vector<Rational>>> collect_nonzero_roots(
    const Expression& e, bool allow_factor) {
  if (e.try_rational()) return std::make_pair(std::nullopt, std::vector<Rational>{});  /* fator constante: não restringe */
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (e.type().family) {
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(e.type().subtype)) {
        case AtomicNodeType::Symbol:
          return std::make_pair(e, std::vector<Rational>{Rational{0}});
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(e.type().subtype)) {
        case AlgebraicNodeType::Mul: {
    const std::vector<Expression> factors = flat_mul_factors(e);
    std::optional<Expression> merged_symbol;
    std::vector<Rational> merged_roots;
    for (const Expression& f : factors) {
      const auto part = collect_nonzero_roots(f, allow_factor);
      if (!part) return std::nullopt;
      if (part->first) {
        if (merged_symbol && !expr_equal(*part->first, *merged_symbol)) return std::nullopt;
        merged_symbol = part->first;
      }
      merged_roots.insert(merged_roots.end(), part->second.begin(), part->second.end());
    }
    return std::make_pair(std::move(merged_symbol), std::move(merged_roots));
        }
        case AlgebraicNodeType::Pow:
          if (ast_arg_count(e) == 2u) {
            const auto exp = ast_arg_at(e, 1).try_rational();
            if (!exp || exp->is_zero()) return std::nullopt;  /* b^e tem o locus de b só se e ≠ 0 */
            return collect_nonzero_roots(ast_arg_at(e, 0), allow_factor);
          }
          break;
        case AlgebraicNodeType::Add: {
    if (const auto affine = affine_add_root(e))
      return std::make_pair(affine->first, std::vector<Rational>{affine->second});
    if (!allow_factor) return std::nullopt;
    const Expression factored = factor(e);
    if (factored.is_null() || expr_equal(factored, e)) return std::nullopt;  /* irredutível */
    return collect_nonzero_roots(factored, /*allow_factor=*/false);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(e.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(e.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(e.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(e.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(e.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(e.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(e.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;
}
}  // namespace

/**
 * @details Tenta formatar uma hipótese nonzero como desigualdades de raízes.
 * @param assumption Hipótese nonzero.
 * @return Texto por raízes quando a apresentação foi usada; std::nullopt caso contrário.
 */
std::optional<std::string> try_format_nonzero_inequality(const Assumption& assumption) {
  if (assumption.kind != PredicateKind::Nonzero || assumption.subject.is_null() ||
      assumption.subject.type() == identity_of(AtomicNodeType::Symbol) || assumption.subject.try_rational())
    return std::nullopt;  /* símbolo puro e constante pura seguem `nonzero(...)` */
  const auto collected = collect_nonzero_roots(assumption.subject, /*allow_factor=*/true);
  if (!collected || collected->second.empty() || !collected->first) return std::nullopt;
  Buffer out;
  const Expression& symbol = *collected->first;
  const std::vector<Rational>& roots = collected->second;
  std::vector<Rational> distinct;
  for (const Rational& r : roots) {
    bool seen = false;
    for (const Rational& d : distinct) seen = seen || (d == r);
    if (!seen) distinct.push_back(r);
  }
  for (std::size_t i = 0; i < distinct.size(); ++i) {
    if (i) out.view(", ");
    out.view(format(symbol));
    out.view(" != ");
    out.rational(distinct[i]);
  }
  return out.take();
}

/**
 * @details Copia texto para um buffer somente quando cabe inteiro, com terminador.
 * @param text Texto copiado.
 * @param buffer Buffer de destino.
 * @param capacity Capacidade do buffer.
 * @return Tamanho exigido; sem escrita parcial quando insuficiente.
 */
std::size_t copy_if_fits(const std::string& text, char* buffer, std::size_t capacity) {
  const std::size_t required = text.size();
  if (buffer == nullptr || capacity == 0) return required;
  if (capacity < required + 1) return required;   // espaço para o terminator incluído
  for (std::size_t index = 0; index < required; ++index) buffer[index] = text[index];
  buffer[required] = '\0';
  return required;
}

}  // namespace

std::size_t format_into(const Expression& expression, char* buffer, std::size_t capacity) {
  // A alocação acontece AQUI, fora do caminho embarcado — o alvo usa esta função
  // justamente para não pagar por ela.
  return copy_if_fits(dump(expression), buffer, capacity);
}

std::string format(const Assumption& assumption) {
  if (const auto rendered = try_format_nonzero_inequality(assumption)) return *rendered;
  return std::string(predicate_label(assumption.kind)) + "(" + dump_assumption_args(assumption) + ")";
}

std::string format(const Assumptions& assumptions) {
  // Dedupe por token na junção: uma condição `nonzero(P)` fatorada expande
  // para várias desigualdades separadas por ", " (mesmo separador da lista),
  // e duas condições distintas podem colapsar na mesma desigualdade
  // (nonzero(-1+y) e nonzero(-y^2+y) ambas dão `y != 1`). Repetir a mesma
  // restrição é ruído de apresentação — a ordem de primeira ocorrência fica.
  // ", " só aparece como separador: os dumps de Assumption usam ',' sem espaço.
  std::vector<std::string> tokens;
  for (const Assumption& item : assumptions.items()) {
    const std::string rendered = format(item);
    std::size_t start = 0;
    for (;;) {
      const std::size_t comma = rendered.find(", ", start);
      const std::string token = rendered.substr(start, comma == std::string::npos
                                                         ? std::string::npos
                                                         : comma - start);
      bool seen = false;
      for (const std::string& kept : tokens) seen = seen || (kept == token);
      if (!seen) tokens.push_back(token);
      if (comma == std::string::npos) break;
      start = comma + 2;
    }
  }
  Buffer out;
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    if (i) out.view(", ");
    out.view(tokens[i]);
  }
  return out.str();
}

std::size_t format_into(const Assumptions& assumptions, char* buffer, std::size_t capacity) {
  // Mesmo contrato de format_into(Expression): escreve só quando cabe inteiro.
  return copy_if_fits(format(assumptions), buffer, capacity);
}

std::string join(const std::initializer_list<Expression>& expressions, const std::string& separator) {
  Buffer out;
  bool first = true;
  for (const auto& expression : expressions) {
    if (!first) out.view(separator);
    first = false;
    out.view(format(expression));
  }
  return out.str();
}

}  // namespace symmath
