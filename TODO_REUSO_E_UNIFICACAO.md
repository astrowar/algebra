# TODO — Reuso e unificação de algoritmos entre módulos

Auditoria 2026-12-10 varredura da árvore por famílias de código duplicado
(motivação dupla: manutenção E ROM embarcado — ver TODO_TAMANHO_ESP32.md).
Estilo da casa: cada candidato com impacto medido/estimado, risco declarado e
critério de aceite verificável. O que está LIMPO fica registrado na §3 — não
reauditar sem mudança estrutural.

## Candidatos reais (ordenados por valor/risco)

### U1 — Família única de achatamento AC (`flatten_*`) — MÉDIO
Três Implementações do mesmo saco Add/Mul coexistem:
- `flatten_ac(op genérico, const Expr*)` em `src/matching/matching_ac.cpp`
- `flatten_mul(const Expr*, vector<const Expr*>)` local em
  `src/integration_engine/engine_match.cpp` (consumido pelos kernels b/c)
- `flatten_mul(move-based)` em `detail::elementary` (+ `flatten_add` equivalente
  em `src/simplify/simplify_flatten.cpp`)

Proposta: utilitário interno único (`include/algebra/rules` não é o lar certo —
proposta: `include/algebra/core/bag_ops.hpp`, namespace detail): núcleo
const-ponteiro + wrapper move por cima. Migração INCREMENTAL (matching primeiro,
depois engine, depois elementary/simplify) — cada passo fecha com suíte verde.
Aceite: uma definição, três consumidores; zero mudança de comportamento (as
suítes A1-A2/PM já pinna-m os sacos). Impacto: ~2-4 KB de ROM + elimina a classe
de defeito "três achataços divergem sutilmente".

### U2 — Tri-state único (dívida honesta do M3) — BAIXO/RISCO BAIXO
Dois enums tri-state idênticos vivem na árvore: `GuardVerdict{True,False,Unknown}`
(público, matching_ac.hpp — M3) e `Tri{True,False,Unknown}` (interno,
rules/axiom_eval_detail.hpp — Batch B/C). O aceite do M3 dizia literalmente
"reuse do precedent Tri"; a implementação criou um irmão em vez de promover o
original (camadas diferentes: matching não pode incluir detail de rules).
Proposta: promover UM enum público (`include/algebra/core/tri_state.hpp`,
`enum class TriState`), aliases nos dois sítios existentes preservando-as APIs.
Aceite: uma definição, dois Consumers; suítes MG/AXM verdes sem mudança.

### U3 — Um walk de substituição para Expr — MÉDIO
Dois recursivos de substituição quase-gêmeos: `instantiate_bindings`
(matching_ac.cpp) e `Replacement::instantiate` (rewrite/rule.cpp — com renomeio
de captures internos). Proposta: extrair o walker compartilhado
(`detail::subst_vars(const Expr&, map<name→tree>) -> UExpr`) usado por ambos;
as duas APIs públicas mantêm SEMÂNTICA própria (matcher: names de usuário;
rule: compiled/internal). Aceite: mesmo walker nas duas rotas; suítes MT/A2/AS
verdes. Impacto: ~40 linhas fora + um só lugar para futuras correções de clone.

## Registrados como NÃO-AÇÃO (motivo — não reabrir sem alvo novo)

- **Overflow-checked int**: `mul_overflow`/`add_overflow` já têm UMA definição
  (expr_eval.hpp); solve/systems usam `Int128` cru de propósito (aritmética
  limitada documentada caso a caso — não é duplicação, é escopo local).
  Mover os helpers de `expr_eval.hpp` para `numeric/` é cosmético (API pública);
  só se houver motivo maior.
- **GCD inteiro**: `factor.cpp` usa `std::gcd` direto; o kernel polinomial tem
  `igcd` próprio com a história INT64_MIN já resolvida (R31-R33, e o cabeçalho
  de numeric_detail registra por que cada um ficou onde está). Unificar arrisca
  reabrir UB antiga por ganho de ~linhas — não vale.
- **Walkers de profundidade/teto**: `too_deep`/`depth` são UMA implementação
  (expr.hpp) usada por todos os módulos — já unificado na refatoração anterior.
- **Valuation/witness**: `domain::try_eval` + `Valuation` são fonte única;
  engines/testes consomem, ninguém reimplementa.
- **Enumeração de combinações** (eliminate/matching/radical_forms): formatos
  distintos (resultantes vs máscaras de partição vs surds) — falsa prima, não
  unificar.

## Plano de execução (quando agendado)

1. U2 primeiro (menor, fecha dívida do M3 explicitamente).
2. U1 com migração passo-a-passó (matching → engine → elementary).
3. U3 por último (toca o contract das Rules — mais eyes).

Cada item fecha só com evidência (suíte verde + contagem de definições antes/depois).

### Medição por objeto (EMBEDDED, `objdump -h`, seções .text$)

