# size_report — Relatório final da missão de otimização de tamanho/RAM

> Regido por `docs/missao_otimizacao_tamanho.md`. Trilha completa e evidências em
> `docs/size_ledger.md`; pins de caracterização em `docs/reference/`. Todas as medições
> dual-proxy: MinGW/COFF (build-embed, compatível com histórico) + WSL/Linux ELF (build-wsl).
> **Proxy = aproximação** (codegen/libstdc++ ≠ xtensa `-Os`); nenhuma mudança foi verificada em
> hardware real — verificação xtensa agendada (toolchain ESP-IDF já mediu o LTO em lab; §5).

## 1. Baseline → final (dual-proxy)

| Métrica | Baseline (HEAD 16a3444+árvore) | Final (pós-C2) | Δ |
|---|---:|---:|---:|
| embedded_min.stripped MinGW | 44 046 B | 44 046 B | 0 (ver §2: TUs tocados fora do consumer mínimo) |
| embedded_min.stripped WSL | 35 016 B* | 35 016 B | 0 (idem) |
| RAM estática (.data+.bss, ELF) | 8 + 40 B | 8 + 40 B | 0 |
| text retido no link (map ELF) | — | 17 953 B | referência p/ futuras ondas |
| heap/op nintegrate (comparativo host) | pico 1 372 B; 1 134 601 allocs | pico 1 308 B; 1 134 599 allocs | −64 B, −2 allocs |
| heap/op caminho de regras (API transform) | pico 1 092 B; 27 allocs | pico 1 060 B; 25 allocs | −32 B, −2 allocs |
| pilha máx (frames, comparativa host) | inalterada | inalterada | 0 |

\* baseline WSL originally publicado como 116 936 B era configurado errado (sem
SYMMATH_EMBEDDED_FLAGS); corrigido durante a sessão (§1.1/§6 do ledger). Números xtensa reais de
controle (lto-missao): 192 276 B stripped / text 81 995.

Escala de aceitação real das duas mudanças aceitas é INTERNA à biblioteca (objeto/nm), porque o
consumer mínimo não linka os TUs tocados — registrado honestamente em vez de inflar o portão.

## 2. ACEITAS (hash + delta por proxy, marca proxy-accepted)

### C1 — `8f94d36` perf(size): Sampler do kernel numérico como fn-ptr+ctx
- `src/numeric/integrate.cpp`: `std::function` → struct fn-pointer+ctx; trampolines
  `expr_probe`/`bb_probe`; chamadores limitados aos 2 internos do TU.
- Objeto integrate.cpp text: COFF 10 512→9 728 (**−784 B**) · ELF 9 281→8 421 (**−860 B**).
- Heap/op nintegrate: −2 allocs, pico −64 B (caixa da captura eliminada).
- Caracterização byte-idêntica ao pin (`docs/reference/size_char_baseline_c1c2.txt`).

### C2 — `5853732` perf(size): drop_from_add como fn-ptr
- `src/engine/rules.cpp`: predicado por-valor `std::function` → ponteiro-de-função; captura 8 B
  vive no SBO ao entrar no RuleFunction.
- Objeto rules.cpp text: COFF 9 280→9 072 (**−208 B**) · ELF 10 266→10 077 (**−189 B**).
- Caminho público algebraic_rules()+transform(x+0): allocs 27→25, pico −32 B
  (probe dedicado `tools/probe_rules_alloc.cpp`).
- Nota honesta: simplify() não usa RuleSet; ganho vale na API transform/rules.

Portões em ambas: ctest build-f3 COMPLETO 36/36 verde (revalidado pelo mantenedor em snapshot
isolado), function_length rc=0, module_budget ok, goldens intactos (nenhum golden editado/regenerado).

## 3. REJEITADAS / NÃO-APLICÁVEIS (com motivo)

