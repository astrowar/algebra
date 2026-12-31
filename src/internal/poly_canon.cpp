// Normalizador polinomial privado do core-integrity: forma canônica exata para provas de
// equivalência (equivalent(l,r) ⟺ canônico(l - r) == 0). Autocontido em core: nenhuma
// dependência de src/algebra (regra de direção de dependência).
//
// Honestidade estrutural: tudo que NÃO é polynomializável devolve std::nullopt
// (Numeric aproximado, expoente fraco/negativo, Lambda/Apply/Hold/List/Derivative/
// Extended/Piecewise/Inactive/RootOf/Complex). Ausência ≠ palpite: quem chama decide o fallback.
#include "internal/poly_canon.hpp"
#include <climits>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>

#include "symmath/core/constants.hpp"   // imaginary_unit: átomo I do caso Complex
#include "symmath/core/identifier.hpp"
#include "internal/ast_args.hpp"
#include "internal/rat_detail.hpp"   // literal_rational_of: expoente literal dobrável (ex.: mul(1,pow(2,-1)) do adapter)
#include "internal/small_sort.hpp"

namespace symmath {
// Overloads BudgetLease: uso so neste TU (removidas do header).
bool canon_budget_spend(BudgetLease& lease, std::size_t units);
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions, BudgetLease& lease);
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions, BudgetLease& lease, CanonAtoms* registry);
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions, BudgetLease& lease, CanonAtoms* registry, bool radical_powers_as_atoms);
std::optional<CanonPoly> canon_poly_mul(const CanonPoly& left, const CanonPoly& right, BudgetLease& lease);
std::optional<std::string> canon_atom_key(const Expression& atom, BudgetLease& lease);
std::optional<std::pair<CanonPoly, CanonPoly>> canon_poly_div(const CanonPoly& numerator, const CanonPoly& denominator, BudgetLease& lease);
std::optional<CanonRatForm> canon_rational_form(const Expression& expr, const Assumptions& assumptions, BudgetLease& lease);
std::optional<CanonRatForm> canon_rational_form(const Expression& expr, const Assumptions& assumptions, BudgetLease& lease, CanonAtoms* registry);
bool canon_rat_functions_equal(const Expression& left, const Expression& right, const Assumptions& assumptions, BudgetLease& lease);
std::optional<CanonRatForm> canon_rat_form_product(const CanonRatForm& left, const CanonRatForm& right, BudgetLease& lease);
std::optional<CanonRatForm> canon_rat_form_quotient(const CanonRatForm& left, const CanonRatForm& right, BudgetLease& lease);
std::optional<CanonRatForm> canon_rat_form_difference(const CanonRatForm& left, const CanonRatForm& right, BudgetLease& lease);


/**
 * @details Desconta unidades do orçamento de trabalho canônico.
 * @param units Unidades a descontar.
 * @return Falso quando o teto foi atingido (chamador deve abortar).
 */
bool canon_budget_spend(CanonBudget& budget, std::size_t units) {
  // Raiz: só gasta do pool NÃO reservado (fatias vivas têm prioridade sobre o
  // pool livre); a fatia efêmera reserva e devolve o não gasto ao sair.
  auto lease = budget.lease(budget.remaining());
  return lease.spend(units);
}

bool canon_budget_spend(BudgetLease& lease, std::size_t units) { return lease.spend(units); }

// --- MonoKey (small-buffer): inline até 2 entradas, heap com dobramento acima ---
MonoKey::MonoKey(std::initializer_list<MonoEntry> init) {
  reserve(init.size());
  for (const MonoEntry& entry : init) data()[size_++] = entry;
}
MonoKey::MonoKey(const MonoKey& other) : size_(other.size_), cap_(other.cap_) {
  if (other.heap_words_) {
    heap_words_ = new MonoEntry[cap_];   // folga preservada: cap_ >= size_ e e' o teto real
    std::copy(other.heap_words_, other.heap_words_ + size_, heap_words_);
  } else {
    std::copy(other.inline_words_, other.inline_words_ + size_, inline_words_);
  }
}
MonoKey::MonoKey(MonoKey&& other) noexcept
    : heap_words_(other.heap_words_), size_(other.size_), cap_(other.cap_) {
  if (heap_words_) {
    other.heap_words_ = nullptr;
  } else {
    std::copy(other.inline_words_, other.inline_words_ + size_, inline_words_);
  }
  other.size_ = 0;
  other.cap_ = kInlineCapacity;
}
MonoKey& MonoKey::operator=(const MonoKey& other) {
  if (this == &other) return *this;
  if (other.heap_words_) {
    if (other.size_ <= cap_ && heap_words_ != nullptr) {
      std::copy(other.heap_words_, other.heap_words_ + other.size_, heap_words_);
    } else {
      discard_heap();
      heap_words_ = new MonoEntry[other.size_];
      std::copy(other.heap_words_, other.heap_words_ + other.size_, heap_words_);
      cap_ = other.size_;
    }
  } else if (heap_words_) {
    discard_heap();
    std::copy(other.inline_words_, other.inline_words_ + other.size_, inline_words_);
  } else {
    std::copy(other.inline_words_, other.inline_words_ + other.size_, inline_words_);
  }
  size_ = other.size_;
  return *this;
}
MonoKey& MonoKey::operator=(MonoKey&& other) noexcept {
  if (this == &other) return *this;
  discard_heap();
  heap_words_ = other.heap_words_;
  size_ = other.size_;
  cap_ = other.cap_;
  if (!heap_words_) std::copy(other.inline_words_, other.inline_words_ + size_, inline_words_);
  other.heap_words_ = nullptr;
  other.size_ = 0;
  other.cap_ = kInlineCapacity;
  return *this;
}
MonoKey::~MonoKey() { delete[] heap_words_; }
MonoEntry* MonoKey::data() { return heap_words_ ? heap_words_ : inline_words_; }
const MonoEntry* MonoKey::data() const { return heap_words_ ? heap_words_ : inline_words_; }
void MonoKey::discard_heap() {
  delete[] heap_words_;
  heap_words_ = nullptr;
  cap_ = kInlineCapacity;
}
void MonoKey::grow_to(std::size_t count) {
  const std::size_t next_cap = std::max(count, cap_ * 2);
  MonoEntry* next = new MonoEntry[next_cap];
  std::copy(data(), data() + size_, next);
  discard_heap();
  heap_words_ = next;
  cap_ = next_cap;
}
void MonoKey::reserve(std::size_t count) {
  if (count > cap_) grow_to(count);
}
MonoEntry* MonoKey::erase(MonoEntry* it) {
  const std::ptrdiff_t offset = it - data();
  std::move(data() + offset + 1, data() + size_, data() + offset);
  --size_;
  return data() + offset;
}
void MonoKey::emplace_back(AtomId atom, std::uint32_t exponent) {
  if (size_ == cap_) grow_to(size_ + 1);
  data()[size_++] = MonoEntry{atom, exponent};
}
void MonoKey::emplace_back(MonoEntry entry) {
  if (size_ == cap_) grow_to(size_ + 1);
  data()[size_++] = entry;
}