Top funções por tamanho (.text, GCC/MinGW proxy):

| KB | módulo | função |
|---:|---|---|
| 14.8 | expr | `algebra::detail::expr::evaluate_impl` |
| 14.4 | elementary | `algebra::detail::elementary::context_rules_pass` |
| 10.0 | solve | `algebra::detail::solve::solve_higher` |
| 9.6 | equality | `algebra::check_equality` |
| 9.0 | simplify | `std::unique_ptr<algebra::Expr, std::default_delete<algebra::Expr> > algebra::simplify` |
| 7.8 | derivative | `algebra::detail::derivative::apply_outer_derivative` |
| 7.5 | manipulation | `algebra::` |
| 5.9 | elementary | `algebra::detail::elementary::simplify::transform_pass` |
| 5.9 | polynomial | `algebra::detail::poly_ops::gcd_checked_impl` |
| 5.8 | expr | `algebra::detail::expr::print_into_impl` |
| 5.4 | trig | `algebra::trig_expand` |
| 5.4 | solve | `algebra::solve_system` |
| 5.2 | derivative | `std::optional<std::unique_ptr<algebra::Expr, std::default_delete<algebra::Expr> > > algebra::derivative` |
| 4.8 | rational | `algebra::detail::rational::` |
| 4.7 | integration_engine | `algebra::engine::detail::u_quotient` |
| 4.7 | solve | `algebra::detail::solve::solve_quadratic_numeric` |
| 4.5 | equality | `algebra::detail::equality::try_rational_tier` |
| 4.5 | elementary | `algebra::detail::elementary::simplify::audited_local_reduce` |
| 4.5 | elementary | `algebra::detail::elementary::try_elementary_tier` |
| 4.4 | eliminate | `algebra::detail::eliminate::determinant_of` |
| 4.4 | manipulation | `algebra::apart` |
| 4.0 | polynomial | `algebra::detail::polynomial::try_to_polynomial` |
| 3.9 | equality | `algebra::detail::equality::try_polynomial_tier` |
| 3.8 | rules | `algebra::derive_shift_quotient` |
| 3.7 | eliminate | `algebra::detail::eliminate::eliminate_one` |

Total medido: 1136 KB em 4599 funções; 22 funções ≥ 4 KB concentram 147 KB.

**Leitura:** os hubs de dispatch dominam (evaluate_impl, simplify driver, context_rules_pass) — são máquinas de estado, não código morto; o corte de ROM neles é o item já registrado (transformações quentes iterativas + LTO do consumidor). A família flatten_* (U1) NÃO está entre as grandes — o ganho dela é manutenção, não bytes. `print_into_impl` iterativo mediu 5,8 KB (o walk por pilha custa heap em runtime, quadros zero na pilha — o contrato PRN intacto).

## §H — Conhecimento hardcoded deduzido do registry (2026-12-10, FEITO)

Auditoria pedida: "otimize o que está hardcoded e poderia ser deduzido por
outros módulos". O dono de name→kind já existe (`funclib::Kind`/`kind_of`) mas
só cobria transcendentes+sqrt; cinco sítios comparavam LITERAIS de nome por
toda a árvore (18 ocorrências em expr_eval/domain/elementary/derivative).

**Implementado (suíte 2018/0 verde):**
- H1: `Kind` estendido com Fact/Abs/Sign/Floor/Ceil (+ linhas na tabela do
  funclib; `family_of` cai no fall-through `Other` — nenhum probe roda,
  comportamento idêntico, propriedade mais clara). Sítios convertidos para
  kind-dispatch: `expr_eval_2` (fact/abs/sign/floor/ceil), `domain_detail`,
  `domain_eval` (abs/sign/fact/floor/ceil), `elementary_sign`,
  `derivative_detail`, `domain.cpp` (registry default usa `name_of(Kind)`).
- H2: caps mágicos do fatorial DERIVADOS da aritmética: `expr_eval_2` solta o
  `> 20` hardcode (multiplicação checked já envenena — `N(fact(21))` = poison,
  `fact(20)` = 20! exato); `domain_eval` troca `n > 20` por bound derivado do
  range int64 (Rational multiplication é unchecked — o bound vem da própria
  aritmética).
- Efeito colateral CORRETO registrado: `funclib::known("abs"/"fact"/...)` passa
  a true ⇒ `define_function`/`declare_axioms` vetam esses nomes como built-ins
  (era possível "definir" abs antes — shadowing silencioso fechado).

**Cauda residual registrada (não convertida — conhecimento comportamental, não
dispatch):** `expr_print_walk` (pós-fixo `!` é forma de IMPRESSÃO),
`simplify.cpp:55/192`, `elementary_rules_1:45`, `simplify_elementary_3:152`
(regras específicas de fact/abs — o literal ali É o conteúdo da regra). Converter
por kind seria cosmético; manter.

