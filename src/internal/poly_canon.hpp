// poly_canon.hpp — normalizador polinomial compartilhado (unidade privada interna).
//
// NÃO é API pública: vive em src/internal/ e é consumido por core/equivalence.cpp (provas de
// equivalência) e pelo módulo algebra (expand/factor/simplify/rational), que NÃO podem ter
// segunda verdade sobre a forma canônica. Precedente: internal/text.* e internal/walk.*.
// Mantém-se autocontido quanto a DEPENDÊNCIAS (usa apenas core: Expression/Rational/Integer/
// Assumptions), para que core-equivalence possa consumi-lo sem ciclo.
//
// MODELO:
//   * um POLINÔMIO canônico é um mapa ordenado monômio -> coeficiente Rational exato;
//   * um MONÔMIO é um vetor ordenado de pares (chave-átomo, expoente inteiro >= 0);
//   * ÁTOMOS são folhas indistinguíveis pelo núcleo: Symbol, Constant e aplicação Fn
//     (a identidade da função + seus argumentos entram na chave, então sin(x) != sin(y));
//   * literais Rational são coeficientes; qualquer outra forma (Numeric, Lambda, Apply,
//     Hold, List, Derivative, Extended, Piecewise, Inactive, RootOf, Complex, expoente
//     fraco/negativo...) NÃO é polynomializável e devolve std::nullopt — ausência honesta,
//     nunca palpite.
#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "internal/atom_intern.hpp"
#include "internal/canon_flat_map.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {

// Orçamento local de trabalho: cada operação canônica desconta unidades; esgotado, o
// normalizador aborta com nullopt ("não sei") em vez de rodar indefinidamente.
//
// [ALLOC-R5 / FRENTE A] Memoização da DERIVAÇÃO de átomos DENTRO do orçamento: a chave
// estrutural injetiva antes era RE-MATERIALIZADA como std::string por OCORRÊNCIA de átomo
// (cadeia opaque_atom → args_key → concatenação recursiva dos filhos). Agora cada nó derivado
// uma vez guarda seu resultado nesta tabela; reaparece-se o MESMO nó, a derivação é REPLAY.
//   * identidade: ponteiro do Node (AST imutável); nós DISTINTOS mas estruturalmente iguais
//     erram a memo e colidem no INTERNAMENTO (mesmo conteúdo ⇒ mesmo AtomId) — a identidade
//     observável não depende da memo;
//   * lifetimes: cada entrada mantém um ANCORAGEM Expression viva — o endereço nunca é reutilizado
//     por outro nó durante a vida do orçamento (evita falso-hit pós-morte); destruição determinística
//     junto com o próprio budget (uma operação de topo tipicamente possui UM budget);
//   * contabilidade EXATA: `spent` grava as unidades que a primeira derivação somou em `used` e o
//     hit as reproduz via canon_budget_spend — a trajetória de orçamento (e portanto as recusas
//     por esgotamento) permanece a MESMA de antes da memoização;
//   * SEM LOCK: engine single-thread, mutex proibido (902a475 — não reintroduzir).
struct CanonMemoEntry {
  const void* identity = nullptr;   // ponteiro do Node derivado (AST imutável)
  Expression anchor;                // mantém o nó vivo enquanto a memo viver (endereço estável)
  AtomId id{};                      // chave internada no interner global (válida sse ok)
  bool ok = false;                  // false = a derivação ORIGINAL falhou (budget/profundidade)
  std::size_t spent = 0;            // unidades somadas por `used` na derivação original — replay no hit
};

struct CanonBudget {
  std::size_t limit = 4096;
  std::size_t used = 0;
  // [ALLOC-R5] Identidade-do-nó → derivação, em ARMAZENAMENTO PLANO (mesma disciplina do
  // CanonPoly/CanonAtoms — internal/canon_flat_map.hpp: sem nós de heap por entrada; busca linear
  // é o regime certo aqui, dezenas de átomos distintos por operação — medido em evidence/r5_progress.md;
  // a variante unordered_map foi MEDIDA e regredia churn do factor em +0.9% pelo custo dos nós).
  std::vector<CanonMemoEntry> atom_memo;
};

// Desconta `units`; false quando o teto foi atingido (chamador deve abortar).
bool canon_budget_spend(CanonBudget& budget, std::size_t units);

// [ALLOC-R1] Monômio = vetor ordenado de (AtomId internado, expoente). As chaves-átomo deixaram
// de ser strings dentro da chave (internamento em internal/atom_intern.hpp — política de identidade
// e ciclo de vida documentada lá); a forma-alvo do dono {AtomId u32, expoente} vive aqui como o
// par portador da ordem léxica histórica: toda comparação passa pelos operadores abaixo, que
// comparam CONTEÚDO de chave via interner — iteração/ordem dos mapas dependentes IDÊNTICAS às
// de antes (golden de formatação preservado; determinismo independente de ordem de inserção).
using MonoEntry = std::pair<AtomId, std::uint32_t>;
using MonoKey = std::vector<MonoEntry>;

