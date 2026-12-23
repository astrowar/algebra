# AUDITORIA DE STRINGS — docs/politica_strings.md (F0)

Baseline: **271 ocorrências** `grep -rn 'std::string' src include` (218 `std::string` reais + 53 `std::string_view`).
Cada ocorrência abaixo está classificada. Legenda:

- **[BORDA]** — API pública de entrada/apresentação/diagnóstico ou infra sancionada (text::*, trace, trap). PERMANECE; única área permitida.
- **[DONO-CENTRAL]** — ponto dono `src/internal/atom_intern.hpp` + registry/implementação do interner em poly_canon. O texto VIVE aqui por design (é o alvo da futura troca por char[N]).
- **[RESOLVIDO-POR-R5]** — construções transitórias eliminadas pela memoização da frente A do agente alloc-r5 (args_key/opaque_atom/RatZ). Não duplicar.
- **[INTERNO→ID]** — derivação/canonização/armazenamento: migra para transporte de AtomId/literais estáticos (F2).
- **[DEAD/REFATORÁVEL]** — removível sem substituto textual (copies/comparações que já são string_view de origem).
- **[ADIADO]** — adiado com justificativa registrada (regra do dono: entrega parcial medida > bloqueio).

## Contagem por categoria

| Categoria | Ocorrências |
|--|--:|
| [BORDA] | 119 |
| [DONO-CENTRAL] | 24 |
| [RESOLVIDO-POR-R5] | 32 |
| [INTERNO→ID] | 85 |
| [DEAD/REFATORÁVEL] | 6 |
| [ADIADO] | 5 |
| **Total** | **271** |

Arquivos classificados INTERNO→ID/R5/DONO/ADIADO+REF (os que a política quer levar a ~zero de `std::string` real):

- `src/algebra/expand_factor_detail.cpp` — 7/7
- `src/algebra/factor.cpp` — 3/3
- `src/algebra/polynomial.cpp` — 24/24
- `src/algebra/rational.cpp` — 14/14
- `src/algebra/simplify_detail.cpp` — 14/14
- `src/algebra/simplify_detail.hpp` — 7/7
- `src/calculus/calc_detail.cpp` — 4/4
- `src/calculus/integ_detail.cpp` — 1/1
- `src/calculus/integ_radical.cpp` — 3/3
- `src/calculus/limit_detail.cpp` — 10/12
- `src/calculus/series.cpp` — 1/1
- `src/core/nodes.cpp` — 2/2
- `src/linalg/eigen.cpp` — 1/2

## Catálogo completo (arquivo → ocorrências classificadas)

### `include/symmath/core/api.hpp` — [BORDA]×1


[BORDA] — comentário de API (symbol(string_view))

- `:35` `//   SYMMATH_API Expression symbol(std::string_view name);`

### `include/symmath/core/constants.hpp` — [BORDA]×1


[BORDA] — entrada por nome (view)

- `:23` `SYMMATH_API bool is_constant_named(const Expression& expression, std::string_view name);`

### `include/symmath/core/expression.hpp` — [BORDA]×5


[BORDA] — entradas por view + diagnostics name-returning views

- `:77` `SYMMATH_API FnKind fn_kind_of(std::string_view name);`
- `:79` `SYMMATH_API std::string_view fn_kind_name(FnKind kind);  // diagnostico / formatacao`
- `:82` `SYMMATH_API std::vector<std::string_view> catalog_fn_names();`
- `:200` `SYMMATH_API Expression symbol(std::string_view name);`
- `:207` `SYMMATH_API Expression constant(std::string_view name);   // pi, e, i: identidade, sem valor`

### `include/symmath/core/failure_matrix.hpp` — [BORDA]×1


[BORDA] — failure_matrix_as_text — apresentação

- `:264` `SYMMATH_API std::string failure_matrix_as_text();`

### `include/symmath/core/format.hpp` — [BORDA]×6


[BORDA] — format/join — borda de apresentação DECLARADA

- `:21` `SYMMATH_API std::string format(const Expression& expression);`
- `:24` `SYMMATH_API std::string format(const Assumption& assumption);`
- `:26` `SYMMATH_API std::string format(const Assumptions& assumptions);`
- `:35` `// Mesma garantia para hipóteses: em alvo embarcado, imprimir conjunção não deveria exigir std::string.`
- `:41` `SYMMATH_API std::string join(const std::initializer_list<Expression>& expressions,`
- `:42` `const std::string& separator = "\n");`

### `include/symmath/core/head.hpp` — [BORDA]×1


[BORDA] — head_kind_name view

- `:53` `SYMMATH_API std::string_view head_kind_name(HeadKind kind);  // diagnostico`

### `include/symmath/core/identifier.hpp` — [BORDA]×9


[BORDA] — tipo Identifier: rationale do buffer fixo + comparações por view — NÃO usa std::string (precedente positivo da política)

