# Portando a camada de texto para uma plataforma nova

O núcleo é C99 conservador e NÃO toca a plataforma. Portar = fornecer o hospede.

## O que cada plataforma deve fornecer

1. **Callbacks de E/S** (única fronteira de saída):
   - `sm_io.puts(user, const char*)` — sessões/impressões (string pode conter `\n`,
     `\f` para clear; nada além de ASCII imprimível + esos controles).
   - `sm_echo.putc(user, int)` — eco do editor de linha.
   - Entrada: bytes para `sm_edit_feed`/`sm_session_repl`. Teclas aceitas: ASCII
     imprimível, CR/LF (ENTER), BS(8)/DEL(127), TAB ignorado, `ESC [ A/B/C/D`
     (histórico/cursor). Em terminais sem ANSI, mapeie as setas no hospede ou
     desative a navegação — o núcleo degrada com clareza (bytes desconhecidos são
     ignorados, nunca corrompem a linha).
2. **Pilha**: ver docs/measurements.md. Sem adaptador: ≥ 8 KB bastam com os padrões
   de compilação. COM adaptador: ≥ 16 KB (op_solve usa um sm_parse_ctx local ~4,7 KB).
3. **Memória**: nenhuma obrigação de `malloc`. Instancie `sm_session` onde couber
   (estático, heap da plataforma, etc.). Medido com padrões: sizeof(sm_session)≈14 KB
   (dominado por `sm_parse_ctx` + `argbuf`); reduza as macros de `sym/config.h`
   para alvos menores — todos os limites são constantes de compilação documentadas.
4. **Tipos**: `sym/types.h` é o único ponto de larguras (`sm_u8/sm_u16/sm_i32`;
   `long` para 32 bits cobre ESP32/MS-DOS/host). Se a plataforma violar isso
   (ex.: `long` de 16 bits), remappeie APENAS nesse header — teste com
   `tests/test_portability.c`.

## Como compilar o adaptador (C++17 + biblioteca)

```sh
# 1. biblioteca em modo host diagnóstico (exceções LIGADAS: o adaptador captura
#    domain_error/trap e traduz para SYM_OP_INVALID_ARG; no perfil embarcado sem
#    exceções, entrada inválida vira abort — aceitável só com gancho SYMMATH_TRAP)
cmake -S <repo> -B ui/build-sym -DSYMMATH_ALLOW_EXCEPTIONS=ON
cmake --build ui/build-sym --target symmath

# 2. projeto standalone apontando para ela
cmake -S ui -B ui/build-adapter -DSMU_BUILD_ADAPTER=ON \
      -DSYMMATH_INCLUDE=<repo>/include -DSYMMATH_LIB=<ui/build-sym/libsymmath.a>
cmake --build ui/build-adapter
```

Para ESP32 sem exceções: recompile a biblioteca com o padrão (SYMMATH_NO_EXCEPTIONS)
e substitua o `catch(...)` do adaptador por pré-validação total — já existe boa parte
(`try_*` accessors da biblioteca são o caminho recomendado pelo próprio trap.hpp);
esse ajuste é conscientemente NÃO feito aqui para não afirmar suportado o que não
foi testado (ver limits.md).

## Compilador/checklist

- Qualquer compilador C99 conforme (`-std=c99 -pedantic -Wall -Wextra -Werror`).
- Sem VLA, complex.h, threads.h, designated initializers, `long long` no núcleo,
  stdint.h no núcleo, globais mutáveis, stdio/locale/time/rand no núcleo.
- Verificações antes de portar: as 7 suítes de ctest verdes + fuzz com sanitizers
  quando disponíveis (`-DSMU_SANITIZE=ON`) + `test_portability`.