namespace {

constexpr int kMaxDepth = 64;            // profundidade máxima da chave estrutural
constexpr long long kMaxMonomialExponent = 1000000;   // trava anti-soufflement

// --- Aritmética rational privada (Rational não expõe operadores aritméticos) ---

/**
 * @details Devolve o racional 1.
 */
Rational rat_one() {
  // [PERF] Constante estatica: copiar dois Limbs inline (memcpy) e' bem mais
  // barato que Integer(long long) + normalizacao a cada chamada (rat_one e'
  // chamado por atom_poly/canon_poly_mul em cada termo).
  static const Rational one{1};
  return one;
}

/**
 * @details Nega um racional pela aritmética privada.
 */
Rational rat_neg(const Rational& a) { return Rational(-a.numerator(), a.denominator()); }

/**
 * @details Soma dois racionais pela aritmética privada, deixando a normalização ao construtor de Rational.
 */
Rational rat_add(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

/**
 * @details Multiplica dois racionais pela aritmética privada.
 */
Rational rat_mul(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.numerator(), a.denominator() * b.denominator());
}

/**
 * @details Lê um racional como inteiro não negativo que caiba em long long.
 * @return Valor inteiro, ou std::nullopt para denominador diferente de 1, valor negativo ou fora de long long.
 */
std::optional<long long> rat_is_nonneg_integer(const Rational& r) {
  if (r.denominator() != rat_one()) return std::nullopt;
  const Integer& n = r.numerator();
  if (n.sign() < 0 || !n.fits_long_long()) return std::nullopt;
  return n.to_long_long();
}

/**
 * @details Lê um racional como inteiro de sinal livre que caiba em long long.
 * @return Valor inteiro, ou std::nullopt para denominador diferente de 1 ou valor fora de long long.
 */
std::optional<long long> rat_is_integer(const Rational& r) {
  if (r.denominator() != rat_one()) return std::nullopt;
  const Integer& n = r.numerator();
  if (!n.fits_long_long()) return std::nullopt;
  return n.to_long_long();
}

/**
 * @details Eleva uma base racional a um expoente inteiro de forma exata.
 * @return Potência exata, ou std::nullopt para 0^0, base zero com expoente negativo ou expoente acima do teto anti-soufflement.
 */
std::optional<Rational> rat_pow_integer(const Rational& base, long long exponent) {
  if (exponent == 0) return base.is_zero() ? std::nullopt : std::optional<Rational>{rat_one()};
  if (exponent == LLONG_MIN) return std::nullopt;  // -LLONG_MIN é UB em long long
  const long long magnitude = exponent < 0 ? -exponent : exponent;
  if (magnitude > kMaxMonomialExponent || base.numerator().is_zero()) return std::nullopt;
  // Sinal preservado NATIVAMENTE por Integer::pow (expoente ímpar mantém negativo, par vira
  // positivo) — sem abs+flip manual: única verdade de potência de inteiro no repo.
  // A base já é normalizada (gcd(num, den) == 1), logo gcd(num^e, den^e) == 1: monta
  // direto via from_normalized, sem o gcd Euclidiano sobre potências de 37k dígitos.
  const Integer num_pow = base.numerator().pow(static_cast<unsigned>(magnitude));
  const Integer den_pow = base.denominator().pow(static_cast<unsigned>(magnitude));
  if (exponent > 0) return std::optional<Rational>{Rational::from_normalized(num_pow, den_pow)};
  if (num_pow.is_negative())
    return std::optional<Rational>{Rational::from_normalized(-den_pow, -num_pow)};
  return std::optional<Rational>{Rational::from_normalized(den_pow, num_pow)};
}

// --- Chaves determinísticas de átomos -----------------------------------------
//
// expressao_key produz um texto INJETIVO sobre os campos semânticos do nó (não depende de
// hash nem de float): mesma árvore => mesma chave; árvores distintas => chaves distintas.
// Falha explícita por lease/profundidade (std::nullopt), nunca truncamento.
//
// [ALLOC-R5 / FRENTE A] A derivação devolve a chave por valor (std::optional<std::string>)
// em vez de acumular num buffer estático compartilhado: cada helper constrói a sua própria
// string local e só a devolve no sucesso. O texto que vive após o internamento é a cópia
// do interner (ciclo de vida = processo); nada transitório entra na AST pública (regra do dono).

constexpr char kKeyHex[] = "0123456789abcdef";

/**
 * @details Devolve os 16 dígitos hex fixos dos bits de um double, na ordem dos bits mais altos.
 * @return String de 16 caracteres hexadecimais.
 */
std::string append_numeric_bits(double value) {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  std::string key(16, '\0');
  for (int i = 15; i >= 0; --i) {
    key[static_cast<std::size_t>(i)] = kKeyHex[bits & 0xF];
    bits >>= 4;
  }
  return key;
}

std::optional<std::string> append_args_key(const Expression& expr, BudgetLease& lease,
                                           int depth);

/**
 * @details Devolve a chave injetiva de uma folha (Rational, Symbol, Constant, Numeric ou Extended).
 * @return Chave da folha, ou std::nullopt quando o tipo não é uma folha suportada.
 */
std::optional<std::string> append_leaf_key(const Expression& expr) {
  std::string out;
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational: {
          const Rational r = expr.rational_value();
          out += 'R';
          out += r.numerator().to_decimal();
          out += '/';
          out += r.denominator().to_decimal();
          return std::move(out);
        }
        case NumericNodeType::Approximate:
          out += "N#";
          out += append_numeric_bits(expr.numeric_payload());
          return std::move(out);
        case NumericNodeType::Extended:
          out += "X#";
          out += std::to_string(static_cast<int>(extended_kind_of(expr)));
          return std::move(out);
        case NumericNodeType::Complex: return std::nullopt;
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: {
          const Identifier id = expr.symbol_identity();
          out += expr.type() == identity_of(AtomicNodeType::Symbol) ? 'S' : 'C';
          out += '#';
          out.append(id.text());   // string_view direto: sem cópia transitória (antes: std::string(...))
          out += '@';
          out += std::to_string(static_cast<int>(id.origin()));
          return std::move(out);
        }
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: return std::nullopt;
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // demais identidades: folha não suportada
}

/**
 * @details Devolve a chave injetiva estrutural de um nó composto, recursivamente sobre seus filhos.
 * @return Chave do nó, ou std::nullopt quando o orçamento se esgota, a profundidade excede o teto ou um filho não tem chave.
 */
std::optional<std::string> append_node_fn_key(const Expression& expr, BudgetLease& lease,
                                              int depth) {
  if (!lease.spend(1) || depth > kMaxDepth) return std::nullopt;
  std::string out;
  const auto type = expr.type();
  out += std::to_string((static_cast<int>(type.family) << 16) | static_cast<int>(type.subtype));
  if (type == identity_of(FunctionalNodeType::Fn)) {
    // Fn carrega DOIS discriminantes além do tipo: catálogo (enum) e identidade de usuário.
    out += '#';
    out += std::to_string(static_cast<int>(expr.fn_kind()));
    out += '#';
    out.append(expr.node()->fn_payload_ref().identity.text());
  }
  out += '(';
  // [ALLOC-R5] iteração DIRETA sobre o vetor de filhos do nó: args() materializava um
  // vector<Expression> heap por visita; embrulhar NodePtr → Expression copia só o shared_ptr.
  for (std::size_t i = 0; i < expr.node()->arg_size(); ++i) {
    const Expression wrapped{expr.node()->arg_at(i)};
    const auto child_key = append_args_key(wrapped, lease, depth + 1);
    if (!child_key) return std::nullopt;
    out += *child_key;
    out += ',';
  }
  out += ')';
  return std::move(out);
}

/**
 * @details Devolve a chave injetiva de uma expressão, tentando folha e, se preciso, a forma de nó composto.
 * @return Chave da expressão, ou std::nullopt quando nenhuma forma de chave é produzida dentro do orçamento e da profundidade.
 */
std::optional<std::string> append_args_key(const Expression& expr, BudgetLease& lease,
                                           int depth) {
  if (const auto leaf_key = append_leaf_key(expr)) return leaf_key;
  return append_node_fn_key(expr, lease, depth);
}

/**
 * @details Deriva o AtomId de uma expressão pela chave estrutural, com memoização por identidade de nó dentro do orçamento.
 * @return Identificador internado, ou std::nullopt quando a derivação falha por orçamento ou profundidade.
 */
std::optional<AtomId> derive_atom_id(const Expression& expr, BudgetLease& lease,
                                     CanonAtoms* registry) {
  const void* identity = expr.node().get();
  // Busca linear no armazenamento plano (dezenas de entradas por operação — regime medido;
  // ver política §CanonBudget em poly_canon.hpp).
  // Memo da raiz via lease (única verdade; o lease é a posse da fatia).
  if (const CanonMemoEntry* entry = lease.find_memo_entry(identity)) {
    if (!lease.spend(entry->spent)) return std::nullopt;   // replay da contabilidade
    if (!entry->ok) return std::nullopt;                   // falha original reproduzida
    // [extensão p3a-expand-factor] registro opcional keyed por AtomId (A.9/L-STRINGS P1):
    // o id já internado é a chave — sem recompor texto.
    if (registry != nullptr) registry->emplace(entry->id, expr);
    return entry->id;
  }
  const std::size_t used_before = lease.used();
  const auto key = append_args_key(expr, lease, 0);
  const std::size_t spent = lease.used() - used_before;   // soma EXATA do percurso original
  const AtomId id = key ? atom_intern(*key) : AtomId{};
  // Âncora mantém o nó vivo enquanto a memo viver: o endereço jamais é reutilizado por outro nó
  // dentro da operação (soundness contra falso-hit pós-morte).
  lease.record_memo(CanonMemoEntry{identity, Expression(expr.node()), id, key.has_value(), spent});
  if (!key) return std::nullopt;
  if (registry != nullptr) registry->emplace(id, expr);
  return id;
}

// --- Operações sobre monômios -------------------------------------------------

/**
 * @details Constrói um monômio de um único átomo com expoente 1.
 * @return MonoKey com o par (átomo, 1).
 */
MonoKey mono_single(AtomId atom) { return MonoKey{{atom, 1u}}; }

/**
 * @details Constrói o polinômio constante 1.
 * @return CanonPoly com um único termo constante 1.
 */
CanonPoly poly_one() { return CanonPoly{{MonoKey{}, rat_one()}}; }

/**
 * @details Testa se a soma de dois expoentes excede o teto anti-soufflement de monômios.
 * @return Verdadeiro quando current + added ultrapassa o teto.
 */
bool exponent_overflow(std::uint32_t current, std::uint32_t added) {
  const long long total = static_cast<long long>(current) + static_cast<long long>(added);
  return total > kMaxMonomialExponent;
}

// Produto de dois monômios ordenados (fusão de duas sequências ordenadas por chave).
//
// [ALLOC-R5 / FRENTE B] A fusão devolve o MonoKey fundido POR VALOR (movimento transfere
// o buffer heap, sem cópia extra): o resultado precisa possuir as chaves — AST/polinômio
// são imutáveis. Semântica IDÊNTICA à fusão antiga: mesma ordem de comparação
// (atom_key_before reproduz o < histórico das strings), mesmo ponto de falha por
// expoente estourado.

/**
 * @details Devolve o AtomId da constante imaginária I, internado uma vez por processo.
 * @return Identificador estável do átomo I.
 */
AtomId imaginary_unit_atom_id() {
  static const std::optional<AtomId> cached = [] {
    CanonBudget scratch{4096};
    auto lease = scratch.lease(scratch.remaining());
    return derive_atom_id(imaginary_unit(), lease, nullptr);
  }();
  return cached.value_or(AtomId{0});
}

/**
 * @details Dobra a potência I^e de um monômio fundido em (−1)^(e/2)·I^(e mod 2), removendo I quando o expoente reduz a zero.
 * @param mono Monômio fundido, recebido por valor (movido) e devolvido dobrado.
 * @return Par (sinal (−1 ou +1) a aplicar ao coeficiente, monômio dobrado).
 */
std::pair<int, MonoKey> fold_imaginary_exponent(MonoKey mono) {
  const AtomId i_id = imaginary_unit_atom_id();
  for (std::size_t k = 0; k < mono.size(); ++k) {
    if (mono[k].first != i_id) continue;
    const std::uint32_t e = mono[k].second;
    if (e < 2) return {1, std::move(mono)};
    const int sign = ((e / 2) % 2u == 1u) ? -1 : 1;
    if (e % 2u == 0u) {
      mono.erase(mono.begin() + static_cast<std::ptrdiff_t>(k));
    } else {
      mono[k].second = 1u;
    }
    return {sign, std::move(mono)};
  }
  return {1, std::move(mono)};
}

/**
 * @details Funde dois monômios ordenados em um único monômio ordenado, somando expoentes de átomos comuns.
 * @return Monômio fundido, ou std::nullopt quando a soma de expoentes de um átomo excede o teto anti-soufflement.
 */
std::optional<MonoKey> mono_mul_into(const MonoKey& left, const MonoKey& right) {
  MonoKey out;
  std::size_t i = 0;
  std::size_t j = 0;
  while (i < left.size() || j < right.size()) {
    // [ALLOC-R1] ordem léxica por CONTEÚDO de chave (atom_key_before reproduz o < histórico das
    // strings entre átomos distintos); átomos IGUAIS (mesmo id) caem sempre no ramo de fusão,
    // somando expoentes — mesma semântica da fusão ordenada antiga.
    const bool left_only =
        j >= right.size() || (i < left.size() && atom_key_before(left[i].first, right[j].first));
    const bool right_only =
        i >= left.size() || (j < right.size() && atom_key_before(right[j].first, left[i].first));
    if (left_only) {
      out.emplace_back(left[i].first, left[i].second);
      ++i;
    } else if (right_only) {
      out.emplace_back(right[j].first, right[j].second);
      ++j;
    } else {
      if (exponent_overflow(left[i].second, right[j].second)) return std::nullopt;
      out.emplace_back(left[i].first,
                       static_cast<std::uint32_t>(left[i].second + right[j].second));
      ++i;
      ++j;
    }
  }
  return std::move(out);
}

/**
 * @details Remove todos os termos de coeficiente zero de um polinômio canônico.
 * @return Polinômio sem termos zerados.
 */
CanonPoly prune_zero(CanonPoly poly) {
  for (auto it = poly.begin(); it != poly.end();)
    it = it->second.is_zero() ? poly.erase(it) : std::next(it);
  return poly;
}

// --- Recursão principal --------------------------------------------------------

/**
 * @details Normaliza uma folha Symbol, Constant ou Fn como polinômio de um único monômio de coeficiente 1.
 * @return Polinômio de um monômio, ou std::nullopt para outros tipos ou falha de derivação de átomo.
 */
std::optional<CanonPoly> atom_poly(const Expression& expr, BudgetLease& lease,
                                   CanonAtoms* registry) {
  const auto type = expr.type();
  if (type != identity_of(AtomicNodeType::Symbol) && type != identity_of(AtomicNodeType::Constant) && type != identity_of(FunctionalNodeType::Fn))
    return std::nullopt;   // gate histórico de atom_key, preservado
  const auto atom = derive_atom_id(expr, lease, registry);
  if (!atom) return std::nullopt;
  CanonPoly poly;
  poly.emplace(mono_single(*atom), rat_one());
  return poly;
}

/**
 * @details Normaliza uma soma de termos como polinômio, somando as normalizações de cada termo.
 * @return Soma, ou std::nullopt quando algum termo não é polynomializável.
 */
std::optional<CanonPoly> sum_poly(const std::vector<Expression>& terms,
                                  const Assumptions& assumptions, BudgetLease& lease,
                                  CanonAtoms* registry, bool radical_powers_as_atoms) {
  CanonPoly acc;
  for (const Expression& term : terms) {
    const auto part = canon_polynomial(term, assumptions, lease, registry, radical_powers_as_atoms);
    if (!part) return std::nullopt;
    acc = canon_poly_add(acc, *part);
  }
  return acc;
}

/**
 * @details Normaliza um produto de fatores como polinômio, validando todos os fatores antes de absorver zero.
 * @return Produto, ou std::nullopt quando algum fator não é polynomializável ou o orçamento se esgota.
 */
std::optional<CanonPoly> product_poly(const std::vector<Expression>& factors,
                                      const Assumptions& assumptions, BudgetLease& lease,
                                      CanonAtoms* registry, bool radical_powers_as_atoms) {
  CanonPoly acc = poly_one();
  for (const Expression& factor : factors) {
    const auto part = canon_polynomial(factor, assumptions, lease, registry, radical_powers_as_atoms);
    if (!part) return std::nullopt;
    // SOMENTE com todos os fatores validados o zero pode absorver: pular a checagem dos
    // demais proveria 0*(1/x) == 0 — mentira de domínio (a forma fora do polinômio deixa
    // de ser vista). Validação primeiro, absorção depois.
    if (acc.empty()) continue;
    const auto next = canon_poly_mul(acc, *part, lease);
    if (!next) return std::nullopt;
    acc = *next;
  }
  return acc;
}

/**
 * @details Dobra (b^m)^q em b^(m·q) somente com positividade declarada de b e expoente combinado inteiro não negativo.
 * @return Potência dobrada, ou std::nullopt sem a hipótese ou fora das formas.
 */
std::optional<Expression> fold_power_of_power(const Expression& base, const Rational& outer,
                                             const Assumptions& assumptions) {
  if (base.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(base) != 2 ||
      ast_arg_at(base, 1).type() != identity_of(NumericNodeType::Rational))
    return std::nullopt;
  const Expression inner_base = ast_arg_at(base, 0);
  const Expression inner_exp = ast_arg_at(base, 1);
  if (!assumptions.has_positive(inner_base)) return std::nullopt;
  const Rational combined = rat_mul(inner_exp.rational_value(), outer);
  const auto exponent = rat_is_nonneg_integer(combined);
  if (!exponent) return std::nullopt;
  return make_pow(inner_base, number(*exponent));
}

/**
 * @details Normaliza um nó Pow para o par (base, expoente inteiro não negativo), dobrando torres de potência quando necessário.
 * @return Par normalizado, ou std::nullopt fora das formas ou acima do teto anti-soufflement.
 */
std::optional<std::pair<Expression, long long>> pow_rational_normalized(const Expression& expr,
                                                              const Assumptions& assumptions) {
  if (ast_arg_count(expr) != 2) return std::nullopt;
  const Expression base = ast_arg_at(expr, 0);
  const Expression exponent = ast_arg_at(expr, 1);
  const auto direct = rat_is_nonneg_integer(exponent.rational_value());
  if (exponent.type() == identity_of(NumericNodeType::Rational) && direct) {
    if (*direct > kMaxMonomialExponent) return std::nullopt;   // trava anti-soufflement
    return std::make_pair(base, *direct);
  }
  if (exponent.type() != identity_of(NumericNodeType::Rational)) return std::nullopt;
  const auto folded = fold_power_of_power(base, exponent.rational_value(), assumptions);
  if (!folded) return std::nullopt;
  const auto merged = rat_is_nonneg_integer(ast_arg_at(*folded, 1).rational_value());
  if (!merged) return std::nullopt;
  if (*merged > kMaxMonomialExponent) return std::nullopt;
  return std::make_pair(ast_arg_at(*folded, 0), *merged);
}

/**
 * @details Eleva um polinômio canônico a um expoente inteiro não negativo por expoente binário.
 * @return Potência, ou std::nullopt quando o orçamento se esgota.
 * @note Expoente zero devolve 1, exceto para a base zero (0^0 indeterminado).
 */
std::optional<CanonPoly> int_pow(const CanonPoly& base, long long exponent, BudgetLease& lease) {
  if (exponent == 0) return base.empty() ? std::optional<CanonPoly>{} : poly_one();   // 0^0 é indeterminado
  CanonPoly result = poly_one();
  CanonPoly factor = base;
  unsigned long long rem = static_cast<unsigned long long>(exponent);
  while (rem > 0) {
    if (!lease.spend(1)) return std::nullopt;
    if ((rem & 1ULL) != 0) {
      const auto next = canon_poly_mul(result, factor, lease);
      if (!next) return std::nullopt;
      result = *next;
    }
    rem >>= 1;
    if (rem == 0) break;
    const auto squared = canon_poly_mul(factor, factor, lease);
    if (!squared) return std::nullopt;
    factor = *squared;
  }
  return result;
}

/**
 * @details Avalia um expoente literal sem símbolo livre, incluindo torres de um nível Pow(literal, inteiro).
 * @return Valor racional exato, ou std::nullopt para outras formas.
 */
std::optional<Rational> literal_exponent(const Expression& expr) {
  if (expr.type() == identity_of(NumericNodeType::Rational)) return expr.rational_value();
  if (expr.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expr) != 2 ||
      ast_arg_at(expr, 0).type() != identity_of(NumericNodeType::Rational))
    return std::nullopt;
  // try_rational OBRIGATORIO: rational_value() devolve 0/1 default para nos nao-Rational e
  // transformaria uma torre de TRES níveis em expoente-zero FABRICADO (pow(2,pow(3,pow(5,2)))
  // valeria 2). Ausência honesta quando o expoente interno não é Rational direto.
  const auto inner_exp = ast_arg_at(expr, 1).try_rational();
  if (!inner_exp) return std::nullopt;
  const auto exponent = rat_is_integer(*inner_exp);
  if (!exponent) return std::nullopt;
  return rat_pow_integer(ast_arg_at(expr, 0).rational_value(), *exponent);
}