- `:3` `// Por que buffer fixo em vez de std::string: um símbolo é o tipo mais frequente da árvore, e cada`
- `:4` `// std::string carrega ponteiro/capacidade/tamanho além do SSO — na prática, uma alocação por nome`
- `:36` `SYMMATH_API Identifier(std::string_view text, Origin origin = Origin::User);`
- `:44` `SYMMATH_API std::string_view text() const { return std::string_view(data_, length_); }`
- `:49` `std::string_view(a.data_, a.length_) == std::string_view(b.data_, b.length_);`
- `:53` `if (const int order = std::string_view(a.data_, a.length_).compare(`
- `:54` `std::string_view(b.data_, b.length_)); order != 0)`
- `:66` `SYMMATH_API std::string_view identifier_text(const Identifier& id);`
- `:76` `for (const char c : std::string_view(id.data(), id.length()))`

### `include/symmath/core/integer.hpp` — [BORDA]×2


[BORDA] — from_decimal/to_decimal — bordas de parse/apresentação

- `:113` `SYMMATH_API static Integer from_decimal(std::string_view digits);`
- `:144` `SYMMATH_API std::string to_decimal() const;`

### `include/symmath/core/numeric_value.hpp` — [BORDA]×2


[BORDA] — to_string — apresentação

- `:21` `/* [PORT-Msvc] to_string() devolve std::string, mas o cabecalso so includia <string_view>: sob MSVC`
- `:56` `SYMMATH_API std::string to_string(unsigned decimals = 6) const;`

### `include/symmath/core/trap.hpp` — [BORDA]×1


[BORDA] — reject(view) — borda de recusa

- `:23` `SYMMATH_API [[noreturn]] void reject(std::string_view context);`

### `include/symmath/engine/patterns.hpp` — [BORDA]×1


[BORDA] — format(MatchResult) — formatação

- `:127` `SYMMATH_API std::string format(const MatchResult& result);  // borda: formatacao`

### `src/algebra/expand_factor_detail.cpp` — [INTERNO→ID]×7


[INTERNO→ID] — map<string,ll>/params chave-átomo sobre CanonPoly — consome atom_key_text/atom_intern

- `:174` `std::map<std::string, long long> distinct_atoms(const CanonPoly& poly) {`
- `:175` `std::map<std::string, long long> atoms;`
- `:186` `bool to_dense(const CanonPoly& poly, const std::string& atom, std::vector<Rational>* out) {`
- `:206` `CanonPoly canon_from_dense(const std::string& atom, const std::vector<Rational>& coeffs) {`
- `:454` `CanonPoly linear_piece(const std::string& atom, long long q, long long p) {`
- `:461` `void univariate_factor(const CanonPoly& poly, const std::string& atom, CanonBudget& budget,`
- `:504` `const std::map<std::string, long long> atoms = distinct_atoms(poly);`

### `src/algebra/factor.cpp` — [INTERNO→ID]×3


[INTERNO→ID] — variable_atom_key/min_exponent/strip_var_power transportam string-chave

- `:79` `std::optional<std::string> variable_atom_key(const Expression& variable,`
- `:93` `long long min_exponent_of(const CanonPoly& poly, const std::string& atom) {`
- `:107` `CanonPoly strip_var_power(const CanonPoly& poly, const std::string& atom, long long power,`

### `src/algebra/polynomial.cpp` — [INTERNO→ID]×24


[INTERNO→ID] — sorted_variables/mono_rest/exponent/shared/param_main keyed por texto — maior consumidor após poly_canon

- `:66` `std::optional<std::string> atom_of(const Expression& variable) {`
- `:75` `std::optional<MonoKey> mono_rest_for(const MonoKey& mono, const std::string& key, long long n) {`
- `:94` `std::optional<CanonPoly> accumulate_coefficient(const CanonPoly& poly, const std::string& key,`
- `:110` `std::vector<std::string> sorted_variables(const CanonPoly& poly) {`
- `:111` `std::vector<std::string> keys;`
- `:120` `long long exponent_of_variable(const MonoKey& mono, const std::string& key) {`
- `:127` `std::optional<std::string> shared_atom_key(const CanonPoly& lhs, const CanonPoly& rhs) {`
- `:128` `const std::vector<std::string> left = sorted_variables(lhs);`
- `:129` `const std::vector<std::string> right = sorted_variables(rhs);`
- `:130` `std::optional<std::string> shared;`
- `:131` `for (const std::string& key : left)`
- `:205` `std::optional<PVoly> pv_split(const CanonPoly& poly, const std::string& key, CanonBudget& budget) {`
- `:297` `std::optional<Expression> pv_render(const PVoly& poly, const std::string& key,`
- `:373` `std::optional<Expression> collect_powers(const PolyContext& context, const std::string& key,`
- `:490` `const std::vector<std::string> variables = sorted_variables(context->poly);`
- `:494` `for (const std::string& variable : variables)`
- `:594` `std::vector<std::string> keys = sorted_variables(lhs);`
- `:595` `const std::vector<std::string> more = sorted_variables(rhs);`
- `:604` `std::optional<std::string> param_main_key(const CanonPoly& lhs, const CanonPoly& rhs) {`
- `:605` `const std::vector<std::string> left = sorted_variables(lhs);`
- `:606` `const std::vector<std::string> right = sorted_variables(rhs);`
- `:607` `std::optional<std::string> best;`
- `:609` `for (const std::string& key : left)`
- `:844` `const std::string& key, const AtomMap& atoms) {`