// Ordem léxica elementar idêntica à do vector<pair<string,int>> histórico: primeira diferença
// decide (átomo por conteúdo de chave, depois expoente); prefixo mais curto vence.
inline bool operator<(const MonoKey& left, const MonoKey& right) {
  const std::size_t common = left.size() < right.size() ? left.size() : right.size();
  for (std::size_t position = 0; position < common; ++position) {
    if (left[position].first != right[position].first)
      return atom_key_less(left[position].first, right[position].first);
    if (left[position].second != right[position].second)
      return left[position].second < right[position].second;
  }
  return left.size() < right.size();
}
inline bool operator==(const MonoKey& left, const MonoKey& right) {
  if (left.size() != right.size()) return false;
  for (std::size_t position = 0; position < left.size(); ++position)
    if (left[position] != right[position]) return false;
  return true;
}
inline bool operator!=(const MonoKey& left, const MonoKey& right) { return !(left == right); }
inline bool operator>(const MonoKey& left, const MonoKey& right) { return right < left; }
// [ROM-09] Armazenamento plano ordenado no lugar da árvore rubro-negra de std::map:
// iteração em ordem léxica idêntica, chaves únicas preservadas. Ver internal/canon_flat_map.hpp.
using CanonPoly = flat_ordered_map<MonoKey, Rational>;              // monômio -> coeficiente

bool canon_is_zero(const CanonPoly& poly);                  // polinômio identicamente nulo

// [extensão p3a-expand-factor] Registro OPCIONAL de átomos concretos: chave-átomo da
// normalização -> Expression original que a gerou. Permite RECONSTRUIR expressões concretas
// a partir de um CanonPoly sem duplicar o esquema de chaves (proibido: segunda verdade).
using CanonAtoms = flat_ordered_map<std::string, Expression>;

// Normaliza `expr` como polinômio sob as hipóteses dadas. std::nullopt quando a forma não é
// polynomializável ou o orçamento esgota — quem chama decide o fallback honesto.
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget);

// [extensão p3a-expand-factor] Idem canon_polynomial, gravando cada átomo visitado em
// `registry` quando não nulo (mesma semântica; registro é subproduto, nunca decide nada).
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget, CanonAtoms* registry);

CanonPoly canon_poly_add(const CanonPoly& left, const CanonPoly& right);
CanonPoly canon_poly_sub(const CanonPoly& left, const CanonPoly& right);
// Produto distributivo com gasto de orçamento (expansão pode explodir; o budget contém).
std::optional<CanonPoly> canon_poly_mul(const CanonPoly& left, const CanonPoly& right,
                                        CanonBudget& budget);

// Conteúdo monominal: maior monômio que divide TODO termo do polinômio (mínimo de
// expoentes por átomo); vazio (constante) se algum termo não menciona o átomo.
MonoKey poly_monomial_content(const CanonPoly& poly);
// Maior monômio comum a dois monômios (mínimo componente a componente).
MonoKey mono_common_factor(const MonoKey& left, const MonoKey& right);
// Divide cada monômio de `poly` por `divisor` (pré-condição: divide todo termo);
// coeficientes intactos, ordem preservada.
CanonPoly poly_div_by_monomial(const CanonPoly& poly, const MonoKey& divisor);
// Conteúdo constante: maior racional que divide todos os coeficientes
// (gcd dos numeradores / mmc dos denominadores); Rational{0} se poly vazio.
Rational poly_constant_content(const CanonPoly& poly);
// MDC de dois racionais (gcd dos numeradores / mmc dos denominadores).
Rational rational_gcd(const Rational& left, const Rational& right);
// Divide todos os coeficientes de `poly` por `divisor` (não zero).
CanonPoly poly_div_by_constant(const CanonPoly& poly, const Rational& divisor);

// --- Extensões aditivas (dono do módulo: algebra-simplify-rational, fase 3b) -------------
// Aritmética de Rational compartilhada: evita que os módulos construídos SOBRE esta camada
// duplichem o par pré-redução/normalização. Compatibilidade: nenhuma assinatura existente muda.
Rational canon_rat_add(const Rational& a, const Rational& b);
Rational canon_rat_sub(const Rational& a, const Rational& b);   // add(a, neg(b)): única verdade
Rational canon_rat_neg(const Rational& a);
Rational canon_rat_mul(const Rational& a, const Rational& b);
// Expressão exata de um Rational: inteiro vira number(Integer), fração vira rational(num, den).
// Única conversão Rational->Expression da biblioteca (era copiada em 4 módulos).
Expression canon_rat_expr(const Rational& value);
std::optional<Rational> canon_rat_div(const Rational& a, const Rational& b);   // nullopt se b == 0

