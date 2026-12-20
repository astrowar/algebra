// trig_identities.cpp — implementação do motor de identidades (ver .hpp para o contrato).
// Estrutura: (1) regras por nó; (2) driver bottom-up; (3) normalização racional exata;
// (4) candidata menor para simplify. Toda aritmética usa Rational exato via poly_canon.
#include "internal/ast_args.hpp"
#include "internal/trig_identities.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/node_build.hpp"  // rebuild_node: cópia fiel + depth-guard (antes: replace_children local)
#include "internal/literal.hpp"  // predicados literais: dona unica
#include "internal/notable_angles.hpp"

#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"

#include <algorithm>
#include <climits>
#include <string>
#include <utility>
#include <vector>
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

bool is_number(const Expression& expr, long long value) {
  return internal::is_literal(expr, value);
}

Expression negated(const Expression& expr) { return mul({number(-1), expr}); }

// Substitui os filhos preservando TODO o payload do nó (fn_identity incluído): rebuild()
// reconstruiria só o cabeçalho e corromperia Fn definidas pelo usuário. rebuild_node faz a
// cópia fiel do Node e troca os operandos via push_operand (null-check + teto de profundidade).
Expression replace_children(const Expression& expr, const std::vector<Expression>& children) {
  return Expression(rebuild_node(expr, children, "trig_identities replace_children"));
}