| Candidato | Motivo da não-aplicação |
|---|---|
| C4 (reserve/acúmulo em frações parciais) | Perfil fechado: ~80% das 14 065 allocs são temporários de `Integer` (vector<unsigned int>: ctor/divmod/operator-) na normalização racional/polimonial; reserve() não ataca esse volume. Reestruturar viola acordo → virou PROPOSTA (§4). |
| C3 (dead code via .map) | Map do link dedicado: text retido 17 953 B todo em core pequeno; gc-sections já removeu 100% do inalcançável; nenhum símbolo morto por teste/registro sobrou. Nada a cortar. |
| C5 (static não-const → const) | Único static mutável é o store de trace (guarda SYMMATH_TRACE, compilado a nada no embarcado); .data 8 B + .bss 40 B no binário vinculado. No-op comprovado. |
| C6 (near-duplicates integ_*) | Skipado por decisão humana prévia: estimativa <64 B viola limiar (§7) e aumentaria complexidade. |
| S1 (dedup interno de core/format.cpp) | MEDIDO E REVERTIDO: helpers explícitos SUBIRAM o símbolo afetado nos dois proxies (objeto format.cpp text COFF 3 008→3 152 = +144 B; ELF 3 223→3 482 = +259 B) com zero redução linkada — sob -Os o GCC já funde corpos idênticos; saídas pinadas byte-idênticas antes/depois (`tools/probe_format_pins.cpp` + `docs/reference/size_format_pins_pre_s1.txt`, pins commitados em `06696f2`). Lição: medir candidatos de dedup ANTES de escrevê-los. |
| Sampler nintegrate (posição 6 da cadeia pós-HWM) | REJEITADO POR MEDIÇÃO SEM CÓDIGO ESCRITO: perfil das 1 134 599 allocs/op mostra compartilhamento DA AVALIAÇÃO DA ÁRVORE = **0,00%** (frames sample_node/sample_fn/rational_double/combine não alocam — recursão pura sobre referências); dominador real = **1 116 238 (98,4%) via `__new_allocator<unsigned int>::allocate` sob `Integer::divmod/operator=/operator-`** — aritmética bignum da REFINAÇÃO de intervalo por painel, não da amostragem. Pré-avaliar a árvore 'UMA vez' economizaria literalmente ZERO ⇒ §7 (<64 B efetivo + complexidade nova). Gate de pré-avaliação SATISFEITO pela medição mesma; item remanescente real virou P-SAMPLER-RATIONALS (§4). Artefatos: pin `docs/reference/size_char_baseline_c1c2.txt` (evals=1837/value exato) reexecutável. SZ-P4 permanece AGUARDANDO-DEC com bisseção N*=202 intacta. |

## 4. PROPOSTAS para decisão humana

- **P-SAMPLER-RATIONALS** (linha GAP-DEC na fila do autopiloto, registrada com meu insumo integral):
  atacar o dominador bignum da refinação de intervalo exige DECISÃO DE DESIGN sob bit-exatidão IEEE
  e ordem canônica preservadas. Duas alternativas explicitamente rotuladas como decisão humana:
  (i) representação de pontos de painel com profundidade racional limitada; (ii) memoização de
  conversões/cálculos repetidos na refinação. Nenhum meio-termo inventado; nada disso toca destruição
  recursiva ⇒ bisseção N*=202 do SZ-P4 permanece intacta e AGUARDANDO-DEC.
- **P-LTO**: x86 incremental −8 192 B (−20,7%); **xtensa real incremental −92 680 B (−48% sobre
  controle -Os+gc)** — docs/lto_report.md §§1–2 (goldens byte-idênticos, UBSan limpo, MinGW
  comprovadamente incompatível com -flto; module_budget fica inválido sob LTO). Veredito da missão
  irmã: aprovar como opt-in condicionado, sectioning primeiro. Decisão de aplicação é sua/repositório.
- **P-HEAP-C4**: atacar os temporários bignum (storage vector<unsigned int> do Integer) no caminho
  de frações parciais — maior alavanca de heap medida (~11,2k allocs/op de um caso simples). Exige
  design (small-buffer optimization ou arena), risco médio-alto em semântica exata. Fora do escopo
  mínimo desta missão.
- **P-ONDAS-S (sobreviventes do gc no consumer mínimo)**: S1 cluster dump/format/fn_kind_name
  (~3,2 KB), S2 clones do ctor Rational (~1,7 KB duplicados), S3 instanciações vector<unsigned int>
  vivas (~0,76 KB), S4 structural_order (695 B; exige prova de equivalência canônica). Não adotadas
  nesta sessão por ordem humana ter mantido C1..C5.
- **P-PILHA-FreeRTOS**: pior-caso estimado de integrate_node ~32–42 KB host-comparativo ×16 níveis
  (teto kMaxDepth) vs tasks típicas 3 584–8 192 B — risco de crash independente de tamanho; sugerir
  protocolo de high-water-mark no hw e limites de profundidade por task. Valores x86 não transferem;
  repetir com -fstack-usage xtensa quando houver toolchain/hardware.

## 5. Alavancas de build NÃO tentadas aqui (apenas sugestões, com estimativa)