### `src/algebra/rational.cpp` — [INTERNO→ID]×14


[INTERNO→ID] — canon_keys/sole_symbol/apart threads de string-chave

- `:81` `std::vector<std::string> canon_keys(const CanonPoly& poly) {`
- `:82` `std::vector<std::string> keys;`
- `:100` `const std::vector<std::string> keys = canon_keys(*poly);`
- `:117` `std::optional<std::string> sole_symbol_key(const AtomMap& atoms) {`
- `:118` `std::optional<std::string> found;`
- `:129` `const std::string& variable_key,`
- `:156` `const std::string& key,`
- `:185` `const std::string& key,`
- `:207` `std::size_t index, const std::string& variable_key,`
- `:230` `const std::string& variable_key) {`
- `:265` `const std::string& key, long long degree,`
- `:284` `const std::string& key, const AtomMap& atoms) {`
- `:304` `Tagged apart_tagged(const Expression& expression, const std::optional<std::string>& forced_key) {`
- `:307` `const std::optional<std::string> key = forced_key ? forced_key : sole_symbol_key(context->atoms);`

### `src/algebra/simplify.cpp` — [BORDA]×1


[BORDA] — nota diagnóstica dinâmica (só compila com SYMMATH_TRACE; conteúdo pinado em golden de trace)

- `:307` `std::string(kept_input ? "entrada mantida (menor custo): " : "candidata vence: ") +`

### `src/algebra/simplify_detail.cpp` — [INTERNO→ID]×14


[INTERNO→ID] — mono_mentions/degree_in/shared_atoms/as_linear por texto

- `:87` `bool mono_mentions(const MonoKey& mono, const std::string& atom) {`
- `:94` `long long degree_in(const MonoKey& mono, const std::string& atom) {`
- `:109` `bool poly_univariate_in(const CanonPoly& poly, const std::string& atom) {`
- `:116` `bool poly_mentions(const CanonPoly& poly, const std::string& atom) {`
- `:122` `long long poly_degree_in(const CanonPoly& poly, const std::string& atom) {`
- `:129` `std::optional<Rational> poly_eval_at(const CanonPoly& poly, const std::string& atom,`
- `:165` `std::vector<std::string> atom_keys_of(const CanonPoly& poly) {`
- `:166` `std::vector<std::string> keys;`
- `:175` `std::vector<std::string> shared_atoms(const RatFn& fn) {`
- `:176` `const std::vector<std::string> den_keys = atom_keys_of(fn.den);`
- `:177` `std::vector<std::string> result;`
- `:178` `for (const std::string& key : atom_keys_of(fn.num))`
- `:277` `const std::string& atom = shared.front();`
- `:316` `std::optional<LinearForm> as_linear(const CanonPoly& poly, const std::string& atom_key,`

### `src/algebra/simplify_detail.hpp` — [INTERNO→ID]×7


[INTERNO→ID] — assinaturas internas param std::string atom

- `:35` `bool mono_mentions(const MonoKey& mono, const std::string& atom);`
- `:36` `long long degree_in(const MonoKey& mono, const std::string& atom);   // -1 quando ausente`
- `:39` `bool poly_univariate_in(const CanonPoly& poly, const std::string& atom);  // só `atom` aparece`
- `:40` `bool poly_mentions(const CanonPoly& poly, const std::string& atom);`
- `:41` `long long poly_degree_in(const CanonPoly& poly, const std::string& atom);   // -1 quando ausente`
- `:45` `std::optional<Rational> poly_eval_at(const CanonPoly& poly, const std::string& atom,`
- `:84` `std::optional<LinearForm> as_linear(const CanonPoly& poly, const std::string& atom_key,`

### `src/calculus/calc_detail.cpp` — [DEAD/REFATORÁVEL]×4


[DEAD/REFATORÁVEL] — exp_identity_of copia identity.text() p/ std::string e compara =="e" via cópia — tudo é string_view nativo do Identifier

- `:229` `std::string exp_identity_of(const Expression& node) {`
- `:232` `if (base.type() != NodeType::Fn) return std::string();`
- `:233` `return std::string(base.node()->fn_payload.identity.text());`
- `:423` `std::string(children.front().symbol_identity().text()) == "e")`

### `src/calculus/diff_detail.cpp` — [BORDA]×2