// Chave-átomo injetiva de um átomo expressional (Symbol/Constant/Fn): permite ao chamador
// nomear a variável principal em grau/divisão/gcd sem reimplementar a codificação de chaves.
std::optional<std::string> canon_atom_key(const Expression& atom, CanonBudget& budget);

// Leitura ÚNICA da forma de torre: expr = (u^r)^n vira {u, r·n} (produto EXATO via canon_rat_mul).
// nullopt quando não é torre sintática (base não-Pow com 2 operandos ou expoente interno não-racional).
// A fusão só é SOUND quando o expoente externo é INTEIRO — quem chama decide; aqui vive apenas a
// leitura e o produto (consumida por rat_of_pow E pelo motor de identidades transcendentes).
std::optional<std::pair<Expression, Rational>>
canon_tower_read(const Expression& expr, const Rational& outer_exponent);

// Achata SOMENTE nós com o head dado (achatamento associativo): Add (termos) e Mul
// (fatores). Única definição do achatamento; consumido pela normalização abaixo e por
// quem monta somas/produtos a partir de árvores (sem segunda verdade sobre a forma).
void canon_flatten(const Expression& expr, NodeType flatten_head, std::vector<Expression>& out);

// Achata com FAIXA [min, max] de folhas (parada precoce — docs/design_principles.md §1):
// aborta (nullopt) assim que o contador passa de `max`, sem varrer o resto da árvore;
// devolve o vetor somente se o total final está em [min, max]. O teste posterior de
// exatidão da forma (ex.: coeficientes) continua no chamador — aqui só se decide a
// quantidade, cedo. Use em vez de canon_flatten + `size() != n` quando a leitura só
// serve para uma faixa estreita (ex.: exatamente 2 fatores).
std::optional<std::vector<Expression>> canon_flatten_range(const Expression& expr,
                                                           NodeType flatten_head,
                                                           std::size_t min, std::size_t max);

// Termo líder de um CanonPoly: máximo MonoKey na ordem léxica do vetor
// (para univariado é o maior expoente). null se vazio. Dona única — antes
// espelhado como lead_mono_local em simplify_detail.cpp.
const MonoKey* canon_poly_lead_mono(const CanonPoly& poly);

// Termo estruturalmente nulo (0 puro ou produto com fator literal zero em QUALQUER
// profundidade aninhada — push_operand preserva Mul{Mul{0,x},x}): nao vaza para os
// coeficientes como esporio "-0" nem contamina o slot de lider quando o equation vem
// de lhs - rhs. Antes: cópias idênticas is_zero_term (solver) e is_zero_term_local
// (linear_form).
inline bool is_zero_term(const Expression& term) {
  if (term.type() == NodeType::Rational) return term.rational_value().is_zero();
  if (term.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    canon_flatten(term, NodeType::Mul, factors);
    for (const Expression& factor : factors)
      if (factor.type() == NodeType::Rational && factor.rational_value().is_zero()) return true;
  }
  return false;
}

// Atalhos de achatamento sobre canon_flatten (única verdade do achatamento):
// achata SOMENTE nós Add (termos) / Mul (fatores). Antes viviam como cópias
// idênticas em exp_rules/special_values/square_collapse/trig_identities.
inline std::vector<Expression> flatten_add(const Expression& expr) {
  std::vector<Expression> terms;
  canon_flatten(expr, NodeType::Add, terms);
  return terms;
}
inline std::vector<Expression> flatten_mul(const Expression& expr) {
  std::vector<Expression> factors;
  canon_flatten(expr, NodeType::Mul, factors);
  return factors;
}

// Renderização DETERMINÍSTICA de um CanonPoly concreto: uma única implementação compartilhada
// por expand/factor e pela camada racional (antes havia duas cópias com ordens distintas).
//   * AtomKey: itera MonoKey em ordem crescente (ordem histórica do expand/factor);
//   * DegreeDesc: grau total decrescente, empate por chave-átomo descendente (camada racional).
// nullopt quando algum átomo da chave não está registrado em `atoms` (ausência honesta).
enum class CanonRenderOrder { AtomKey, DegreeDesc };
std::optional<Expression> canon_render(const CanonPoly& poly, const CanonAtoms& atoms,
                                       CanonRenderOrder order);

// Divisão polinomial por termo líder (ordem lexicográfica de MonoKey): devolve {q, r} com
// num = q*den + r e termo líder de r menor que o de den na ordem léxica. nullopt quando den
// é zero ou o orçamento esgota. r vazio <=> divisão exata.
std::optional<std::pair<CanonPoly, CanonPoly>>
canon_poly_div(const CanonPoly& numerator, const CanonPoly& denominator, CanonBudget& budget);