bool covered_kind(FnKind kind) {
  // [CAT-C] conjunto identities via CATÁLOGO (TRA-10): kIdentitySurface = os MESMOS kinds do
  // switch antigo (trig6 + 3 arcos + Exp + Log) — mesma pertinência ⇒ mesmo casamento.
  return internal::fn_in_family(kind, internal::kIdentitySurface);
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

// --- regras incondicionais -----------------------------------------------------

// Valores especiais EXATOS e incondicionais em ARGUMENTO NUMÉRICO. Os múltiplos racionais de π
// (π/2, π, π/4…) vivem em pi_special_value_rule mais abaixo (TRG-03): ali o átomo pi() é
// reconhecido estruturalmente, sem valor numérico no nó.
std::optional<Expression> special_value_rule(const Expression& node) {
  const auto args = node.args();
  // [CAT-C] valores notáveis VIA CATÁLOGO (TRA-11 ≡ TRA-43 fundidos em fn_catalog): o dado
  // (Zero/One em 0, log_at_one) tem UM dono; a lógica de matching permanece aqui uma só vez.
  const auto* spec = internal::fn_spec(node.fn_kind());
  if (args.size() != 1 || !spec) return std::nullopt;
  if (spec->at_zero != internal::NotableAtZero::Absent)
    return is_number(args[0], 0)
               ? std::optional<Expression>(number(spec->at_zero == internal::NotableAtZero::Zero ? 0 : 1))
               : std::nullopt;
  if (node.fn_kind() == FnKind::Log) {
    if (spec->log_at_one && is_number(args[0], 1)) return number(0);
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
      if (literal) factor = canon_rat_mul(factor, *literal);
      else if (is_constant_named(piece, "pi")) saw_pi = true;
      else return std::nullopt;   // símbolo livre ou outra folha: fora do domínio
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

// tan(arctan x) = x vale em todo R (arctan tem imagem em (−π/2, π/2)); a composição inversa
// função∘inversa NÃO é segura (ramos) e fica de fora propositalmente.
std::optional<Expression> inverse_rule(const Expression& node) {
  if (node.fn_kind() != FnKind::Tan) return std::nullopt;
  const auto args = node.args();
  if (args.size() != 1 || args[0].type() != NodeType::Fn) return std::nullopt;
  if (args[0].fn_kind() != FnKind::ArcTan || args[0].args().size() != 1) return std::nullopt;
  return args[0].args()[0];
}

// Definições exponenciais (válidas universalmente): habilitam prova algébrica pura de
// cosh²−sinh²=1, tanh=sinh/cosh etc., sem relação especial nenhuma.
std::optional<Expression> hyperbolic_exp_rule(const Expression& node) {
  const FnKind kind = node.fn_kind();
  const auto args = node.args();
  if (args.size() != 1) return std::nullopt;
  if (kind != FnKind::Sinh && kind != FnKind::Cosh && kind != FnKind::Tanh) return std::nullopt;
  const Expression pos = make_fn(FnKind::Exp, {args[0]});
  const Expression back = make_fn(FnKind::Exp, {negated(args[0])});
  const Expression difference = add({pos, negated(back)});   // e^t − e^(−t)
  const Expression sum = add({pos, back});                   // e^t + e^(−t)
  if (kind == FnKind::Sinh) return mul({rational(1, 2), difference});
  if (kind == FnKind::Cosh) return mul({rational(1, 2), sum});
  return mul({difference, pow(sum, number(-1))});
}

// Piragórica: cos²t → 1 − sin²t ; cosh²t → 1 + sinh²t (ambas valem para TODO argumento t;
// direção determinística consistente nos dois lados de qualquer comparação; só expoente
// LITERAL 2 sobre base Fn simples — sem isso a ausência é honesta).
// [DEC-06=B] Extensão a formas COM RECÍPROCO (açúcar estrutural, sem enum novo):
//   tanh²t = sinh²t/cosh²t = (cosh²t − 1)/cosh²t = 1 − cosh(t)^{−2}
// derivada da identidade hiperbólica já presente (cosh²−sinh²=1) dividida por cosh²; vale em
// todo R (cosh nunca anula). O recíproco vive como Pow — matching por kind NÃO distingue
// sec/csc/sech/csch (gap aceito por decisão do usuário; ver core/expression.hpp).
// [R2-TRG-1] Single parameterized core: the three rules differ only in (source kind, partner
// kind, exponent, sign of the partner term). A coefficient/sign table replaces the three
// near-identical blocks without changing any constructed node: exponent −2 keeps the explicit
// multiplication by −1 through negated(), and Cosh keeps add() without a +1 factor —
// byte-identical output shapes (pins unchanged).
namespace {
struct PythagoreanRow {
  FnKind source;
  FnKind partner;
  long long exponent;
  int sign;   // <0: partner term enters negated; >0: enters directly
};
constexpr PythagoreanRow k_pythagorean_table[] = {
    {FnKind::Cos, FnKind::Sin, 2, -1},     // cos^2 t -> 1 - sin^2 t
    {FnKind::Cosh, FnKind::Sinh, 2, +1},   // cosh^2 t -> 1 + sinh^2 t
    {FnKind::Tanh, FnKind::Cosh, -2, -1},  // tanh^2 t -> 1 - cosh(t)^(-2)
};
}  // namespace

std::optional<Expression> pythagorean_rule(const Expression& node) {
  if (node.type() != NodeType::Pow) return std::nullopt;
  const auto args = node.args();
  if (args.size() != 2 || args[0].type() != NodeType::Fn || args[0].args().size() != 1)
    return std::nullopt;
  if (!is_number(args[1], 2)) return std::nullopt;
  const Expression angle = args[0].args()[0];
  const auto kind = args[0].fn_kind();
  for (const PythagoreanRow& row : k_pythagorean_table) {
    if (row.source != kind) continue;
    const Expression partner = pow(make_fn(row.partner, {angle}), number(row.exponent));
    return add({number(1), row.sign < 0 ? negated(partner) : partner});
  }
  return std::nullopt;
}

// tan(x) = sin(x)/cos(x) (igual onde ambos são definidos; pólos de cos excluem os dois lados).
std::optional<Expression> tangent_quotient_rule(const Expression& node) {
  if (node.fn_kind() != FnKind::Tan || ast_arg_count(node) != 1) return std::nullopt;
  const Expression angle = ast_arg_at(node, 0);
  return mul({make_fn(FnKind::Sin, {angle}),
              pow(make_fn(FnKind::Cos, {angle}), number(-1))});
}

// Candidata-colapso (definição adiante, mesma unidade): usada como segunda tentativa de
// prova estrutural quando a álgebra racional direta não fecha (ex.: cosh²−sinh²=1).
std::optional<Expression> candidate_impl(const Expression& expr, CanonBudget& budget);

// --- regras sob hypotheses ------------------------------------------------------

// −1 < x < 1 declarado via Greater/Less explícitos (não há desigualdade não-estrita na API;
// o subintervalo aberto é sound; endpoints ficam como gap documentado).
bool bounded_by(const Expression& x, const Expression& lo, const Expression& hi,
                const Assumptions& assumptions) {
  bool lower = false;
  bool upper = false;
  for (const Assumption& item : assumptions.items()) {
    if (item.kind == PredicateKind::Greater && expr_equal(item.lhs, x) &&
        expr_equal(item.rhs, lo)) lower = true;
    if (item.kind == PredicateKind::Less && expr_equal(item.lhs, x) &&
        expr_equal(item.rhs, hi)) upper = true;
  }
  return lower && upper;
}

bool bound_between(const Expression& x, const Assumptions& assumptions) {
  return bounded_by(x, number(-1), number(1), assumptions);
}

// log(a^r) = r·log a exige positive(a); senão {multiplicador, base} ausente.
std::optional<std::pair<Rational, Expression>> log_factor(const Expression& factor,
                                                          const Assumptions& assumptions) {
  // Racional literal positivo é POSITIVO por aritmética exata — não exige hypothesis.
  if (const auto literal = factor.try_rational()) {
    if (literal->sign() > 0) return std::make_pair(Rational(1), factor);
    return std::nullopt;
  }
  if (factor.type() == NodeType::Pow) {
    const auto args = factor.args();
    if (args.size() == 2 && args[1].try_rational() && assumptions.has_positive(args[0]))
      return std::make_pair(args[1].rational_value(), args[0]);
    return std::nullopt;
  }
  if (!assumptions.has_positive(factor)) return std::nullopt;
  return std::make_pair(Rational(1), factor);
}

// log(a*b…) = Σ log(fator) (n-ário) e log(a^r) = r·log a: exige positive nas bases; um único
// fator sem domínio corta a decomposição inteira (ausência honesta, forma preservada).
std::optional<Expression> log_decomposition(const Expression& argument,
                                            const Assumptions& assumptions,
                                            CanonBudget& budget) {
  const bool power_argument = argument.type() == NodeType::Pow;   // log(a^r): caso unitário
  std::vector<Expression> factors;
  if (power_argument || argument.type() == NodeType::Mul) canon_flatten(argument, NodeType::Mul, factors);
  else factors.push_back(argument);
  std::vector<Expression> terms;
  for (const Expression& factor : factors) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    const auto part = log_factor(factor, assumptions);
    if (!part) return std::nullopt;
    const Expression term = make_fn(FnKind::Log, {part->second});
    terms.push_back(part->first.is_one() ? term : mul({canon_rat_expr(part->first), term}));
  }
  if (!power_argument && terms.size() < 2) return std::nullopt;   // nada a decompor
  return terms.size() == 1 ? terms[0] : make_add(terms);
}

// [DEC-04=B] Composições função∘inversa no RAMO PRINCIPAL: só provadas quando hypotheses
// Greater/Less delimitam o intervalo principal ABERTO (endpoints fora: arccos vale em [0,π],
// mas a API não tem desigualdade não-estrita — gap documentado). π entra como átomo opaco:
// matching estrutural contra os MESMES terminais canônicos que o usuário constrói com pi().
Expression pi_half() { return mul({rational(1, 2), pi()}); }

// [R2-TRG-2] Single parameterized core: the three inverse compositions differ only in the
// matching inner kind and in which open interval delimits the principal branch. The table
// replaces the three near-identical switch arms; matching order and bounds are unchanged.
namespace {
struct InverseCompositionRow {
  FnKind outer;
  FnKind inner;
  bool half_pi_interval;   // true: (-pi/2, pi/2); false: (0, pi)
};
constexpr InverseCompositionRow k_inverse_composition_table[] = {
    {FnKind::ArcSin, FnKind::Sin, true},    // arcsin(sin x)=x under -pi/2<x<pi/2 (TRG-02)
    {FnKind::ArcCos, FnKind::Cos, false},   // arccos(cos x)=x under 0<x<pi [repin SHC-086/DEC-58]
    {FnKind::ArcTan, FnKind::Tan, true},    // arctan(tan x)=x under -pi/2<x<pi/2 (poles excluded)
};
}  // namespace

std::optional<Expression> inverse_composition_rule(const Expression& node,
                                                   const Assumptions& assumptions) {
  const auto args = node.args();
  if (args.size() != 1 || args[0].type() != NodeType::Fn || args[0].args().size() != 1)
    return std::nullopt;
  const Expression angle = args[0].args()[0];
  const Expression half_pi = pi_half();
  for (const InverseCompositionRow& row : k_inverse_composition_table) {
    if (row.outer != node.fn_kind()) continue;
    if (args[0].fn_kind() == row.inner &&
        bounded_by(angle, row.half_pi_interval ? negated(half_pi) : number(0),
                   row.half_pi_interval ? half_pi : pi(), assumptions))
      return angle;
    break;
  }
  return std::nullopt;
}

std::optional<Expression> conditional_rule(const Expression& node, const Assumptions& assumptions) {
  const auto args = node.args();
  if (args.empty()) return std::nullopt;
  switch (node.fn_kind()) {
    case FnKind::Log:
      if (args.size() == 1 && args[0].type() == NodeType::Fn &&
          args[0].fn_kind() == FnKind::Exp && args[0].args().size() == 1 &&
          assumptions.has_real(args[0].args()[0]))
        return args[0].args()[0];                          // log(exp x) = x, x real
      return std::nullopt;
    case FnKind::Exp:
      if (args.size() == 1 && args[0].type() == NodeType::Fn &&
          args[0].fn_kind() == FnKind::Log && args[0].args().size() == 1 &&
          assumptions.has_positive(args[0].args()[0]))
        return args[0].args()[0];                          // exp(log x) = x, x > 0
      return std::nullopt;
    case FnKind::Sin:
    case FnKind::Cos: {
      // [R2-TRG-3] Merged duplicate arms: sin(arcsin x)=x and cos(arccos x)=x share the exact
      // same shape, differing only in the matched inverse kind; the bound predicate is identical.
      const FnKind inner = node.fn_kind() == FnKind::Sin ? FnKind::ArcSin : FnKind::ArcCos;
      if (args.size() == 1 && args[0].fn_kind() == inner && args[0].args().size() == 1 &&
          bound_between(args[0].args()[0], assumptions))
        return args[0].args()[0];
      return std::nullopt;
    }
    default:
      return inverse_composition_rule(node, assumptions);   // DEC-04=B: ramos principais
  }
}

// =====================================================================
// (3) Normalização racional exata: l ≡ r ⟺ num_l·den_r − num_r·den_l ≡ 0.
// Um MONÔMIO é vetor ordenado de pares (chave-átomo, expoente inteiro ≠ 0); expoentes
// negativos vivem só dentro da prova (multiplicação cruzada em Qátomos). Chaves são
// injetivas DENTRO desta unidade; Numeric/Extended/Lambda/... ficam fora do domínio.
// =====================================================================

// A MÁQUINA POLINOMIAL é a de poly_canon (MonoKey/CanonPoly + canon_poly_add/sub/mul): esta
// unidade só acrescenta o esquema de CHAVES próprio (átomos opacos com ordem preservada).
using MonoZ = MonoKey;
using PolyZ = CanonPoly;

PolyZ poly_one() { return PolyZ{{MonoKey{}, Rational(1)}}; }

PolyZ poly_scale(const PolyZ& poly, const Rational& factor) {
  PolyZ scaled;
  for (const auto& entry : poly) {
    const Rational value = canon_rat_mul(entry.second, factor);
    if (!value.is_zero()) scaled.emplace(entry.first, value);
  }
  return scaled;
}

// Fração canônica: denominador NUNCA vazio (invariante: sempre um PolyZ válido).
// [CONS-01] Aritmética num/den delegada ao DONO ÚNICO (internal/poly_canon:
// CanonRatForm + canon_rat_form_*), via conversão trivial de campos. O que NÃO migra
// por decisão registrada: o ESQUEMA DE CHAVES — preserva a ORDEM dos operandos sob
// política EQ-23 própria (folha S:text sem @origin, literais Q:n/d) e fundir os domínios
// mudaria QUAL expressões casam na prova (semântica observável). rat_of/pow_rule e o
// atom_key_of permanecem aqui; ratz_mul/ratz_add são apenas a casca sobre o dono.
struct RatZ {
  PolyZ numerator{};
  PolyZ denominator{poly_one()};
};

std::optional<RatZ> rat_of(const Expression& expr, CanonBudget& budget);

CanonRatForm to_form(const RatZ& form) { return CanonRatForm{form.numerator, form.denominator}; }
RatZ from_form(const CanonRatForm& form) { return RatZ{form.num, form.den}; }

std::optional<RatZ> ratz_mul(const RatZ& left, const RatZ& right, CanonBudget& budget) {
  const auto product = canon_rat_form_product(to_form(left), to_form(right), budget);
  return product ? std::optional<RatZ>(from_form(*product)) : std::nullopt;
}

std::optional<RatZ> ratz_add(const RatZ& left, const RatZ& right, CanonBudget& budget) {
  // L + R = L - (-R): canon_rat_form_difference faz os mesmos 3 canon_poly_mul
  // (mesmo consumo de budget) e a mesma soma cruzada com sinal trocado.
  CanonRatForm negated_right{canon_poly_sub(PolyZ{}, to_form(right).num), to_form(right).den};
  const auto sum = canon_rat_form_difference(to_form(left), negated_right, budget);
  return sum ? std::optional<RatZ>(from_form(*sum)) : std::nullopt;
}

std::optional<std::string> atom_key_of(const Expression& expr, CanonBudget& budget);

// Chave-átomo injetiva: prefixo discrimina espécie; Fn carrega kind + identidade de usuário
// + chaves recursivas dos argumentos. A ORDEM dos operandos é preservada (não ordenada):
// a aplicação de função é OPACA no núcleo — f(x+y) e f(y+x) permanecem distintos (EQ-23);
// comutatividade só entra onde uma IDENTIDADE a usa legitimamente (fusão de expoentes).
std::optional<std::string> composite_atom_key(const Expression& expr, CanonBudget& budget) {
  if (expr.type() != NodeType::Add && expr.type() != NodeType::Mul) return std::nullopt;
  std::vector<std::string> parts;
  for (const Expression& arg : expr.args()) {
    const auto part = atom_key_of(arg, budget);
    if (!part) return std::nullopt;
    parts.push_back(*part);
  }
  std::string key = expr.type() == NodeType::Add ? "A:" : "M:";
  for (const auto& part : parts) key += "|" + part;
  return key;
}

std::optional<std::string> fn_atom_key(const Expression& expr, CanonBudget& budget) {
  if (expr.type() != NodeType::Fn) return std::nullopt;
  std::string key = "F" + std::to_string(static_cast<int>(expr.fn_kind()));
  key += ":" + std::string(expr.node()->fn_payload.identity.text());
  for (const Expression& arg : expr.args()) {
    const auto part = atom_key_of(arg, budget);
    if (!part) return std::nullopt;
    key += "|" + *part;
  }
  return key;
}

std::optional<std::string> leaf_atom_key(const Expression& expr, CanonBudget& budget) {
  switch (expr.type()) {
    case NodeType::Rational: {   // literais dentro de argumentos compostos (ex.: e^(−x))
      const auto value = expr.rational_value();
      if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
        return std::nullopt;
      return "Q:" + std::to_string(value.numerator().to_long_long()) + "/" +
             std::to_string(value.denominator().to_long_long());
    }
    case NodeType::Symbol:
      return std::string("S:") + std::string(expr.symbol_identity().text());
    case NodeType::Constant:
      return std::string("K:") + std::string(expr.symbol_identity().text());
    default:
      return fn_atom_key(expr, budget);
  }
}

std::optional<std::string> pow_atom_key(const Expression& expr, CanonBudget& budget) {
  if (expr.type() != NodeType::Pow) return std::nullopt;
  const auto args = expr.args();
  if (args.size() != 2) return std::nullopt;
  const auto base = atom_key_of(args[0], budget);
  const auto exponent = atom_key_of(args[1], budget);
  if (!base || !exponent) return std::nullopt;
  return "P:" + *base + "^" + *exponent;
}

std::optional<std::string> atom_key_of(const Expression& expr, CanonBudget& budget) {
  if (!canon_budget_spend(budget, 1)) return std::nullopt;
  if (auto key = leaf_atom_key(expr, budget)) return key;
  if (auto key = composite_atom_key(expr, budget)) return key;
  return pow_atom_key(expr, budget);
}

constexpr long long kMaxIntegerPower = 4096;   // teto determinístico além do budget

std::optional<RatZ> integer_power(const Expression& base, long long exponent,
                                  CanonBudget& budget) {
  const auto fraction = rat_of(base, budget);
  if (!fraction) return std::nullopt;
  if (exponent > kMaxIntegerPower || exponent < -kMaxIntegerPower) return std::nullopt;
  RatZ accumulator{poly_one(), poly_one()};
  for (long long step = 0; step < (exponent < 0 ? -exponent : exponent); ++step) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    const RatZ& factor = exponent < 0
                            ? RatZ{fraction->denominator, fraction->numerator}
                            : *fraction;
    const auto product = ratz_mul(accumulator, factor, budget);
    if (!product) return std::nullopt;
    accumulator = *product;
  }
  return accumulator;
}

// Chave-átomo única de Pot(u, p/q) — mesma forma textual da linha opaca de pow_rule, para que
// (√Q)^{-1} e Q^{-1/2} casem na prova (destrava primitivas arcsin/log com raiz, G&R 2.2xx).
std::optional<RatZ> power_atom_key(const Expression& base, const Rational& exponent,
                                   CanonBudget& budget) {
  const auto base_key = atom_key_of(base, budget);
  if (!base_key || !exponent.numerator().fits_long_long()
      || !exponent.denominator().fits_long_long())
    return std::nullopt;
  const std::string key = "P:" + *base_key + "^" +
                          std::to_string(exponent.numerator().to_long_long()) + "/" +
                          std::to_string(exponent.denominator().to_long_long());
  return RatZ{PolyZ{{MonoZ{{atom_intern(key), 1u}}, Rational(1)}}, poly_one()};   // [ALLOC-R1] chave internada
}

std::optional<RatZ> pow_rule(const Expression& expr, CanonBudget& budget) {
  const auto args = expr.args();
  if (args.size() != 2) return std::nullopt;
  const auto exponent = args[1].try_rational();
  if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long()) {
    // Leitura da torre vem do dono ÚNICO: poly_canon::canon_tower_read ({base, produto exato}).
    // Soundness continua aqui: fundir só com expoente EXTERNO inteiro (ramo do log principal).
    if (const auto tower = canon_tower_read(expr, *exponent)) {
      const Rational merged = tower->second;
      if (merged.is_integer() && merged.numerator().fits_long_long())
        return integer_power(tower->first, merged.numerator().to_long_long(), budget);
      if (const auto atom = power_atom_key(tower->first, merged, budget)) return atom;
      // expoente fora do domínio: segue para o caminho opaco abaixo (ausência honesta).
    } else if (const auto folded =
                   integer_power(args[0], exponent->numerator().to_long_long(), budget))
      return folded;
  }
  // Expoente não-inteiro: átomo opaco com chave estrutural própria (sqrt(2)^x != 2^(x/2)
  // sem hipóteses — ausência honesta, nunca palpite).
  const auto base_key = atom_key_of(args[0], budget);
  if (!base_key || !exponent || !exponent->numerator().fits_long_long()
      || !exponent->denominator().fits_long_long())
    return std::nullopt;
  const std::string key = "P:" + *base_key + "^" +
                          std::to_string(exponent->numerator().to_long_long()) + "/" +
                          std::to_string(exponent->denominator().to_long_long());
  return RatZ{PolyZ{{MonoZ{{atom_intern(key), 1u}}, Rational(1)}}, poly_one()};   // [ALLOC-R1] chave internada
}

