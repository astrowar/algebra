# Portabilidade std:: — inventário da superfície libstdc++ e plano de replacements

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: F1a efetivamente feito em código; F2b/R2 e re-medição `NO_EXCEPTIONS` seguem abertos (L-F2B).

Diretiva do dono (dez/2026): *"fazer replacements para as partes que usam coisas da stdc++ — o
código deve ser o mais portável possível"*. Este documento é a **FASE A**: auditoria completa +
plano faseado. Nenhuma linha de `src/`, `include/` ou `tests/` foi alterada nesta fase.

Gatilho vivo: o experimento MiniCRT (`evidence/minicrt`, coordenação com agente irmão) tropeçou
exatamente na superfície libstdc++ real do core — `unordered_map` (murmur `_Hash_bytes` +
`_Prime_rehash_policy::_M_need_rehash`), cold-paths de `basic_string` (`_M_replace_cold`),
`operator new/Delete` globais, exception machinery — cada um exigindo shim manual hoje. A lição
desses shims vira o programa estruturado abaixo. **Lista final de símbolos trocados no MiniCRT:
ENTREGUE** pelo agente irmão e incorporada no apêndice §6 (cross-validação direta do inventário).

---

## 1. Inventário medido da dependência std::

### 1.1 Superfície binária (o que realmente importa)

Medido sobre `evidence/build-tour-embed/libsymmath.a` (perfil embarcado, `-fno-exceptions
-fno-rtti`, snapshot 865939a). Símbolos libstdc++ **undefined únicos** após limpeza do mapa do
archive (`evidence/port_audit_undef_clean.txt`, artefato da varredura em `evidence/port_audit_scan.sh`):

| Categoria | Symbols únicos | Peso semântico (onde mora) |
|---|---:|---|
| `std::vector<>` (instantiate-outsourced) | 134 | payloads quentes: `Node::args` (`vector<NodePtr>`), args/payloads de Expression, CanonMemoEntry, RatVec |
| libm/math | 18 | acos/asin/atan/cos/sin/tan/cosh/sinh/exp/log/pow/floor/ceil/fabs/frexp/ldexp/erf/trunc — dependem só de libc/libm, NÃO de libstdc++ |
| `basic_string` cold paths | 15 | `_M_replace_cold`, SSO — confinados pela política de strings às bordas + AtomInterner |
| EH/throw | 8 | `__throw_bad_alloc/_length_error/_logic_error/_out_of_range(_fmt)/_bad_array_new_length/_bad_function_call`, `__cxa_thread_atexit` |
| `std::_Rb_tree` (map/set) | 4 | `insert_and_rebalance/decrement/increment` — os 14 `std::map<>` internos (roots, ode_special, linear_programming…) |
| `operator new/delete` | 4 | novos/delete globais + array — PONTO ÚNICO de alocação (ver §2-F0) |
| `shared_ptr` | 3–4 | `Sp_counted`/make_shared — atrás do `NodePtr` público |
| `std::function` | 8 | engine público (rules/composition/patterns/definitions/simplify) |
| unordered/hashtable | 2 | **UM único sítio**: `AtomInterner::index_` (`unordered_map<string,AtomId>`) |
| ostream (bordas) | 3 | `operator<<(char const*)`, `ostream::write` — já isoladas por `SYMMATH_NO_IO` |

Ocorrências-fonte (grep em `src/`+`include/`): `vector` 1416 · `string` 191 · `string_view` 86 ·
`initializer_list` 50 · `function` 34 · `map<` 14 · `shared_ptr` 9 + `make_shared` 4 ·
`unordered_map` **1** · `throw/catch` 7 · iostream já cercado por `#ifndef SYMMATH_NO_IO`.

Notas honestas:

- **`unordered_map` quase sumiu sozinho**: a arbitragem R1 (`docs/plano_alocacao.md`) já converteu
  as chaves de canonização em `AtomId` (u32); o único `unordered_map` remanescente é o próprio
  internador (`src/internal/atom_intern.hpp`). A premissa "unordered_maps das canonizações" está
  parcialmente realizada — falta apenas trocar o container do interner e os `std::map` ordenados.
