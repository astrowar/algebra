# Sketches ESP32 — SymMath REPL no M5Stack Cardputer ADV (ESP32-S3)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: `src/lib/` congelado/divergente por decisão registrada (D-15) — divergência intencional, não erro.

Dois sketches **autocontidos** para `arduino-cli`: cada um carrega cópias das fontes
de biblioteca/UI em `src/` (a compilação não depende de nada fora da pasta do sketch).
As armadilhas medidas nesta plataforma (flags, stack, serial, flash) estão em
`NOTES.md` — ler antes de mexer.

| Sketch | O que é |
|---|---|
| `repl_cardputer_slim/` | REPL COMPLETO: teclado+tela, parser/sessão do `ui/` + lib `symmath/`. Tiering Round 1: EDO simbólico, recorrência, `n_minimize`, eigen e LP foram EXCLUÍDOS e viram recusas nomeadas em `src/glue/slim_stubs.cpp` (ver `repl_cardputer_slim.ino`). **A cópia de lib em `src/lib/` é um snapshot vendorizado CONGELADO e já divergente de `src/`** (ex.: falta Si/Ei/Beta e Lambert W) — não é gerada por `sync_nolib_ui.sh` (que só sincroniza `repl_nolib/src/ui/`); sincronizar à mão quando necessário, nunca presumir paridade. |
| `repl_nolib/` | Mesma casca UI mas engine stub: toda operação matemática é recusada com nome (`src/engine_stub.cpp`). Serve para bissecionar a camada de UI sem biblioteca. A cópia de `ui/` em `src/ui/` é **gerada** por `sync_nolib_ui.sh` — nunca editar à mão. |

## Toolchain (medido)

- `arduino-cli` 1.6.1 (no PATH) + core oficial `esp32:esp32` 4.0.0
  (toolchain xtensa-esp-elf-gcc 15.2 em `Arduino15/packages`).
- Otimização `-Os` (default da placa). **NÃO usar `-Oz`**: neste core ele quebra o
  boot (CDC não enumera, nada imprime) — detalhe com evidence em `NOTES.md` §1.

## Compile

Os comandos abaixo usam `%REPO%` (raiz do repo, caminho absoluto) e `%LOCALAPPDATA%`
(padrão Windows onde o Arduino IDE guarda os pacotes). Defina antes de rodar:

```bat
set REPO=C:\caminho\para\algebra
```

### repl_cardputer_slim

```bat
arduino-cli compile ^
  --fqbn "esp32:esp32:m5stack_cardputer:USBMode=default,CDCOnBoot=cdc,PartitionScheme=no_ota" ^
  --build-property "compiler.optimization_flags=-Os" ^
  --build-property "build.extra_flags=-I%REPO%/esp32/repl_cardputer_slim/src/ui/inc -I%REPO%/esp32/repl_cardputer_slim/src/lib/inc -I%REPO%/esp32/repl_cardputer_slim/src/lib/src -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_IO" ^
  "%REPO%/esp32/repl_cardputer_slim"
```

- `CDCOnBoot=cdc`: SEM isso o `Serial` vai para UART0 (pinos), nunca na porta USB.
- `no_ota`: app slot de 2MB — o REPL completo + M5GFX (~1.38MB) não cabe no
  default 1.31MB.

### repl_nolib

```bat
arduino-cli compile ^
  --fqbn "esp32:esp32:m5stack_cardputer:USBMode=default,CDCOnBoot=cdc" ^
  --build-property "compiler.optimization_flags=-Os" ^
  --build-property "build.extra_flags=-I%REPO%/esp32/repl_nolib/src/ui/inc -DSYM_UI_MAX_TEXT=256" ^
  "%REPO%/esp32/repl_nolib"

> Antes de compilar pela primeira vez (ou após qualquer mudança em `ui/`):
> `sh esp32/sync_nolib_ui.sh` — regenera `src/ui/` a partir de `ui/`.
> O teto de 256 B do ESP32 é o flag `-DSYM_UI_MAX_TEXT=256` acima (guarda
> `#ifndef` em `config.h`), não uma edição da cópia.
```

Artefatos saem em `<sketch>/build/` (cópias de `*.ino.bin/.bootloader.bin/.partitions.bin`
na raiz e o conjunto completo em `build/esp32.esp32.m5stack_cardputer/`, incluindo
`boot_app0.bin` e o `flash_args` gravado pela própria ferramenta).

## Flash (esptool)

Offsetes idênticos aos de `build/esp32.esp32.m5stack_cardputer/flash_args`
(`--flash-mode dio --flash-freq 80m --flash-size 4MB`):

```bat
set ESPTOOL=%LOCALAPPDATA%\Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe
set CORE=%LOCALAPPDATA%\Arduino15\packages\esp32\hardware\esp32\4.0.0

