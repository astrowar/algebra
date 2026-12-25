// trig_solve.cpp — F2 sub-lotes B+C+D (docs/solver_engine_prep_f2.md §3 linhas 1–8): famílias
// trig n∈ℤ sob domínio Real (gate feito no chamador): mono-termo sin/cos/tan(x)=c, argumento
// afim sin/cos/tan(a·x+b)=c com a,b concretos E famílias de ZEROS c=0 com argumento simólico-
// linear (sub-lote D, linha 'casos-gatilho') + fold harmônico de PARES de ZEROS com coeficientes
// CONCRETOS A·sin(θ)+B·cos(θ)=0 (DEC-47 GAP-AA-α, seção própria abaixo). Zero double no caminho
// simbólico: todo decisore é aritmética Rational exata via canon_rat_*. Determinismo C1:
// gerador principal primeiro (ramo principal do inverso), companheiro/de-escala depois; ordem
// canônica fixada nos pin de forma dos testes. Stack (diretriz size_ledger §8 @7c424ce, citada
// conforme prep F2 §4): a única recursão é a travessia da AST e a leitura do argumento afim
// (profundidade = árvore, sem acumulação por nível do solver); nenhuma função recursora além
// disso — o teto defensivo global CORE-DEPTH (eb3c0cc) já cobre as famílias trig.
#include "internal/ast_args.hpp"
#include "solver/trig_solve.hpp"

#include <vector>

#include "internal/poly_canon.hpp"   // canon_flatten/canon_rat_* — mesma base do matcher DEC-04=B
#include "internal/trace.hpp"
#include "internal/nonzero_canon.hpp"   // [CANON-NONZERO] forma canônica do sujeito nonzero(...)
#include "symmath/algebra/simplify.hpp"   // dobra de sinal exata da forma simbólica de c
#include "symmath/algebra/expand.hpp"     // [G1] distribuição pública p/ retry do menos-unário não dobrado
#include "symmath/core/constants.hpp"     // pi() opaco + is_constant_named (folhas permitidas em b)