- **`poly_canon` usa `std::map` com comparador**, não unordered: a variante `unordered_map` foi
  MEDIDA e regredia (+0.9% churn — comentário em `src/internal/poly_canon.hpp:67`). Substituição
  dos mapas precisa preservar **ordem** (determinismo byte-a-byte dos goldens), não só lookup.
- **EH já está mitigado**: perfil `SYMMATH_NO_EXCEPTIONS` (trap único em `core/trap.hpp`: ~15% do
  binário medido com bloaty entre perfis; shim `embedded_eh_shim.cpp` já economizou **−58.880 B**
  nos dois binários estáticos — `docs/size_ledger.md` §9.9). Mas os 8 `__throw_*` continuam
  undefined no build embed: vêm de guardas internas de `vector`/`function` (caminhos de erro que
 sobreviveram ao `-fno-exceptions`) e precisam ser roteados pelo canal `reject()`/trap.
- **iostream/locale já estão isoladas** na borda (`SYMMATH_NO_IO`; `format_into(buf,n)` existe como
  saída sem alocação nem iostream — `core/format.hpp:50`).

### 1.2 quanto a máquina libstdc++ pesa (probe novo desta fase)

Probe reprodutível (`evidence/port_audit_scan.sh`): o mesmo `examples/api_tour.cpp` linkado duas vezes
contra o `libsymmath.a` do build embed oficial (flags idênticas — reprodução byte-exata conferida:
o binário dinâmico strippado deu **872.974 B = exatamente o artifact oficial**):

| Link | stripped | delta |
|---|---:|---:|
| dinâmico (atual, DLL libstdc++-6) | 872.974 B | — |
| `-static-libstdc++ -static-libgcc` | 1.729.038 B | **+856.064 B (≈ 836 KiB)** |

Os membros de `libstdc++.a` puxados nesse link (lista completa em `evidence/port_map_static.txt`) incluem
a máquina inteira de `locale`+`iostream` (codecvt, collate, ctype, monetary, messages, time…),
todo o EH runtime (eh_throw/catch/personality/type_info…), `cp-demangle`, `sso_string`, `tree.o`,
`hash_bytes`, `hashtable_c++0x`. Isto é o **teto** do que um alvo ROM/freestanding deixaria de pagar
se a superfície std:: fosse substituída — inclui boot CRT que não é culpa do core.

Complemento (`docs/size_ledger.md` §2.3, já publicado): dentro do próprio `api_tour` embed,
**341,8 KiB das 897,5 KiB** são instanciações-inline de templates std (vector/map/string/sort) nas
nossas TUs. Estas ficam MESMO sem libstdc++ (código nosso gerado por templates) — substituições que
trocam só as *chamadas* não as eliminam; só trocar as **formas de dados públicas** (`vector`,
`shared_ptr`) alcança essa fatia.

## 2. Top-5 dependentes por peso e caminho de substituição

Critério: portabilidade freestanding × ROM × risco. Cada fase auto-contida, green-through-goldens
byte-a-byte antes de avançar, API pública compatível (replacement interno visível só sob
`SYMMATH_EMBEDDED_PROFILE` quando aplicável). Estimativas seguem a lição ROM-04: **hipótese ≠
resultado** — números marcados `[MEDIR-DEPOIS]`.

