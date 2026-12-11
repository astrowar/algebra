# Auditoria de tamanho com Bloaty — host MinGW/UCRT64 (2026-12-11)

Ferramenta: [google/bloaty](https://github.com/google/bloaty) 1.1, compilado deste host
(MinGW UCRT64, GCC 16.2.0, Ninja, submódulos embutidos: abseil-cpp, protobuf, re2, capstone,
zlib, zstd, lief_pe).

```sh
git clone --depth 1 --recurse-submodules --shallow-submodules https://github.com/google/bloaty.git /c/dev/bloaty-src
cmake -S /c/dev/bloaty-src -B /c/dev/bloaty-src/build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DBLOATY_ENABLE_CMAKETARGETS=OFF
cmake --build /c/dev/bloaty-src/build-mingw -j 8          # ~937 alvos, alguns minutos
cp /c/dev/bloaty-src/build-mingw/bloaty.exe /c/dev/bin/   # e /c/dev/bin no PATH
bloaty --version                                          # -> Bloaty McBloatface 1.1
```

Sem pacote no winget/choco/scoop para Windows; compilar do fonte funciona e é rápido
(`third_party/*` já traz tudo versionado). O binário fica em `C:/dev/bin/bloaty.exe`
(**fora** do repositório — não versionar).

---

## 0. O que o Bloaty entrega e o que NÃO entrega em PE/COFF

Verificado na prática nesta árvore — importante para não perder tempo:

| Fonte de dados | Em `.exe`/`.dll` MinGW | Em `libalgebra.a` (arquivo COFF) |
|---|---|---|
| `sections`, diff (`-- base`) | ✅ funciona | ⚠️ só agregado (`[AR Non-ELF Member File]`) |
| `inputfiles` (vários arquivos) | ✅ funciona | ❌ `.obj` avulso = `unknown file type` |
| `armembers` | — | ❌ membros COFF não decompostos |
| `symbols`, `compileunits`, `inlines`, source-map | ❌ `PE doesn't support this data source` (source-map: só Wasm) | ❌ |

Conclusão: **no host Windows o Bloaty dá seção + diff, não dá função/unidade de compilação.**
A atribuição por função continua sendo `tools/bin_code_hogs.py` (nm+c++filt sobre o exe linkado).
O ganho grande do Bloaty aparece **no alvo real** (ESP32/ELF via esp-idf), onde
`-d compileunits,symbols,inlines` e o modo diff funcionam de ponta a ponta:

```sh
riscv32-esp-elf-bloaty ... build/spiffs/algebra_app.elf -- build/antigo.elf   # diff entre builds
bloaty -d compileunits,inlines app.elf -n 40                                  # quem come flash
```

Enquanto isso, no host, os achados abaixo vieram de `bloaty -d sections` + diff + `nm`/`objdump`.

---

## 1. Perfis de seção (`bloaty -d sections`, build-gcc, Release -O3)

| Binário | arquivo | .text | .data | .rdata | .xdata |
|---|---|---|---|---|---|
| `algebra_demo.exe` | 2.96 Mi | 1.49 Mi (50%) | **1.05 Mi (35%)** | 42 Ki | 63 Ki |
| `algebra_tests.exe` | 5.6 MB | 3.41 Mi (63%) | 1.05 Mi (20%) | 180 Ki | 164 Ki |
| `algebra_diff_probe.exe` | 3.1 MB | 1.57 Mi | 1.05 Mi | 43 Ki | 71 Ki |
| `algebra_equality_tests.exe` | 3.2 MB | 1.85 Mi | 1.05 Mi | 72 Ki | 74 Ki |
| `algebra_pairs.exe` | 2.2 MB | 843 Ki | 1.05 Mi | 18 Ki | 36 Ki |
| `algebra_ram_probe.exe` | 2.2 MB | 1.01 Mi | 1.05 Mi | 29 Ki | 39 Ki |
| `algebra_gcd_bench.exe` | 2.0 MB | 714 Ki | 1.05 Mi | 17 Ki | 31 Ki |
| `algebra_numeric_tests.exe` | 219 Ki | 130 Ki | — | 9 Ki | 4 Ki |

Um `.data` de **exatos 1.05 Mi em todo executável que linka a lib** → ver §2.

---

## 2. Achado A — 1,073,152 B de `.data` 100% zeros: o registry de símbolos

`nm -S --size-sort build-gcc/algebra_demo.exe` aponta um único responsável:

```
000000014017e220 000000000010cd00 D _ZZN7algebra6detail15symbol_registryEvE3reg   # 1 101 056 B
```

É `include/algebra/expr/symbol_store.hpp:101` — `static SymbolRegistry reg;` dentro de
`symbol_registry()`. `objdump -h` confirma a colocação:

```
.data$_ZZN7algebra6detail15symbol_registryEvE3reg   0010cd00   ALLOC, LOAD, DATA   <-- bytes de imagem
.bss                                                00000000
```

E `tools/bin_sections.cpp` (próprio da árvore) reporta a mesma coisa por outro ângulo:
`.data virt 1075.8 KB — %zero 100.0%, maior run de zeros 1088 KB`.

**Impacto:** ~35% do arquivo de `algebra_demo.exe` é uma região inicializada com zeros —
imagem em flash/disco **e** carga em RAM, quando o registro é usado de qualquer forma.
O comentário no código (linhas 90–93) já previa exatamente esse risco
("…put the whole registry in .data (image bytes) instead of .bss — 1 MB of flash on ESP32"),
só que **no host GCC 16.2 a intenção não se realiza**.

Testes feitos (todos `-O3/-Os`, `-std=gnu++20`, GCC 16.2/MinGW):

| Forma da declaração | Seção resultante |
|---|---|
| `static SymbolRegistry reg;` dentro da função (atual) | `.data$…` (1.05 Mi em imagem) |
| idem + `-fno-threadsafe-statics` | `.data$…` (sem mudança) |
| variável `inline SymbolRegistry g_symbol_registry;` em namespace scope | **ainda** `.data$…` |

Ou seja: o gatilho não é o guard do static-local — GCC trata o próprio tipo como
não-constant-initializable aqui (os NSDMIs de `SymbolSlot`/`InternedName` entram na conta).
Não há, portanto, conserto trivial por sintaxe; as opções reais são:

1. **Medir no alvo antes de decidir.** Em ELF/GCC o mesmo padrão pode cair em `.bss`
   (`.data` de zeros só existe porque o linker COFF precisa de conteúdo para seção inicializada).
   Isso decide se o problema é do host ou do alvo — hoje os números de
   `TODO_TAMANHO_ESP32.md` vieram de `size -t` do arquivo estático, que não vê essa seção.
2. **Dividir o registro em objetos separados** (slots / by_id / block_storage), cada um um
   array de nível de arquivo com zero-init puro — o caminho que *garante* `.bss` nos testes
   acima (array em namespace scope foi para `.bss`; o struct agregado, não).
3. **Gate automático:** `tools/bin_sections` já imprime `%zero` por seção; transformá-lo em
   gate ("nenhuma seção > 64 Ki com %zero ≥ 99%") pega regressões desta classe de volta.
4. **Dimensionar por config:** `ALGEBRA_SYMBOL_SLOT_BITS`/`ALGEBRA_NAME_BLOCK_*` vêm de
   `algebra_config.hpp`; em build embarcado esses números valem revisitar — cada byte aqui
   custa flash *ou* RAM, e hoje custa os dois.

### 2b. Feito (2026-12-11): perfil simbólico `-DALGEBRA_TINY_REGISTRY=ON` — medido

Novo knob (`ALGEBRA_SYMBOL_CAPACITY`, com valor default 0 = regra derivada atual) + opção
CMake que aplica o orçamento de 64 símbolos: slots 2^7 = 128 (load 0.50), arena de nomes
4 × 1 KiB.

```sh
cmake -S . -B build-size-tiny -G Ninja -DCMAKE_BUILD_TYPE=Release -DALGEBRA_TINY_REGISTRY=ON
cmake --build build-size-tiny -j 8 && ctest --test-dir build-size-tiny -j 8
# teto custom: -DALGEBRA_SYMBOL_CAPACITY=512 (e subir ALGEBRA_SYMBOL_SLOT_BITS para 9)
```

| | default | `TINY=ON` |
|---|---|---|
| registry (bytes) | 1 101 056 | ~7 300 (slots 2 048 + by_id 1 040 + arena 4 096) |
| `.data` do `algebra_demo.exe` | 1 075,78 KB | **7,59 KB** |
| `.text` do demo | 1 521,7 KB | 1 521,4 KB (sem mudança de código) |
| `algebra_demo.exe` | 3 102 862 B | **2 008 718 B (−35,3%)** |
| maior símbolo do exe | `symbol_registry()::reg` (1,05 Mi) | `expr::evaluate_impl` (34,9 KB) |
| suite | 93/94 | **93/94** (mesmo gate pré-existente) |

Capacidade verificada em execução: internar 200 nomes aceita exatamente 64 e recusa 136;
`parse()` das formas que dependem do nome recusado devolve `<null>` sem crash (antes do
conserto do caminho de recusa, ver ISSUES.md 2026-12-11, isso SEGFAULTAVA em `print()`).

Leitura: no host o ganho é arquivo/disco; no alvo ELF o mesmo corte tira ~1 Mi da imagem
**e** mantém a RAM igual (o registro continua residente). O preço é capacidade: 64 nomes
distintos por processo — suíte inteira passa, mas carga real com vocabulário grande precisa
de um teto intermediário (medição sugerida: instrumentar `reg.count` máximo no workload real
escolhendo entre 64 / 512 / 4096).

---

## 3. Achado B — `ALGEBRA_EMBEDDED=ON` não linka no host, e a causa é só `-Os`

`TODO_TAMANHO_ESP32.md` (§"Bloqueador de proxy no host") atribui o
`undefined reference` ao move-ctor de `std::basic_string` sob `-fno-exceptions`. A bisseção
por flag, no arquivo que falha primeiro (`src/derivative/derivative_detail.cpp`), corrige isso:

| Flags (GCC 16.2/MinGW) | referencia `…basic_stringIcSt11char_traitsIcESaIcEEC4EOS4_`? | obj |
|---|---|---|
| `-O0` | não | 168 736 B |
| `-O1` | não | 26 914 B |
| `-O2` | não | 26 198 B |
| `-O3` | não | 25 482 B |
| **`-Os`** | **sim** | 24 132 B |
| `-Os -fno-exceptions` | sim | — |
| `-O3 -fno-exceptions` | não | — |

E o símbolo **não existe em nenhum runtime instalado**: `nm --defined-only` sobre
`libstdc++.a`, `libstdc++.dll.a`, `libstdc++exp.a`, `libsupc++.a` → 0 ocorrências. Reproduz
também fora desta árvore (6 linhas: `std::string s(sv); … return std::move(s);` + uso).
Portanto é **defeito do toolchain** (codegen de `-Os` chamando um ctor inline que não é
emitido nem exportado), não um erro da lib — vale relatório upstream no GCC.

Consequências práticas:

* Nenhum executável (`algebra_demo`, `algebra_tests`, …) linka contra `libalgebra.a`
  EMBEDDED neste host — a library compila, o link falha (6 referências não resolvidas).
* Trocar `-Os` por `-O2` no bloco EMBEDDED **dessa plataforma** desbloqueia o link de
  proxies no host sem tocar no alvo (esp-idf compila o próprio libstdc++). Medido:
  demo EMBEDDED-like com `-O2 -ffunction-sections -fdata-sections -fno-exceptions
  -fno-rtti -fno-asynchronous-unwind-tables` → linka, `algebra_demo.exe` 3 084 188 B.
* Custo do `-Os` medido objeto a objeto (`.text`): ele é a alavanca de tamanho, não um detalhe —

| `libalgebra.a` | `.text` (todos os TUs) | `.data+.rdata` | archive |
|---|---|---|---|
| `-O3` (default) | 2 692.1 KB | 14 030.7 KB | 18 899 064 B |
| `-Os` (EMBEDDED) | **863.5 KB (−68%)** | 14 026.2 KB | 17 129 070 B |
| `-O2` + flags embedded | 2 689.4 KB | 14 025.4 KB | 18 650 286 B |

Por objeto: `elementary_rules_1` 80 624 → 23 984 B; `solve_2` 54 784 → 17 632;
`equality_check_1` 54 736 → 16 768; `factor` 61 632 → 23 904. Ou seja: `-O2` **não** substitui
`-Os`; a decisão correta é manter `-Os` e contornar o bug do link no host (flag por plataforma),
não abandonar `-Os`.

---

## 4. Achado C — LTO é a maior alavanca medida no host (`-d` diff do Bloaty)

`bloaty build-size-lto/algebra_demo.exe -- build-gcc/algebra_demo.exe`:

```
  [ = ]       0  +35e3% +1.05Mi    .bss        <- zeros saíram da imagem, viraram .bss
 +7.9% +23.1Ki  [ = ]       0    [Unmapped]
-36.4% -6.00Ki -34.6% -5.53Ki    .pdata
-36.9% -15.5Ki -36.7% -15.3Ki    .rdata
-31.5% -20.0Ki -31.3% -19.8Ki    .xdata
-45.2%  -687Ki -45.2%  -687Ki    .text
-99.9% -1.05Mi -100.0% -1.05Mi   .data         <- o registry do §2 colapsa
-58.7% -1.74Mi -26.6%  -726Ki    TOTAL
```

| Build | `algebra_demo.exe` |
|---|---|
| Release default (`build-gcc`) | 3 103 410 B |
| `ALGEBRA_LTO=ON` | **1 280 825 B (−58.7%)** |

Nota dupla: com LTO o registry sai da **imagem** (`.data` −99.9%) e vai para `.bss` (+1.05 Mi
de VM, zero custo de arquivo). É a evidência mais forte de que o §2 é resolvível por
configuração de link — e de que as medições de flash do alvo precisam rodar **com** LTO
+ `--gc-sections`, senão medem um artefato que o consumidor final nunca verá.

---

## 5. Achado D — Engine v2 não chega a nenhum binário do host (dead strip)

`WITH_INTEGRATION_ENGINE=OFF` vs `ON` produzem `algebra_demo.exe` de **mesmo tamanho**
(3 103 410 B ambos; `bloaty new -- old` → delta zero em toda seção), embora o archive mude
(18 899 064 → 18 418 128 B) e contenha 16 objetos de engine. `nm` no exe não acha nenhum
símbolo `algebra::engine`. Traduzindo: no host o linker joga o engine fora por completo, então
o número "`engine` = 35 KB isolado" de `TODO_TAMANHO_ESP32.md` só se aplica a toolchains sem
`--gc-sections` ativo. Novas medições de módulo devem ser feitas sobre o ELF final do alvo,
não sobre o proxy host.

---

## 6. Onde o código realmente vai (complemento nm, já que PE não tem symbols no Bloaty)

`python tools/bin_code_hogs.py build-gcc/algebra_demo.exe build-gcc/libalgebra.a`, agregado
por módulo (funções do exe linkado, pós-dedup COMDAT):

```
378.2 KB  24.9%  core/expr/numeric
260.7 KB  17.1%  STL/runtime (templates)
195.5 KB  12.8%  outros algebra
114.8 KB   7.5%  polynomial
103.9 KB   6.8%  equality
 95.6 KB   6.3%  simplify
 90.7 KB   6.0%  elementary
 60.3 KB   4.0%  systems
 50.5 KB   3.3%  rules/rewrite
 38.4 KB   2.5%  parser
 38.3 KB   2.5%  solve
```

Maior função individual: `detail::expr::evaluate_impl` 35.0 KB; depois `main` 23.4 KB
(demo) e as tiers de equality (`try_polynomial_tier` 19.9 KB, `try_rational_tier` 16.1 KB).
Duas cópias de `__introsort_loop<std::string*>` somam 38.8 KB — candidato a dedup
(`-fno-...`/unify de sort_detail), mesma classe de duplicidade já registrada em §2 daquele doc.

Bug de ferramenta encontrado no caminho: `tools/bin_size.py` ignora `argv` e lê sempre
`build-gcc/libalgebra.a` (linha 3–4) — por isso os totais saíam idênticos para três configs
diferentes. Corrigir passando o caminho por parâmetro antes de confiarem nele.

---

## 7. Comandos reproduzíveis

```sh
export PATH=/c/dev/bin:$PATH
cd /c/dev/algebra

# perfil de seção de qualquer binário
bloaty build-gcc/algebra_demo.exe -d sections -n 25 -w

# diff entre duas configs (novo -- antigo)
cmake -S . -B build-size-lto -G Ninja -DCMAKE_BUILD_TYPE=Release -DALGEBRA_LTO=ON
cmake --build build-size-lto --target algebra_demo -j 8
bloaty build-size-lto/algebra_demo.exe -- build-gcc/algebra_demo.exe -n 15 -w

# múltiplos binários numa tabela só
bloaty -d inputfiles build-gcc/*.exe

# quem ocupa a imagem (PE: nm, não bloaty)
nm -S --size-sort build-gcc/algebra_demo.exe | tail -3
```

## 8. Próximos passos sugeridos (em ordem de valor)

1. Rodar este mesmo protocolo no toolchain esp-idf (ELF): `bloaty -d compileunits,symbols`
   + diff entre `WITH_INTEGRATION=ON/OFF` — só lá os números valem para flash.
2. Decidir o §2 com dado de ELF; se o registry cair em `.bss` no alvo, o item morre ali
   (fica só o custo de RAM, que já existe).
3. Gate anti-regressão usando `%zero` por seção (`tools/bin_sections`) no CI.
4. Contornar o bug `-Os`/GCC 16.2 por plataforma para liberar links de proxy no host
   (medir os executáveis EMBEDDED sem esperar o esp-idf).
5. Reportar o `undefined reference` ao GCC (repro de 6 linhas em §3).
6. Corrigir `tools/bin_size.py` (argv ignorado).