"%ESPTOOL%" --chip esp32s3 --port COM3 ^
  write_flash 0x0    repl_cardputer_slim.ino.bootloader.bin ^
              0x8000 repl_cardputer_slim.ino.partitions.bin ^
              0xE000 "%CORE%\tools\partitions\boot_app0.bin" ^
              0x10000 repl_cardputer_slim.ino.bin
"%ESPTOOL%" --chip esp32s3 --port COM3 run
```

(notas: porta COM oscila entre reenumerations — `COM3` download ↔ `COM5` app; se a
porta-app não responde, entrar em modo download pelo botão físico. Gravar o conjunto
COMPLETO acima: gravar só 0x10000 pode ser ignorado pelo boot com otadata próprio —
`NOTES.md` §6.)

## Desvios deliberados vs o repo (auditoria de drift 2026-12-18, atualizada na upstreamização)

As cópias em `src/lib/` e `src/ui/` NÃO são espelhos byte-a-byte do repo — os desvios
abaixo são decisões de port/tiering e DEVEM permanecer:

- **UPSTREAMIZADO (não é mais desvio)** — os consertos pré-scheduler foram levados para o
  repo no commit `889958e`, logo os arquivos voltaram a ser IDÊNTICOS nos dois lados
  (`cmp` limpo): `[PORT-ESP32]` lazy-init (function-local static) dos globais com ctor
  não-trivial (`calculus/integ_detail.cpp` kPiLo/kPiHi, `internal/notable_angles.cpp`
  kQuarterMarks/kTanMarks/kSixthSin/kSixthCos), scratches `thread_local`→`static` em
  `core/integer.cpp` (5) e `internal/poly_canon.cpp` (2), e `[PORT-32]` em
  `core/expression.hpp` (limite de refcount em `uint64_t` explícito — `size_t{1}<<32`
  não é constante válida em-alvo). As notas que documentam o porquê vivem no código
  (`NOTES.md` §3/§4 continua valendo como registro de hardware).
- `ui/src/render_result.c`: rótulos `[exato]`/`<qualifier>` removidos + wrap automático
  ~19 cols (tela pequena).
- TUs excluídos (tiering Round 1): `solver/ode_exact.cpp`, `ode_families.cpp`,
  `ode_special.cpp`, `recurrence.cpp`, `numeric/ode.cpp`, `numeric/optimize.cpp`,
  `linalg/eigen.cpp`, `linear_programming.cpp`, `lp_detail.cpp` — substituídos pelas
  recusas nomeadas de `slim_stubs.cpp`. Restos da lib (sturm/isolate_real_roots,
  matrix/solve/vector_geometry, interval) estão PRESENTES e idênticos ao repo.
- `glue/symmath_adapter.cpp` NÃO é desvio: é cópia integral do `ui/adapter/symmath_adapter.cpp`
  do repo (verificado idêntico por `cmp`, 6027 linhas). Consequência prática: qualquer
  edição no adaptador host deve ser replicada aqui para os dois lados continuarem alinhados.
- A correção `[CANON-NONZERO]` de `integ_detail.cpp` (poles publicam a base profunda:
  `nonzero(x^2)`→`nonzero(x)`) está APLICADA nos dois lados (repo e sketch, arquivo
  idêntico). A fatia `[CANON-NONZERO-SOLVER]` (mesma série de commits desta sessão) também: a leitura
  do expoente passou pelo canal compartilhado `internal/nonzero_canon.hpp` (presente nos
  dois lados), cobrindo o expoente que o parser entrega NÃO dobrado (`sqrt(a)` →
  `pow(a, mul(1,pow(2,-1)))`), e os emissores inferidos do solver (`solve.cpp`,
  `solve_detail.cpp`, `trig_solve.cpp` — presentes e idênticos ao repo) publicam agora a
  forma canônica `nonzero(b)` em vez de `nonzero(b^e)`.