namespace symmath {
namespace solver_detail {
namespace {

// Travessia rasa da AST (size_ledger §8 @7c424ce): sem pilha acumulada por frames de solve.
// references_unknown: versão única mentions() em internal/ast_args.hpp.

// Divide a diferença normalizada em f(arg) + termos restantes livres de x. linear_argument
// falso exige arg == INCÓGNITA NUA (dobra mono-termo do sub-lote B); verdadeiro registra o
// argumento para o leitor afim do sub-lote C. False fora da dobra: o chamador cai no fluxo
// DEC-04=B intacto (ausência honesta > palpite).
// Numeric-opaco/símbolo devolvem false ⇒ tratamos como c sem bound (BranchLimited populado).
bool rational_within_unit(const Expression& value) {
  const auto fraction = value.try_rational();
  if (!fraction) return false;
  return *fraction <= Rational{1} && Rational{-1} <= *fraction;
}

// Leitura de um termo como Rational exato: literal direto OU produto puramente racional
// (o canônico emite −literals como mul(-1, q) sem dobrar o sinal no nó — CONS-01/poly_canon
// dobra só em coeficientes polinomiais; aqui acumulamos via canon_rat_mul).
std::optional<Rational> rational_of_term(const Expression& term) {
  if (term.try_rational()) return *term.try_rational();
  if (term.type() != NodeType::Mul) return std::nullopt;
  Rational factor{1};
  bool any_child = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
    const auto piece = ast_arg_at(term, ast_arg_i).try_rational();
    if (!piece) return std::nullopt;
    factor = canon_rat_mul(factor, *piece);
    any_child = true;
  }
  if (!any_child) return std::nullopt;
  return factor;
}

// Coeficiente racional do termo trig: Fn NUA vale 1; Mul com EXATAMENTE um filho Fn do kind
// (1 argumento) e demais filhos literais racionais vale o produto deles (2·cos(x), −cos(x),
// −2·sin(x) — coeficiente lido via rational_of_term: o canônico emite −literais como
// mul(−1, q)). Coeficiente zero descarta (0·fn(u) não informa sobre u). Demais formas não casam.
std::optional<Rational> trig_term_coefficient(const Expression& term, FnKind kind,
                                              Expression& argument) {
  if (term.type() == NodeType::Fn && term.fn_kind() == kind && ast_arg_count(term) == 1) {
    argument = ast_arg_at(term, 0);
    return Rational{1};
  }
  if (term.type() != NodeType::Mul) return std::nullopt;
  // A diferença crua aninha mul(-1, mul(2, fn(u))) — achatar o Mul antes de ler os fatores.
  std::vector<Expression> factors;
  canon_flatten(term, NodeType::Mul, factors);
  Rational coefficient{1};
  bool fn_seen = false;
  for (const Expression& child : factors) {
    if (child.type() == NodeType::Fn && child.fn_kind() == kind && ast_arg_count(child) == 1 &&
        !fn_seen) {
      fn_seen = true;
      argument = ast_arg_at(child, 0);
      continue;
    }
    if (const auto literal = rational_of_term(child)) {
      coefficient = canon_rat_mul(coefficient, *literal);
      continue;
    }
    return std::nullopt;   // filho não-racional fora do Fn: forma não-reconhecida
  }
  if (!fn_seen || coefficient.is_zero()) return std::nullopt;
  return coefficient;
}

bool split_trig_difference(const Expression& difference, FnKind kind,
                           const Expression& unknown, bool linear_argument,
                           std::vector<Expression>& rest, Expression& argument,
                           Rational& coefficient) {
  std::vector<Expression> terms;
  canon_flatten(difference, NodeType::Add, terms);
  bool fn_seen = false;
  for (const Expression& term : terms) {
    Expression candidate_argument;
    if (!fn_seen && (linear_argument ||
                     (term.type() == NodeType::Fn && ast_arg_at(term, 0) == unknown))) {
      if (const auto coeff = trig_term_coefficient(term, kind, candidate_argument)) {
        fn_seen = true;
        argument = candidate_argument;
        coefficient = *coeff;
        continue;
      }
    }
    if (mentions(term, unknown)) return false;   // forma não-reconhecida
    rest.push_back(term);
  }
  return fn_seen;
}

// c = -(soma dos termos restantes). O ADD canônico NÃO colapsa aritmética de constantes, por
// isso acumulamos em Q exato via canon_rat_* quando TODOS os restantes são racionais;
// senão nullopt e o chamador publica a forma simbólica (BranchLimited — decisão dura).
std::optional<Expression> literal_rhs(const std::vector<Expression>& rest) {
  Rational total{0};
  for (const Expression& term : rest) {
    const auto fraction = rational_of_term(term);
    if (!fraction) return std::nullopt;
    total = canon_rat_add(total, *fraction);
  }
  return canon_rat_expr(canon_rat_neg(total));
}

// Soma simbólica dos restantes com sinal trocado (c = −Σ): o ADD canônico não dobra sinais
// (CONS-01), então a troca de sinal passa pela camada pública simplify() — aritmética exata,
// determinística. Caso não-racional ⇒ BranchLimited populado na sequência.
Expression symbolic_rhs(const std::vector<Expression>& rest) {
  Expression total;
  for (const Expression& term : rest) total = total.is_null() ? term : total + term;
  return simplify(total.is_null() ? number(0) : number(0) - total);
}

// Dados publicados pela família — base do cheque de frescor do parâmetro (BUG-13):
// termos restantes da diferença + valor rhs + offset afim opcional.
std::vector<Expression> published_data(const std::vector<Expression>& rest,
                                       const Expression& value,
                                       const Expression& offset) {
  std::vector<Expression> data{rest.begin(), rest.end()};
  data.push_back(value);
  if (!offset.is_null()) data.push_back(offset);
  return data;
}

// Parâmetro fresco da família para as dobras B/C (mesmo padrão de frescor do sub-lote D):
// 'k' primeiro (convenção da casa), 'n' fallback quando k é a própria incógnita OU já ocorre
// nos dados publicados (rest/value/offset). Ambos capturados ⇒ nullopt ⇒ ausência honesta;
// binder auto-referencial jamais se publica (BUG-13: gerador π·k na incógnita k criava ponto-
// fixo espúrio sob Complete).
std::optional<Expression> family_parameter(const Expression& unknown,
                                           const std::vector<Expression>& data) {
  for (const char* name : {"k", "n"}) {
    const Expression candidate = symbol(name);
    if (candidate == unknown) continue;
    bool clash = false;
    for (const Expression& item : data)
      if (!item.is_null() && mentions(item, candidate)) { clash = true; break; }
    if (!clash) return candidate;
  }
  return std::nullopt;
}

// Porteiro DEC-S1=A compartilhado pelas dobras B+C: c RACIONAL concreto ⇒ Complete (a prova
// de completude é a publicação dos geradores ±/período sob bound provado em Q exato); caso
// contrário BranchLimited POPULADO + condition integer(k). Sem enum novo: o status carrega a
// informação (prep F2 §3, condição dura do usuário).
SolutionSet gated_family(const Expression& difference, const Expression& value,
                         const Expression& param,
                         std::vector<std::vector<Replacement>> generators, const char* stage,
                         const char* complete_note, const char* branch_note) {
  // Os parâmetros diagnósticos só o canal de tracing consome (evapora quando SYMMATH_TRACE off).
  (void)difference; (void)stage; (void)complete_note; (void)branch_note;
  SolutionSet result;
  result.solutions = std::move(generators);
  result.conditions = Assumptions{}.with(integer(param));
  result.status = value.type() == NodeType::Rational ? SolveStatus::Complete
                                                     : SolveStatus::BranchLimited;
  TRACE_STEP(stage, difference, Expression(),
             result.status == SolveStatus::Complete ? complete_note : branch_note);
  return result;
}

// |c|>1 como PROVA em Q exato nas dobras ACOTADAS (sin/cos: range [−1,1]). tan NÃO passa por
// aqui: é sobrejetiva em ℝ, logo todo c racional tem solução arctan(c)+πk (sem caso vazio).
std::optional<SolutionSet> proved_out_of_range(const std::optional<Expression>& literal,
                                               const Expression& difference,
                                               const char* stage) {
  (void)difference; (void)stage;   // só o canal de tracing consome (evapora quando trace off)
  if (!literal || rational_within_unit(*literal)) return std::nullopt;
  SolutionSet proved_empty;   // refutado estruturalmente: Complete+vazio legítimo
  proved_empty.status = SolveStatus::Complete;   // default do struct é Unknown: declarar a prova
  TRACE_STEP(stage, difference, Expression(),
             "F2-B/C: |c|>1 refutado estruturalmente sob Real => Complete+empty legitimo");
  return proved_empty;
}

// Folhas admitidas no termo constante b do argumento afim: Racionais e π (Constant "pi").
// Potências valem quando a BASE é concreta: o canônico emite divisão como pow(q,-1) (CONS-01),
// ex.: −π/3 = mul(-1, mul(pi, pow(3,-1))). [SHC-052 reconciliação comentário-vs-comportamento:
// o porteiro TAMBÉM aceita expoente NÃO-concreto — pow(2,s) com s símbolo passa (medido: probe
// evidence/probe_shc052.*, sin(x+2^s)=0 Completa publicando o gerador portador de 2^s). Publicação
// universalmente VÁLIDA (zeros de sen(A)=A=πn ⇒ x=πn−2^s para TODO s), logo nada foi estreitado;
// o comentário agora declara o alcance REAL (>o declarado antes). Símbolos NUOS/Numeric/etc ⇒
// recusa segue: DEC-09=A exige hipótese EXPLÍCITA para coeficientes/divisores simbólicos —
// afim-símbólico fica pro sub-lote D (ausência honesta).
bool constant_leaf_allowed(const Expression& node) {
  if (node.type() == NodeType::Rational || is_constant_named(node, "pi")) return true;
  if (node.type() == NodeType::Pow && ast_arg_count(node) == 2 &&
      (ast_arg_at(node, 0).type() == NodeType::Rational || is_constant_named(ast_arg_at(node, 0), "pi")))
    return true;   // base concreta; expoente pode ser símbolo (SHC-052: alcance real declarado)
  if (node.type() == NodeType::Add || node.type() == NodeType::Mul) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
      if (!constant_leaf_allowed(ast_arg_at(node, ast_arg_i))) return false;
    }
  }
  if (node.type() == NodeType::Add || node.type() == NodeType::Mul) return true;
  return false;   // símbolos/Numeric/etc: fora da dobra concreta (sub-lote D)
}