[BORDA] — stage dinâmico "differentiate/<fn>" montado no canal de diagnóstico (build diag only; conteúdo pinado)

- `:229` `TRACE_STEP(std::string("differentiate/") + std::string(fn_kind_name(expression.fn_kind())),`
- `:234` `TRACE_STEP(std::string("differentiate/") + std::string(fn_kind_name(expression.fn_kind())),`

### `src/calculus/integ_closure.cpp` — [ADIADO]×5


[ADIADO] — Coord = map<string,Rational> com key = format(atom): ordem das colunas renderizadas depende da ordem LEXICA DO TEXTO FORMATADO — migrar p/ id exige prova de ordem idêntica (risco de golden)

- `:27` `using Coord = std::map<std::string, Rational>;`
- `:94` `const std::string key = format(atom);`
- `:102` `std::vector<std::string> union_keys(const std::vector<Coord>& columns) {`
- `:103` `std::vector<std::string> keys;`
- `:114` `const std::vector<std::string> keys = union_keys(columns);`

### `src/calculus/integ_detail.cpp` — [INTERNO→ID]×1


[INTERNO→ID] — var_key derivado de canon_atom_key — converter p/ AtomId na entrada

- `:75` `std::string var_key;`

### `src/calculus/integ_radical.cpp` — [INTERNO→ID]×3


[INTERNO→ID] — s_key thread — s_degree/reduce_step reconstroem MonoKey via atom_intern(s_key)

- `:151` `int s_degree(const MonoKey& key, const std::string& s_key) {`
- `:163` `std::optional<CanonPoly> reduce_step(const CanonPoly& poly, const std::string& s_key, long long q,`
- `:192` `bool reduce_mod_radical(CanonPoly& poly, const std::string& s_key, long long q,`

### `src/calculus/limit_detail.cpp` — [BORDA]×2, [INTERNO→ID]×10


[INTERNO→ID] — helpers keyed por texto (single_variable/leading_coefficient/linear_factor...) — thread de AtomId

- `:137` `bool single_variable(const CanonPoly& poly, const std::string& key) {`
- `:145` `const std::string& key, CanonBudget& budget) {`
- `:172` `const std::string& key, CanonBudget& budget);`
- `:176` `const std::string& key, CanonBudget& budget) {`
- `:191` `const std::string& key, CanonBudget& budget) {`
- `:205` `const std::string& key, CanonBudget& budget) {`
- `:217` `const std::string& key, CanonBudget& budget) {`
- `:251` `Rational leading_coefficient(const CanonPoly& poly, const std::string& key, int degree) {`
- `:263` `CanonPoly linear_factor(const std::string& key, const Rational& target) {`
- `:348` `const std::string& key, const Rational& target, DirectionKind direction,`

[BORDA] — mensagens nomeadas dinâmicas (polo/grau-vs-grau) — borda de diagnóstico

- `:377` `std::string("polo de multiplicidade ") + std::to_string(multiplicity) +`
- `:1209` `std::string("grau-vs-grau: ") + std::to_string(deg_num) + " vs " +`

### `src/calculus/series.cpp` — [INTERNO→ID]×1


[INTERNO→ID] — degree_of_x comparava atom_key_text != x_key

- `:48` `int degree_of_x(const MonoKey& mono, const std::string& x_key) {`

### `src/core/assumptions.cpp` — [BORDA]×2


[BORDA] — mensagem de recusa nomeada com sujeito dinâmico — borda de falha

- `:181` `if (f.is_null()) reject(std::string(nome) + ": sujeito nulo");`
- `:183` `reject(std::string(nome) + ": intervalo exige os dois limites nao-nulos (escopo obrigatorio)");`

### `src/core/constants.cpp` — [BORDA]×2


[BORDA] — comparação por string_view (API de entrada por nome)

- `:6` `bool is_constant_named(const Expression& expression, std::string_view name) {`
- `:8` `return expression.symbol_identity().text() == std::string_view(name);`

### `src/core/equivalence.cpp` — [BORDA]×1


[BORDA] — ordenação por view::compare — sem construção

- `:127` `const int by_text = std::string_view(left.text()).compare(std::string_view(right.text()));`

### `src/core/expression.cpp` — [BORDA]×9


[BORDA] — API pública: fn_kind_name/of, symbol()/constant() aceitam string_view

- `:61` `std::string_view fn_kind_name(FnKind kind) {`
- `:92` `std::vector<std::string_view> catalog_fn_names() {`
- `:94` `std::vector<std::string_view> names;`
- `:97` `const std::string_view text = fn_kind_name(static_cast<FnKind>(k));`
- `:103` `FnKind fn_kind_of(std::string_view name) {`
- `:111` `const std::string_view text = fn_kind_name(static_cast<FnKind>(k));`
- `:321` `Expression symbol(std::string_view name) {`
- `:323` `if (std::string_view(name).find('#') != std::string_view::npos)`
- `:336` `Expression constant(std::string_view name) {`