| # | Dependente | Por que está lá (papel semântico) | Substituição proposta | Risco |
|---|---|---|---|---|
| 1 | **operator new/delete globais** | toda分配 passa por eles; pré-requisito estrutural de qualquer alvo sem heap C++ | gancho único `SymAlloc{alloc,free}` injetável (casa com memory_budget R4); migração em funil: `node_build.cpp::new_node` já é funil parcial dos Nodes, faltam vectors/scratch/interner; opcionalmente `operator new` override global sob EMBEDDED_PROFILE | baixo (mecânico) |
| 2 | **`std::vector` em payloads** | `Node::args` (Pow usa exatamente 2!), payloads numéricos, memo entries | F2a: capacidade reusada + hooks do #1 (zerorisk); F2b: small-vector/caller-buffer interno sob EMBEDDED_PROFILE — muda tipo público ⇒ decisão do dono | médio (F2b toca API) |
| 3 | **mapas de canonização** (`unordered_map<string,AtomId>` + 14 `std::map<>`) | identidade textual central (política strings) + ordem canônica determinística | F1a: tabela open-addressing própria no AtomInterner (chaves u32-id + arena append-only já existente `keys_` — infra R1 pronta); F1b: `_Rb_tree` → red-black minúsculo intrusivo preservando ordem e estabilidade de ponteiros | baixo-médio (determinismo é contrato) |
| 4 | **`shared_ptr<const Node>`** | propriedade da AST imutável + DAG compartilhado | F3: camada fina de ownership com alocação INJETÁVEL (allocator specialization / controle próprio atrás do alias público `NodePtr`) — **caminho neutro à arbitragem R2** (`plano_alocacao.md` adiou pool/slab; nada aqui substitui o modelo sem pedido explícito do dono) | alto se violar R2; neutro se só injetar allocator |
| 5 | **superfície EH/throw residual + `function`** | guardas de erro herdadas de vector/function; callbacks públicos do engine | rotear os 8 `__throw_*` restantes pelo trap/reject já existente; `std::function` (34 usos) → template/callback próprio nas APIs de engine sob EMBEDDED_PROFILE | baixo (roteamento) / médio (API) |

Fora do top-5, mas mapeados: `initializer_list` (50 usos, custo zero além de construção de
vector — manter), `optional` (header-only, trivialmente substituível se necessário), `cmath`
(18 funções, dependem de libc/libm não de libstdc++; freestanding puro exige decisão aparte de
fixed-point — fora deste plano), `string_view` (borda já disciplinada por `docs/politica_strings.md`).

## 3. Plano faseado

**F0 — ponto único de alocação** (pré-requisito estrutural; nenhuma mudança de comportamento).
Criar `src/internal/alloc_hook.hpp` com `SymAlloc` configurável (default = operator new/delete).
Migrar: `node_build.cpp` (Nodes), AtomInterner, scratch R3/R5, `make_shared` (4 sítios internos).
Aceitação: ctest raiz verde, goldens byte-idênticos, churn medido ANTES/DEPOIS por workload
(mesmo protocolo de `docs/plano_alocacao.md`). Ganho imediato: sem F0, nenhum FREESTANDING linka;
com F0, o MiniCRT deixa de precisar shim de `operator new`/delete. `[MEDIR-DEPOIS]` tempo/churn.

**F1 — contêineres próprios** (mata `_Hash_bytes`, `_Prime_rehash`, `_Rb_tree`, `tree.o`).
STATUS ATUALIZADO (arbitragem do dono, dez/2026): F1b EXECUTADO pela via flat_ordered_map
(vector ordenado de pairs + busca binária/inserção — não red-black intrusivo; ordem idêntica,
_Rb_tree zero no link) e MANTIDO pelo dono apesar dos custos medidos (+1.024B pós-link tour,
roots +7% churn/+15,6% tempo — ledger §17). F1a pendente: open-addressing no AtomInterner.
F1a: open-addressing no AtomInterner (capacidade potência de 2, probe linear, chave u32 internada;
`atom_key_less` continua comparando CONTEÚDO — ordem canônica intacta por contrato já documentado
no header). F1b: red-black mínimo para os `std::map` com iteradores ordenados (preservar ordem de
percorrer = deterministic output). Aceitação: goldens byte-a-byte; pico/churn medido.
Ganho esperado: remoção de `hashtable_c++0x.o/hash_bytes.o/tree.o` do link estático + fim do murmur.
`[MEDIR-DEPOIS]` em KB do static-link e ns/op.
**Atualização pós-MiniCRT (§6)**: a corrida freestanding provou a ROTA-B de menor risco — extrair os
objetos REAIS (`hash_bytes.o`+`hashtable_c++0x.o` = 2.736 B juntos, fiéis por construção, custo de
shim ~3,1 KB total). A Rota-A (open-addressing caseiro u32) continua recomendada para o alvo ESP32
(objetos COFF x86_64 não portam lá; chaves u32 tornam o murmur desnecessário), mas a Rota-B existe
como fallback documentado para alvos Windows-freestanding e como desemperrador de risco da F1:
decisão registrada para o dono na hora da execução da fase.
**Status F1b: EXECUTADO por arbitragem DIRETA do dono (dez/2026): "substitua o map por um vector
de pair e uma api de busca e inserção"** — rota diferente da red-black mínima planejada aqui: TODOS os
`std::map<>`/`std::set<>` de src/ migraram para o contêiner da casa `flat_ordered_map` (vector
ordenado de pairs, busca binária + inserção ordenada, comparador configurável; ordem de iteração
idêntica ⇒ determinismo preservado). `_Rb_tree`: archive 200→0, exe embed 102→0. Números completos
— incluindo a REGRESSÃO honesta de +1.024 B pós-link no classe-tour e +7% churn em roots (fica com
o dono a decisão flash-prime, precedente §15) — em `docs/size_ledger.md` §17 (commit 9c66ba5).
F1a (interner) permanece aberto.