// Lê um termo linear q·x (q∈Q): átomo nu ou Mul com EXATAMENTE UMA ocorrência da incógnita
// e demais filhos racionais. Contagem de ocorrências espelha symbolic_slope_of (sub-lote D):
// mul(x,x)/mul(2,x,x) NÃO são lineares — ler átomo duplicado como "1·x" publicava Complete
// com geradores que não resolvem a equação dada (SHC-050, auditoria ciclo 8: sin(x²)=1/2 tem
// solução real √(π/6) fora de qualquer rede π·m — Lindemann ⇒ recusa é a resposta correta).
// Expoente ≠1 ou coeficiente fora de Q ⇒ nullopt (DEC-09=A: nonzero(a) simbólico é hipótese
// explícita do sub-lote D, nunca inferida ad-hoc).
std::optional<Rational> linear_coefficient(const Expression& term, const Expression& unknown) {
  if (term == unknown) return Rational{1};
  if (term.type() != NodeType::Mul) return std::nullopt;
  Rational factor{1};
  int atom_seen = 0;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
    const Expression child = ast_arg_at(term, ast_arg_i);
    if (child == unknown) { ++atom_seen; continue; }
    const auto fraction = child.try_rational();
    if (!fraction) return std::nullopt;
    factor = canon_rat_mul(factor, *fraction);
  }
  if (atom_seen != 1) return std::nullopt;   // 0: sem átomo; ≥2: não-linear (SHC-050)
  return std::optional<Rational>(factor);
}

struct AffineArgument { Rational coefficient; Expression offset; };

// Argumento afim a·x+b: a acumulado em Q exato via canon_rat_add (≠0 exigido estruturalmente)
// e b somado na ordem canônica de canon_flatten (determinismo C1). Símbolo em a ou b ⇒ nullopt.
std::optional<AffineArgument> read_affine(const Expression& argument,
                                          const Expression& unknown) {
  std::vector<Expression> parts;
  canon_flatten(argument, NodeType::Add, parts);
  AffineArgument affine{};
  bool slope_seen = false;
  for (const Expression& part : parts) {
    if (!mentions(part, unknown)) {
      if (!constant_leaf_allowed(part)) return std::nullopt;   // b símbolo: sub-lote D
      affine.offset = affine.offset.is_null() ? part : affine.offset + part;
      continue;
    }
    const auto slope = linear_coefficient(part, unknown);
    if (!slope) return std::nullopt;   // a símbolo/expoente: sub-lote D
    affine.coefficient = slope_seen ? canon_rat_add(affine.coefficient, *slope) : *slope;
    slope_seen = true;
  }
  if (!slope_seen || affine.coefficient.is_zero()) return std::nullopt;
  return affine;
}

// [G1 mini-lote do GAP-AB] Menos-unário NÃO dobrado: o canon emite −u como mul(-1,u) sem dobrar
// o sinal no nó (operator- em core/expression.cpp; CONS-01/poly_canon dobra só coeficientes
// polinomiais), então coeficiente por menos-unário (mul(-1,mul(2,x)), mul(mul(-1,3),x), -(x+1))
// cai fora da leitura estrutural acima. Retry UMA vez com expand_all — machinery pública da casa,
// total e orçada (estouro devolve expansão parcial, nunca lança): essas formas colapsam em
// coeficiente Rational legível (mul(-2,x), add(-1,mul(-1,x))). Dispara SÓ quando a leitura crua
// já falhou ⇒ tudo que hoje é aceito segue o caminho byte-idêntico (drift-zero por construção);
// símbolos/non-linear seguem caindo em nullopt (ausência > palpite, DEC-09=A/SLD-07).
std::optional<AffineArgument> read_affine_folded(const Expression& argument,
                                                const Expression& unknown) {
  return read_affine(expand_all(argument), unknown);
}