/**
 * @details Avalia uma potência de base racional literal e expoente inteiro como polinômio constante exata.
 * @return Polinômio constante, ou std::nullopt quando a base não é literal racional ou o expoente não é inteiro.
 */
std::optional<CanonPoly> constant_rational_pow(const Expression& expr, BudgetLease& lease) {
  if (ast_arg_count(expr) != 2 || ast_arg_at(expr, 0).type() != identity_of(NumericNodeType::Rational) ||
      !lease.spend(1))
    return std::nullopt;
  const auto evaluated = literal_exponent(ast_arg_at(expr, 1));
  if (!evaluated) return std::nullopt;
  const auto exponent = rat_is_integer(*evaluated);
  if (!exponent) return std::nullopt;
  const auto value = rat_pow_integer(ast_arg_at(expr, 0).rational_value(), *exponent);
  if (!value) return std::nullopt;
  CanonPoly poly;
  if (!value->is_zero()) poly.emplace(MonoKey{}, *value);
  return poly;
}

/**
 * @details Normaliza um nó Pow como polinômio: constantes literais direto, demais por expoente normalizado e int_pow.
 * @return Polinômio, ou std::nullopt quando x^0 com base simbólica carece de Nonzero declarado ou a forma está fora do domínio.
 */
std::optional<CanonPoly> poly_pow(const Expression& expr, const Assumptions& assumptions,
                                  BudgetLease& lease, CanonAtoms* registry,
                                  bool radical_powers_as_atoms) {
  // [SHC-108/111 / BUG-22] Fold LITERAL na forma POLINOMIAL (espelho de rat_of_pow): base 0
  // com expoente RACIONAL > 0 vale 0 em qualquer ramo — sem isto pow(0, 1/2) caía em
  // nullopt aqui e expand() devolvia o nó intacto (expoente fracionário é átomo opaco).
  // Expoente <= 0 segue intacto: 0^0 é DEC-13 (ausência via int_pow) e 0^-n é ausência
  // honesta; base simbólica nunca é tocada. literal_rational_of cobre a forma do adapter
  // mul(1, pow(2, -1)) além do nó Rational direto.
  if (ast_arg_count(expr) == 2) {
    bool base_zero = false;
    if (const auto base_rat = ast_arg_at(expr, 0).try_rational())
      base_zero = base_rat->is_zero();
    else if (ast_arg_at(expr, 0).type() == identity_of(NumericNodeType::Complex) &&
             ast_arg_count(ast_arg_at(expr, 0)) == 2) {
      // Zero gaussiano (0+0i): mesma verdade literal, representação Complex.
      const auto re = ast_arg_at(ast_arg_at(expr, 0), 0).try_rational();
      const auto im = ast_arg_at(ast_arg_at(expr, 0), 1).try_rational();
      base_zero = re && im && re->is_zero() && im->is_zero();
    }
    if (base_zero)
      if (const auto exponent = detail::literal_rational_of(ast_arg_at(expr, 1)))
        if (exponent->sign() > 0) return CanonPoly{};   // polinômio zero
  }
  if (const auto constant = constant_rational_pow(expr, lease)) return constant;   // base literal + expoente
  const auto normalized = pow_rational_normalized(expr, assumptions);
  if (!normalized) {
    // [RADICAL-ATOMO] Opt-in: expoente literal-racional não inteiro (x^(1/2), x^(-1),
    // 2^(1/2)) vira átomo opaco do próprio nó Pow — igualdade só estrutural, sem nenhuma
    // identidade de potência. literal_rational_of resolve tanto o nó Rational quanto a
    // forma dobrável do adapter (mul(1,pow(2,-1))). Expoente não literal continua nullopt.
    if (radical_powers_as_atoms && ast_arg_count(expr) == 2 &&
        detail::literal_rational_of(ast_arg_at(expr, 1)).has_value()) {
      const auto atom = derive_atom_id(expr, lease, registry);
      if (!atom) return std::nullopt;
      CanonPoly poly;
      poly.emplace(mono_single(*atom), rat_one());
      return poly;
    }
    return std::nullopt;
  }
  // [DEC-09=A, docs/archive/questionario_decisoes.md, §DEC-09/GAP-01] x^0≡1 vale SOMENTE com Nonzero(base) declarado:
  // sem hipótese é AUSÊNCIA honesta (em x=0, 0^0 é indeterminado — coerência com o gate de
  // literais EQU-002). Base literal não passa por aqui: constant_rational_pow/rat_pow_integer seguem
  // como antes (0^0 recusado; b≠0 raised a 0 vira 1).
  if (normalized->second == 0 && has_free_symbol(normalized->first) &&
      !assumptions.has_nonzero(normalized->first))
    return std::nullopt;
  const auto base = canon_polynomial(normalized->first, assumptions, lease, registry, radical_powers_as_atoms);
  if (!base) return std::nullopt;
  return int_pow(*base, normalized->second, lease);
}

}  // namespace