**F2 — payloads vector** (alcança a fatia inline de 341,8 KiB, aos poucos).
F2a (seguro): capacity-reuse + allocation via F0, zero mudança de tipo.
F2b (decisão do dono): small-vector/caller-buffer nos profiles embed — muda `Node::args` visível
publicamente; fazer só com aval explícito (padrão R2: arbitragem do dono manda). `[MEDIR-DEPOIS]`.
**ARBITRAGEM DO DONO (dez/2026): "se for trocar os vectors, que sejam TODOS ou NENHUM"** —
migração PARCIAL de contêineres está vedada como estado final: ou a superfície std::vector inteira
é substituída de forma coerente, ou nada é trocado (std::vector permanece como representação
canônica). Consequência prática registrada: a fatia interna revertida (§15 do ledger) não pode ser
reativada como estado intermediário; o caminho "TODOS" exige primeiro a variante de superfície
mínima (opção c da §15) para não pagar +1,5–3 KB de flash por instanciations espalhadas.
**Atualização dez/2026 (fatia INTERNAL EXECUTADA e MEDIDA → REVERTIDA por ROM negativa):** port
vendorizado de `folly/container/small_vector.h` está PORTADO em `src/internal/folly_vec.hpp` (Apache-2.0
Meta, adaptação throws→reject etc.) + substituição cirúrgica de 13 vectors locais quentes
(canon/integ_detail/solve_detail/linear_form — SEM tocar `Node::args` público). Resultado medido:
churn/alocs CAEM (−130.456 alocs no harness = −2,8%; ODE −310) mas o pós-link embed REGREDE
(+1,5…+3,0 KB por binário classe-tour) — pela política flash-prime (§10.1 size_ledger) e a lição
ROM-04, as substituições foram REVERTIDAS com dados completos em `docs/size_ledger.md §15`.
O contêiner vendorizado PERMANECE em `src/internal/folly_vec.hpp` (zero custo quando não
instanciado) como base para uma decisão futura do dono: adotar por churn ou arquivar.