**Auditado e LIMPO:** ranks de precedência (fonte única em expr_print.hpp),
caps numéricos (limits.hpp centralizado; AcMatchOptions tem default local
documentado), `is_math_constant` (fonte única), Valuation/witness (§3 acima).

## §M — Interseção manipulation × simplify (auditoria 2026-12-10)

Pergunta: os dois módulos compartilham funcionalidades repetidas? Verificado
par a par, com código lido (não presumido):

| Par | Veredito | Evidência |
|---|---|---|
| **Camadas** | LIMPO | `src/simplify` não inclui NENHUM header de manipulation (zero dependência reversa); manipulation→simplify é composição legítima (`expand` usa `simplify_low` como pré/pós-passo; `full_simplify` compõe). Sem ciclo, sem duplicação estrutural. |
| **Distribuição** | FALSA PRIMA | Só `expand.cpp` distribui Mul-over-Add; o `distribute_minus` do `simplify_low` achata NEGS (outra coisa). Não unificar. |
| **Dobra de constantes** | FONTE ÚNICA | Both passam pelas operações NumValue checadas; nenhum fold paralelo. |
| **Achatação de sacos** | Já registrado (U1) | `flatten_add` (simplify) vs `flatten_mul` (elementary/manipulation-consumers) vs `flatten_ac` (matching). |
| **Cancelamento** | CAMADAS INTENCIONAIS — ver abaixo | Dois sistemas com contratos distintos. |
| **Extração variável×grau** | CANDIDATO REAL (U6) — ver abaixo | Quatro representações coexistem. |

### Cancelamento: dois sistemas, fronteira registrada (NÃO unificar às cegas)

- `detail::simplify::cancel_division_factors` (simplify_fractions): subtração
  LOCAL de exposientes em mapas de monômio para Div de UM termo — rápido, roda
  no driver quente do simplify, sem guards de domínio.
- `cancel_checked` (manipulation): forma racional completa + GCD polinomial
  checado + DomainGuard reportado — para frações gerais ((x²−1)/(x−1)).

Sobrepostos só no caso monômio simples. Unificar o caminho rápido no machinery
chequeado traria extração racional+pólio ao driver QUENTE — decisão dePerformance
no espírito da política LTO/pool: **medição A/B antes, nunca silêncio**. Se um
dia a bancada pedir, o candidato é roteirizar cancel_division_factors pelo
RationalForm com cache de shapes já vistos.

### U6 — núcleo único de extração variável×grau — CONCLUÍDO (2026-12-10)

Quatro representações do mesmo conceito "variáveis e expoentes desta árvore":
1. `collect::degree_in` (walk recursivo por UMA variável — manipulation)
2. `detail::simplify::extract_monomial` (coeff + map<string,int64> — fast path)
3. `try_to_polynomial` / `try_to_rational_form` (extração COMPLETA com caps e
   recusas honestas — polynomial/rational)
4. análise de Term do simplify_term (grau/chave/coeficiente internos)

**Implementado**: `detail::expr::scalar_powers(e, policy)` em
`expr_shape.hpp/.cpp` (o lar natural — o cabeçalho dos "shape readers" já conta
a história dessa família, R24 inclusa). DUAS políticas tornam os contratos
distintos adapters finos sobre UM walker: `Reject` (caminhos estritos) e
`Ignore` (tolerância estilo-grau: subárvores desconhecidas contribuem nada,
irmãos contam). Adaptadores migrados:
- `collect::degree_in` → Ignore + narrowing int64→int fica NO adapter (o teto do
  índice é decisão do caller — como expr_shape documenta); R24/R30 pinados.
- `extract_monomial` (cancel rápido) → Reject + a regra "exact cancel needs an
  exact scalar" fica NO adapter (é contrato DESSE caminho, não do walker).

Evidência: suíte 2018/0 sem UMA linha de teste mudada (zero mudança de
comportamento provada pela frota existente — S-series do collect, cancel/formula,
regressões R24/R30); equality binary + ctest verdes; gates de linhas limpos
(collect 155←, simplify_fractions 158←, walker 143). Detalhe honesto: o novo
adapter REJEITA escalares complexos no cancel rápido (antes caíam em
`to_rational()`) — recusa mais correta, coberta pela mesma frota.

As outras duas representações (try_to_polynomial/rational_form COMPLETAS, análise
de Term interna) mantém-se deliberadamente separadas: contratos de cap/recusa
diferem por design (§M tabela). U1 (família flatten_*) segue como próximo.

### Nota sobre "engine carregada por demanda"

Em biblioteca estática sem dependências, "por demanda" = opção de LINK
(`ALGEBRA_WITH_INTEGRATION_ENGINE=OFF`, já existente e medido: −150K). Runtime
loading (dlopen/plugin) contraria a política ROM da casa (§6 do PLANO de funções
não interpretadas) — registrado para não reabrir.