std::optional<RatZ> fold_operands(bool multiply, const Expression& expr, CanonBudget& budget) {
  const auto operands = expr.args();
  if (operands.empty()) return std::nullopt;   // Add()/Mul() sem operandos: fora do domínio
  std::optional<RatZ> accumulator = rat_of(operands[0], budget);
  if (!accumulator) return std::nullopt;
  for (std::size_t index = 1; index < operands.size(); ++index) {
    const auto part = rat_of(operands[index], budget);
    if (!part) return std::nullopt;
    accumulator = multiply ? ratz_mul(*accumulator, *part, budget)
                           : ratz_add(*accumulator, *part, budget);
    if (!accumulator) return std::nullopt;
  }
  return accumulator;
}

// Normalização de um nó pós-rewrite. Ausência honesta em qualquer forma fora do domínio
// (Numeric, Extended, Lambda, Apply, Hold, List, Derivative, Piecewise, Complex, RootOf...).
std::optional<RatZ> rat_of(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return std::nullopt;
  if (const auto literal = expr.try_rational())
    return RatZ{poly_scale(poly_one(), *literal), poly_one()};
  // Átomo STRUCTURAL: folha indecomponível. Add/Mul/Pow NÃO são átomos aqui — eles seguem a
  // normalização algébrica; a chave profunda existe só para ARGUMENTOS dentro de Fn.
  const bool atomic = expr.type() == NodeType::Symbol || expr.type() == NodeType::Constant ||
                      expr.type() == NodeType::Fn;
  if (atomic) {
    const auto key = atom_key_of(expr, budget);
    if (!key) return std::nullopt;
    return RatZ{PolyZ{{MonoZ{{atom_intern(*key), 1u}}, Rational(1)}},
                poly_one()};   // [ALLOC-R1] chave internada
  }
  if (expr.type() == NodeType::Add) return fold_operands(false, expr, budget);
  if (expr.type() == NodeType::Mul) return fold_operands(true, expr, budget);
  if (expr.type() == NodeType::Pow) return pow_rule(expr, budget);
  return std::nullopt;
}