// Ângulos-base por família (determinismo C1 declarado): sin → arcsin(c) primeiro e
// π−arcsin(c) depois (par simétrico do sub-lote B); cos → arccos(c) e −arccos(c), união
// equivalente ao par único com shift 2π; tan → gerador ÚNICO arctan(c) com período π
// (pegadinha pinada: NUNCA confundir com 2π). Polos implícitos de tan (prep §3 linha 6):
// arctan(c)∈(−π/2,π/2) aberto jamais toca polo π/2+πm e transladar por π preserva a
// distância ≢ π/2 (mod π) — a exclusão vem de graça, sem condition nonzero(cos) extra.
std::vector<Expression> base_angles(FnKind kind, const Expression& value,
                                    const Expression& shift) {
  // [SHC-051] Borda |c|=1 em Q exato: os dois ângulos-base caem na MESMA classe resíduo mod
  // período (sin ±1: π−arcsin(±1)≡arcsin(±1); cos ±1: −θ≡θ só em θ∈{0,π}) ⇒ o par seria
  // redundância somatória. Dispara SÓ em Rational ±1 literal; simbólico permanece em par.
  const auto ratio = value.try_rational();
  const bool unit_boundary = ratio && (*ratio == Rational{1} || *ratio == Rational{-1});
  if (kind == FnKind::Sin) {
    const Expression arc = arcsin(value);
    if (unit_boundary) return {arc + shift};
    return {arc + shift, pi() - arc + shift};
  }
  if (kind == FnKind::Cos) {
    const Expression arc = arccos(value);
    if (unit_boundary) return {arc + shift};
    return {arc + shift, -arc + shift};
  }
  return {arctan(value) + shift};
}

constexpr const char* k_complete_note =
    "F2-B/C: c racional concreto dentro do range da familia => Complete com geradores "
    "publicados + integer(k)";
constexpr const char* k_branch_note =
    "F2-B/C: c sem prova de range (simbolo/numeric-opaco) => familia publicada mas "
    "BranchLimited (decisao dura DEC-S1=A: nunca Complete sem prova de completude)";

const char* family_stage(FnKind kind) {
  switch (kind) {
    case FnKind::Sin: return "solve/sin_family";
    case FnKind::Cos: return "solve/cos_family";
    default: return "solve/tan_family";
  }
}

// [R2-TRG-4] Núcleo ÚNICO parametrizado compartilhado pelas dobras MONO-TERMO (sub-lotes B/C,
// argumento NUA) e ARGUMENTO AFIM (sub-lote C, prep §3 linha 7): as duas dobras seguiam o mesmo
// esqueleto (split -> leitura afim opcional -> rhs literal -> refutacao |c|>1 -> parametro fresco
// -> geradores por angulo-base -> gated_family), diferindo apenas em (flag afim, estagio de trace,
// escala 1/a e offset b). A indirection extra em runtime e aceita pelo objetivo de TAMANHO; a
// ORDEM de decisoes, os estagios de trace e as formas publicadas sao byte-idênticas às duas
// funções anteriores (pins trig*/solve* inalterados).
//
// Mono (flag falsa): período 2π em sin/cos e π em tan (período pinado — pegadinha da tabela prep
// §3 linha 6). Afim (flag verdadeira): sin/cos/tan(a·x+b)=c com a∈Q\{0} e b concreto; escala de
// período publicada pelo denominador em Q exato: x=(ângulo−b)/a, com 1/a via canon_rat_div/
// canon_rat_expr (ex.: sin(2x−π/3)=0 ⇒ rede π/6+πk/2). GAP-AB/SHC-054: tan entra por esta MESMA
// machinery; só o período muda (π, não 2π) e a refutação |c|>1 é podada — espelho do gate do mono
// (tan sobrejetiva em ℝ, sem caso vazio por range).
std::optional<SolutionSet> trig_family_folder(const Expression& difference,
                                              const Expression& unknown, FnKind kind,
                                              bool affine_argument, const char* stage) {
  std::vector<Expression> rest;
  Expression argument;
  Rational coefficient{1};
  if (!split_trig_difference(difference, kind, unknown, affine_argument, rest, argument,
                             coefficient))
    return std::nullopt;
  std::optional<AffineArgument> affine;
  std::optional<Rational> inverse;
  if (affine_argument) {
    affine = read_affine(argument, unknown);   // a/b símbolo => sub-lote D
    if (!affine) affine = read_affine_folded(argument, unknown);   // [G1]: retry c/ sinal dobrado via expand_all
    if (!affine) return std::nullopt;
    inverse = canon_rat_div(Rational{1}, affine->coefficient);   // a≠0 estrutural
    if (!inverse) return std::nullopt;
  }
  // Coeficiente do termo trig: c·fn(u) + Σrest = 0 ⟺ fn(u) = (−Σrest)/c. Coeficiente 1
  // segue o caminho byte-idêntico; c≠1 divide o alvo (literal em Q exato; simbólico via
  // simplify — mesmo canal do symbolic_rhs). O cheque |c|>1 julga o valor DIVIDIDO.
  std::optional<Expression> value;
  if (const auto literal = literal_rhs(rest)) {
    const auto fraction = literal->try_rational();   // literal_rhs emite só Rational
    if (!fraction) return std::nullopt;
    if (coefficient.is_one()) {
      value = *literal;
    } else if (const auto divided = canon_rat_div(*fraction, coefficient)) {
      value = canon_rat_expr(*divided);
    } else {
      return std::nullopt;
    }
  } else {
    value = symbolic_rhs(rest);
    if (!coefficient.is_one())
      value = simplify(make_mul({*value, canon_rat_expr(*canon_rat_div(Rational{1}, coefficient))}));
  }
  if (kind != FnKind::Tan)   // tan é sobrejetiva em ℝ: não há caso |c|>1
    if (const auto value_literal = value->try_rational(); value_literal)
      if (const auto empty =
              proved_out_of_range(std::optional<Expression>{canon_rat_expr(*value_literal)},
                                  difference, stage))
        return empty;
  const Expression& value_ref = *value;
  // BUG-13: parâmetro FRESCO — sem captura da incógnita nem de símbolos dos dados publicados;
  // offset concreta entra no cheque de colisão na dobra afim.
  const auto param = family_parameter(
      unknown, published_data(rest, value_ref, affine ? affine->offset : Expression()));
  if (!param) return std::nullopt;   // ambos capturados: ausência honesta, jamais fabricar
  // Período é da FAMÍLIA, não da dobra: π para tan (período pinado prep §3 linha 6),
  // 2π para sin/cos — mesma escolha declarada nas duas dobras fundidas aqui.
  const Expression shift = kind == FnKind::Tan ? pi() * *param : number(2) * pi() * *param;
  const Expression scale = affine ? canon_rat_expr(*inverse) : Expression();
  std::vector<std::vector<Replacement>> generators;
  for (const Expression& angle : base_angles(kind, value_ref, shift)) {
    if (!affine) {
      generators.push_back({Replacement{unknown, angle}});
      continue;
    }
    // b ausente (offset nulo) NÃO entra na construção — push_operand rejeita operando nulo
    // (regra da casa); sem b o ramo é apenas a escala do ângulo-base.
    const Expression shifted = affine->offset.is_null() ? angle : angle - affine->offset;
    generators.push_back({Replacement{unknown, shifted * scale}});
  }
  return gated_family(difference, value_ref, *param, std::move(generators), stage,
                      k_complete_note, k_branch_note);
}