### `src/core/failure_matrix.cpp` — [BORDA]×5


[BORDA] — matriz de falhas vira texto — apresentação pura

- `:27` `std::string line_of(const FailureMatrixEntry& entry) {`
- `:39` `return std::string(buffer, used);`
- `:53` `if (entry.reason != nullptr && std::string(entry.reason) == reason) return &entry;`
- `:57` `std::string failure_matrix_as_text() {`
- `:58` `std::string out("family | kind | reason | producer\n");`

### `src/core/format.cpp` — [BORDA]×11


[BORDA] — FORMATADOR: único fabricante de saída presentation

- `:7` `// tudo éappend em std::string por ponteiros/contagens, e `operator<<` (se existirem) delega ao mesmo`
- `:121` `? std::string_view(custom_function_name(expression).text())`
- `:122` `: std::string_view(fn_kind_name(expression.fn_kind())));`
- `:136` `const std::string digits = Numeric{expression.numeric_payload()}.to_string(kDisplayDecimalPlaces);`
- `:251` `std::string format(const Expression& expression) {`
- `:263` `const std::string& text = measured.str();`
- `:274` `std::string format(const Assumption& assumption) {`
- `:283` `std::string format(const Assumptions& assumptions) {`
- `:295` `const std::string text = format(assumptions);`
- `:304` `std::string join(const std::initializer_list<Expression>& expressions, const std::string& separator) {`
- `:318` `const std::string text = format(expression);`

### `src/core/head.cpp` — [BORDA]×1


[BORDA] — head_kind_name devolve view estático

- `:51` `std::string_view head_kind_name(HeadKind kind) {`

### `src/core/identifier.cpp` — [BORDA]×3


[BORDA] — Identifier nasce de string_view (entrada) — buffer fixo já sem std::string

- `:10` `Identifier::Identifier(std::string_view text, Origin origin) {`
- `:14` `if (origin == Origin::User && text.find('#') != std::string_view::npos)`
- `:25` `std::string_view identifier_text(const Identifier& id) { return id.text(); }`

### `src/core/identifier_generator.cpp` — [BORDA]×2


[BORDA] — gerador escreve em buffer do chamador SEM std::string intermediário (precedente positivo)

- `:14` `// Escrita no buffer do chamador, sem std::string intermediário e sem snprintf: o contador vira`
- `:27` `return Identifier(std::string_view(buffer, base_length + 1 + written),`

### `src/core/integer.cpp` — [BORDA]×4


[BORDA] — from_decimal (entrada) + to_decimal (apresentação) + recusa com dígito inválido

- `:303` `Integer Integer::from_decimal(std::string_view digits) {`
- `:319` `reject(std::string("Integer::from_decimal: digito invalido '") + digit + "'");`
- `:549` `std::string Integer::to_decimal() const {`
- `:575` `std::string digits;`

### `src/core/nodes.cpp` — [DEAD/REFATORÁVEL]×2


[DEAD/REFATORÁVEL] — lista de nomes reservados como vector<string> estático — vira tabela constexpr de literais (init sem heap)

- `:111` `void reject_reserved_name(std::string_view text) {`
- `:112` `static const std::vector<std::string> reserved{"add",      "mul",`

### `src/core/numeric_core.cpp` — [BORDA]×2


[BORDA] — ponte mundo-exato→aproximado: to_decimal p/ strtod (mundo numérico é borda declarada)

- `:67` `const std::string numerator_text = value.numerator().to_decimal();`
- `:68` `const std::string denominator_text = value.denominator().to_decimal();`

### `src/core/numeric_value.cpp` — [BORDA]×3


[BORDA] — Numeric::to_string — apresentação do mundo aproximado

- `:11` `std::string Numeric::to_string(unsigned decimals) const {`
- `:12` `std::string rendered;`
- `:13` `if (!text::format_fixed(value_, decimals, rendered)) return std::string();`

### `src/core/trap.cpp` — [BORDA]×2


[BORDA] — sink único de recusa: view→c_str para trap() do runtime

- `:37` `void reject(std::string_view context) {`
- `:42` `trap(std::string(context).c_str(), 0);`

### `src/engine/patterns.cpp` — [BORDA]×3


[BORDA] — format(MatchResult) — formatação de bindings

- `:453` `std::string format(const MatchResult& result) {`
- `:456` `std::string out = "{";`
- `:460` `out += std::string_view(bindings[index].first.text());`

### `src/internal/atom_intern.hpp` — [DONO-CENTRAL]×10


[DONO-CENTRAL] — PONTO ÚNICO DONO: armazenamento index_/keys_ vive AQUI por design (futuro char[N] localiza aqui)

