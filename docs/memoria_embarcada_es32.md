# Memória embarcada — ledger medido do INLINE-LIMBS e orçamento ESP32

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: recalibração de `estimate_footprint`/sonda de pico como gate de CI segue proposta aberta.

Data: dez/2026 · Branch: v2 · Commits relacionados: `08728e9` (SSO+fix), `003add0` (pin de regressão)

## Contexto

O alvo real de execução é um **ESP32 com ~600 KB de RAM livre**. A métrica que importa não é o
total acumulado de alocação, e sim o **pico de bytes vivos simultâneos** por operação. Os números
deste documento são MEDIDOS (sondas com override global de `operator new/delete`, high-water mark
de bytes vivos, pico delta por workload isolado) — artefatos brutos em `evidence/peak_memory_report.md`,
`evidence/memory_sso_report.md`, `evidence/diag_hang_report.md`.

## O que é o INLINE-LIMBS (`08728e9`)

`Integer` carregava `std::vector<uint32>` (24 B de ponteiros) para CADA literal; toda constante
pequena pagava heap. Agora até **2 limbs (≤64 bits)** vivem inline e o bit de sinal mora no
meta-word (`[limbs:31][sinal:1]`), derrubando a cadeia inteira de tipos:

| Tipo | Antes | Depois | Δ |
|---|---:|---:|---:|
| `Integer` | 32 B | 24 B | −25% |
| `Rational` | 64 B | 48 B | −25% |
| `NumericValue` | 72 B | 56 B | −22% |
| `Node` | 104 B | 88 B | −15% |

Tráfego cumulativo de alocação: **−77%** (15,3 MB → 3,4 MB nos workloads medidos); normalização de
racionais pequenos: **−99,7% de alocações** (~42 MB → 320 KB por 10k operações — o caminho
gcd/canon deixou de pagar heap por literal intermediário). Resident residual: 54 blocos → 1.

### Lição de correção embutida no commit (dispatch por PROPRIEDADE)

Os cópias de `Limbs` despachavam por `size() > kInlineCapacity`, mas existe estado legítimo
**size ≤ 2 com dados no heap**: `grow_to` aloca quando o tamanho REQUERIDO passa de 2 (o add
reserva `max+1` words) e o `trim` devolve o size sem migrar de volta. Copiar nesse estado lia o
inline zerado e silenciava o valor → `gcd` entrava em loop → 10 dos 15 binários de teste travavam
pré-`main` (o gatilho era `kPiLo` normalizando via gcd no init estático). Correção: despachar pela
propriedade `heap_words_ != nullptr`; validado por fuzz de 200k amostras vs `__int128` = 0 falhas;
pin de regressão em `tests/core_numbers_test.cpp` (`sso_dispatch_por_propriedade`).

## Pico por workload (perfil exceções ≡ perfil embarcado; as flags mudam só canal de erro/EH)

| Workload | Baseline f6ec54e | Atual (INLINE) | Δ |
|---|---:|---:|---:|
| Construir polinômio grau 3 | 2 472 B | 2 144 B | −13% |
| EDO y''+(2/5)y=0 | 17 574 B | 15 550 B | −12% |
| EDO y'+y=x | 12 688 B | 11 232 B | −11% |
| integrate racional | 10 848 B | 9 288 B | −14% |
| diff racional | 6 816 B | 6 032 B | −12% |
| factor grau 5 | 7 400 B | 6 184 B | −16% |
| simplify racional | 4 936 B | 4 256 B | −14% |
| expand(pow(x+1,n)) adversarial | recusa n≈512 | máx 332 KB @ n=384 | −12…−15% |

## Conclusões para o orçamento de 600 KB

1. **ZERO operações representativas estouram 600 KB** — picos de 2–16 KB (folga de 35×–280×).
2. O teto real efetivo vem do `max_nodes=1024`, não do heap: `memory_budget_bytes` default é 0
   (ilimitado) e antes da recusa por nós o expand adversarial chega a ~332–377 KB.
3. `estimate_footprint` **subestima o heap real em ~1,6×** no caso pesado — quem cobrar orçamento
   por ela precisa de fator de segurança.

## Recomendações — ADOTADAS no passo 2 do roadmap (frente MEM-BUDGET)

1. **LIGADO**: `memory_budget_bytes` default passou de 0 para **256 KB** (`kDefaultMemoryBudgetBytes`
   em `include/symmath/engine/limits.hpp`), valor aprovado pelo dono na arbitragem
   (`docs/arbitragem_rodada_consolidacao.md`). Desligar explicitamente continua possível:
   `set_default_limits()` com `memory_budget_bytes = 0` = ilimitado documentado (comportamento
   histórico desktop). Pins: suíte `memory_budget` em `tests/memory_budget_test.cpp`.
2. **Checagem pré-alocação implementada**: os núcleos de composição que usam `default_limits()`
   (`fixed_point`/`nest_while`/`nest_list`/`fold_left` e `rewrite_to_stable`) e os motores por opção
   (`transform`/`rewrite`, campo novo `memory_budget_bytes`) cobram
   `estimate_footprint × kFootprintSafetyFactor (=2)` ANTES de cada alocação e antes de adotar cada
   forma. Recusa estruturada nomeada (`FailureKind::ResourceLimit` + reason ASCII por operação;
   `StopReason::MemoryBudget` append-only) — nunca expressão parcial como sucesso. O teto de nós
   mantém precedência onde ambos estouram: o orçamento pega O QUE `max_nodes` não pega.
3. **Recalibração de `estimate_footprint`/sonda de pico como gate de CI**: permanece PROPOSTA em
   aberto (não autorizada nesta rodada); a sonda de peak continua fora da lib, com o fator de
   segurança 2 documentado cobrindo a subestimação medida de ~1,6× (R4(4)).

### Nota ESP32 — memória EFETIVAMENTE disponível (requisito R4(7))

O orçamento de 256 KB é escolhido contra a RAM **efetivamente** disponível, não contra o total:

- O alvo medido tem ~600 KB de RAM **livre**; dos 256 KB do orçamento de AST/subexprensões devem
  sair também: frames de pilha já reservados pelo teto de profundidade único
  (`internal::stack_budget_reserved_bytes()`, D4 — ver `docs/size_ledger.md §8`), buffers de I/O da
  borda (REPL/UI) e fragmentação do heap do FreeRTOS. A folga resultante mantém o patamar de
  segurança das medições desta página (picos representativos ≤16 KB ⇒ folga ≥16× sob o budget).
- Em alvo embarcado real, quem integra deve REVALIDAR o número: configurar
  `set_default_limits({...; memory_budget_bytes = <bytes livres medidos> - reservas})` após o boot,
  porque "livre" no linker ≠ livre em execução (tasks, DMA, Bluetooth coexistem). O default de
  256 KB é conservador por construção para esse cenário.
- O contador de `operator new` novo/delete da sonda (`evidence/mem_bench` e afins) NÃO entra na lib — a
  contabilização em runtime é exclusivamente estimativa (`estimate_footprint × 2`), cobrindo
  temporários e permanentes na mesma cobrança (R4(4)).