// Soma canônica de expoentes e fusão de exponenciais: e^u·e^v = e^(u+v) vale em todo C,
// logo é incondicional. Combina termos estruturalmente iguais (com sinal e coeficiente
// racional) e acumula os literais; sem inferência além disto (ausência honesta no resto).
struct ExpTerm {
  Rational coefficient;
  std::vector<Expression> factors;   // ordenados por structural_less; vazio => termo numérico
};

void collect_exp_term(const Expression& part, std::vector<ExpTerm>& terms, CanonBudget& budget) {
  if (!canon_budget_spend(budget, 1)) return;
  ExpTerm term{Rational(1), {}};
  for (const Expression& factor : flatten_mul(part)) {
    const auto literal = factor.try_rational();
    if (literal) term.coefficient = canon_rat_mul(term.coefficient, *literal);
    else term.factors.push_back(factor);
  }
  internal::small_sort(term.factors.begin(), term.factors.end(),
            [](const Expression& left, const Expression& right) {
              return structural_less(left, right);
            });
  if (!term.coefficient.is_zero()) terms.push_back(term);
}

Expression exp_arg_add(const Expression& left, const Expression& right, CanonBudget& budget) {
  std::vector<ExpTerm> terms;
  for (const Expression& part : flatten_add(left)) collect_exp_term(part, terms, budget);
  for (const Expression& part : flatten_add(right)) collect_exp_term(part, terms, budget);
  // Fusão de termos com a MESMA base fatorial: coeficientes somam, duplicatas desaparecem.
  for (std::size_t i = 0; i < terms.size(); ++i)
    for (std::size_t j = i + 1; j < terms.size();) {
      bool same = terms[i].factors.size() == terms[j].factors.size();
      for (std::size_t k = 0; same && k < terms[i].factors.size(); ++k)
        if (!expr_equal(terms[i].factors[k], terms[j].factors[k])) same = false;
      // Bases fatoriais DISTINTAS não fundem: sem o ++j o laço interno giraria para sempre
      // (busy-loop SHC-087/DEC-58; gatilho: Mul com >=2 fatores Exp de bases estruturalmente distintas).
      if (!same) { ++j; continue; }
      terms[i].coefficient = canon_rat_add(terms[i].coefficient, terms[j].coefficient);
      terms.erase(terms.begin() + static_cast<long>(j));
    }
  std::vector<Expression> values;
  for (ExpTerm& term : terms) {
    std::vector<Expression> factors;
    if (!term.coefficient.is_one()) factors.push_back(canon_rat_expr(term.coefficient));
    for (const Expression& factor : term.factors) factors.push_back(factor);
    if (factors.empty()) values.push_back(number(0));
    else if (factors.size() == 1) values.push_back(factors[0]);
    else values.push_back(make_mul(factors));
  }
  if (values.empty()) return number(0);
  if (values.size() == 1) return values[0];
  return make_add(values);
}