- `:20` `//     das chaves (atom_key_less reproduz exatamente o operador< de std::string histórico), logo a`
- `:43` `AtomId intern(std::string_view key);`
- `:46` `std::optional<AtomId> find(std::string_view key) const;`
- `:49` `const std::string& key_of(AtomId id) const;`
- `:51` `// Ordem LÉXICA das chaves — exatamente o operador< de std::string comparado antes de R1`
- `:56` `std::unordered_map<std::string, AtomId> index_;`
- `:57` `std::vector<const std::string*> keys_;               // estável: nós do map não se movem`
- `:61` `AtomId atom_intern(std::string_view key);`
- `:65` `std::optional<AtomId> atom_id_of(std::string_view key);`
- `:66` `const std::string& atom_key_text(AtomId id);`

### `src/internal/node_build.cpp` — [BORDA]×1


[BORDA] — recusa nomeada de construção inválida — mensagem dinâmica na borda de falha

- `:54` `reject(std::string("construção inválida: operando nulo em ") + context);`

### `src/internal/poly_canon.cpp` — [DONO-CENTRAL]×11, [RESOLVIDO-POR-R5]×18


[RESOLVIDO-POR-R5] — cadeia args_key/node_key/leaf_key/atom_key/opaque — construções transitórias que a memoização R5 elimina (alloc-r5, frente A)

- `:85` `std::string numeric_bits_key(double value) {`
- `:89` `std::string out(16, '0');`
- `:97` `std::string args_key(const Expression& expr, CanonBudget& budget, int depth, CanonAtoms* registry);`
- `:99` `std::string node_key(const Expression& expr, CanonBudget& budget, int depth,`
- `:102` `std::string head = std::to_string(static_cast<int>(expr.type()));`
- `:106` `std::string(expr.node()->fn_payload.identity.text());`
- `:108` `std::string key = head + "(";`
- `:110` `const std::string child = args_key(arg, budget, depth + 1, registry);`
- `:118` `std::string leaf_key(const Expression& expr) {`
- `:127` `return std::string(expr.type() == NodeType::Symbol ? "S" : "C") + "#" +`
- `:128` `std::string(id.text()) + "@" + std::to_string(static_cast<int>(id.origin()));`
- `:139` `std::string args_key(const Expression& expr, CanonBudget& budget, int depth, CanonAtoms* registry) {`
- `:140` `const std::string leaf = leaf_key(expr);`
- `:145` `std::optional<std::string> atom_key(const Expression& expr, CanonBudget& budget,`
- `:150` `const std::string key = args_key(expr, budget, 0, registry);`
- `:161` `MonoKey mono_single(const std::string& atom) { return MonoKey{{atom_intern(atom), 1u}}; }`
- `:518` `std::optional<std::string> canon_atom_key(const Expression& atom, CanonBudget& budget) {`
- `:646` `const std::string key = args_key(expr, budget, 0, registry);`

[DONO-CENTRAL] — implementação do interner + registry flat_ordered_map<string,Expression> — ciclo de vida central documentado

- `:934` `AtomId AtomInterner::intern(std::string_view key) {`
- `:936` `const auto found = index_.find(std::string(key));`
- `:941` `const auto inserted = index_.emplace(std::string(key), id);`
- `:946` `std::optional<AtomId> AtomInterner::find(std::string_view key) const {`
- `:947` `const auto found = index_.find(std::string(key));`
- `:952` `const std::string& AtomInterner::key_of(AtomId id) const {`
- `:958` `// MESMA ordem léxica histórica: operador< de std::string sobre as chaves internadas.`
- `:962` `AtomId atom_intern(std::string_view key) { return AtomInterner::global().intern(key); }`
- `:964` `std::optional<AtomId> atom_id_of(std::string_view key) { return AtomInterner::global().find(key); }`
- `:966` `const std::string& atom_key_text(AtomId id) { return AtomInterner::global().key_of(id); }`
- `:983` `template class symmath::flat_ordered_map<std::string, symmath::Expression>;`

### `src/internal/poly_canon.hpp` — [DONO-CENTRAL]×3


[DONO-CENTRAL] — CanonAtoms registry + declaração canon_atom_key (serviço de nomenclatura do dono)

- `:84` `using CanonAtoms = flat_ordered_map<std::string, Expression>;`
- `:115` `std::optional<std::string> canon_atom_key(const Expression& atom, CanonBudget& budget);`
- `:207` `extern template class symmath::flat_ordered_map<std::string, symmath::Expression>;`

### `src/internal/text.cpp` — [BORDA]×2


[BORDA] — infra do FABRICANTE ÚNICO de texto (format_fixed) — borda sancionada

- `:75` `bool format_fixed(double value, unsigned decimals, std::string& out) {`
- `:125` `std::string rendered;`

### `src/internal/text.hpp` — [BORDA]×6


[BORDA] — text::Buffer — único acumulador textual da lib; troco por arena é decisão de hardware futura