/**
 * @details Testa se um polinômio canônico é identicamente nulo.
 * @return Verdadeiro quando todos os coeficientes são zero.
 */
bool canon_is_zero(const CanonPoly& poly) {
  for (const auto& entry : poly)
    if (!entry.second.is_zero()) return false;
  return true;
}

/**
 * @details Normaliza uma expressão como polinômio sob as hipóteses dadas.
 * @return Polinômio canônico, ou std::nullopt quando a forma não é polynomializável ou o orçamento se esgota.
 */
// [S-09] Raiz: carva a fatia de todo o restante (pool não reservado) e delega.
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget) {
  auto lease = budget.lease(budget.remaining());
  return canon_polynomial(expr, assumptions, lease);
}

std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          BudgetLease& lease) {
  return canon_polynomial(expr, assumptions, lease, nullptr);
}

/**
 * @details Normaliza uma expressão como polinômio, registrando cada átomo visitado quando o registro não é nulo.
 * @return Polinômio canônico, ou std::nullopt quando a forma não é polynomializável ou o orçamento se esgota.
 */
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget, CanonAtoms* registry) {
  auto lease = budget.lease(budget.remaining());
  return canon_polynomial(expr, assumptions, lease, registry);
}

std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          BudgetLease& lease, CanonAtoms* registry) {
  return canon_polynomial(expr, assumptions, lease, registry, false);
}

/**
 * @details Normaliza uma expressão como polinômio, registrando cada átomo visitado quando o registro não é nulo.
 * @return Polinômio canônico, ou std::nullopt quando a forma não é polynomializável ou o orçamento se esgota.
 */
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget, CanonAtoms* registry,
                                          bool radical_powers_as_atoms) {
  auto lease = budget.lease(budget.remaining());
  return canon_polynomial(expr, assumptions, lease, registry, radical_powers_as_atoms);
}

std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          BudgetLease& lease, CanonAtoms* registry,
                                          bool radical_powers_as_atoms) {
  if (expr.is_null() || !lease.spend(1)) return std::nullopt;
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational: {
          const Rational value = expr.rational_value();
          CanonPoly poly;
          if (!value.is_zero()) poly.emplace(MonoKey{}, value);
          return poly;
        }
        case NumericNodeType::Complex: {
          // Complex(a,b) com partes RACIONAIS = a + b·I: reusa sum_poly/product_poly
          // e a dobra I² = -1 de canon_poly_mul. Partes não-racionais: ausência
          // honesta (mesma régua das demais formas fora do domínio polinomial).
          if (ast_arg_count(expr) != 2) return std::nullopt;
          const auto re = ast_arg_at(expr, 0).try_rational();
          const auto im = ast_arg_at(expr, 1).try_rational();
          if (!re || !im) return std::nullopt;
          std::vector<Expression> terms;
          if (!re->is_zero()) terms.push_back(canon_rat_expr(*re));
          if (!im->is_zero()) terms.push_back(make_mul({canon_rat_expr(*im), imaginary_unit()}));
          if (terms.empty()) return CanonPoly{};
          return sum_poly(terms, assumptions, lease, registry, radical_powers_as_atoms);
        }
        case NumericNodeType::Approximate:
          return std::nullopt;   // forma fora do domínio polinomial: ausência honesta
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
          return atom_poly(expr, lease, registry);
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> terms;
          canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
          return sum_poly(terms, assumptions, lease, registry, radical_powers_as_atoms);
        }
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> factors;
          canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
          return product_poly(factors, assumptions, lease, registry, radical_powers_as_atoms);
        }
        case AlgebraicNodeType::Pow:
          return poly_pow(expr, assumptions, lease, registry, radical_powers_as_atoms);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn:
          return atom_poly(expr, lease, registry);
        case FunctionalNodeType::Lambda:
          return std::nullopt;   // forma fora do domínio polinomial: ausência honesta
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // demais identidades fora do domínio polinomial
}


/**
 * @details Soma dois polinômios canônicos, somando coeficientes de monômios comuns e removendo zeros.
 * @return Soma canônica.
 */
CanonPoly canon_poly_add(const CanonPoly& left, const CanonPoly& right) {
  CanonPoly merged = left;
  merged.reserve(left.size() + right.size());  // teto exato: cada entrada de right vira no máx. uma nova
  for (const auto& [mono, coeff] : right) {
    auto slot = merged.find(mono);
    if (slot == merged.end()) merged.emplace(mono, coeff);
    else slot->second = rat_add(slot->second, coeff);
  }
  return prune_zero(merged);
}

/**
 * @details Subtrai dois polinômios canônicos pela aritmética privada.
 * @return Diferença canônica.
 */
CanonPoly canon_poly_sub(const CanonPoly& left, const CanonPoly& right) {
  CanonPoly negated;
  negated.reserve(right.size());
  for (const auto& [mono, coeff] : right) negated.emplace(mono, rat_neg(coeff));
  return canon_poly_add(left, negated);
}

/**
 * @details Multiplica dois polinômios canônicos distributivamente, descontando orçamento por par de monômios.
 * @return Produto, ou std::nullopt quando o orçamento se esgota ou um expoente excede o teto.
 */
std::optional<CanonPoly> canon_poly_mul(const CanonPoly& left, const CanonPoly& right,
                                        CanonBudget& budget) {
  auto lease = budget.lease(budget.remaining());
  return canon_poly_mul(left, right, lease);
}

std::optional<CanonPoly> canon_poly_mul(const CanonPoly& left, const CanonPoly& right,
                                        BudgetLease& lease) {
  if (left.empty() || right.empty()) return CanonPoly{};   // zero absorve
  CanonPoly acc;
  // Teto seguro: no máx. um produto por par visitado e pares visitados ≤ orçamento restante,
  // mas reservar o teto inteiro desperdiçaria quando o resultado é muito menor (medido em
  // alloc_stress/expand384). Reserva modesta: cresce amortizado a partir daqui.
  acc.reserve(std::min({left.size() * right.size(), lease.remaining(), std::size_t{64}}));
  for (const auto& [mono_l, coeff_l] : left) {
    for (const auto& [mono_r, coeff_r] : right) {
      if (!lease.spend(1)) return std::nullopt;
      const auto fused = mono_mul_into(mono_l, mono_r);
      if (!fused) return std::nullopt;
      // Dobra I² = -1 no monômio fundido (Complex vira re + im·I no caso Complex
      // de canon_polynomial; sem isto I² ficaria como átomo opaco e (1+i)(1-i)
      // não colapsaria a 2). Só o sinal muda; a ordenação do monômio se mantém.
      auto [i_sign, merged] = fold_imaginary_exponent(std::move(*fused));
      Rational coefficient = rat_mul(coeff_l, coeff_r);
      if (i_sign < 0) coefficient = rat_neg(coefficient);
      auto slot = acc.find(merged);
      if (slot == acc.end()) acc.emplace(merged, coefficient);
      else slot->second = rat_add(slot->second, coefficient);
    }
  }
  return prune_zero(acc);
}

// --- Helpers privados das extensões aditivas ---------------------------------------

/**
 * @details Devolve o termo líder de um polinômio canônico, o máximo MonoKey na ordem léxica.
 * @return Monômio líder, ou std::nullopt se o polinômio for vazio.
 */
std::optional<MonoKey> canon_poly_lead_mono(const CanonPoly& poly) {
  if (poly.empty()) return std::nullopt;
  const MonoKey* best = &poly.begin()->first;
  for (const auto& [mono, coeff] : poly)
    if (*best < mono) best = &mono;
  return *best;
}

namespace {

/**
 * @details Testa se um divisor monominal divide um dividendo monominal expoente a expoente.
 * @return Verdadeiro quando todo átomo do divisor está presente com expoente suficiente.
 */
bool mono_divides(const MonoKey& divisor, const MonoKey& dividend) {
  std::size_t cursor = 0;
  for (const auto& [atom, needed] : divisor) {
    bool found = false;
    while (cursor < dividend.size()) {
      const auto& [candidate_atom, candidate_exp] = dividend[cursor];
      // [ALLOC-R1] "não antes" com átomos internados: ordem por conteúdo de chave (atom_key_before
      // reproduz o < histórico); igualdade segue sendo igualdade de id (unívoca na tabela).
      if (!atom_key_before(candidate_atom, atom)) {
        found = candidate_atom == atom && candidate_exp >= needed;
        break;
      }
      ++cursor;
    }
    if (!found) return false;
    ++cursor;
  }
  return true;
}

/**
 * @details Divide um monômio pelo quociente monominal, subtraindo expoentes dos átomos comuns.
 * @return Monômio quociente, sem entradas de expoente zero.
 */
MonoKey mono_quotient(const MonoKey& dividend, const MonoKey& divisor) {
  MonoKey diff;
  // Correspondência por átomo (ordem preservada): entradas do dividendo ANTES do
  // primeiro átomo do divisor NÃO podem ser descartadas (medido: dividir C1*x por x
  // devolvia monômio vazio, perdendo C1 — exposto pela divisão por conteúdo monominal).
  for (const auto& [atom, exp] : dividend) {
    std::uint32_t needed = 0;
    for (const auto& [d_atom, d_exp] : divisor)
      if (d_atom == atom) {
        needed = d_exp;
        break;
      }
    // Expoente zerado não entra na chave: x^0 não é monômio (seria segunda verdade).
    if (exp > needed) diff.emplace_back(atom, exp - needed);
  }
  return diff;
}

/**
 * @details Constrói um polinômio de um único monômio com o coeficiente indicado.
 * @return Polinômio vazio quando o coeficiente é zero; caso contrário, um único termo.
 */
CanonPoly single_monomial(const MonoKey& mono, const Rational& coeff) {
  CanonPoly poly;
  if (!coeff.is_zero()) poly.emplace(mono, coeff);
  return poly;
}

}  // namespace

/**
 * @details Calcula o maior monômio que divide todo termo de um polinômio.
 * @return Mínimo de expoentes por átomo; vazio (constante) se algum termo não menciona o átomo.
 */
MonoKey poly_monomial_content(const CanonPoly& poly) {
  if (poly.empty()) return MonoKey{};
  MonoKey content = poly.begin()->first;
  for (auto it = std::next(poly.begin()); it != poly.end() && !content.empty(); ++it) {
    MonoKey next;
    for (const auto& [atom, needed] : content) {
      std::uint32_t have = 0;
      for (const auto& [candidate_atom, candidate_exp] : it->first)
        if (candidate_atom == atom) {
          have = candidate_exp;
          break;
        }
      if (have > 0) next.emplace_back(atom, std::min(needed, have));
    }
    content = std::move(next);
  }
  return content;
}