// Multiplicação de exponenciais dentro de um Mul: funde TODOS os fatores exp de uma vez
// (e^0 vira o neutro 1 e sai do produto). Um único fator exp: forma preservada.
std::optional<Expression> exp_product_rule(const Expression& node, CanonBudget& budget) {
  if (node.type() != NodeType::Mul) return std::nullopt;
  std::vector<Expression> others;
  std::vector<Expression> exponents;
  for (const Expression& factor : flatten_mul(node)) {
    if (factor.type() == NodeType::Fn && factor.fn_kind() == FnKind::Exp &&
        ast_arg_count(factor) == 1) {
      exponents.push_back(ast_arg_at(factor, 0));
      continue;
    }
    others.push_back(factor);
  }
  if (exponents.size() < 2 || !canon_budget_spend(budget, 2)) return std::nullopt;
  Expression merged = exponents[0];
  for (std::size_t index = 1; index < exponents.size(); ++index)
    merged = exp_arg_add(merged, exponents[index], budget);
  if (is_number(merged, 0)) return others.empty() ? number(1) : make_mul(others);
  others.push_back(make_fn(FnKind::Exp, {merged}));
  return others.size() == 1 ? others[0] : make_mul(others);
}

// (e^t)^r = e^(r*t). Expoente INTEIRO é ungated: (e^z)^2 ≡ e^{2z} vale em ℂ e o fold depende
// desta regra. r NÃO-inteiro exige real(t) DECLARADO: sem isso Log(e^t)=t−2πik pode trocar o
// sinal do valor publicado (z=3πi: (−1)^{1/2}=i correto vs e^{3πi/2}=−i; SHC-037/DEC-40).
// Sem hypothesis a regra NÃO dispara — ausência honesta (refiners não têm canal FailureKind:
// guardar e recusar são o mesmo evento). A condição afiada é modular (k·r∈ℤ) e vive como
// candidato GAP-R — aqui não há predicado de faixa-de-Im, e inventá-la seria superfície nova.
std::optional<Expression> exp_power_rule(const Expression& node, const Assumptions& assumptions,
                                         CanonBudget& budget) {
  if (node.type() != NodeType::Pow) return std::nullopt;
  const auto args = node.args();
  if (args.size() != 2 || args[0].type() != NodeType::Fn || args[0].fn_kind() != FnKind::Exp ||
      args[0].args().size() != 1) return std::nullopt;
  const auto exponent = args[1].try_rational();
  if (!exponent) return std::nullopt;
  if (!exponent->is_integer() && !assumptions.has_real(args[0].args()[0])) return std::nullopt;
  if (!canon_budget_spend(budget, 2)) return std::nullopt;
  return make_fn(FnKind::Exp, {mul({args[1], args[0].args()[0]})});
}

}  // namespace