// ==================== DEC-47 GAP-AA-α: fold harmônico de ZEROS (coeficientes CONCRETOS) =======
// PROVA DE COMPLETUDE REGISTRADA PELA ARBITRAGEM (DEC-47 item 2 — comentário-de-cabeçalho
// OBRIGATÓRIO, padrão k_zeros_complete_note): para QUALQUER solução real θ de
// A·sin(θ)+B·cos(θ)=0 com A∈Q concreto A≠0: se cosθ=0 então sinθ=±1 e o lado esquerdo vale
// ±A≠0 — contradição com a equação (=0). Logo cosθ≠0 é FORÇADO e a divisão por cosθ é
// LEGÍTIMA: A·tanθ+B=0 ⇔ tanθ=−B/A ∈ Q-exato (A≠0 estrutural na leitura). Recíproco imediato:
// todo θ com tanθ=−B/A satisfaz a equação multiplicando por cosθ≠0. A rede de tan é
// π-periódica e os zeros são π-periódicos (sin(θ+π)=−sinθ e cos(θ+π)=−cosθ invertem ambos os
// sinais ⇒ mesmo zero), logo o quadrante é IRRELEVANTE para c=0 e arctan basta — arctan nunca
// toca o polo π/2+πm ((−π/2,π/2) aberto, mesmo argumento do mono em base_angles/:229–235).
// Divisões por A e por a são estruturais em Q (A≠0 e a≠0 exigidos na leitura; canon_rat_div).
// Status Complete JUSTIFICADO por esta prova — BranchLimited aqui seria sub-claim indevido.
constexpr const char* k_harmonic_complete_note =
    "DEC-47 GAP-AA-alpha: cos(theta)=0 forcado por A concreto !=0 => divisao por cos legitima; "
    "tan(theta)=-B/A em Q-exato; rede de tan pi-periodica == zeros pi-periodicos (quadrante "
    "irrelevante p/ c=0); arctan nunca toca polo => Complete provado (sem bound |c|<=1: c=0)";

struct HarmonicTerm { FnKind kind; Rational coefficient; Expression argument; };

// Lê um termo como COEFICIENTE racional × UM átomo Fn(sin|cos|outro) de argumentos size==1:
// átomo nu ou Mul com filhos puramente racionais acumulados via canon_rat_mul (CONS-01: sinais
// vêm como mul(-1,q) — nunca comparação de nós crus). Dois filhos Fn (produto-forma sin·cos é
// GAP-AD, superfície nova fora deste fatia) ou filho não-racional (símbolo/Numeric/pow: DEC-09=A
// exige hipótese explícita) ⇒ nullopt. Contagem por átomo segue o padrão canônico pós-SHC-050:
// estrutura mal-lida jamais vira coeficiente somado.
std::optional<HarmonicTerm> harmonic_term_of(const Expression& term) {
  HarmonicTerm out{};
  bool fn_seen = false;
  Rational factor{1};
  if (term.type() == NodeType::Fn) {
    if (ast_arg_count(term) != 1) return std::nullopt;
    out.kind = term.fn_kind();
    out.argument = ast_arg_at(term, 0);
    fn_seen = true;
  } else {
    if (term.type() != NodeType::Mul) return std::nullopt;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
      const Expression child = ast_arg_at(term, ast_arg_i);
      if (child.type() == NodeType::Fn) {
        if (fn_seen || ast_arg_count(child) != 1) return std::nullopt;   // produto: fora
        out.kind = child.fn_kind();
        out.argument = ast_arg_at(child, 0);
        fn_seen = true;
        continue;
      }
      const auto piece = child.try_rational();
      if (!piece) return std::nullopt;
      factor = canon_rat_mul(factor, *piece);
    }
  }
  if (!fn_seen) return std::nullopt;
  out.coefficient = factor;
  return std::optional<HarmonicTerm>(out);
}

struct HarmonicPair { Rational sine{0}; Rational cosine{0}; Expression argument; };
struct HarmonicRead { HarmonicPair pair; std::vector<Expression> rest; };

