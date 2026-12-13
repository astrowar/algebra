# Relatório LTO — missão DEDICADA (avaliação ANTES de decisão humana)

> Agente: lto-missao · Data da medição: snapshot da working tree em HEAD `2b0f1da` (+WIP de outras
> frentes visível na árvore). Nenhum build do repo foi alterado (regra §2.10 da missão irmã);
> todos os números vieram de builds experimentais dedicados (`~/lto-lab` no WSL, scripts
> `tools/lto_build.sh`, `tools/lto_xtensa.sh`, `tools/lto_measure.sh`, `tools/lto_sections.py`,
> `tools/lto_stack.py`, probe `tools/lto_golden_probe.cpp`).
> **Este documento NÃO é aceitação**: é insumo para a decisão humana sobre P-LTO (§9 PROPOSTA).

## 0. Resumo executivo (veredito adiantado)

O delta de −77% registrado originalmente era **artefato de controle incorreto** (baseline sem
`-ffunction-sections/-fdata-sections`, já corrigido pela frente irmã — ledger §1.1/§6). Com o
controle correto, a decomposição é:

| Alvo | Ganho sectioning+gc (SEM LTO) | Ganho LTO INCREMENTAL sobre esse controle |
|---|---:|---:|
| x86-64/WSL (proxy) | −81 920 B (−70%) | **−8 192 B (−23% sobre controle)** |
| **Xtensa real (ESP32-like)** | −432 632 B stripped (−69%) | **−92 680 B stripped (−48% sobre controle)** |

**Veredito recomendado: APROVAR COMO OPT-IN CONDITIONADO** (detalhe §7), com duas condições duras:
(1) o ganho grande vem primeiro do *sectioning* (`SYMMATH_EMBEDDED_FLAGS`), que NÃO exige LTO e tem
risco muito menor — adotar essa alavanca primeiro; LTO é a segunda fase, medida e validada em
xtensa real com protocolo de pilha FreeRTOS. (2) Guard por compilador: **MinGW não pode receber a
flag** (quebra de link comprovada empiricamente, §3.5).

---

## 1. Ponto 1 — CONTROLE CORRETO e decomposição do ganho

### 1.1 O que os flags gravados provam

Flags reais gravadas nos `flags.make`/`link.txt` dos builds registrados (verificadas antes desta
missão):

- `build-wsl` (baseline antigo): `-Os -DNDEBUG … -fno-exceptions -fno-rtti -DSYMMATH_NO_LIBC_FLOAT …`
  + `-Wl,--gc-sections` NO LINK — mas **SEM** `-ffunction-sections/-fdata-sections`
  (`SYMMATH_EMBEDDED_FLAGS=OFF`). Sem seções por função, o gc-sections quase não tem o que coletar:
  `--gc-sections` só remove seções inteiras referenciadas individualmente.
- `build-wsl-lto`: idem + `-flto` em compilação E link (`-flto=auto -fno-fat-lto-objects`).
  Também sem function-sections.

Conclusão: o baseline registrado **não era** "-Os + gc-sections eficaz"; era "-Os + gc-sections
ineficaz". Comparar LTO contra ele creditava ao LTO o trabalho do sectioning. Confirmado
independentemente por rebuild limpo no lab: base reproduz exatamente 116 936 B; gcf (controle
correto) reproduz exatamente 35 016 B; lto reproduz exatamente 26 824 B — batendo com o ledger
corrigido da frente irmã (§1.1/§3).

### 1.2 Decomposição medida (x86-64 WSL, GCC 15.2.0, `-j20`)

| Config | Flags deltas vs perfil embarcado | stripped | text* | build s |
|---|---|---:|---:|---:|
| base | (como registrado) | 116 936 | 98 742 | 19 |
| **gcf (CONTROLE)** | `+ -ffunction-sections -fdata-sections` | **35 016** | 18 900 | 21 |
| lto | `+ -flto` (como build-wsl-lto registrado) | 26 824 | 14 864 | 34 |
| ltogcf | sectioning + `-flto` | 26 824 | 14 864 | 41 |

\* text/data/bss medidos via `readelf -S` (`tools/lto_sections.py`); método próprio deste relatório,
internamente comparável. Totais stripped conferem exatamente com o ledger.