/**
 * @details Calcula o maior monômio comum a dois monômios.
 * @return Mínimo componente a componente (átomos ausentes contam como expoente zero).
 */
MonoKey mono_common_factor(const MonoKey& left, const MonoKey& right) {
  MonoKey common;
  for (const auto& [atom, needed] : left) {
    for (const auto& [candidate_atom, candidate_exp] : right)
      if (candidate_atom == atom && candidate_exp > 0) {
        common.emplace_back(atom, std::min(needed, candidate_exp));
        break;
      }
  }
  return common;
}

/**
 * @details Divide cada monômio de um polinômio por um divisor monominal, mantendo coeficientes e ordem.
 * @note Pré-condição: o divisor divide todo termo do polinômio.
 */
CanonPoly poly_div_by_monomial(const CanonPoly& poly, const MonoKey& divisor) {
  CanonPoly out;
  for (const auto& [mono, coeff] : poly) out.emplace(mono_quotient(mono, divisor), coeff);
  return out;
}

/**
 * @details Calcula o máximo divisor comum de dois racionais.
 * @return MDC dos numeradores sobre o MMC dos denominadores.
 */
Rational rational_gcd(const Rational& left, const Rational& right) {
  const Integer num_gcd = gcd(left.numerator().abs(), right.numerator().abs());
  const Integer den_gcd = gcd(left.denominator(), right.denominator());
  const Integer den_lcm = (left.denominator() * right.denominator()) / den_gcd;
  return Rational(num_gcd, den_lcm);
}

/**
 * @details Calcula o maior racional que divide todos os coeficientes de um polinômio.
 * @return Conteúdo constante; Rational{0} se o polinômio for vazio.
 */
Rational poly_constant_content(const CanonPoly& poly) {
  if (poly.empty()) return Rational{0};
  Integer num_gcd = poly.begin()->second.numerator().abs();
  Integer den_lcm = poly.begin()->second.denominator();
  for (auto it = std::next(poly.begin()); it != poly.end(); ++it) {
    num_gcd = gcd(num_gcd, it->second.numerator().abs());
    den_lcm = (den_lcm * it->second.denominator()) / gcd(den_lcm, it->second.denominator());
  }
  return Rational(num_gcd, den_lcm);
}

/**
 * @details Lista os átomos distintos de um polinômio canônico, ordenados por `atom_key_less`.
 * @return AtomIds únicos ordenados; vazio se o polinômio for vazio ou só constante.
 */
std::vector<AtomId> sorted_atom_keys(const CanonPoly& poly) {
  std::vector<AtomId> keys;
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono) keys.push_back(key);
  internal::small_sort(keys.begin(), keys.end(),
                       [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

/**
 * @details Divide todos os coeficientes de um polinômio por um racional não nulo.
 * @note Pré-condição: `divisor` não é zero.
 */
CanonPoly poly_div_by_constant(const CanonPoly& poly, const Rational& divisor) {
  CanonPoly out;
  for (const auto& [mono, coeff] : poly)
    out.emplace(mono, Rational(coeff.numerator() * divisor.denominator(),
                               coeff.denominator() * divisor.numerator()));
  return out;
}

// poly_monomial_content / mono_common_factor / poly_div_by_monomial acima vivem no
// namespace symmath (fora do anonimo): declarados em poly_canon.hpp, usados por
// algebra/simplify e algebra/simplify_detail. rat_div segue interno.
namespace {

/**
 * @details Divide dois racionais pela aritmética privada.
 */
Rational rat_div(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator(), a.denominator() * b.numerator());
}

}  // namespace

/**
 * @details Soma dois racionais pela aritmética canônica única.
 */
Rational canon_rat_add(const Rational& a, const Rational& b) { return rat_add(a, b); }

/**
 * @details Subtrai dois racionais pela aritmética canônica única.
 */
Rational canon_rat_sub(const Rational& a, const Rational& b) {
  return canon_rat_add(a, canon_rat_neg(b));
}

/**
 * @details Nega um racional pela aritmética canônica única.
 */
Rational canon_rat_neg(const Rational& a) { return rat_neg(a); }

/**
 * @details Multiplica dois racionais pela aritmética canônica única.
 */
Rational canon_rat_mul(const Rational& a, const Rational& b) { return rat_mul(a, b); }

/**
 * @details Divide dois racionais pela aritmética canônica única.
 * @return Quociente, ou std::nullopt quando `b` é zero.
 */
std::optional<Rational> canon_rat_div(const Rational& a, const Rational& b) {
  if (b.is_zero()) return std::nullopt;
  return rat_div(a, b);
}

/**
 * @details Calcula a chave-átomo textual de um átomo expressional (Symbol, Constant ou Fn).
 * @return Chave textual, ou std::nullopt fora dessas formas ou quando o orçamento se esgota.
 */
std::optional<std::string> canon_atom_key(const Expression& atom, CanonBudget& budget) {
  auto lease = budget.lease(budget.remaining());
  return canon_atom_key(atom, lease);
}

std::optional<std::string> canon_atom_key(const Expression& atom, BudgetLease& lease) {
  const auto type = atom.type();
  if (type != identity_of(AtomicNodeType::Symbol) && type != identity_of(AtomicNodeType::Constant) && type != identity_of(FunctionalNodeType::Fn))
    return std::nullopt;   // gate histórico de atom_key, preservado
  const auto id = derive_atom_id(atom, lease, nullptr);
  if (!id) return std::nullopt;
  // Borda string ISOLADA: contrato público optional<string> inalterado; o texto vem da tabela
  // inversa do interner (única verdade), não de recomposição.
  return std::string(atom_key_text(*id));
}

/**
 * @details Lê a forma de torre (u^r)^n como o par (u, r·n) com produto exato de racionais.
 * @return Par (base, expoente combinado), ou std::nullopt quando não é torre sintática ou o expoente interno não é racional.
 */
std::optional<std::pair<Expression, Rational>>
canon_tower_read(const Expression& expr, const Rational& outer_exponent) {
  if (ast_arg_count(expr) != 2 || ast_arg_at(expr, 0).type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  const Expression inner = ast_arg_at(expr, 0);
  if (ast_arg_count(inner) != 2) return std::nullopt;
  const auto inner_exp = ast_arg_at(inner, 1).try_rational();
  if (!inner_exp) return std::nullopt;
  return std::make_pair(ast_arg_at(inner, 0), canon_rat_mul(*inner_exp, outer_exponent));
}

// Resultado de um passo da divisão polinomial: quociente/resto ATUALIZADOS mesmo em
// falha tardia (o produto do termo pode estourar o orçamento depois de o quociente
// ter avançado), com `ok()` indicando se o termo líder foi zerado.
struct DivisionStepResult {
  CanonPoly quotient;
  CanonPoly remainder;
  bool succeeded = false;
  bool ok() const noexcept { return succeeded; }
};

/**
 * @details Executa um passo da divisão polinomial, zerando o termo líder do resto com um termo de quociente.
 * @return Resultado com quociente/resto atualizados; `ok()` falso quando o líder do denominador não divide o do resto ou o orçamento se esgota (nesse caso o quociente pode já ter avançado, o resto fica intacto).
 */
DivisionStepResult division_step(const CanonPoly& quotient, const CanonPoly& remainder,
                                 const CanonPoly& denominator, BudgetLease& lease) {
  const auto rest_lead = canon_poly_lead_mono(remainder);
  const auto den_lead = canon_poly_lead_mono(denominator);
  if (!rest_lead || !den_lead) return DivisionStepResult{quotient, remainder, false};
  if (!mono_divides(*den_lead, *rest_lead)) return DivisionStepResult{quotient, remainder, false};
  const Rational scale = rat_div(remainder.at(*rest_lead), denominator.at(*den_lead));
  const MonoKey shift = mono_quotient(*rest_lead, *den_lead);
  CanonPoly next_quotient = canon_poly_add(quotient, single_monomial(shift, scale));
  const auto product = canon_poly_mul(single_monomial(shift, scale), denominator, lease);
  if (!product) return DivisionStepResult{std::move(next_quotient), remainder, false};
  return DivisionStepResult{std::move(next_quotient),
                            canon_poly_sub(remainder, *product), true};
}

/**
 * @details Divide um polinômio canônico por outro por termo líder na ordem léxica de MonoKey.
 * @return Par (quociente, resto), ou std::nullopt quando o denominador é zero ou o orçamento se esgota.
 */
std::optional<std::pair<CanonPoly, CanonPoly>>
canon_poly_div(const CanonPoly& numerator, const CanonPoly& denominator, CanonBudget& budget) {
  auto lease = budget.lease(budget.remaining());
  return canon_poly_div(numerator, denominator, lease);
}

std::optional<std::pair<CanonPoly, CanonPoly>>
canon_poly_div(const CanonPoly& numerator, const CanonPoly& denominator, BudgetLease& lease) {
  if (canon_is_zero(denominator) || !lease.spend(1)) return std::nullopt;
  CanonPoly quotient;
  CanonPoly remainder = numerator;
  // Cada passo destrói o termo líder em ordem léxica decrescente e custa 1
  // unidade DA FATIA (nunca `limit + 1`: o laço não pode rodar além do que
  // esta fatia reservou, mesmo quando division_step não gasta via mul).
  while (!canon_is_zero(remainder)) {
    if (!lease.spend(1)) break;
    auto step = division_step(quotient, remainder, denominator, lease);
    quotient = std::move(step.quotient);
    remainder = std::move(step.remainder);
    if (!step.ok()) break;
  }
  // REVIEW(defect)[confirmed]: canon_poly_div(x^2-1, x-1, orcamento=1) -> par (quociente vazio, resto = numerador) em vez de nullopt; expected nullopt ao esgotar o orcamento (contrato no header), nao divisao parcial como sucesso.
  return std::make_pair(prune_zero(quotient), remainder);
}

/**
 * @details Converte um Rational exato para a forma Expression canônica.
 * @return Numeral inteiro para inteiros; racional(n, d) para frações.
 */
Expression canon_rat_expr(const Rational& value) {
  return value.is_integer() ? number(value.numerator())
                            : rational(value.numerator(), value.denominator());
}

/**
 * @details Achata somente nós com o head indicado (Add para termos, Mul para fatores), recursivamente.
 * @param flatten_head Head a achatar (Add ou Mul).
 * @param out Vetor de saída com os elementos achatados.
 */
void canon_flatten(const Expression& expr, NodeIdentity flatten_head, std::vector<Expression>& out) {
  if (expr.type() != flatten_head) {
    out.push_back(expr);
    return;
  }
  // [PERF] Folhas >= filhos diretos: reservar o limite inferior evita
  // crescimento geometrico do vetor em arvores rasas (caso comum).
  out.reserve(out.size() + ast_arg_count(expr));
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i)
    canon_flatten(ast_arg_at(expr, ast_arg_i), flatten_head, out);
}

namespace {

/**
 * @details Coleta os elementos achatados de uma expressão com parada precoce quando o número de folhas excederia `remaining`.
 * @param remaining Folhas ainda permitidas (teto `max` menos o já coletado pelos irmãos anteriores).
 * @return Elementos achatados, ou std::nullopt assim que uma folha excederia o teto.
 */
std::optional<std::vector<Expression>> flatten_range_collect(const Expression& expr,
                                                              NodeIdentity flatten_head,
                                                              std::size_t remaining) {
  if (expr.type() != flatten_head) {
    if (remaining == 0) return std::nullopt;   // teto estourado: aborta sem tocar no resto
    return std::vector<Expression>{expr};
  }
  std::vector<Expression> out;
  std::size_t budget = remaining;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    auto child = flatten_range_collect(ast_arg_at(expr, ast_arg_i), flatten_head, budget);
    if (!child) return std::nullopt;
    budget -= child->size();
    out.insert(out.end(), std::make_move_iterator(child->begin()),
               std::make_move_iterator(child->end()));
  }
  return std::move(out);
}

}  // namespace