// [extensão integracoes-tecnicas L1] Normalização racional canônica ADITIVA: par num/den de
// polinômios canônicos (den NUNCA zero) representando a expressão como função racional exata.
// Subtermos não polynomializáveis (potências fracionárias etc.) viram ÁTOMOS OPAcos: provar
// igualdade polinomial sobre eles continua SOUND (homomorfismo de substituição). Ausência
// honesta para formas fora do domínio (aproximados NS-05, Lambda/Hold/etc., budget esgotado).
struct CanonRatForm {
  CanonPoly num;   // numerador (vazio <=> zero)
  CanonPoly den;   // denominador (nunca zero)
};

std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                CanonBudget& budget);

// [BUG-19/BUG-20] Idem, gravando cada átomo (inclusive opacos) em `registry` quando não nula:
// permite RECONSTRUIR a forma canônica como Expression concreta sem segunda verdade de chaves
// (mesmo padrão da extensão p3a-expand-factor de canon_polynomial). Registro é subproduto.
std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                CanonBudget& budget, CanonAtoms* registry);

// Prova por produto cruzado: l ≡ r ⟺ num_l*den_r − num_r*den_l ≡ 0. É MAIS forte que
// equivalent() publico (cancela frações k*f'/f ≡ numer/f destravando o oráculo de integração),
// mas os contratos de domínio do core (D01 x/x, D04 0*(1/x)) permanecem INALTERADOS: a forma
// pública equivalent() continua sem prova de domínio. Uso previsto: camada de verificação
// matemática (oráculo de derivação), nunca como substituta do contrato público.
bool canon_rat_functions_equal(const Expression& left, const Expression& right,
                               const Assumptions& assumptions, CanonBudget& budget);

// --- [CONS-01] Aritmética num/den canônica de funções racionais -------------------------
// DONO ÚNICO das operações sobre CanonRatForm: quem precisa de um corpo de funções racionais
// sobre Q(átomos) consome ESTAS primitivas, nunca reimplementa localmente (precedente da
// duplicação SymForm eliminada em linalg/solve.cpp pela rodada CONS-01). Semântica:
//   * denominador NUNCA é formalmente zero nas formas construídas pelo dono (invariante);
//   * "zero" tem prova estrutural: numerador identicamente nulo;
//   * orçamento esgotado ou divisão por zero => std::nullopt (ausência honesta, nunca palpite).
// NÃO-fusão deliberada com o esquema de chaves de internal/trig_identities (RatZ): lá os átomos
// opacos preservam a ORDEM dos operandos sob política EQ-23 própria e as chaves de folha têm
// formato distinto (S:text vs S#text@origin). Fundir os domínios mudaria QUAL expressões casam
// em prova — semântica observável. Compartilham apenas a máquina polinomial (CanonPoly abaixo).
bool canon_rat_form_is_zero(const CanonRatForm& form);
CanonRatForm canon_rat_form_from_poly(const CanonPoly& numerator);   // elevação: den = 1
std::optional<CanonRatForm>
canon_rat_form_product(const CanonRatForm& left, const CanonRatForm& right, CanonBudget& budget);
std::optional<CanonRatForm>
canon_rat_form_quotient(const CanonRatForm& left, const CanonRatForm& right, CanonBudget& budget);
std::optional<CanonRatForm>
canon_rat_form_difference(const CanonRatForm& left, const CanonRatForm& right,
                          CanonBudget& budget);

}  // namespace symmath

// [ROM-PAS-8] ROM-02 discipline extended to the most duplicated internal container shapes found by
// this round's linked-image census: the monomial key list (MonoKey) and the ordered term list built
// from a CanonPoly. Each shape gets exactly one explicit instantiation definition, in
// src/internal/poly_canon.cpp; every translation unit that includes this header stops emitting its
// own copy of those member bodies, which GNU ld does not fold on COFF output. Measured effect on the
// embedded profile is recorded in docs/size_ledger.md section 12.
// [ALLOC-R1] a forma do par-chave mudou de pair<string,int> para MonoEntry (pair<AtomId,uint32>):
// mesma disciplina de instanciação explícita, nova forma.
extern template class std::vector<symmath::MonoEntry>;
extern template class std::vector<std::pair<symmath::MonoKey, symmath::Rational>>;
extern template class symmath::flat_ordered_map<symmath::MonoKey, symmath::Rational>;
extern template class symmath::flat_ordered_map<std::string, symmath::Expression>;
// [ALLOC-R5] mesma disciplina ROM-PAS-8 para a memo de derivação: os consumidores deste header
// DESTROEM CanonBudget locais (dtor implicitamente instanciaria o vector da memo em cada TU);
// a definição única vive em src/internal/poly_canon.cpp.
extern template class std::vector<symmath::CanonMemoEntry>;