**F3 — ownership Node** (respeitando R2 integralmente): interface de alocação injetável atrás de
`NodePtr`; referência/contagem permanece idêntica observavelmente. Pool/slab (R2) continua ADIADO
até benchmarks consolidados — este plano não o antecipa nem o contorna. `[MEDIR-DEPOIS]`.
**Status: EXECUTADO pela via mais dura — REFCONTAGEM INTRUSIVA (diretiva do dono: "vamos fazer de
forma intrusiva"; commit ec65bc5).** `NodePtr = IntrusivePtr<const Node>`: rc u32 NÃO-atômico num
sidecar `[rc+pad][Node]` na MESMA alocação (::operator new uma chamada por nó); make_shared fora do
caminho do Node; destruição rc→0 reaproveita o dreno iterativo QV2; zero átomos/locks (contrato
single-thread 902a475), zero weak, sizeof(Node)=88 INTACTO (decisão de layout medida em
`evidence/intrusive_rc_plan.md`). Símbolos `_Sp_counted_*` do link: **eliminados por completo** (archive
166→0 ocorrências da família shared_ptr; embed api_tour exe 72→0). Números completos + tabela
antes/depois: `docs/size_ledger.md` §16. A "interface de alocação injetável" planejada aqui ficou
subsumida: o funil real é a fábrica única `IntrusivePtr<T>::make` (+ ::operator new global como
gancho F0 futuro natural). R2 (pool/slab) segue ADIADO e intocado.

**F4 — residues de portabilidade**: roteamento dos `__throw_*` restantes pelo canal `reject()`;
`std::function` → callback template sob EMBEDDED_PROFILE; confirmação de que `NO_IO` +
`format_into` cobrem 100% das bordas de texto (já existe o mecanismo — falta audit fecha-lista).

Cada fase: PR/doc próprio, comparação ANTES/DEPOIS medida (criterios de aceitação de
`plano_alocacao.md` reaproveitados), rollback local se golden mover.

## 4. Conexão com artefatos existentes

- `docs/plano_alocacao.md` — R1 (AtomId u32) é o que torna F1a trivial; R2 (pool adiada) limita F3;
  R4 (memory_budget) absorve o hook de F0; critérios de aceitação reutilizados tal qual.
- `docs/politica_strings.md` — F1a implementa o design-alvo declarado ("backing pode virar char[N]").
- `docs/machine_precision.md` / `docs/size_ledger.md` — baseline de tamanho (§2.3: 341,8 KiB de
  templates inline; §9.9: shim EH −58.880 B) e regra HY-03 de flags.
- `docs/memoria_embarcada_es32.md` — ledger ESP32; F0–F2 reportam para lá.
- `evidence/minicrt` (agente irmão) — prova de conceito freestanding; lista final de símbolos trocados
  entrará como apêndice (coordenação via agent_send registrada).

## 5. Estimativa honesta total

- **Teto medido**: 836 KiB de libstdc++(+libgcc) por imagem classe `api_tour` se linkado estático
  hoje (probe §1.2). Substituir a superfície std:: mira eliminar o `libstdc++.a` do link embed por
  completo → até esse teto menos o que CRT/boot exige. Para `embedded_min` (48 KiB stripped) a
  proporção tende a ser MAIOR (a máquina std pesa mais que o core mínimo) — `[MEDIR-DEPOIS]`.
- **Portabilidade**: F0+F1+F4 eliminam libstdc++ do núcleo (vetado: só ficam templates inline do
  F2 caso não feito); o código-core passa a depender de libc+mathe básica — requisito do fornecedor
  atendido sem tocar API pública.
- **Não-promessa**: os 341,8 KiB inline de templates só caem com F2b (small-vector/shapes próprios),
  que depende de decisão do dono. Sem F2b, o ganho de ROM é o do runtime libstdc++, não do inline.
- **Refinamento medido pós-MiniCRT** (§6): o runtime libstdc++ *alcançável* pela superfície real do
  core é **~38,8 KB** (string-inst 23.764 + emutls 12.254 + rehash 2.308 + hash_bytes 432) — não
  os 836 KiB do teto, que incluem locale/iostream/CRT-boot puxados por links full-surface sem
  `NO_IO`. Dois números honestos: teto de link 836 KiB; piso mensurável do core ~39 KB. O valor
  real para um alvo classe-tour fica entre os dois `[MEDIR-DEPOIS]`.

## 6. Apêndice — lista FINAL MiniCRT (agente irmão, entregue e incorporada)

Fonte autoritativa: `evidence/minicrt_report.md` (tabela trap×fiel completa em §3, sizes em §4).
Link freestanding SimMath+MiniCRT fechado com ZERO undefined; sonda saída byte-idêntica ao build
host. Decisão central de lá: **em vez de reimplementar, EXTRAIR os objetos reais** (fiéis por
construção) — cross-valida diretamente este inventário.

### 6.1 Classificação trap × fiel (superfície confirmada pelo experimento)

| Símbolo | Tratamento | Papel no plano aqui |
|---|---|---|
| `operator new/delete(+sized)`/arrays | fiel sobre Heap API (~3,1 KB shim todo) | confirma F0: novo/delete globais são O caminho; shim já é protótipo do hook |
| `std::_Hash_bytes` | FIEL objeto real `hash_bytes.o` (432 B) | atom_intern é o único site (bate com §1.1); Rota-B da F1a |
| `_Prime_rehash_policy::_M_need_rehash/_M_next_bkt` | FIEL `hashtable_c++0x.o` (2.308 B, zero deps) | idem |
| `basic_string::_M_replace_cold` + instanciations | FIEL `string-inst.o` (23.764 B) | maior peça do runtime; deps (new/delete, mem*, throw_*) resolvidas pelo shim — superior ao trap planejado |
| `__emutls_get_address` | FIEL `emutls.o` REAL de libgcc_eh.a (12.254 B); stub caseiro anterior ERRADO (segfault nos scratch TLS de Integer::divmod) | TLS thread_local do core exige o objeto real; lesson learned documentado |
| `floor/fabs/ceil/trunc/ldexp/atexit/mem*/pthread_*` | fiéis triviais / stubs single-thread honestos | fecha a lista libm/CRT da §1.1 |
| `__throw_*` (5) + `__cxa_*`/`_Unwind_Resume`/abort/exit/strtod | TRAP (`__builtin_trap`), nunca exercitados | bate exatamente com os 8 `__throw_*`/EH do §1.1 → F4 (rotear pelo `reject()`/trap) confirmado |
| `ostream::write`/`operator<<`, vtables type_info | TRAP/dados zerados; com `--gc-sections` nem são referenciados | confirma isolamento `SYMMATH_NO_IO` + `format_into` |

Notas estruturais que viram pré-requisitos de qualquer porta: startup próprio caminhando
`__CTOR_LIST__` (sem CRT ctors de namespace-scope não rodam → segfault), entry `-Wl,-e`, renomeações
via `objcopy --redefine-sym` exigem nome MANGLED, licenças GPL+Runtime Exception dos objetos
extraídos (decisão do dono para versionamento — hoje só `evidence/`).

### 6.2 Sizes medidos (probe gc stripped 61.440 B, decomposição de seções)

libsymmath.puxado 131.768 B (~73%) · **libstdc++/libgcc REAL 38.758 B (~21%)** · shim 3.100 B ·
MiniCRT 6.642 B · probe ~1.100 B. O binário final freestanding fica ABAIXO do `embedded_min` com
CRT (61.440 < 76.814) porque `--gc-sections` deleta instanciations órfãs presas junto do CRT no
embed recipe atual — dado direto para a §5 (piso ~39 KB vs teto 836 KiB).

Pendências restantes desta seção: nenhuma quanto à coordenação (entregue). Permanecem abertas:
decisão do dono F2b/R2 (§5) e re-medição NO_EXCEPTIONS isolada se F0 mudar o funil de alloc.

*Artefatos desta fase (todos em `evidence/`, read-only quanto a src/include/tests):*
`port_audit_scan.sh` (varredura reproduzível), `port_audit_undef*.txt` (símbolos classificados),
`port_tour_dyn.stripped.exe` / `port_tour_static.stripped.exe` (probe de link estático),
`port_map_static.txt` (mapa de link com membros puxados do libstdc++.a).
## 7. Decisão do dono (dez/2026): MiniCRT NÃO adotado — uso revertido

O experimento freestanding com MiniCRT (seções/apêndice anteriores, dados preservados como
medição histórica) foi DESADO pelo dono: nenhum artefato MiniCRT é usado ou referenciado pelo
produto — clones e sondas removidos de evidence/. O plano permanece o da §3 (F0 funil SymAlloc → F1
mapas próprios → F2b small-vector sob decisão), sem depender de CRT externo: o caminho de link
minimalista futuro consumirá o F0 diretamente. Lições que sobrevivem como dado medido (e não como
diretriz): extrair objetos reais do runtime em vez de reimplementar; shim manual custa ~3 KB;
startup próprio precisa percorrer lista de ctors.