/**
 * @details Achata somente nós com o head indicado, abortando cedo quando o número de folhas excede `max`.
 * @return Elementos achatados somente se o total final está em [min, max]; std::nullopt caso contrário.
 */
std::optional<std::vector<Expression>> canon_flatten_range(const Expression& expr,
                                                           NodeIdentity flatten_head,
                                                           std::size_t min, std::size_t max) {
  if (min > max) return std::nullopt;
  auto out = flatten_range_collect(expr, flatten_head, max);
  if (!out || out->size() < min) return std::nullopt;
  return std::move(out);
}

namespace {

/**
 * @details Calcula o grau total de um monômio, a soma de todos os seus expoentes.
 */
long long total_degree_of(const MonoKey& mono) {
  long long degree = 0;
  for (const auto& pair : mono) degree += pair.second;
  return degree;
}

/**
 * @details Renderiza um monômio como produto concreto, precedido do coeficiente quando diferente de 1.
 * @return Produto, ou std::nullopt quando algum átomo não está registrado em `atoms`.
 */
std::optional<Expression> render_monomial(const MonoKey& mono, const Rational& coeff,
                                          const CanonAtoms& atoms) {
  std::vector<Expression> factors;
  factors.reserve(mono.size() + (coeff.is_one() ? 0u : 1u));
  if (!coeff.is_one()) factors.push_back(canon_rat_expr(coeff));
  for (const auto& pair : mono) {
    // [A.9/L-STRINGS P1] CanonAtoms keyed por AtomId: lookup direto pelo id do monômio,
    // sem resolução de texto (a ordem continua por conteúdo via AtomKeyLess).
    const auto found = atoms.find(pair.first);
    if (found == atoms.end()) return std::nullopt;
    factors.push_back(pair.second == 1u ? found->second
                                       : make_pow(found->second, number(static_cast<long long>(pair.second))));
  }
  if (factors.empty()) return number(1);
  if (factors.size() == 1) return factors.front();
  return make_mul(factors);
}

}  // namespace

/**
 * @details Renderiza um polinômio canônico concreto de forma determinística, na ordem indicada.
 * @param order AtomKey (crescente por chave) ou DegreeDesc (grau total decrescente).
 * @return Expressão renderizada, ou std::nullopt quando algum átomo não está registrado em `atoms`.
 */
std::optional<Expression> canon_render(const CanonPoly& poly, const CanonAtoms& atoms,
                                       CanonRenderOrder order) {
  if (canon_is_zero(poly)) return number(0);
  std::vector<std::pair<MonoKey, Rational>> ordered(poly.begin(), poly.end());
  if (order == CanonRenderOrder::DegreeDesc)
    internal::small_sort(ordered.begin(), ordered.end(),
                     [](const auto& left, const auto& right) {
                       const long long by_degree =
                           total_degree_of(left.first) - total_degree_of(right.first);
                       return by_degree != 0 ? by_degree > 0 : left.first > right.first;
                     });
  std::vector<Expression> terms;
  terms.reserve(ordered.size());
  for (const auto& entry : ordered) {
    const auto rendered = render_monomial(entry.first, entry.second, atoms);
    if (!rendered) return std::nullopt;
    terms.push_back(*rendered);
  }
  if (terms.size() == 1) return terms.front();
  return make_add(terms);
}

