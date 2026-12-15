// trig_solve.cpp — F2 sub-lotes B+C+D (docs/solver_engine_prep_f2.md §3 linhas 1–8): famílias
// trig n∈ℤ sob domínio Real (gate feito no chamador): mono-termo sin/cos/tan(x)=c, argumento
// afim sin/cos/tan(a·x+b)=c com a,b concretos E famílias de ZEROS c=0 com argumento simólico-
// linear (sub-lote D, linha 'casos-gatilho'). Zero double no caminho simbólico: todo decisore é
// aritmética Rational exata via canon_rat_*. Determinismo C1: gerador principal primeiro
// (ramo principal do inverso), companheiro/de-escala depois; ordem canônica fixada nos pin de
// forma dos testes. Stack (diretriz size_ledger §8 @7c424ce, citada conforme prep F2 §4): a
// única recursão é a travessia da AST e a leitura do argumento afim (profundidade = árvore, sem
// acumulação por nível do solver); nenhuma função recursora além disso — o teto defensivo
// global CORE-DEPTH (eb3c0cc) já cobre as famílias trig.
#include "solver/trig_solve.hpp"

#include <vector>

#include "internal/poly_canon.hpp"   // canon_flatten/canon_rat_* — mesma base do matcher DEC-04=B
#include "internal/trace.hpp"
#include "symmath/algebra/simplify.hpp"   // dobra de sinal exata da forma simbólica de c
#include "symmath/core/constants.hpp"     // pi() opaco + is_constant_named (folhas permitidas em b)

