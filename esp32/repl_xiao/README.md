# REPL SymMath — XIAO ESP32-S3 (Arduino)

Sketch Arduino que roda o REPL SymMath (mesma camada `ui/` + adaptador
`ui/adapter/`) na placa Seeed XIAO ESP32-S3, via `arduino-cli`.

## Build

```sh
arduino-cli compile --jobs 10 --fqbn esp32:esp32:XIAO_ESP32S3 \
  --build-path build-arduino-repl-xiao/work \
  --output-dir build-arduino-repl-xiao \
  --build-property "build.extra_flags=-I<C:/repo>/esp32/repl_xiao/src/ui/inc \
    -I<C:/repo>/esp32/repl_xiao/src/lib/inc \
    -I<C:/repo>/esp32/repl_xiao/src/lib/src \
    -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_IO \
    -mlongcalls -mtext-section-literals -ffunction-sections -fdata-sections" \
  esp32/repl_xiao
```

- `arduino-cli` **>= 1.3.0** (testado com 1.6.1); core `esp32:esp32` 3.3.12.
- `--jobs 10` (ou `0` p/ auto) — sem ele o build é serial e demora minutos.
- Saída: `build-arduino-repl-xiao/repl_xiao.ino.merged.bin`
  (bootloader `0x0`, partições `0x8000`, boot_app0 `0xe000`, app `0x10000`).
- No `setup()`: boas-vindas + `intg(ln(x^2-a^2),x)` (saída esperada
  verificada no host); depois REPL em `Serial` (USB CDC) numa task de 64 KB.

## Flags

- `-mlongcalls` / `-mtext-section-literals`: alcance de literal/call do
  Xtensa (sem isso o link falha com `l32r: literal target out of range`).
- `-ffunction-sections` / `-fdata-sections`: gc-sections do core Arduino.
- **Nunca `-Oz`**: quebra o boot neste core (ver `esp32/NOTES.md`).

## Fontes vendorizadas

`src/` contém cópias de `src/` (biblioteca), `ui/` (camada de texto) e
`ui/adapter/` (motor) — **não editar à mão**. Regenerar com:

```sh
sh esp32/sync_repl_xiao.sh
```

## Lentidão do build no Windows

Em builds repetidos, o Defender em tempo real escaneando cada header/objeto
domina o tempo. Como administrador, adicione exclusões cirúrgicas (não
desative a proteção global):

```powershell
Add-MpPreference -ExclusionPath 'C:/Users/<voce>/AppData/Local/Arduino15'
Add-MpPreference -ExclusionPath 'C:/dev/algebra'
```

Depois disso, builds incrementais caem de minutos para dezenas de segundos.