// --- [extensão integracoes-tecnicas L1] Funções racionais canônicas num/den -----------------
//
// decomposição SOMENTE por formas exatas: átomos e somas/produtos/potências INTEIRAS de
// polynomializáveis. Expoente fracionário/irracional vira átomo opaco (a chave estrutural do nó
// inteiro entra na chave-átomo), preservando soundness por homomorfismo de substituição.
namespace {

/**
 * @details Lê um racional como expoente inteiro de sinal livre cabível em monômio.
 * @return Valor inteiro, ou std::nullopt para denominador diferente de 1, valor fora de long long ou acima do teto anti-soufflement.
 */
std::optional<long long> rat_is_integer_exp(const Rational& value) {
  if (!(value.denominator() == rat_one())) return std::nullopt;
  const Integer& n = value.numerator();
  if (!n.fits_long_long()) return std::nullopt;
  const long long exponent = n.to_long_long();
  if (exponent < -kMaxMonomialExponent || exponent > kMaxMonomialExponent) return std::nullopt;
  return exponent;
}

/**
 * @details Normaliza um nó não decomponível como átomo opaco de um único monômio.
 * @return Polinômio de um monômio, ou std::nullopt quando a derivação de átomo falha por orçamento.
 */
std::optional<CanonPoly> opaque_atom(const Expression& expr, BudgetLease& lease,
                                     CanonAtoms* registry) {
  const auto atom = derive_atom_id(expr, lease, registry);
  if (!atom) return std::nullopt;
  CanonPoly result;
  result.emplace(mono_single(*atom), rat_one());
  return result;
}

/**
 * @details Soma duas formas racionais canônicas por produto cruzado, (na/da) + (nb/db) = (na·db + nb·da)/(da·db).
 * @return Soma, ou std::nullopt quando o orçamento se esgota.
 */
std::optional<CanonRatForm> rat_add_forms(const CanonRatForm& left, const CanonRatForm& right,
                                          BudgetLease& lease) {
  const auto numer = canon_poly_mul(left.num, right.den, lease);
  const auto cross = canon_poly_mul(right.num, left.den, lease);
  const auto denom = canon_poly_mul(left.den, right.den, lease);
  if (!numer || !cross || !denom) return std::nullopt;
  CanonRatForm merged;
  merged.num = canon_poly_add(*numer, *cross);
  merged.den = prune_zero(*denom);
  return merged;
}

/**
 * @details Constrói uma forma racional canônica constante a partir de um racional.
 * @return Forma com denominador 1 e numerador vazio quando o valor é zero.
 */
CanonRatForm rat_unit(const Rational& value) {   // [CONSTREF] só lê; cópia do param eliminada (emplace copia uma vez)
  CanonRatForm form;
  if (!value.is_zero()) form.num.emplace(MonoKey{}, value);
  form.den = poly_one();
  return form;
}

std::optional<CanonRatForm> rat_of(const Expression& expr, const Assumptions& assumptions,
                                   BudgetLease& lease, CanonAtoms* registry);

/**
 * @details Normaliza uma soma de termos como forma racional canônica, somando as normalizações de cada termo.
 * @return Soma, ou std::nullopt quando algum termo não é normalizável.
 */
std::optional<CanonRatForm> rat_of_sum(const std::vector<Expression>& terms,
                                       const Assumptions& assumptions, BudgetLease& lease,
                                       CanonAtoms* registry) {
  CanonRatForm acc = rat_unit(Rational{0});   // zero: {vazio, um}
  for (const Expression& term : terms) {
    const auto part = rat_of(term, assumptions, lease, registry);
    if (!part) return std::nullopt;
    const auto merged = rat_add_forms(acc, *part, lease);
    if (!merged) return std::nullopt;
    acc = *merged;
  }
  return acc;
}

/**
 * @details Normaliza um produto de fatores como forma racional canônica, validando todos os fatores antes de multiplicar.
 * @return Produto, ou std::nullopt quando algum fator não é normalizável ou o orçamento se esgota.
 */
std::optional<CanonRatForm> rat_of_product(const std::vector<Expression>& factors,
                                           const Assumptions& assumptions, BudgetLease& lease,
                                           CanonAtoms* registry) {
  CanonRatForm acc;
  acc.num = poly_one();
  acc.den = poly_one();
  for (const Expression& factor : factors) {
    const auto part = rat_of(factor, assumptions, lease, registry);
    if (!part) return std::nullopt;           // TODOS os fatores validados antes de absorver zero
    const auto numer = canon_poly_mul(acc.num, part->num, lease);
    const auto denom = canon_poly_mul(acc.den, part->den, lease);
    if (!numer || !denom) return std::nullopt;
    acc.num = prune_zero(*numer);
    acc.den = prune_zero(*denom);
  }
  return acc;
}

// --- [BUG-21] Fusão base^a·base^b → base^{a+b} com expoentes RACIONAIS da MESMA base --------
// SOMNESSSE: vale INCONDICIONALMENTE DENTRO do domínio declarado positive(base): lá todas as
// convenções de potência coincidem (x^r = e^{r·ln x}), a soma de expoentes é EXATA
// (canon_rat_add) e positive ⇒ nonzero — cobre base=0 e a armadilha DEC-09/x^0 (u^0=1 só com
// Nonzero(u); a hipótese positiva o fornece). SEM hypothesis não funde: fora de ℝ⁺ as
// convenções de ramo podem divergir entre fatores (raiz real ímpar × principal), exatamente a
// regra pré-ratificada da fusão de torres BUG-20 (expoente fracionário exige positive(base)).
struct PowGroup {
  std::vector<std::size_t> slots; // TODAS as posições dos fatores da mesma base na saída
  Expression base;         // base comum (estrutura igual via expr_equal)
  Rational sum{0};         // soma exata dos expoentes do grupo
  bool fraction_seen;      // só com ≥1 expoente NÃO-inteiro o grupo commita (inteiros já
                           // fundem via int_pow — goldens inteiros intactos)
};

/**
 * @details Extrai (base, expoente racional) de um fator participável: Pow com expoente racional, ou Symbol/Constant como expoente implícito 1.
 * @return Par (base, expoente), ou std::nullopt fora dessas formas.
 */
std::optional<std::pair<Expression, Rational>> rational_pow_parts(const Expression& factor) {
  if (factor.type() == identity_of(AtomicNodeType::Symbol) || factor.type() == identity_of(AtomicNodeType::Constant))
    return std::make_pair(factor, Rational{1});
  if (factor.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(factor) != 2) return std::nullopt;
  const auto exponent = ast_arg_at(factor, 1).try_rational();
  if (!exponent) return std::nullopt;
  return std::make_pair(ast_arg_at(factor, 0), *exponent);
}

/**
 * @details Testa se uma base é o literal racional zero.
 * @return Verdadeiro para o racional 0.
 */
bool base_is_zero_literal(const Expression& base) {
  const auto value = base.try_rational();
  return value && value->is_zero();   // 0^{a}·0^{b}: fora do domínio mesmo sob hypothesis
}

/**
 * @details Constrói o fator fundido de um grupo de potências da mesma base pelo expoente somado.
 * @return A base pura quando a soma é 1, 1 quando é zero, senão pow(base, soma).
 */
Expression merged_power_factor(const Expression& base, const Rational& total) {
  if (total.is_one()) return base;
  if (total.is_zero()) return number(1);
  return make_pow(base, canon_rat_expr(total));
}

/**
 * @details Funde grupos de potências da mesma base com expoentes racionais sob positividade declarada da base.
 * @return Fatores achatados com os grupos fundidos (demais slots viram 1), inalterados quando não há grupo fundível.
 */
std::vector<Expression> fold_same_base_powers(const std::vector<Expression>& factors,
                                              const Assumptions& assumptions) {
  std::vector<Expression> out = factors;
  std::vector<PowGroup> groups;
  for (std::size_t index = 0; index < factors.size(); ++index) {
    const auto parts = rational_pow_parts(factors[index]);
    if (!parts) continue;
    PowGroup* group = nullptr;
    for (PowGroup& candidate : groups)
      if (expr_equal(candidate.base, parts->first)) group = &candidate;
    if (group == nullptr) {
      groups.push_back(PowGroup{std::vector<std::size_t>{index}, parts->first,
                                parts->second, !parts->second.is_integer()});
      continue;
    }
    if (!assumptions.has_positive(group->base) || base_is_zero_literal(group->base)) continue;
    group->slots.push_back(index);
    group->sum = canon_rat_add(group->sum, parts->second);
    group->fraction_seen = group->fraction_seen || !parts->second.is_integer();
  }
  // Commit: PRIMEIRO slot recebe o fator fundido; demais viram 1 (absorvidos pelo produto).
  for (PowGroup& group : groups)
    if (group.slots.size() >= 2 && group.fraction_seen) {
      out[group.slots.front()] = merged_power_factor(group.base, group.sum);
      for (std::size_t i = 1; i < group.slots.size(); ++i) out[group.slots[i]] = number(1);
    }
  return out;
}

/**
 * @details Normaliza um nó Pow como forma racional canônica: expoentes inteiros elevam/invertem num/den, fracionários viram átomos opacos.
 * @return Forma racional, ou std::nullopt quando o denominador resultante seria zero ou o orçamento se esgota.
 */
std::optional<CanonRatForm> rat_of_pow(const Expression& expr, const Assumptions& assumptions,
                                       BudgetLease& lease, CanonAtoms* registry) {
  // [BUG-22] Fold LITERAL: base 0 com expoente RACIONAL > 0 vale 0 em QUALQUER ramo
  // (0^{p/q}=0 e incondicional p/ p/q>0). Expoente <= 0 segue intacto (0^0 pertence a
  // DEC-09/DEC-13 — recusado em toda parte; 0^{-n} permanece ausencia honesta); base
  // simbolica nao e tocada aqui (zero-set de radicais vive no canal cond_equal do solver).
  if (ast_arg_count(expr) == 2 && base_is_zero_literal(ast_arg_at(expr, 0))) {
    const auto value = ast_arg_at(expr, 1).try_rational();
    if (value && value->sign() > 0) return CanonRatForm{CanonPoly{}, poly_one()};
  }
  const auto exponent_opt = ast_arg_count(expr) == 2 &&
                                ast_arg_at(expr, 1).type() == identity_of(NumericNodeType::Rational)
                                ? rat_is_integer_exp(ast_arg_at(expr, 1).rational_value())
                                : std::nullopt;
  if (!exponent_opt) {
    const auto atom = opaque_atom(expr, lease, registry);
    if (!atom) return std::nullopt;
    return CanonRatForm{*atom, poly_one()};   // expoente fracionário: átomo opaco
  }
  long long exponent = *exponent_opt;
  // Fusão de torre ((u^r)^n ≡ u^{r·n}): sound INCONDICIONAL porque n é INTEIRO (não cruza
  // cortes de ramo). Expoente fundido inteiro reescreve a base; o fracionário vira átomo com a
  // MESMA chave estrutural de pow(u, r·n) direto — fecha a prova (√Q)^{-1} ≡ Q^{-1/2} que as
  // primitivas arcsin/log com raiz produzem ao derivar (G&R 2.2xx / níveis L6).
  // A LEITURA da torre é única: canon_tower_read (compartilhada com o motor transcendental).
  Expression base_node = ast_arg_at(expr, 0);
  if (const auto tower = canon_tower_read(expr, Rational(exponent))) {
    const Rational merged = tower->second;
    if (merged.is_integer() && merged.numerator().fits_long_long()) {
      base_node = tower->first;
      exponent = merged.numerator().to_long_long();
    } else if (const auto atom =
                   opaque_atom(make_pow(tower->first, canon_rat_expr(merged)), lease, registry))
      return CanonRatForm{*atom, poly_one()};
  }
  const auto base = rat_of(base_node, assumptions, lease, registry);
  if (!base) return std::nullopt;
  const long long magnitude = exponent < 0 ? -exponent : exponent;
  const auto up = int_pow(exponent < 0 ? base->den : base->num, magnitude, lease);
  const auto down = int_pow(exponent < 0 ? base->num : base->den, magnitude, lease);
  if (!up || !down || down->empty()) return std::nullopt;
  CanonRatForm powered;
  powered.num = prune_zero(*up);
  powered.den = prune_zero(*down);
  return powered;
}

/**
 * @details Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos.
 * @return Forma racional, ou std::nullopt para formas fora do domínio ou orçamento esgotado.
 */
std::optional<CanonRatForm> rat_of(const Expression& expr, const Assumptions& assumptions,
                                   BudgetLease& lease, CanonAtoms* registry) {
  if (expr.is_null() || !lease.spend(1)) return std::nullopt;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational:
          return rat_unit(expr.rational_value());
        case NumericNodeType::Complex: {
          // Espelha canon_polynomial: Complex(a,b) com partes racionais = a + b·I
          // (I como átomo); partes não-racionais: ausência honesta.
          if (ast_arg_count(expr) != 2) return std::nullopt;
          const auto re = ast_arg_at(expr, 0).try_rational();
          const auto im = ast_arg_at(expr, 1).try_rational();
          if (!re || !im) return std::nullopt;
          std::vector<Expression> terms;
          if (!re->is_zero()) terms.push_back(canon_rat_expr(*re));
          if (!im->is_zero()) terms.push_back(make_mul({canon_rat_expr(*im), imaginary_unit()}));
          if (terms.empty()) return CanonRatForm{CanonPoly{}, poly_one()};
          return rat_of(terms.size() == 1 ? terms.front() : make_add(terms), assumptions, lease,
                        registry);
        }
        case NumericNodeType::Approximate:
          return std::nullopt;   // Numeric/Lambda/Apply/Hold/...: ausência honesta (NS-05)
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: {
          const auto atom = atom_poly(expr, lease, registry);
          if (!atom) return std::nullopt;
          return CanonRatForm{*atom, poly_one()};
        }
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> terms;
          canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
          return rat_of_sum(terms, assumptions, lease, registry);
        }
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> factors;
          canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
          // [BUG-21] fusão de potências fracionárias da mesma base sob positive(base) DECLARADA
          // (camada única: a forma normalizada já nasce com os expoentes somados — sem segunda verdade).
          return rat_of_product(fold_same_base_powers(factors, assumptions), assumptions, lease,
                                registry);
        }
        case AlgebraicNodeType::Pow:
          return rat_of_pow(expr, assumptions, lease, registry);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn: {
          const auto atom = atom_poly(expr, lease, registry);
          if (!atom) return std::nullopt;
          return CanonRatForm{*atom, poly_one()};
        }
        case FunctionalNodeType::Lambda:
          return std::nullopt;   // Numeric/Lambda/Apply/Hold/...: ausência honesta (NS-05)
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // demais identidades fora do domínio
}

}  // namespace

/**
 * @details Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos.
 * @return Forma racional, ou std::nullopt para formas fora do domínio ou orçamento esgotado.
 */
std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                CanonBudget& budget) {
  auto lease = budget.lease(budget.remaining());
  return canon_rational_form(expr, assumptions, lease);
}

std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                BudgetLease& lease) {
  return rat_of(expr, assumptions, lease, nullptr);
}

/**
 * @details Normaliza uma expressão como forma racional canônica, registrando cada átomo (inclusive opacos) quando o registro não é nulo.
 * @return Forma racional, ou std::nullopt para formas fora do domínio ou orçamento esgotado.
 */
std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                CanonBudget& budget, CanonAtoms* registry) {
  auto lease = budget.lease(budget.remaining());
  return canon_rational_form(expr, assumptions, lease, registry);
}

std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                BudgetLease& lease, CanonAtoms* registry) {
  return rat_of(expr, assumptions, lease, registry);
}

/**
 * @details Testa se uma forma racional canônica é identicamente zero.
 * @return Verdadeiro quando o numerador é identicamente nulo.
 */
bool canon_rat_form_is_zero(const CanonRatForm& form) { return canon_is_zero(form.num); }

/**
 * @details Eleva um polinômio canônico a forma racional com denominador 1.
 * @return Forma racional num = `numerator`, den = 1.
 */
CanonRatForm canon_rat_form_from_poly(const CanonPoly& numerator) {
  return CanonRatForm{numerator, poly_one()};
}

/**
 * @details Multiplica duas formas racionais canônicas, multiplicando numeradores e denominadores.
 * @return Produto, ou std::nullopt quando o orçamento se esgota.
 */
std::optional<CanonRatForm>
canon_rat_form_product(const CanonRatForm& left, const CanonRatForm& right, CanonBudget& budget) {
  auto lease = budget.lease(budget.remaining());
  return canon_rat_form_product(left, right, lease);
}

std::optional<CanonRatForm>
canon_rat_form_product(const CanonRatForm& left, const CanonRatForm& right, BudgetLease& lease) {
  auto numer = canon_poly_mul(left.num, right.num, lease);
  auto denom = canon_poly_mul(left.den, right.den, lease);
  if (!numer || !denom) return std::nullopt;
  return CanonRatForm{*numer, *denom};
}

/**
 * @details Divide duas formas racionais canônicas.
 * @return Quociente, ou std::nullopt quando o denominador é zero ou o orçamento se esgota.
 */
std::optional<CanonRatForm>
canon_rat_form_quotient(const CanonRatForm& left, const CanonRatForm& right, CanonBudget& budget) {
  auto lease = budget.lease(budget.remaining());
  return canon_rat_form_quotient(left, right, lease);
}

std::optional<CanonRatForm>
canon_rat_form_quotient(const CanonRatForm& left, const CanonRatForm& right, BudgetLease& lease) {
  if (canon_rat_form_is_zero(right)) return std::nullopt;   // divisão por zero: ausência
  auto numer = canon_poly_mul(left.num, right.den, lease);
  auto denom = canon_poly_mul(left.den, right.num, lease);
  if (!numer || !denom) return std::nullopt;
  return CanonRatForm{*numer, *denom};
}