bool has_identity_surface(const Expression& expression) {
  if (expression.is_null()) return false;
  if (expression.type() == NodeType::Fn && covered_kind(expression.fn_kind())) return true;
  for (const Expression& arg : expression.args())
    if (has_identity_surface(arg)) return true;
  return false;
}

std::optional<Expression> trig_id_node_rule(const Expression& node, const Assumptions& assumptions,
                                            CanonBudget& budget) {
  if (node.is_null() || !canon_budget_spend(budget, 2)) return std::nullopt;
  if (auto hit = pythagorean_rule(node)) return hit;   // casa em nós Pow
  if (auto hit = exp_power_rule(node, assumptions, budget)) return hit;
  if (auto hit = exp_product_rule(node, budget)) return hit;   // casa em nós Mul
  if (node.type() != NodeType::Fn || !covered_kind(node.fn_kind())) return std::nullopt;
  if (auto hit = special_value_rule(node)) return hit;
  if (auto hit = pi_special_value_rule(node)) return hit;   // TRG-03: antes da Quociente de tan
  if (auto hit = inverse_rule(node)) return hit;
  if (node.fn_kind() == FnKind::Log && ast_arg_count(node) == 1 &&
      (ast_arg_at(node, 0).type() == NodeType::Mul || ast_arg_at(node, 0).type() == NodeType::Pow))
    return log_decomposition(ast_arg_at(node, 0), assumptions, budget);
  if (auto hit = tangent_quotient_rule(node)) return hit;
  if (auto hit = hyperbolic_exp_rule(node)) return hit;
  return conditional_rule(node, assumptions);
}