- `:35` `// além do próprio buffer (que cresce como qualquer std::string — trocar por arena é decisão à parte).`
- `:38` `void view(std::string_view value) { out_.append(value.data(), value.size()); }`
- `:53` `const std::string& str() const { return out_; }`
- `:54` `std::string take() { return std::move(out_); }`
- `:58` `std::string out_;`
- `:63` `bool format_fixed(double value, unsigned decimals, std::string& out);`

### `src/internal/trace.cpp` — [BORDA]×2


[BORDA] — canal de diagnóstico (compila OFF no shipped; storage std::string só em build diag)

- `:34` `void trace_record(std::string stage, const Expression& input, const Expression& output,`
- `:35` `std::string note) {`

### `src/internal/trace.hpp` — [BORDA]×4


[BORDA] — TraceStep.stage/note — borda de diagnóstico opt-in

- `:28` `std::string stage;    // convenio "modulo/regra", ex.: "integrate/row_log_ratio"`
- `:31` `std::string note;     // decisao/justificativa curta (coeficientes, motivo, custo...)`
- `:55` `SYMMATH_API void trace_record(std::string stage, const Expression& input,`
- `:56` `const Expression& output, std::string note);`

### `src/internal/trig_identities.cpp` — [RESOLVIDO-POR-R5]×14


[RESOLVIDO-POR-R5] — RatZ duplica esquema args_key/leaf_key (S:/K:/F:/P:) — arbitragem alloc-r5: resolvido pela frente A; verificar pós-commit, senão INT-ID na rodada seguinte

- `:409` `std::optional<std::string> atom_key_of(const Expression& expr, CanonBudget& budget);`
- `:415` `std::optional<std::string> composite_atom_key(const Expression& expr, CanonBudget& budget) {`
- `:417` `std::vector<std::string> parts;`
- `:423` `std::string key = expr.type() == NodeType::Add ? "A:" : "M:";`
- `:428` `std::optional<std::string> fn_atom_key(const Expression& expr, CanonBudget& budget) {`
- `:430` `std::string key = "F" + std::to_string(static_cast<int>(expr.fn_kind()));`
- `:431` `key += ":" + std::string(expr.node()->fn_payload.identity.text());`
- `:440` `std::optional<std::string> leaf_atom_key(const Expression& expr, CanonBudget& budget) {`
- `:450` `return std::string("S:") + std::string(expr.symbol_identity().text());`
- `:452` `return std::string("K:") + std::string(expr.symbol_identity().text());`
- `:458` `std::optional<std::string> pow_atom_key(const Expression& expr, CanonBudget& budget) {`
- `:468` `std::optional<std::string> atom_key_of(const Expression& expr, CanonBudget& budget) {`
- `:503` `const std::string key = "P:" + *base_key + "^" +`
- `:532` `const std::string key = "P:" + *base_key + "^" +`

### `src/linalg/eigen.cpp` — [BORDA]×1, [INTERNO→ID]×1


[INTERNO→ID] — using AtomKey = std::string — charpoly keyed por texto; consumidor do interner

- `:123` `using AtomKey = std::string;`

[BORDA] — symbol_of(variable).text() view — comparação sem construção

- `:862` `const std::string_view target = symbol_of(variable).text();`

### `src/linalg/matrix.cpp` — [BORDA]×3


[BORDA] — kBridgeTag literal estático (forma-alvo!) + mensagens de dimensão na borda de falha

- `:54` `reject(std::string(context) + ": exige dimensoes positivas");`
- `:59` `constexpr std::string_view kBridgeTag = "Matrix";`
- `:350` `reject(std::string(operation) + ": exige dimensoes identicas (nao ha broadcast implicito)");`

### `src/linalg/solve.cpp` — [BORDA]×6


[BORDA] — consumidor legítimo de canon_atom_key (arbitragem alloc-r5: contrato optional<string> estável) + recusa posto/dimensões

- `:39` `if (matrix.rows() != matrix.cols()) reject(std::string(context) + ": exige matriz quadrada");`
- `:161` `int find_unknown_column(const MonoKey& mono, const std::vector<std::optional<std::string>>& keys) {`
- `:170` `bool extract_one_equation(const Expression& equation, const std::vector<std::optional<std::string>>& keys,`
- `:187` `const std::vector<std::optional<std::string>>& keys,`
- `:900` `std::string("posto=") + std::to_string(gauss.rank) +`
- `:976` `std::vector<std::optional<std::string>> keys;`

### `src/numeric/integrate.cpp` — [BORDA]×2


[BORDA] — nota de aceite do painel — diagnóstico (trace-only na prática)

- `:160` `const std::string note =`
- `:161` `std::string(accepted ? "painel aceito (critica |S2-S1|/15 <= tol local), profundidade "`

### `src/solver/ode_special.cpp` — [BORDA]×2


[BORDA] — family_token devolve string_view — literal estático (forma-alvo)

- `:86` `std::string_view family_token(int index) {`
- `:87` `if (index < 0 || index > 3) return std::string_view();`