namespace symmath {
namespace solver_detail {
namespace {

// Travessia rasa da AST (size_ledger §8 @7c424ce): sem pilha acumulada por frames de solve.
bool references_unknown(const Expression& node, const Expression& unknown) {
  if (node == unknown) return true;
  for (const Expression& child : node.args())
    if (references_unknown(child, unknown)) return true;
  return false;
}

// Divide a diferença normalizada em f(arg) + termos restantes livres de x. linear_argument
// falso exige arg == INCÓGNITA NUA (dobra mono-termo do sub-lote B); verdadeiro registra o
// argumento para o leitor afim do sub-lote C. False fora da dobra: o chamador cai no fluxo
// DEC-04=B intacto (ausência honesta > palpite).
bool split_trig_difference(const Expression& difference, FnKind kind,
                           const Expression& unknown, bool linear_argument,
                           std::vector<Expression>& rest, Expression& argument) {
  std::vector<Expression> terms;
  canon_flatten(difference, NodeType::Add, terms);
  bool fn_seen = false;
  for (const Expression& term : terms) {
    const bool shape = term.type() == NodeType::Fn && term.fn_kind() == kind &&
                       term.args().size() == 1;
    if (!fn_seen && shape && (linear_argument || term.args()[0] == unknown)) {
      fn_seen = true;
      argument = term.args()[0];
      continue;
    }
    if (references_unknown(term, unknown)) return false;   // forma não-reconhecida
    rest.push_back(term);
  }
  return fn_seen;
}

// |c| ≤ 1 como PROVA estrutural: só nó Rational concreto decide (Q exato, sem double).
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
  for (const Expression& child : term.args()) {
    const auto piece = child.try_rational();
    if (!piece) return std::nullopt;
    factor = canon_rat_mul(factor, *piece);
    any_child = true;
  }
  if (!any_child) return std::nullopt;
  return factor;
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
      if (!item.is_null() && references_unknown(item, candidate)) { clash = true; break; }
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
// Potências CONCRETAS valem também: o canônico emite divisão como pow(q,-1) (CONS-01),
// ex.: −π/3 = mul(-1, mul(pi, pow(3,-1))). Símbolos/Numeric/etc ⇒ recusa: DEC-09=A exige
// hipótese EXPLÍCITA para coeficientes/divisores simbólicos — afim-símbólico fica pro
// sub-lote D (ausência honesta).
bool constant_leaf_allowed(const Expression& node) {
  if (node.type() == NodeType::Rational || is_constant_named(node, "pi")) return true;
  if (node.type() == NodeType::Pow && node.args().size() == 2 &&
      (node.args()[0].type() == NodeType::Rational || is_constant_named(node.args()[0], "pi")))
    return true;   // pow(concreto, expoente): valor fixo, sem símbolo na base
  if (node.type() == NodeType::Add || node.type() == NodeType::Mul)
    for (const Expression& child : node.args())
      if (!constant_leaf_allowed(child)) return false;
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
  for (const Expression& child : term.args()) {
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
    if (!references_unknown(part, unknown)) {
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

// Ângulos-base por família (determinismo C1 declarado): sin → arcsin(c) primeiro e
// π−arcsin(c) depois (par simétrico do sub-lote B); cos → arccos(c) e −arccos(c), união
// equivalente ao par único com shift 2π; tan → gerador ÚNICO arctan(c) com período π
// (pegadinha pinada: NUNCA confundir com 2π). Polos implícitos de tan (prep §3 linha 6):
// arctan(c)∈(−π/2,π/2) aberto jamais toca polo π/2+πm e transladar por π preserva a
// distância ≢ π/2 (mod π) — a exclusão vem de graça, sem condition nonzero(cos) extra.
std::vector<Expression> base_angles(FnKind kind, const Expression& value,
                                    const Expression& shift) {
  if (kind == FnKind::Sin) {
    const Expression arc = arcsin(value);
    return {arc + shift, pi() - arc + shift};
  }
  if (kind == FnKind::Cos) {
    const Expression arc = arccos(value);
    return {arc + shift, -arc + shift};
  }
  return {arctan(value) + shift};
}

std::vector<std::vector<Replacement>> replacements_for(const Expression& unknown, FnKind kind,
                                                       const Expression& value,
                                                       const Expression& shift) {
  std::vector<std::vector<Replacement>> generators;
  for (const Expression& angle : base_angles(kind, value, shift))
    generators.push_back({Replacement{unknown, angle}});
  return generators;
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

// Dobra MONO-TERMO (sub-lotes B/C): argumento = incógnita NUA; período 2π em sin/cos e π em
// tan (período pinado — pegadinha da tabela prep §3 linha 6).
std::optional<SolutionSet> trig_mono_folder(const Expression& difference,
                                            const Expression& unknown, FnKind kind) {
  std::vector<Expression> rest;
  Expression argument;
  if (!split_trig_difference(difference, kind, unknown, false, rest, argument))
    return std::nullopt;
  const auto literal = literal_rhs(rest);
  if (kind != FnKind::Tan)   // tan é sobrejetiva em ℝ: não há caso |c|>1
    if (const auto empty = proved_out_of_range(literal, difference, family_stage(kind)))
      return empty;
  const Expression value = literal ? *literal : symbolic_rhs(rest);
  // BUG-13: parâmetro FRESCO — sem captura da incógnita nem de símbolos dos dados publicados.
  const auto param = family_parameter(unknown, published_data(rest, value, Expression()));
  if (!param) return std::nullopt;   // ambos capturados: ausência honesta, jamais fabricar
  const Expression shift = kind == FnKind::Tan ? pi() * *param : number(2) * pi() * *param;
  return gated_family(difference, value, *param,
                      replacements_for(unknown, kind, value, shift), family_stage(kind),
                      k_complete_note, k_branch_note);
}

// Dobra ARGUMENTO AFIM (sub-lote C, prep §3 linha 7): sin/cos/tan(a·x+b)=c com a∈Q\{0} e b
// concreto. Escala de período publicada pelo denominador em Q exato: x=(ângulo−b)/a, com
// 1/a via canon_rat_div/canon_rat_expr (ex.: sin(2x−π/3)=0 ⇒ rede π/6+πk/2). GAP-AB/SHC-054:
// tan entra por esta MESMA machinery; só o período muda (π, não 2π) e a refutação |c|>1 é
// podada — espelho exato do gate do mono (tan sobrejetiva em ℝ, sem caso vazio por range).
std::optional<SolutionSet> trig_affine_folder(const Expression& difference,
                                              const Expression& unknown, FnKind kind) {
  std::vector<Expression> rest;
  Expression argument;
  if (!split_trig_difference(difference, kind, unknown, true, rest, argument))
    return std::nullopt;
  const auto affine = read_affine(argument, unknown);   // a/b símbolo ⇒ sub-lote D
  if (!affine) return std::nullopt;
  const auto inverse = canon_rat_div(Rational{1}, affine->coefficient);   // a≠0 estrutural
  if (!inverse) return std::nullopt;
  const auto literal = literal_rhs(rest);
  if (kind != FnKind::Tan)   // tan sobrejetivo em ℝ: sem refutação por range (gate do mono)
    if (const auto empty = proved_out_of_range(literal, difference, "solve/affine_family"))
      return empty;
  const Expression value = literal ? *literal : symbolic_rhs(rest);
  // BUG-13: mesma guarda de frescor do mono — offset concreta entra no cheque de colisão.
  const auto param = family_parameter(unknown, published_data(rest, value, affine->offset));
  if (!param) return std::nullopt;   // ambos capturados: ausência honesta
  const Expression scale = canon_rat_expr(*inverse);
  // Período é da FAMÍLIA, não da dobra: π para tan (período pinado prep §3 linha 6),
  // 2π para sin/cos — mesma escolha declarada no mono (trig_mono_folder).
  const Expression angle_shift =
      kind == FnKind::Tan ? pi() * *param : number(2) * pi() * *param;
  std::vector<std::vector<Replacement>> generators;
  for (const Expression& angle : base_angles(kind, value, angle_shift)) {
    // b ausente (offset nulo) NÃO entra na construção — push_operand rejeita operando nulo
    // (regra da casa); sem b o ramo é apenas a escala do ângulo-base.
    const Expression shifted = affine->offset.is_null() ? angle : angle - affine->offset;
    generators.push_back({Replacement{unknown, shifted * scale}});
  }
  return gated_family(difference, value, *param, std::move(generators), "solve/affine_family",
                      k_complete_note, k_branch_note);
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
  for (const Expression& child : term.args()) {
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
    if (!references_unknown(part, unknown)) {
      slot.offset = slot.offset.is_null() ? part : slot.offset + part;
      continue;
    }
    const auto slope = symbolic_slope_of(part, unknown);
    if (++slope_terms > 1 || !slope || references_unknown(*slope, unknown)) return std::nullopt;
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
    if (references_unknown(linear.slope, candidate)) continue;
    if (!linear.offset.is_null() && references_unknown(linear.offset, candidate)) continue;
    return candidate;
  }
  return std::nullopt;
}

bool mentions_symbol(const Expression& node) {
  if (node.type() == NodeType::Symbol) return true;
  for (const Expression& child : node.args())
    if (mentions_symbol(child)) return true;
  return false;
}

bool negative_power_of(const Expression& node) {
  if (node.type() != NodeType::Pow || node.args().size() != 2) return false;
  const auto exponent = node.args()[1].try_rational();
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
    for (const Expression& child : node.args()) collect_factors(child, out);
    return;
  }
  if (node.try_rational() || negative_power_of(node)) return;   // potências negativas: abaixo
  push_unique(out, node);
}

// Travessia rasa da AST (size_ledger §8 @7c424ce — mesma diretriz do resto desta unidade).
void collect_denominators(const Expression& node, std::vector<Expression>& out) {
  if (negative_power_of(node) && mentions_symbol(node.args()[0])) {
    push_unique(out, node.args()[0]);
    return;
  }
  for (const Expression& child : node.args()) collect_denominators(child, out);
}

// Ordem DECLARADA de determinismo C1: integer(param) primeiro, depois nonzero dos fatores da
// slope, depois denominadores simbólicos da slope e por fim os do offset (ordem de travessia).
Assumptions zeros_conditions(const Expression& param, const SymbolicLinear& linear) {
  Assumptions conditions = Assumptions{}.with(integer(param));
  std::vector<Expression> divisors;
  collect_factors(linear.slope, divisors);
  collect_denominators(linear.slope, divisors);
  if (!linear.offset.is_null()) collect_denominators(linear.offset, divisors);
  for (const Expression& divisor : divisors) conditions = conditions.with(nonzero(divisor));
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
  if (!split_trig_difference(difference, kind, unknown, true, rest, argument)) return std::nullopt;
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
  if (const auto solved = trig_mono_folder(difference, unknown, FnKind::Sin)) return solved;
  if (const auto solved = trig_mono_folder(difference, unknown, FnKind::Cos)) return solved;
  if (const auto solved = trig_mono_folder(difference, unknown, FnKind::Tan)) return solved;
  if (const auto solved = trig_affine_folder(difference, unknown, FnKind::Sin)) return solved;
  if (const auto solved = trig_affine_folder(difference, unknown, FnKind::Cos)) return solved;
  if (const auto solved = trig_affine_folder(difference, unknown, FnKind::Tan)) return solved;   // GAP-AB/SHC-054
  if (const auto solved = trig_zeros_folder(difference, unknown, FnKind::Sin)) return solved;
  return trig_zeros_folder(difference, unknown, FnKind::Cos);
}

}  // namespace solver_detail
}  // namespace symmath