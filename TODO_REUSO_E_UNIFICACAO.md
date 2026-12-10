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