Decomposição do ganho declarado (−90 112 B original):
- **−81 920 B (90,9%)** = sectioning + gc — alcançável SEM LTO (`gcf`). Não é ganho de LTO.
- **−8 192 B (9,1%)** = incremento REAL do LTO sobre o melhor controle não-LTO
  (gcf→ltogcf; `lto` puro chega ao mesmo 26 824 porque o gc inter-TU do LTO substitui o papel do
  sectioning). É a "redundância inter-TU que gc sozinho não alcança": dead code removível só após
  fusão das TUs (ex.: chamadas cruzadas que mantinham vivos símbolos que morreriam caso a TU fosse
  vista como um todo).

Redundância "real" (dentro da TU, duplicação de código gerado): **zero medido** — LTO não duplica
nem remove duplicatas intra-TU aqui; o ganho incremental é exclusivamente inter-TU (IPA-DCE +
inlining cross-object). Candidatos C1–C6 da frente irmã permanecem válidos e ortogonais ao LTO.

## 2. Ponto 2 — XTENSA REAL (medido; instalação autorizada concluída)

### 2.1 Toolchain e versões documentadas

- Toolchain: **crosstool-NG Espressif oficial** `esp-13.2.0_20260203`,
  `xtensa-esp-elf-gcc (crosstool-NG esp-13.2.0_20260203) 13.2.0`, host linux-x86_64
  (tarball `xtensa-esp-elf-13.2.0_20260203-x86_64-linux-gnu.tar.xz`, 111 MB, release oficial
  github.com/espressif/crosstool-NG). Instalado em `~/lto-lab/xtensa`.
- ESP-IDF: clone raso de `master` (commit `2ef4b3a9`) apenas para inspeção dos Kconfig/cmake.

### 2.2 "O baseline xtensa real incluiria LTO?" — **NÃO** (item explícito pedido)

Verificado direto na árvore-fonte do ESP-IDF master:

- `CONFIG_COMPILER_LTO_LINKTIME`: `bool … default n` (Kconfig, ~linha 877).
- `CONFIG_COMPILER_LTO_COMPILETIME`: `default n`, depende do linktime (~linha 900).
- Quando HABILITADOS, o IDF usa `-flto=auto` (`tools/cmake/compiler_options.cmake:455,668`) e —
  detalhe importante — passa a injetar `-ffunction-sections -fdata-sections` **também no link**
  (comentário do próprio IDF: sem isso o LTRANS emite seção única e o gc-sections falha).
- Ou seja: **não há dupla-contagem** — o baseline de projeto sob ESP-IDF padrão compila sem LTO.
  Mas o IDF padrão JÁ usa `-ffunction-sections -fdata-sections` + `-Wl,--gc-sections`
  (compiler_options.cmake:79 e :475) → **o controle honesto no xtensa real é a config `x-gcf`**,
  não a `x-base`. Qualquer ganho anunciado deve ser medido contra `x-gcf`.