/**
 * @details Subtrai duas formas racionais canônicas por produto cruzado sobre denominador comum.
 * @return Diferença, ou std::nullopt quando o orçamento se esgota.
 */
std::optional<CanonRatForm>
canon_rat_form_difference(const CanonRatForm& left, const CanonRatForm& right,
                          CanonBudget& budget) {
  auto lease = budget.lease(budget.remaining());
  return canon_rat_form_difference(left, right, lease);
}

std::optional<CanonRatForm>
canon_rat_form_difference(const CanonRatForm& left, const CanonRatForm& right,
                          BudgetLease& lease) {
  auto lhs = canon_poly_mul(left.num, right.den, lease);   // L − R sobre denominador comum
  auto rhs = canon_poly_mul(right.num, left.den, lease);
  auto denom = canon_poly_mul(left.den, right.den, lease);
  if (!lhs || !rhs || !denom) return std::nullopt;
  return CanonRatForm{canon_poly_sub(*lhs, *rhs), *denom};
}

/**
 * @details Prova a equivalência de duas expressões por produto cruzado de suas formas racionais normalizadas.
 * @return Verdadeiro quando num_l·den_r − num_r·den_l é identicamente nulo; falso quando não provado.
 */
bool canon_rat_functions_equal(const Expression& left, const Expression& right,
                               const Assumptions& assumptions, CanonBudget& budget) {
  // Uma fatia para a operação inteira (ambos os lados na mesma fatia: o
  // gasto total fica limitado e atribuível a esta fatia, não a dois pools).
  auto lease = budget.lease(budget.remaining());
  return canon_rat_functions_equal(left, right, assumptions, lease);
}

bool canon_rat_functions_equal(const Expression& left, const Expression& right,
                               const Assumptions& assumptions, BudgetLease& lease) {
  const auto lhs = rat_of(left, assumptions, lease, nullptr);
  const auto rhs = rat_of(right, assumptions, lease, nullptr);
  if (!lhs || !rhs) return false;
  const auto across = canon_poly_mul(lhs->num, rhs->den, lease);
  const auto back = canon_poly_mul(rhs->num, lhs->den, lease);
  if (!across || !back) return false;
  return canon_is_zero(canon_poly_sub(*across, *back));
}


// --- corpos inline extraídos do header (declarações ficam no .hpp) ---

/**
 * @details Compara dois monômios lexicograficamente pelo conteúdo de suas chaves-átomo e expoentes.
 * @return Verdadeiro quando a primeira diferença decide `left` antes de `right`; um prefixo mais curto vence.
 */
bool operator<(const MonoKey& left, const MonoKey& right) {
  const std::size_t common = left.size() < right.size() ? left.size() : right.size();
  for (std::size_t position = 0; position < common; ++position) {
    if (left[position].first != right[position].first)
      return atom_key_less(left[position].first, right[position].first);
    if (left[position].second != right[position].second)
      return left[position].second < right[position].second;
  }
  return left.size() < right.size();
}

/**
 * @details Testa a igualdade lexicográfica de dois monômios.
 * @return Verdadeiro quando átomos e expoentes coincidem em toda a sequência.
 */
bool operator==(const MonoKey& left, const MonoKey& right) {
  if (left.size() != right.size()) return false;
  for (std::size_t position = 0; position < left.size(); ++position)
    if (left[position] != right[position]) return false;
  return true;
}

/**
 * @details Testa a desigualdade lexicográfica de dois monômios.
 * @return Verdadeiro quando os monômios diferem em algum átomo ou expoente.
 */
bool operator!=(const MonoKey& left, const MonoKey& right) { return !(left == right); }

/**
 * @details Compara dois monômios lexicograficamente, invertendo a ordem de operator<.
 * @return Verdadeiro quando `right` precede `left` lexicograficamente.
 */
bool operator>(const MonoKey& left, const MonoKey& right) { return right < left; }

/**
 * @details Testa se um termo é estruturalmente nulo, incluindo produtos com fator literal zero em qualquer profundidade.
 * @return Verdadeiro para zero puro ou produto com fator zero.
 */
bool is_zero_term(const Expression& term) {
  if (term.type() == identity_of(NumericNodeType::Rational)) return term.rational_value().is_zero();
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors)
      if (factor.type() == identity_of(NumericNodeType::Rational) && factor.rational_value().is_zero()) return true;
  }
  return false;
}

/**
 * @details Achata somente nós Add de uma expressão.
 * @return Termos achatados.
 */
std::vector<Expression> flatten_add(const Expression& expr) {
  std::vector<Expression> terms;
  canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
  return terms;
}

/**
 * @details Achata somente nós Mul de uma expressão.
 * @return Fatores achatados.
 */
std::vector<Expression> flatten_mul(const Expression& expr) {
  std::vector<Expression> factors;
  canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
  return factors;
}

}  // namespace symmath

// --- [ALLOC-R1] Interner de átomos: IMPLEMENTAÇÃO ÚNICA (declaração em internal/atom_intern.hpp;
// política de identidade/ciclo de vida documentada lá).
namespace symmath {
// AtomInterner: uso so neste TU (classe movida do header; wrappers abaixo ficam em symmath).
namespace {
class AtomInterner {
 public:
  /**
   * @details Devolve a instância global do interner de átomos.
   * @return Instância única compartilhada por todo o processo.
   */
  static AtomInterner& global();

  /**
   * @details Interne a chave, inserindo-a se ausente, e devolve seu identificador estável.
   * @param key Chave a internar.
   * @return Identificador estável da chave.
   * @note Contrato single-thread: uso concorrente é proibido.
   */
  AtomId intern(std::string_view key);

  /**
   * @details Busca o identificador de uma chave sem inserí-la.
   * @param key Chave buscada.
   * @return Identificador da chave, ou std::nullopt se ela nunca foi internada.
   */
  std::optional<AtomId> find(std::string_view key) const;

  /**
   * @details Devolve o texto da chave correspondente a um identificador.
   * @param id Identificador internado.
   * @return Texto da chave associada a `id`.
   * @note Lança fora do domínio de identificadores internados.
   */
  const std::string& key_of(AtomId id) const;

  /**
   * @details Compara dois identificadores pela ordem léxica de suas chaves.
   * @return Verdadeiro quando a chave de `left` precede a de `right` na ordem léxica de std::string.
   */
  bool atom_less(AtomId left, AtomId right) const;

 private:
  flat_hash_map<AtomId> index_;
  std::deque<std::string> keys_;                       // append-only: referências estáveis
};


/**
 * @details Devolve a instância global do interner de átomos.
 * @return Instância única compartilhada por todo o processo.
 */
AtomInterner& AtomInterner::global() {
  static AtomInterner instance;   // ciclo de vida = processo; destruído na saída do programa
  return instance;
}

/**
 * @details Interne a chave, inserindo-a se ausente, e devolve seu identificador estável.
 * @param key Chave a internar.
 * @return Identificador estável da chave.
 * @note Contrato single-thread: uso concorrente é proibido.
 */
AtomId AtomInterner::intern(std::string_view key) {
  // [DONO] sem lock: engine single-thread, ESP32 não paga sincronização (contrato em atom_intern.hpp).
  // Lookup por string_view, sem cópia: hit é o caminho quente das operações canônicas.
  if (const auto found = index_.find(key)) return *found;
  // ids monotônicos NUNCA reutilizados; a chave mora no deque append-only — push_back nunca
  // move elementos guardados, logo as referências de key_of() são estáveis para sempre.
  const AtomId id = static_cast<AtomId>(keys_.size());
  keys_.push_back(std::string(key));
  index_.insert(key, id);   // ausência já provada pelo find acima: insere sempre
  return id;
}

/**
 * @details Busca o identificador de uma chave sem inserí-la.
 * @param key Chave buscada.
 * @return Identificador da chave, ou std::nullopt se ela nunca foi internada.
 */
std::optional<AtomId> AtomInterner::find(std::string_view key) const {
  return index_.find(key);
}

/**
 * @details Devolve o texto da chave correspondente a um identificador.
 * @param id Identificador internado.
 * @return Texto da chave associada a `id`.
 * @note Lança fora do domínio de identificadores internados.
 */
const std::string& AtomInterner::key_of(AtomId id) const {
  if (id >= keys_.size()) reject("internal/atom_intern: AtomId fora do domínio da tabela");
  return keys_[id];
}

/**
 * @details Compara dois identificadores pela ordem léxica de suas chaves.
 * @return Verdadeiro quando a chave de `left` precede a de `right` na ordem léxica de std::string.
 */
bool AtomInterner::atom_less(AtomId left, AtomId right) const {
  // MESMA ordem léxica histórica: operador< de std::string sobre as chaves internadas.
  return keys_[left] < keys_[right];
}

/**
 * @details Interne a chave na instância global e devolve seu identificador estável.
 * @param key Chave a internar.
 * @return Identificador estável da chave.
 */
}  // namespace (AtomInterner)

AtomId atom_intern(std::string_view key) { return AtomInterner::global().intern(key); }

/**
 * @details Busca o identificador de uma chave na instância global sem inserí-la.
 * @param key Chave buscada.
 * @return Identificador da chave, ou std::nullopt se ela nunca foi internada.
 */
std::optional<AtomId> atom_id_of(std::string_view key) { return AtomInterner::global().find(key); }

/**
 * @details Devolve o texto da chave correspondente a um identificador internado.
 * @param id Identificador internado.
 * @return Texto da chave associada a `id`.
 */
const std::string& atom_key_text(AtomId id) { return AtomInterner::global().key_of(id); }

/**
 * @details Compara dois identificadores internados pela ordem léxica de suas chaves.
 * @return Verdadeiro quando a chave de `left` precede a de `right` lexicamente.
 */
bool atom_key_less(AtomId left, AtomId right) { return AtomInterner::global().atom_less(left, right); }

/**
 * @details Testa se a chave de um identificador internado precede estritamente a de outro.
 * @return Verdadeiro apenas quando as chaves são distintas e a de `left` precede a de `right` lexicamente.
 */
bool atom_key_before(AtomId left, AtomId right) {
  return left != right && AtomInterner::global().atom_less(left, right);
}

}  // namespace symmath


// [ROM-PAS-8] Explicit instantiation matching the `extern template` declared in
// internal/poly_canon.hpp: one definition of the most duplicated internal container shape instead
// of a copy per translation unit.
template class std::vector<symmath::MonoEntry>;   // [ALLOC-R1] par-chave agora {AtomId,uint32}
template class std::vector<std::pair<symmath::MonoKey, symmath::Rational>>;
template class symmath::flat_ordered_map<symmath::MonoKey, symmath::Rational>;
template class symmath::flat_ordered_map<symmath::AtomId, symmath::Expression, symmath::AtomKeyLess>;
template class std::vector<symmath::CanonMemoEntry>;   // [ALLOC-R5] memo de derivação