// Classifica a diferença achatada: coeficientes Sin/Cos somados em Q exato por kind (canon
// PRESERVA termos duplicados — sin(x)+sin(x) SOMA em vez de colidir), exige o PAR genuíno
// (ambos os kinds presentes) com coeficientes NÃO-NULOS — a prova cosθ≠0-forced nomeia A≠0;
// formas degeneradas (coeficiente zero em qualquer lado) ficam FORA da dobra α e caem no fluxo
// legado IDÊNTICO ao atual (recusa nomeada; design gap_aa_ac §4.2), e termos não-sinusoidais
// vão para rest onde o cheque c=0 (literal_rhs) os julga. Argumentos estruturalmente DIFERENTES
// entre os dois termos (frequência mista / offsets distintos) ⇒ nullopt: lattice é trabalho do
// γ (sum-to-product), jamais palpite aqui.
std::optional<HarmonicRead> read_harmonic(const Expression& difference) {
  std::vector<Expression> terms;
  canon_flatten(difference, NodeType::Add, terms);
  HarmonicRead read{};
  int seen_sin = 0;
  int seen_cos = 0;
  for (const Expression& term : terms) {
    const auto piece = harmonic_term_of(term);
    if (!piece || (piece->kind != FnKind::Sin && piece->kind != FnKind::Cos)) {
      read.rest.push_back(term);
      continue;
    }
    if (seen_sin + seen_cos > 0 && piece->argument != read.pair.argument)
      return std::nullopt;   // frequência mista: fora da dobra α
    read.pair.argument = piece->argument;
    if (piece->kind == FnKind::Sin) {
      read.pair.sine = seen_sin ? canon_rat_add(read.pair.sine, piece->coefficient)
                                : piece->coefficient;
      ++seen_sin;
    } else {
      read.pair.cosine = seen_cos ? canon_rat_add(read.pair.cosine, piece->coefficient)
                                  : piece->coefficient;
      ++seen_cos;
    }
  }
  if (!seen_sin || !seen_cos) return std::nullopt;   // par genuíno exigido
  if (read.pair.sine.is_zero() || read.pair.cosine.is_zero())
    return std::nullopt;   // degenerado: recusa nomeada (prova exige A≠0; B=0 fora da dobra α)
  return std::optional<HarmonicRead>(read);
}

// Numerador do gerador: ângulo-base arctan(−B/A) + π·param − b (b nulo NÃO entra na construção —
// operandos nulos são recusados pela camada pública, regra da casa; espelho do afim folder).
Expression harmonic_numerator(const Expression& param, const HarmonicPair& pair,
                              const AffineArgument& affine) {
  const auto ratio = canon_rat_div(canon_rat_neg(pair.cosine), pair.sine);   // −B/A em Q exato
  if (!ratio) return Expression();   // inalcançável após o gate ≠0; ausência > palpite
  Expression numerator = arctan(canon_rat_expr(*ratio)) + pi() * param;
  return affine.offset.is_null() ? numerator : numerator - affine.offset;
}

std::optional<SolutionSet> trig_harmonic_zeros_folder(const Expression& difference,
                                                      const Expression& unknown) {
  const auto read = read_harmonic(difference);
  if (!read) return std::nullopt;                        // não é par harmônico concreto
  // [HARM-UN] Retry ÚNICO com sinal dobrado via expand_all — MESMA machinery já publicada em
  // trig_affine_folder ([G1]); dispara só quando a leitura crua recusa ⇒ aceitos hoje seguem o
  // caminho byte-idêntico (drift-zero por construção). O menos-unário NÃO altera a prova acima:
  // tan(θ)=−B/A e a rede (base+πk−b)/a são invariantes sob a↦−a (a≠0 estrutural); a paridade
  // sin(−t)=−sin t / cos(−t)=cos t apenas reposiciona sinais lidos — mesma rede em Q exato.
  auto affine = read_affine(read->pair.argument, unknown);
  if (!affine) affine = read_affine_folded(read->pair.argument, unknown);   // [HARM-UN] menos-unário não dobrado
  if (!affine) return std::nullopt;                      // a/b símbolo ou não-linear: SLD-07 intacto
  const auto literal = literal_rhs(read->rest);
  const auto rhs = literal ? literal->try_rational() : std::nullopt;
  if (!rhs || !rhs->is_zero()) return std::nullopt;      // c≠0 (fatia β vetada) ou rest simbólico
  // Frescor BUG-13 estendido (design §3-AA-α): A, B e offset entram no cheque de colisão.
  std::vector<Expression> data{read->rest.begin(), read->rest.end()};
  data.push_back(canon_rat_expr(read->pair.sine));
  data.push_back(canon_rat_expr(read->pair.cosine));
  if (!affine->offset.is_null()) data.push_back(affine->offset);
  const auto param = family_parameter(unknown, data);
  if (!param) return std::nullopt;                       // binder capturado: ausência honesta
  Expression generator = harmonic_numerator(*param, read->pair, *affine);
  if (generator.is_null()) return std::nullopt;
  if (!affine->coefficient.is_one()) {                   // escala por 1/a ∈ Q exato (a≠0)
    const auto inverse = canon_rat_div(Rational{1}, affine->coefficient);
    if (!inverse) return std::nullopt;
    generator = generator * canon_rat_expr(*inverse);
  }
  SolutionSet result;
  result.solutions.push_back({Replacement{unknown, generator}});
  result.conditions = Assumptions{}.with(integer(*param));
  result.status = SolveStatus::Complete;   // completude PROVADA no comentário-de-cabeçalho acima
  TRACE_STEP("solve/harmonic_zeros_family", difference, Expression(), k_harmonic_complete_note);
  return result;
}