- Bônus: o próprio Kconfig do IDF documenta o risco de pilha do LTO ("LTO can also increase task
  stack usage…check the stack high water mark") — converge com nosso §4.

### 2.3 Medições xtensa (target mínimo equivalente a embedded_min.cpp)

Método: todas as 69 TUs da library (lista exata do `add_library(symmath ...)`) +
`examples/embedded_min.cpp`, flags idênticas ao perfil embarcado do repo
(`-Os -DNDEBUG -fno-exceptions -fno-rtti -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_IO
-DSYMMATH_NO_LIBC_FLOAT -fno-threadsafe-statics -fno-ident -fno-asynchronous-unwind-tables
-fno-unwind-tables`) + flags de alvo `-mlongcalls -mtext-section-literals`, link estático com
`-Wl,--gc-sections`. Script `tools/lto_xtensa.sh`.

| Config | stripped total | .text | .rodata | .eh_frame | data | bss | tempo s |
|---|---:|---:|---:|---:|---:|---:|---:|
| x-base (-Os+gc, sem fsections) | 624 908 | 353 859 | 9 921 | 7 180 | 272 | 596 | 46 |
| **x-gcf (CONTROLE honesto)** | **192 276** | **81 995** | 5 037 | 7 132 | 268 | 432 | 42 |
| x-lto (-flto+fsections+gc) | **99 596** | **40 031** | 4 089 | 7 024 | 268 | 432 | 41 |

Leitura no alvo real:
- Sectioning+gc: −432 632 B stripped / −271 864 B text (mesma história do proxy: é a alavanca grande).
- **LTO incremental sobre controle: −92 680 B stripped (−48%) / −41 964 B text (−51%).**
  No xtensa o ganho INCREMENTAL do LTO é proporcionalmente ~2× maior que no proxy x86
  (−48% vs −23%) — instruction density RISC amplifica dead-code inter-TU elimination.
  **A tese central se confirma, com número maior no alvo real.**

### 2.4 Avisos específicos xtensa (IRAM/seções/atributos)

- Compilação + link das 3 configs: **0 avisos próprios** do código SymMath (25 warnings totais por
  build, todos stubs de syscall do newlib genérico — `_getpid`, `pthread_*` etc., filtrados).
- Nenhum warning de atributo de seção/`section type conflict`: esperado, pois libsymmath não usa
  nenhum atributo de seção hoje. Risco futuro relevante: se algum dia houver colocação IRAM/
  `.flash.rodata` manual, componentes/targets com linker fragments são EXCLUÍDOS do LTO
  compile-time pela própria política do IDF (documentado no Kconfig) — registrar como restrição
  de design future (§7 riscos).

### 2.5 Desvios declarados (honestidade da medição)

- Toolchain bare-metal + newlib genérico, NÃO firmware ESP-IDF completo: sem particionamento real
  de segmentos `.iram0.text`/`.flash.rodata` (isso exigiria app IDF completa). Os números são
  COMPARATIVOS entre as três configs no mesmo apparatus — válidos para o delta, não absolutos
  para orçamento de chip.
- Novo LTO também otimiza libstdc++/libgcc estáticas; parte dos −92 KB inclui biblioteca padrão.
- Um único target xtensa genérico (sem `-mtune` específico de LX6/C3); repetir por chip quando
  houver hardware (usuário mencionou possuir).

## 3. Ponto 3 — TESTES VERDES COM LTO + goldens byte-a-byte + UBSan

Ambiente: builds Debug `SYMMATH_ALLOW_EXCEPTIONS=ON` no WSL (GCC 15.2), ctest -j20.

| Build | ctest | Observação |
|---|---|---|
| b-t-nolto (sem LTO) | 35/36 | única falha: gate `function_length` |
| b-t-lto (Debug + `-flto`) | 35/36 | MESMA única falha, idêntica |
| b-san (UBSan+ASan-lite, `-fsanitize=undefined,fno-sanitize-recover=all`) | 35/36 | mesma falha; **zero achados de sanitizador** |

A falha `function_length` é **pré-existente e atribuível a WIP de outra frente** (regra 9 — não
consertei, relato): violações novas em `tests/modules/solver_solve_test.cpp:562` etc.; prova de
atribuição: no snapshot limpo de HEAD (`git archive`, somente leitura) o gate passa
("nenhuma violação fora da baseline"). Idêntica nos três builds ⇒ **neutra para a comparação
LTO×nolto**. Portões matemáticos: 35/35 verdes em ambos.

### 3.1 Goldens numéricos IDÊNTICOS byte-a-byte (prova direta)

Probe dedicado `tools/lto_golden_probe.cpp` imprime as saídas numéricas douradas em forma
determinística e linkage separado; compilado contra `libsymmath.a` dos builds nolto e LTO:

- bisseção RIGOROSA `x²−2` em [1,2]: valor racional exato
  `3184525836262887/2251799813685248`, cota de erro `1/2251799813685248`, iterações/avaliações;
- `bounded_roots(x³−x)`: midpoints/cotas formatados + campos failure/status/bound;
- `definite_integral(x², [0,1])` (Simpson → Estimated/F10): midpoint `1/3` + cotas;
- RK4 (`y'=y`, passo 1/50, 51 nós): reached exato + valores interpolados em 1 e 1/2;
- `nroots(x²−2)`: completude, soma de multiplicidades, partes re/im com BoundKind;
- formas simbólicas estáveis (`integrate(x·cos x)`, `integrate(x/(x²−1))`).

Resultado: **diff das saídas = IDÊNTICO (39 linhas, byte-a-byte)** entre nolto e LTO.
LTO não expôs UB latente observável nesta superfície (convergente com UBSan limpo).

### 3.2 MinGW: limitação local COMPROVADA (não é suposição)

Premissa "LTO indisponível no MinGW" verificada empiricamente: o compilador do repo
(BrechtSanders UCRT GCC 16.2.0 r3) ACEITA `-flto` em hello-world, mas no build dedicado completo
(`build-lto-mingw`, removido após a medição) a **biblioteca compila e os executáveis FALHAM no
link**: `undefined reference to symmath::solve(...)`, `symmath::failure_kind_name(...)` ao ligar
contra `libsymmath.a` — falha clássica de seleção de membros de arquivo-arquivo COFF sob LTO.
Portanto: **LTO nunca pode ser oferecido no caminho MinGW desta máquina**; a implementação futura
precisa de guard por compilador/plataforma (§7). (Não é causado pelo WIP de solver: a TU compila;
a resolução no link é que quebra.)

## 4. Ponto 4 (+ alerta do usuário) — PILHA e BUILD TIME

### 4.1 Frames (`-fstack-usage`, max static frame por função, B)

| Função (recursiva/calorosa) | sem LTO | com LTO | Δ |
|---|---:|---:|---:|
| `integrate_node` (recursiva) | 1 136 | 1 040 | −96 |
| `row_sqrt_quadratic` | 1 008 | 1 008 | 0 |
| `fold_operands` | 720 | 736 | +16 |
| `diff_core` | 672 | 656 | −16 |
| `canon_polynomial` | 432 | 576 (+clone `.constprop` 592) | **+144** |
| `basis_self_rule` | 624 | 576 | −48 |
| **Σ todos os frames da suíte** | 410 000 | 441 336 | **+31 336** |

Leituras obrigatórias (o usuário trata pilha como risco de crash):

1. Nas recursivas monitoradas o efeito líquido é PEQUENO e misto (−96…+144 B/frame); o crescimento
   agregado de +31 KB concentrate-se em clones `.isra/.constprop` e código de teste, não nas
   recursivas do kernel.
2. **`.su` sob LTO SUBESTIMA o pior caso**: inline cross-TU ocorre no link e os inlinees entram no
   frame do chamador sem aparecerem como funções próprias no `.su` (limite conhecido do mecanismo).
   O número honesto é: "frames medidos quase neutros; margem de erro a favor do risco desconhecida".
3. Contexto da frente irmã (ledger/alerta): profundidade máx. observada de `integrate_node` = 4
   (teto `kMaxDepth`=16), worse-case estimado 32–42 KB host-comparativo — **já acima da pilha típica
   de task FreeRTOS (3 584–8 192 B) COM OU SEM LTO**. Frame × teto: `integrate_node` ≈ 16,6–18,2 KB
   só ela × 16 níveis. Conclusão: LTO não é o fator decisivo do risco de pilha, mas qualquer
   rollout DEVE vir com protocolo de high-water-mark (ver §7).
4. Repetibilidade: medição única por config (determinística por construction); oscilação <1% não
   investigada — diferença relevante mínima aqui é +144 B.

### 4.2 Build time (CI iterativo)

| | configure+build x86 `-j20` | xtensa sequencial |
|---|---:|---:|
| sem LTO (gcf) | 21 s | 42 s |
| com LTO (ltogcf) | 41 s (**+95%**) | 41 s (~neutro*) |

\* no xtensa a compilação sequencial domina e o `-flto` ficou dentro do ruído; em CI real com
parallelism o custo do LTRANS aparece no link (no x86 medido: +20 s p/ link LTO). Impacto de CI:
moderado, aceitável para perfil embarcado opt-in (builds diários seguem sem LTO).

## 5. Ponto 5 — IMPACTO POR MÓDULO e mudança de ranking

### 5.1 module_budget (teto 200 KiB/módulo) sob LTO — semântica QUEBRA

Objetos `.o` do profile LTO contêm GIMPLE IR slim (`-fno-fat-lto-objects`), NÃO código de máquina:

| módulo | objetos gcf (code machine) | objetos ltogcf (IR) |
|---|---:|---:|
| calculus | 559 240 B | 3 828 952 B (~7×) |
| algebra | 513 624 B | 3 699 752 B |
| internal | 268 824 B | 1 647 240 B |

Portanto `tools/module_budget.sh` medindo bytes compilados **fica semanticamente inválido sob
LTO** (mediria IR). Recomendação: manter o gate de módulo NO build de perfil não-LTO (que continua
sendo o default mesmo se LTO virar opt-in) e, quando LTO estiver ativo, medir contribuição no
binário final vinculado (map file), não objetos. Teto de 200 KiB/módulo permanece válido como está.

### 5.2 Ranking pós-LTO (para a onda perf(size) da agente irmã)

Top símbolos do ELF final (nm --size-sort, desmanchado abreviado):

- **Baseline registrado (sem fsections)**: dominado pelo kernel de canonização —
  `trig_id_node_rule` 8 028, `rat_of` 3 493, `canon_polynomial` 3 053, `atom_key_of` 2 276,
  `candidate_impl` 2 232, `canon_render` 2 009…
- **Controle correto (gcf)**: o embedded_min exercita um footprint pequeno — maiores símbolos caem
  para `dump` 1 153, `Rational::Rational` 859, `Integer::operator*` 840, `divmod` 792,
  `structural_order` 695, `main` 689 (símbolo total 21 032 B). O `integrate_node` de 14 KB do
  ledger §5 não está mais no conjunto vivo deste alvo — foi morto pelo gc agora eficaz.
- **Pós-LTO (ltogcf)**: `main` 3 044 (absorveu inline cross-TU), `dump` 2 373,
  `Integer::divmod` 1 866, `Buffer::integer`/`Integer::operator*` 732, `structural_order` 703
  (símbolo total 15 123 B, −28% vs gcf).

**Mensagem à agente irmã (enviada via agent_send):** o ranking de candidatos dela mudou de base —
usar o top-símbolos do controle corrigido (gcf) como referência de "o que pesa no alvo", não o do
baseline inchado; sob LTO o ranking colapsa para helpers de Integer/text e o ganho passa a ser
dominado por eliminação inter-TU (que o LTO cuida sozinho), então candidatos intra-TU (C1 std::function,
C2 cópias) continuam sendo a alavanca COMPLEMENTAR, não redundante. Números exatos neste §5.2.

## 6. Números antes/depois por métrica (consolidado)

| Métrica | Antes (registro) | Depois (medido) | Fonte |
|---|---:|---:|---|
| Delta LTO publicado (proxy WSL) | −90 112 B (−77%) | **−8 192 B (−23% vs controle)** | §1.2 |
| Alavanca real por trás do número | "LTO" | **sectioning+gc: −81 920 B** | §1.2 |
| Delta LTO xtensa vs controle honesto | (não existia) | **−92 680 B stripped (−48%)** | §2.3 |
| Goldens numéricos sob LTO | (não verificados) | **byte-idênticos** (bissection/Simpson/RK4/nroots/simbólico) | §3.1 |
| UBSan suite | (não roda com LTO) | limpo (35/35 matemáticos) | §3 |
| Ctest LTO Linux | — | 35/36 (falha única pré-existente/WIP, idêntica sem LTO) | §3 |
| MinGW + LTO | premissa "indisponível" | **confirmado: link quebra** (undefined refs, COFF archive) | §3.2 |
| Frame integrate_node | — | 1 136→1 040 B (−96); Σ suíte +31 KB (clones/testes) | §4.1 |
| Build time | — | x86 +95%; xtensa ~neutro | §4.2 |
| module_budget sob LTO | — | invalido p/ objetos (IR); manter gate no build não-LTO | §5.1 |

## 7. Ponto 6 — RISCO/ESFORÇO da implementação futura + VEREDITO

### 7.1 Design proposto (opt-in, NÃO aplicado — só proposta)

- Novo option em CMakeLists.txt (ao lado dos existentes, ~linha 22):
  `option(SYMMATH_LTO "LTO no perfil embarcado (GNU apenas)" OFF)` — default OFF, **somente**
  consumido dentro do bloco `SYMMATH_EMBEDDED_PROFILE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang"`
  com guard extra `AND NOT MINGW` (link quebrado comprovado §3.2).
- Aplicação: `SYMMATH_EMBEDDED_FLAGS=ON` + `-flto` em compile/link dos alvos do perfil
  (padrão idéntico ao usado nos builds experimentais: `-DCMAKE_CXX_FLAGS=-flto`
  `-DCMAKE_EXE_LINKER_FLAGS=-flto` ou target-level; recomenda-se target-level para não vazar em tests).
- Arquivos afetados: **apenas CMakeLists.txt** (~6–8 linhas) + docs (API.md nota; size_ledger §3
  atualizado com este relatório). Nenhuma alteração em src/, include/, tests/, goldens.
- Esforço estimado: <1 h incluindo portões; risco de implementação BAIXO; risco de uso MÉDIO.

### 7.2 Riscos registrados

1. **MinGW/UCRT**: link quebra (comprovado) → guard obrigatório. Conda: N/A neste repo (sem
   toolchain Conda); registrado por completeness da spec irmã.
2. **Pilha FreeRTOS**: `.su` sob LTO subestima (inline cross-TU); worst-case de simbólica já estoura
   3,5–8 KB independentemente de LTO (§4.1 item 3). Rollout exige high-water-mark em hardware real.
3. **Seções/IRAM futuras**: componentes com linker fragments devem ficar FORA do LTO compile-time
   (política do próprio IDF); libsymmath não usa atributos de seção hoje — restrição herada,文档ar.
4. **Numerical drift**: não observado (goldens byte-idênticos + UBSan limpo), mas LTO pode reordenar
   FP associativity em OUTRO compilador/version — manter regra §2.6 (resultados/ordenação canônicos)
   como critério de reversão.
5. **Ferramenta de medição**: module_budget precisa de adaptação se LTO virar default do perfil (§5.1).

### 7.3 VEREDITO RECOMENDADO

**APROVAR o opt-in `SYMMATH_LTO` (default OFF, EMBEDDED_PROFILE apenas, guard GNU-não-MinGW),
CONDITIONADO a:**
1. **Fase 1 primeiro**: aturar/recomendar `SYMMATH_EMBEDDED_FLAGS=ON` (sectioning+gc) como alavanca
   primária — entrega −81,9 KB (x86) / −432,6 KB (xtensa) sem tocar em LTO nem em flag global nova
   de otimização (é a flag que o próprio option já expõe).
2. Fase 2 (LTO) só com **revalidação em xtensa real** (hardware do usuário, chip específico) antes
   de qualquer aceite de métrica, usando este apparatus (`tools/lto_xtensa.sh`) — o número de
   proposal hoje é −92 680 B (−48% vs controle) em toolchain bare-metal novolib.
3. Protocolo de pilha: medição de high-water-mark FreeRTOS nas tasks que rodam simbólica, antes/depois.
4. Portões permanentes: ctest 100% (guard MinGW), probe de goldens byte-a-byte, UBSan — todos já
   verdes com LTO noLinux (§3).

Sem a decisão humana nada é aplicado: nenhum build do repo recebeu flags novas nesta missão.

---

## Apêndice A — Reprodução

```bash
# x86-64 no WSL (snapshot da tree em ~/lto-lab/src):
bash tools/lto_build.sh base | gcf | lto | ltogcf | su-base | su-lto
python3 tools/lto_sections.py            # text/data/bss por build
python3 tools/lto_stack.py su-base su-lto
bash tools/lto_xtensa.sh all             # xtensa real (3 configs)
g++ -std=c++17 -Iinclude tools/lto_golden_probe.cpp <build>/libsymmath.a -o probe && diff saidas
```

Snapshot: HEAD `2b0f1da` + WIP da árvore (solver/linalg/tests de outras frentes — neutro para as
comparações: idêntico em todos os lados). GCC 15.2.0 (WSL Ubuntu), xtensa-esp-elf-gcc 13.2.0
(crosstool-NG esp-13.2.0_20260203), ESP-IDF master `2ef4b3a9` (inspeção Kconfig).