### `src/solver/solve.cpp` — [BORDA]×4


[BORDA] — consumidor legítimo de canon_atom_key: keys vector<string> do contrato interno estável (arbitragem alloc-r5)

- `:1277` `bool sld05_split_row(const CanonPoly& poly, const std::vector<std::string>& keys,`
- `:1285` `[&atom](const std::string& key) { return atom_key_text(atom) == key; });`
- `:1304` `const std::vector<std::string>& keys,`
- `:1335` `std::vector<std::string> keys;`

### `src/solver/solve_detail.cpp` — [BORDA]×1


[BORDA] — dens_univariate_from consome var_key do contrato atual

- `:531` `std::optional<DensePoly> dense_univariate_from(const CanonPoly& poly, const std::string& var_key) {`

## Plano de migração priorizado por churn (tmp/mem_bench_report.md)

Calor medido:CanonPoly/MonoKey storage = 26% do pico e 30–60% do churn em expandⁿ³⁸⁴/ODE/integrate/factor;
`distinct_atoms map<string,ll>` (expand_factor_detail:174) domina factor/simplify grau5; diagnose strings <3% do pico.

| Prioridade | Subsistema | Ocorrências | Ação | Estado nesta rodada |
|--|--|--:|--|--|
| P1 | `internal/poly_canon` args_key/atom_key/opaque (18) | 18 | memoização estrutural dentro do CanonBudget | **alloc-r5 frente A (ativo — não tocar)** |
| P2 | `algebra/{polynomial,rational,simplify_detail,expand_factor_detail,factor}` | 69 | transportar AtomId desde a entrada (`atom_intern(*canon_atom_key(...))`); ordenações via atom_key_less (< histórico byte-a-byte ⇒ ordem idêntica) | F2 desta missão, commit por subsistema |
| P3 | `calculus/{limit_detail,integ_radical,integ_detail,series}` | 15 | mesmo padrão P2 (chaves locais → AtomId) | F2 desta missão |
| P4 | `internal/trig_identities` RatZ | 14 | arbitragem: resolvido pela frente A (duplica esquema de chaves) | verificar pós-R5; senão próxima rodada |
| P5 | `core/nodes.cpp` reserved list, `calc_detail` copies | 6 | literais constexpr / string_view nativo | REF imediato desta missão |
| — | `linalg/solve`, `solver/solve`, `solve_detail` consumidores de canon_atom_key | 11 | contrato optional<string> estável (arbitragem alloc-r5) | permanece consumo legítimo |
| — | `calculus/integ_closure` (format()-keyed) | 5 | ordem de colunas amarrada ao texto formatado | **ADIADO** (exige prova de ordem idêntica) |
| — | DONO (interner+registry) | 24 | permanece; futura troca char[N] localizada aqui | F1 doc/proposta |

## PROPOSTA F1 — chaves estruturais sem materializar texto (não implementada; requer aprovação do dono)

O registro `CanonAtoms = flat_ordered_map<std::string, Expression>` mapeia chave→expr. Como o interner
já garante unicidade e `atom_key_less` reproduz `<` byte-a-byte histórico, uma variant
`flat_ordered_map<AtomId, Expression, ...hash/eq por id, ordem por atom_key_less>` preservaria a ordem de
iteração IDÊNTICA (prova: atom_key_less ≡ comparação léxica das chaves — registrada em atom_intern.hpp R1).
Combinado com a memoização R5 (chave estrutural → id sem concatenação), os consumers P2/P3 passariam a
transportar apenas u32 e o `std::string` sobrevivente ficaria restrito a: DONO + bordas (format/reject/render).
RISCO: muda schema compartilhado com a frente A do alloc-r5 ⇒ **somente após commit dele**, com golden
byte-a-byte pinado antes/depois. Não implementado nesta rodada (coordenação + regra do dono).

---
## Estado pós-execução (F1–F3 desta rodada)

Migrados p/ AtomId (net std::string = 0, exceto notas): algebra/{polynomial,simplify_detail.*,
expand_factor_detail,factor}, calculus/{integ_radical,integ_detail,series,calc_detail},
core/nodes.cpp, linalg/eigen.cpp. Restantes legítimos nos internos: rational.cpp 1 (contrato
público forced_key), limit_detail.cpp 2 (mensagens nomeadas/borda diag), DONO interner ~24,
R5 em poly_canon/trig_identities (texto vive lá por design até char[N]).
Guard catraca: tools/check_internal_strings.sh (verde). Global bruto: 271 → 181.

Nota final (fecho integrado com alloc-r5): trig_identities NÃO migra — as 14 ocorrências são o
formato próprio das chaves RatZ (non-fusão deliberada EQ-23 declarada no header do módulo); a
duplicação da cadeia args_key/leaf_key foi eliminada pela memo R5. Baseline do manifest fica
como storage interno estável, não "regravável por remoção".