// ==================== Sub-lote D (prep F2 §3 linha 'casos-gatilho'): família de ZEROS ==========
// com argumento simólico-linear sin/cos(a·u+b)=0 onde a,b podem ser SÍMBOLOS livres.

// Leitura linear estrutural aceitando coeficiente SIMBÓLICO: termo único q·u com q expressão
// livre de u. Expoente ≠1 (Pow), múltiplas referências a u ou símbolo dentro de q ⇒ nullopt
// (ausência honesta; forma não-reconhecida nunca vira palpite).
std::optional<Expression> symbolic_slope_of(const Expression& term, const Expression& unknown) {
  if (term == unknown) return number(1);
  if (term.type() != NodeType::Mul) return std::nullopt;
  Expression factor;
  int atom_seen = 0;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
    const Expression child = ast_arg_at(term, ast_arg_i);
    if (child == unknown) { ++atom_seen; continue; }
    factor = factor.is_null() ? child : factor * child;
  }
  if (atom_seen != 1 || factor.is_null()) return std::nullopt;
  return factor;
}

struct SymbolicLinear { Expression slope; Expression offset; };

// Lê o argumento como slope·u+offset com slope possivelmente SIMBÓLICO (o afim do sub-lote C
// exigia coeficiente em Q exato — aqui a hipótese vira condition publicada nonzero(slope)).
// Contrato da dobra: a incógnita aparece em EXATAMENTE UM termo (uma única vez, linearmente).
std::optional<SymbolicLinear> read_symbolic_linear(const Expression& argument,
                                                   const Expression& unknown) {
  std::vector<Expression> parts;
  canon_flatten(argument, NodeType::Add, parts);
  SymbolicLinear slot{};
  int slope_terms = 0;
  for (const Expression& part : parts) {
    if (!mentions(part, unknown)) {
      slot.offset = slot.offset.is_null() ? part : slot.offset + part;
      continue;
    }
    const auto slope = symbolic_slope_of(part, unknown);
    if (++slope_terms > 1 || !slope || mentions(*slope, unknown)) return std::nullopt;
    slot.slope = *slope;
  }
  return slope_terms == 1 ? std::optional<SymbolicLinear>(slot) : std::nullopt;
}

// Parâmetro inteiro da família SEM captura de binder: 'k' primeiro (convenção da casa), 'n'
// fallback quando k é a própria incógnita (golden sin(kL)=0 ⇒ k=nπ/L) ou já ocorre nos dados
// publicados. Ambos capturados ⇒ nullopt (ausência honesta; binder nunca inventado).
std::optional<Expression> fresh_parameter(const Expression& unknown,
                                          const SymbolicLinear& linear) {
  for (const char* name : {"k", "n"}) {
    const Expression candidate = symbol(name);
    if (candidate == unknown) continue;
    if (mentions(linear.slope, candidate)) continue;
    if (!linear.offset.is_null() && mentions(linear.offset, candidate)) continue;
    return candidate;
  }
  return std::nullopt;
}

// mentions_symbol (sem alvo): versão única has_free_symbol() em internal/ast_args.hpp.

bool negative_power_of(const Expression& node) {
  if (node.type() != NodeType::Pow || ast_arg_count(node) != 2) return false;
  const auto exponent = ast_arg_at(node, 1).try_rational();
  return exponent && exponent->is_negative();
}

void push_unique(std::vector<Expression>& found, const Expression& item) {
  for (const Expression& seen : found) {
    if (seen == item) return;
  }
  found.push_back(item);
}

// DEC-09=A: nenhum divisor que surge na divisão fica silencioso (precedente SOLV-002 publica
// Nonzero(lider)). Fatores multiplicativos da slope publicam seu próprio nonzero; racionais
// puros são não-nulos estruturais (Q decide) e NÃO ganham condition. O canon emite divisão
// como pow(base,negativo) (CONS-01): toda base com símbolo publica nonzero(base).
void collect_factors(const Expression& node, std::vector<Expression>& out) {
  if (node.type() == NodeType::Mul) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i)
      collect_factors(ast_arg_at(node, ast_arg_i), out);
    return;
  }
  if (node.try_rational() || negative_power_of(node)) return;   // potências negativas: abaixo
  push_unique(out, node);
}

// Travessia rasa da AST (size_ledger §8 @7c424ce — mesma diretriz do resto desta unidade).
// [R4/SC-46] Renomeado de `collect_denominators`: coleta bases de potências negativas
// com símbolo livre (não os denominadores de `algebra_detail::collect_denominators`).
void collect_negative_power_bases(const Expression& node, std::vector<Expression>& out) {
  if (negative_power_of(node) && has_free_symbol(ast_arg_at(node, 0))) {
    push_unique(out, ast_arg_at(node, 0));
    return;
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i)
    collect_negative_power_bases(ast_arg_at(node, ast_arg_i), out);
}

// Ordem DECLARADA de determinismo C1: integer(param) primeiro, depois nonzero dos fatores da
// slope, depois denominadores simbólicos da slope e por fim os do offset (ordem de travessia).
// [CANON-NONZERO] cada divisor é publicado na forma CANÔNICA dos seus zeros (b^e -> b): medido
// antes, sin(sqrt(k)*x)=0 publicava nonzero(k^(1/2)) enquanto o calculus já publicava nonzero(x).
Assumptions zeros_conditions(const Expression& param, const SymbolicLinear& linear) {
  Assumptions conditions = Assumptions{}.with(integer(param));
  std::vector<Expression> divisors;
  collect_factors(linear.slope, divisors);
  collect_negative_power_bases(linear.slope, divisors);
  if (!linear.offset.is_null()) collect_negative_power_bases(linear.offset, divisors);
  for (const Expression& divisor : divisors)
    conditions = conditions.with(detail::nonzero_canonical(divisor));
  return conditions;
}