Expression trig_id_rewrite(const Expression& expression, const Assumptions& assumptions,
                           CanonBudget& budget) {
  if (expression.is_null() || !canon_budget_spend(budget, 1)) return expression;
  // A piragórica PRECISA ver a forma nua Pow(Cos|Cosh t, 2): a descida dos filhos primeiro
  // desdobraria sinh/cosh pelas definições exponenciais (hyperbolic_exp_rule) e destruíria o
  // padrão. O resultado é renormalizado pela própria recursão; termina porque as bases
  // parceiras (sin/sinh) não carregam regra quadrática nesta tabela.
  if (auto hit = pythagorean_rule(expression))
    return trig_id_rewrite(*hit, assumptions, budget);
  // [DEC-04=B] Composições função∘inversa precisam ver a forma NUA: descer nos filhos
  // primeiro desdobraria tan(x) em sin/cos (tangent_quotient_rule) e destruiria o padrão
  // arcTan∘tan — mesma racionalidade do pre-check piragráfico acima.
  if (!expression.is_null() && expression.type() == NodeType::Fn)
    if (const auto hit = inverse_composition_rule(expression, assumptions))
      return trig_id_rewrite(*hit, assumptions, budget);
  std::vector<Expression> children;
  bool changed = false;
  for (const Expression& arg : expression.args()) {
    const auto next = trig_id_rewrite(arg, assumptions, budget);
    changed = changed || next != arg;
    children.push_back(next);
  }
  const Expression rebuilt = changed ? replace_children(expression, children) : expression;
  if (auto hit = trig_id_node_rule(rebuilt, assumptions, budget)) return *hit;
  return rebuilt;
}

bool rational_difference_zero(const RatZ& lhs, const RatZ& rhs, CanonBudget& budget) {
  const auto cross_left = canon_poly_mul(lhs.numerator, rhs.denominator, budget);
  const auto cross_right = canon_poly_mul(rhs.numerator, lhs.denominator, budget);
  if (!cross_left || !cross_right) return false;
  return canon_is_zero(canon_poly_sub(*cross_left, *cross_right));
}

bool trig_id_equal(const Expression& left, const Expression& right, const Assumptions& assumptions,
                   CanonBudget& budget) {
  const auto lhs = rat_of(trig_id_rewrite(left, assumptions, budget), budget);
  const auto rhs = rat_of(trig_id_rewrite(right, assumptions, budget), budget);
  if (!lhs && !rhs) return false;
  if (lhs && rhs && rational_difference_zero(*lhs, *rhs, budget)) return true;
  // Segunda tentativa: colapso estrutural piragráfico nos dois lados (cosh²−sinh²=1 exige a
  // relação hiperbólica como IDENTIDADE de padrão — Álgebra de monômios não a derivaria).
  const auto collapsed_left = candidate_impl(left, budget);
  const auto collapsed_right = candidate_impl(right, budget);
  const Expression& left_form = collapsed_left ? *collapsed_left : left;
  const Expression& right_form = collapsed_right ? *collapsed_right : right;
  return expr_equal(left_form, right_form);
}