- Adoção formal de `SYMMATH_EMBEDDED_FLAGS` como contrato (já presente nos builds de perfil; um
  terceiro o desligou por engano durante a sessão — incidente registrado no ledger §6).
- `-flto`/IPO condicional (ver P-LTO; ganho xtensa estimado ~−92 KB no alvo mínimo).
- Toolchain xtensa no CI: controle 192 276 B medido em lab; confirmação final das mudanças
  proxy-accepted pendente do hardware do usuário.

## 6. Estado dos portões no encerramento

ctest build-f3 36/36 verde · function_length rc=0 · module_budget ≤200 KiB/módulo · gate flash
MinGW 44 046 ≤ 65 536 · goldens D01/D04 e adversariais intactos · nenhuma regra da seção 2 violada
(additive-only preservado; nenhuma superfície pública alterada; nenhuma ausência/promessa invertida;
ordem canônica intocada).
## 7. PROPOSTA LTO Fase 2 — virada `SYMMATH_LTO` default-OFF → ON (documento de decisão; o flip NÃO está aplicado)

Elo 3 da cadeia QV2 (§APÊNDICE QV2 de docs/decisiones.md). Evidência-base já landeada: D2 Fase 1
(`65a88f2`) entregou a option CMake `SYMMATH_LTO` default-**OFF** com guard GNU-não-MinGW e delta
validado no lab: embedded_min.stripped **35 016 → 26 824 B (−8 192, −23,4%)** no proxy WSL/ELF,
reproduzido no experimental; goldens byte-idênticos sob LTO conforme docs/lto_report.md §3.1.
ROTULAÇÃO DE PROXY (disciplina adaptação-B): esse delta é x86-64 Linux ELF / GCC do toolchain WSL;
JAMAIS apresentado como footprint xtensa-alvo — o alvo real só pode ser medido quando houver
hardware físico ou QEMU funcional.
HWM pós-VIA-D (elo 2, estático xtensa esp-13.2.0 SEM LTO rotulado): destruição colapsada a
~Node 560 B FIXO; dominator atual canon-construction ≈592 B/nível; frames mudaram de regime —
medição HWM dinâmica pós-LTO segue PENDENTE (QEMU exige libSDL2 sem sudo; sem proxy silencioso).

CONTEÚDO DO FLIP PROPOSTO (uma linha em CMakeLists.txt): `option(SYMMATH_LTO ...)` passa de OFF
para ON **apenas dentro do bloco do perfil embarcado**; host/CI inalterados; MinGW segue sem LTO
(documentado como limitação do toolchain local — proxy COFF continua sem `-flto`).

PROTOCOLO DE VERIFICAÇÃO NA VIRADA (obrigatório antes de commitar o flip):
1. build-embed + build-wsl com LTO ON: ctest FULL verde nos dois modos;
2. goldens NUMÉRICOS (bisseção/Simpson/RK4/n_value com cotas) byte-idênticos EMPIRICAMENTE re-verificados nesta HEAD (não confiar apenas no §3.1 do lto_report);
3. -fsanitize=address,undefined corrido sob flags equivalentes ao perfil (UB latente pode ser exposto por LTO);
4. module_budget --check ≤ 200 KiB/módulo pós-virada; gate flash factual registrado (MinGW inalterado);
5. HY-05 rebuild fresco dos artefatos canônicos após mudança de flag.

RISCOS REGISTRADOS: (i) GCC xtensa tem histórico de avisos IRAM/ISR sob `-flto` — revisar warnings
no build-alvo real quando houver hardware/QEMU; (ii) frames crescem sob inlining inter-TU — tetos
defensivos do canal stack_budget foram auditados SEM LTO e devem ser re-auditados na virada (remedição
junto do HWM dinâmico); (iii) tempo de build cresce (CI iterativo) — custo documentado, não bloqueante.

DECLARAÇÃO EXPLÍCITA DE PENDÊNCIA (condição ratificada pelo orquestrador): a validação de frames
PÓS-LTO está **PENDENTE** — `-fstack-usage` por TU sob `-flto` não mede inlining inter-TU
honestamente e o HWM dinâmico está bloqueado por libSDL2/sudo/pool-404. A virada default-OFF→ON
só ocorre APÓS essa validação **OU** decisão humana explícita assumindo o risco — NUNCA
silenciosamente por ausência de medição.

RECOMENDAÇÃO: aprovar a virada CONDICIONADA aos 5 itens acima verdes nesta HEAD; caso o item 2 falhe
em qualquer golden, PARE e reporte (classe S1-latente-UB, protocolo de parada dura da casa). A decisão
final é humana; este documento não aplica nada.