// Gerador da rede de zeros (período π nos zeros): ângulo-base (cos ⇒ π/2; sin ⇒ 0) + π·param − b.
Expression zeros_numerator(FnKind kind, const Expression& param, const SymbolicLinear& linear) {
  Expression numerator =
      kind == FnKind::Cos ? pi() / number(2) + pi() * param : pi() * param;
  return linear.offset.is_null() ? numerator : numerator - linear.offset;
}

// COMPLETUDE PUBLICADA (mesmo rigor exigido das dobras B/C): para c=0 NÃO há checagem |c|≤1 —
// 0 está SEMPRE no alcance das dobras acotadas; a completude da rede {base+π·k/a} para os zeros
// de sin/cos é prova ESTRUTURAL análoga à sobrejetividade de tan aceita no ciclo C (todo zero
// de sin/cos é da forma base+π·m com m∈ℤ — caracterização padrão dos zeros). A divisão por a é
// válida sob nonzero(a) PUBLICADO como condition, cobrindo o caso degenerado a=0 (contrato
// F1-2/DEC-09=A: Complete ⇔ condição publicada cobre o degenerado). Sem lookup de forma
// famosa (anti-SOLV-003): tudo sai da machinery genérica de split+leitura linear.
constexpr const char* k_zeros_complete_note =
    "F2-D familia de ceros: c=0 dispensa bound |c|<=1 (0 sempre em alcance); rede de zeros "
    "base+pi*k completa para sin/cos (analogia estrutural da sobrejetividade de tan, ciclo C); "
    "divisao valida sob nonzero publicado => degenerado coberto (DEC-09=A)";

std::optional<SolutionSet> trig_zeros_folder(const Expression& difference,
                                             const Expression& unknown, FnKind kind) {
  std::vector<Expression> rest;
  Expression argument;
  Rational coefficient{1};   // ceros: c·fn(u)=0 ⟺ fn(u)=0 (c≠0 garantido pelo split)
  if (!split_trig_difference(difference, kind, unknown, true, rest, argument, coefficient))
    return std::nullopt;
  // Escopo D é só ceros: o ADD canônico PRESERVA o termo 0 (CONS-01), então a checagem é
  // "rhs literal vale zero em Q exato" (não rest.empty()); c≠0 ou não-decidido ⇒ recusa.
  const auto literal = literal_rhs(rest);
  const auto rhs = literal ? literal->try_rational() : std::nullopt;
  if (!rhs || !rhs->is_zero()) return std::nullopt;   // c≠0 ou não-decidido em Q: recusa
  const auto linear = read_symbolic_linear(argument, unknown);
  if (!linear) return std::nullopt;
  const auto param = fresh_parameter(unknown, *linear);
  if (!param) return std::nullopt;   // binder capturado: ausência honesta, jamais fabricar
  SolutionSet result;
  result.solutions.push_back(
      {Replacement{unknown, zeros_numerator(kind, *param, *linear) / linear->slope}});
  result.conditions = zeros_conditions(*param, *linear);
  result.status = SolveStatus::Complete;   // completude publicada no comentário acima + trace
  TRACE_STEP("solve/zeros_family", difference, Expression(), k_zeros_complete_note);
  return result;
}

}  // namespace

// Boundary SLD-07 (ausência nomeada pinada em tests sld07_trig_composition_absence_pinned):
// argumento NÃO-linear (ex.: tan((x−a)²+b), mesmo com literais) permanece FORA das dobras —
// publicar geradores exige rede k-radicals com provas de ramo/polo (design B2, decisão de
// dono escalada). O NotSupported honesto que sobra é o desfecho CONTRATO desta unidade,
// nunca uma lacuna a fechar silenciosamente.
std::optional<SolutionSet> trig_family_solution(const Expression& difference,
                                               const Expression& unknown) {
  // Ordem canônica do despacho: dobras mono-termo (argumento NUA) primeiro — são o caso mais
  // específico — depois o argumento afim (que também casa a=1,b=0, mas sempre perde p/ o mono)
  // e por último as famílias de ZEROS simólico-lineares (sub-lote D: só atingidas quando o
  // afim concreto recusa, pois a/b simbólicos exigem nonzero publicado).
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Sin, false, family_stage(FnKind::Sin))) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Cos, false, family_stage(FnKind::Cos))) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Tan, false, family_stage(FnKind::Tan))) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Sin, true, "solve/affine_family")) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Cos, true, "solve/affine_family")) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Tan, true, "solve/affine_family")) return solved;   // GAP-AB/SHC-054
  // Fold harmônico de ZEROS (DEC-47 GAP-AA-α): formas DISJUNTAS das dobras acima e das de zeros
  // abaixo — split_trig_difference exige UM único nó Fn por diferença, enquanto o par harmônico
  // exige DOIS kinds (sin E cos) sobre um argumento comum; a ordem é irrelevante matematicamente,
  // mantida após o afim por legibilidade (caso mais específico antes dos famílias simbólicos).
  if (const auto solved = trig_harmonic_zeros_folder(difference, unknown)) return solved;
  if (const auto solved = trig_zeros_folder(difference, unknown, FnKind::Sin)) return solved;
  return trig_zeros_folder(difference, unknown, FnKind::Cos);
}

}  // namespace solver_detail
}  // namespace symmath