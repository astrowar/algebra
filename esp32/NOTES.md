# Notas de build ESP32-S3 (Cardputer ADV) —SymMath REPL

Lições medidas nesta sessão (2026-12-18), para não repeatserros:

## Toolchain / build
- **arduino-cli** no PATH + core oficial `esp32:esp32` 4.0.0
  (placa `m5stack_cardputer`, toolchain xtensa-esp-elf-gcc 15.2 em Arduino15/packages).
- FQBN usado: `esp32:esp32:m5stack_cardputer:USBMode=default,CDCOnBoot=cdc,PartitionScheme=no_ota`
  - `CDCOnBoot=cdc`: SEM isso o `Serial` vai para UART0 (pinos), nunca na porta USB.
  - `no_ota`: app slot de 2MB (o REPL completo + M5GFX ~1.38MB não cabe no default 1.31MB).
- Includes via `--build-property "build.extra_flags=-I.../src/ui/inc -I.../src/lib/inc -I.../src/lib/src -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_IO"`.

## Armadilhas encontradas (todas com evidence)
1. **`-Oz` quebra o boot neste core** — hello puro com `-Oz` não enumera CDC nem imprime;
   com `-Os` (default da placa) funciona. NÃO usar `-Oz` aqui.
2. **Stack da task loop = 8KB (pré-compilado no core)** — `diff`/`solve` recursionais
   estouram e reiniciam a placa. Solução: rodar o REPL em `xTaskCreate(..., 65536, ...)`.
3. **`thread_local` não-funciona antes do scheduler** — ctors globais ( integ_detail kPiLo/kPiHi,
   notable_angles) que chamam Integer::divmod crashavam (LoadProhibited ~0x50) em
   `__libc_init_array`. Solução aplicada na cópia do sketch: lazy-init (function-local static)
   + thread_local→static nos scratches de integer.cpp/poly_canon.cpp. Repo original NÃO alterado.
4. **`-fno-threadsafe-statics` + thread_local vector** = mesmo crash (não era a única causa).
5. **Porta serial é instável nesta máquina** — após reenumerations o CDC muda de COM number
   (COM3 download ↔ COM5 app); pyserial por vezes não lê onde o Arduino IDE lê. Para testes
   interativos usar o monitor do Arduino IDE; para flash, esptool auto-reset funciona a partir
   do modo download (botão físico quando a porta-app não responde).
6. **Launcher (bmorcelli)** usa otadata próprio + partições nomeadas por app; gravar só em
   0x10000 pode ser ignorado pelo boot. Fluxo direto: apagar/ignorar e gravar conjunto completo
   (0x0 bootloader, 0x8000 partitions, 0xE000 boot_app0, 0x10000 app).
7. **Escaping perigoso**: scripts bash/python corromperam `'\0'` → `' '`/NUL literal no .ino.
   Editar este arquivo com ferramentas de edição diretas, não com heredocs.

## Estrutura dos sketches
- `repl_nolib/` — REPL sem biblioteca (engine stub: recusa nomeada em tudo); teclado+tela.
- `repl_cardputer_slim/` — REPL COMPLETO (tiering Round 1: sem EDO simbólico/recorrência/n_minimize;
  stubs em `slim_stubs.cpp`). Rótulos `[exato]`/`<qualifier>` removidos em `src/ui/src/render_result.c`
  (cópia do sketch). Wrap automático ~19 cols fonte tamanho 2.
- `hello_serial/`, `hello_oz/`, `hello_def/`, `hello_verbose/`, `hello_uart/`, `symmin*/` e
  `repl_cardputer/` (antecessor do slim) — bisseções/diagnóstico da sessão; REMOVIDAS da
  árvore após o port fechar (não versionadas). Comandos de build/flash dos sketches
  mantidos estão em `README.md`.

## Flash rápido
```bat
set ESPTOOL=%LOCALAPPDATA%\Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe
"%ESPTOOL%" --chip esp32s3 --port COM3 write_flash 0x0 <bootloader> 0x8000 <partitions> 0xE000 boot_app0.bin 0x10000 <app.bin>
"%ESPTOOL%" --chip esp32s3 --port COM3 run
```
(boot_app0.bin: `...\hardware\esp32\4.0.0\tools\partitions\boot_app0.bin`)