// =====================================================================
// (4) Candidata MENOR para simplify: colapso de combinações piragráficas em somas e as
// regras incondicionais do pacote. O custo de nós decide depois se a candidata vence.
// =====================================================================
namespace {

struct SquareHit {
  Rational coefficient;
  Expression angle;
};

// Casa `term` = coeficiente · kind(ângulo)²; coeficientes não unitários são aceitos no
// casamento mas o colapso só dispara com coeficiente unitário (decisão documentada).
bool match_squared(const Expression& term, FnKind kind, SquareHit& hit) {
  Rational coefficient(1);
  const Expression* body = &term;
  // [DEC-54] O armazenamento precisa viver alem do bloco if: `body` aponta para dentro dele
  // e o uso final (`body->type()`/`body->args()`) acontece DEPOIS do '}'. Declarado dentro
  // do if, o vetor morre antes da leitura = heap-use-after-free (RED medido sob ASAN:
  // evidence/investigate-uaf/red_asan_pre_edit.log, READ size 8 em :770 liberado por :769).
  std::vector<Expression> factors;
  if (term.type() == NodeType::Mul) {
    // [BUG-MATCH-SQUARED-LIFETIME] flatten_mul devolve o vetor POR VALOR: endereços tirados
    // dos elementos morreriam com o temporário ao fim do range-for — `body` leria memória
    // liberada (UB medido sob alocador de quarentena: bloco não-vivo em trig_identities.cpp:765).
    // O armazenamento NOMEADO mantem os fatores vivos: agora no escopo da FUNCAO (DEC-54).
    factors = flatten_mul(term);
    std::vector<const Expression*> rest;
    for (const Expression& factor : factors) {
      const auto rational_factor = factor.try_rational();
      if (rational_factor) coefficient = canon_rat_mul(coefficient, *rational_factor);
      else rest.push_back(&factor);
    }
    if (rest.size() != 1) return false;
    body = rest.front();
  }
  const auto args = body->type() == NodeType::Pow ? body->args()
                                                  : std::vector<Expression>{};
  if (args.size() != 2 || !is_number(args[1], 2)) return false;
  if (args[0].type() != NodeType::Fn || args[0].fn_kind() != kind ||
      args[0].args().size() != 1)
    return false;
  hit = {coefficient, args[0].args()[0]};
  return true;
}

bool is_unit(const Rational& value) {
  return value == Rational(1) || value == Rational(-1);
}

// Regras exatas de colapso (só coeficiente unitário dispara; o resto permanece honesto).
// As QUATRO combinações de sinal são distintas — regressão EQU-001/EQU-HYP (auditoria
// soundness @47e1016): antes a ramificação circular devolvia 1 para todas (engolindo os
// casos mistos) e o ramo hiperbólico caía em +doubled também em (−,+)/(−,−):
//   circular:   +sin²+cos² → 1 ; −sin²−cos² → −1 ; +sin²−cos² → −cos(2t) ; −sin²+cos² → cos(2t)
//   hiperbólica:+cosh²−sinh² → 1 ; −cosh²+sinh² → −1 ; ±(cosh²+sinh²) → ±cosh(2t)
std::optional<Expression> collapse_circular(const SquareHit& first, const SquareHit& second,
                                            const Expression& doubled) {
  if (!is_unit(first.coefficient) || !is_unit(second.coefficient)) return std::nullopt;
  const bool first_pos = first.coefficient.sign() > 0;
  const bool second_pos = second.coefficient.sign() > 0;
  if (first_pos != second_pos) return first_pos ? negated(doubled) : doubled;
  return first_pos ? number(1) : negated(number(1));
}

std::optional<Expression> collapse_hyper(const SquareHit& first, const SquareHit& second,
                                         const Expression& doubled) {
  if (!is_unit(first.coefficient) || !is_unit(second.coefficient)) return std::nullopt;
  const int first_sign = first.coefficient.sign();
  const int second_sign = second.coefficient.sign();
  if (first_sign > 0 && second_sign < 0) return number(1);      // cosh² − sinh² = 1
  if (first_sign < 0 && second_sign > 0) return negated(number(1));
  return first_sign > 0 ? doubled : negated(doubled);           // ±(cosh² + sinh²) = ±cosh(2t)
}

std::optional<Expression> collapse_hit(const SquareHit& first, const SquareHit& second,
                                       bool circular) {
  const Expression doubled =
      make_fn(circular ? FnKind::Cos : FnKind::Cosh, {mul({number(2), first.angle})});
  return circular ? collapse_circular(first, second, doubled)
                  : collapse_hyper(first, second, doubled);
}

// Par canônico por KIND (não por posição do vetor): o PRIMEIRO lado é sempre Sen²/Cosh²,
// o SEGUNDO Cos²/Sinh² — nas DUAS orientações de operandos da soma. A ordem em que os
// termos chegam ao colapso nunca decide se ele dispara (simetria exigida pela regressão
// EQU-001/EQU-HYP: sin²−cos² e −cos²+sin² são a MESMA expressão).
struct SquaredPair {
  SquareHit first;
  SquareHit second;
  bool circular;
};

std::optional<SquaredPair> match_squared_pair(const Expression& left, const Expression& right) {
  const std::pair<FnKind, FnKind> combos[] = {{FnKind::Sin, FnKind::Cos},
                                              {FnKind::Cos, FnKind::Sin},
                                              {FnKind::Cosh, FnKind::Sinh},
                                              {FnKind::Sinh, FnKind::Cosh}};
  for (const auto& combo : combos) {
    SquareHit lhs_hit{};
    SquareHit rhs_hit{};
    if (!match_squared(left, combo.first, lhs_hit)) continue;
    if (!match_squared(right, combo.second, rhs_hit)) continue;
    if (!expr_equal(lhs_hit.angle, rhs_hit.angle)) continue;
    // Papéis canônicos independentes da posição no vetor: FIRST é sempre o lado
    // PRIMÁRIO (Sen²/Cosh²) e SECOND o secundário — collapse_circular/hyper documentam
    // as regras de sinal nessa atribuição (ex. (+sin²,−cos²) → −cos(2t)).
    const bool circular = combo.first == FnKind::Sin || combo.first == FnKind::Cos;
    const bool lhs_is_primary = combo.first == FnKind::Sin || combo.first == FnKind::Cosh;
    return lhs_is_primary ? SquaredPair{lhs_hit, rhs_hit, circular}
                          : SquaredPair{rhs_hit, lhs_hit, circular};
  }
  return std::nullopt;
}

std::optional<std::vector<Expression>> collapse_terms(std::vector<Expression> terms,
                                                      CanonBudget& budget) {
  for (std::size_t i = 0; i < terms.size(); ++i)
    for (std::size_t j = i + 1; j < terms.size(); ++j) {
      const auto pair = match_squared_pair(terms[i], terms[j]);
      if (!pair) continue;
      if (!canon_budget_spend(budget, 2)) return std::nullopt;
      const auto replacement = collapse_hit(pair->first, pair->second, pair->circular);
      if (!replacement) continue;
      terms.erase(terms.begin() + static_cast<long>(j));
      terms.erase(terms.begin() + static_cast<long>(i));
      terms.push_back(*replacement);
      if (terms.size() == 1) return terms;
    }
  return std::nullopt;
}

std::optional<Expression> candidate_impl(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return std::nullopt;
  std::vector<Expression> children;
  bool changed = false;
  for (const Expression& arg : expr.args()) {
    const auto next = candidate_impl(arg, budget);
    if (next && *next != arg) {
      changed = true;
      children.push_back(*next);
    } else {
      children.push_back(arg);
    }
  }
  const Expression base = changed ? replace_children(expr, children) : expr;
  // Só regras REDUTORAS aqui: a piragórica/tan-expansivo CRESCEMos o nó e são domínio da
  // prova de equivalência, não da candidata-menor (o colapso abaixo trata os quadrados).
  if (base.type() == NodeType::Fn) {
    if (auto hit = special_value_rule(base)) return hit;
    if (auto hit = inverse_rule(base)) return hit;
  }
  if (base.type() != NodeType::Add) return std::nullopt;
  const auto collapsed = collapse_terms(flatten_add(base), budget);
  if (!collapsed || collapsed->size() == ast_arg_count(base)) return std::nullopt;
  if (collapsed->size() == 1) return (*collapsed)[0];
  return make_add(*collapsed);
}

}  // namespace

std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget) {
  return candidate_impl(expression, budget);
}

}  // namespace symmath