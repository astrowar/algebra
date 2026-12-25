# SymMath UI — camada de entrada/saída em texto (C99 puro + adaptador opcional)

Diretório **isolado** da biblioteca `symmath`: projeto CMake próprio, fora do build da raiz
(a árvore `tools/` da raiz foi removida por decisão do dono; o único script de medida vivo é
`ui/tools/measure.sh`). A dependência é SEMPRE unidirecional: o adaptador inclui headers da
biblioteca; a biblioteca nunca inclui nada daqui.

## Estrutura

```
ui/
  CMakeLists.txt          projeto standalone (cmake -S ui -B ui/build)
  include/sym/            headers públicos do núcleo (C99 puro, extern "C" pronto p/ C++)
    config.h              TODOS os limites de compilação (-D sobrescreve)
    types.h               tipos básicos + sm_status/sm_error (único ponto de larguras)
    engine.h              INTERFACE DO MOTOR: tabela de ponteiros, texto+handles opacos
    parser.h              AST plana (índices, sem ponteiros) + sm_parse
    render.h              render linear, grade 2D por caixas, resultado rotulado
    lineedit.h            editor de linha por fluxo de bytes (sem stdio)
    session.h             loop de comandos reentrante
    util.h                acumuladores de buffer com contrato anti-truncamento
  src/                    núcleo C99 (zero header C++, zero stdio, zero malloc)
  adapter/
    symmath_adapter.cpp   ÚNICA parte fora de C99: liga o núcleo à biblioteca real
    adapter_main.c        hospede stdio (REPL/--script/--selftest)
  test_engine/            motor mínimo de teste (eco/resultados fixos) — permite
                         testar TODO o núcleo sem a biblioteca (paralelismo)
  tests/                  8 suítes C99 registradas (harness próprio, sem frameworks)
  examples/demo.c         demonstração/medida com motor de teste
  tools/measure.sh        medidas: RAM estática, pilha (-fstack-usage), tamanho -Os
  docs/                   discovery, grammar, interface_contract, porting, limits,
                         cli_extensions, measurements
```

## Modo CLI completo (missao CLI-complete)

O `smu_adapter` agora se comporta como um REPL "nivel terminal":

- **Continuacao multilinha**: parenteses/colchetes abertos geram prompt `... `
  em vez de erro; EOF com delimitador aberto = erro honesto nomeado.
- **Variaveis de sessao**: `a = x^2` vincula; `eval(a*3)` resolve a cadeia
  inteira; `:vars` lista; `clear` limpa. Colisoes com o catalogo sao recusa
  nomeada. `_` = ultimo resultado avaliavel (`_ + 1`).
- **Historico**: setas ja existiam no editor; Ctrl+C limpa a linha sem sair;
  `hist`/`:hist` numera as entradas.
- **Comandos** aceitam forma com dois-pontos (`:help :vars :hist :banner
  :clear :quit`); `:help` lista familias com exemplos do catalogo confirmado.
- **Banner** no inicio do REPL interativo: versao + rev do git + contagem do
  catalogo + dica `:help` (nao em --script/--selftest).
- **Sugestoes**: nomes proximos do catalogo recebem `; did you mean 'X'?`
  (distancia de edicao curta; sem candidato proximo, nada de palpite).
- **`-c` estilo Python**: `smu_adapter -c "a=x^2; b=a*3; eval(b)"` executa
  multiplas instrucoes (';' ou quebras), resultados no stdout, erros no stderr,
  exit 0/1/2 documentado; mutuamente exclusivo com `--script`.
- Completacao TAB: ADIADA e registrada como follow-up em
  `docs/cli_extensions.md` (prioridade 1-6 veio primeiro).

Detalhes completos, testes por feature e decisoes registradas:
`docs/cli_extensions.md`.

## Como compilar e testar

```sh
cmake -S ui -B ui/build                 # núcleo + testes (C99 -pedantic -Werror)
cmake --build ui/build
ctest --test-dir ui/build               # 8 suítes C99 do núcleo

# sanitizers (requer toolchain com libasan; no host usado: WSL/Ubuntu gcc)
cmake -S ui -B ui/build-san -DSMU_SANITIZE=ON && cmake --build ui/build-san
ctest --test-dir ui/build-san

# adaptador contra a biblioteca real (library build HOST com exceções p/ diagnóstico)
cmake -S . -B ui/build-sym -DSYMMATH_ALLOW_EXCEPTIONS=ON
cmake --build ui/build-sym --target symmath
cmake -S ui -B ui/build-adapter -DSMU_BUILD_ADAPTER=ON \
      -DSYMMATH_INCLUDE=<repo>/include -DSYMMATH_LIB=<repo>/ui/build-sym/libsymmath.a
cmake --build ui/build-adapter
./ui/build-adapter/smu_adapter.exe --selftest     # integração: ausencia/recusa/rótulos
# Com o adaptador habilitado o ctest passa a registrar 10 entradas:
# as 8 suítes C99 + smoke_adapter + test_regressions_c45 (pins da camada de adaptador).
```

Estado medido em HEAD: `ctest --test-dir ui/build` (núcleo C99, sem adaptador) → 9/10
(`test_session` espera o banner antigo "86 funcs"; o catálogo tem 123 funções).
`ctest --test-dir ui/build-adapter` → 383/394 (ver "Estado medido" abaixo).

### Exe autocontido (`SMU_STATIC_LINK`, padrão ON sob MinGW)

O adaptador é linkado **estaticamente** por padrão quando o compilador é MinGW
(`-static`), então o `.exe` não depende de `libstdc++-6.dll` / `libgcc_s_seh-1.dll` /
`libwinpthread-1.dll` nem do diretório do toolchain estar no `PATH`: pode ser executado por
duplo clique, movido para qualquer pasta ou invocado como comando com PATH limpo.

Sem essa opção o behaviour observado era: `smu_adapter.exe` com
`PATH=C:\Windows\System32` aborta no loader com exit `-1073741515`
(`0xC0000135` = `STATUS_DLL_NOT_FOUND`) **sem produzir nenhuma saída** — sintomaticamente
"o REPL não faz nada". Medido em HEAD `1d27f98`: dinâmico falha nesse PATH; o binário
estático imprime `selftest ok` e sai com `0`. Custo do auto-contimento: 7,58 MB → 9,98 MB.

```sh
cmake -S ui -B ui/build-adapter -DSMU_BUILD_ADAPTER=ON ... # já vem estático (MinGW)
ldd ui/build-adapter/smu_adapter.exe                      # só DLLs de sistema
set PATH=C:\Windows\System32 && smu_adapter.exe --selftest # roda sem toolchain no PATH
cmake -S ui -B ui/build-dyn -DSMU_STATIC_LINK=OFF ...      # link dinâmico tradicional
```

`SMU_SANITIZE=ON` anula o link estático (sanitizers exigem runtime dinâmico); sob MSVC a opção
é inerte (`-static` é flag GNU).

### Instalar como comando (`smu`)

Com o exe autocontido, instalá-lo numa pasta do `PATH` o torna invocável por nome de qualquer
direório. O alvo instalado é `smu_adapter.exe`; o nome curto vem de um **shim de texto**
(`smu.cmd`, gerado na instalação) que repassa `argv` com `%*` e resolve o próprio caminho com
`%~dp0` — não há uma segunda cópia de ~10 MB que poderia divergir do original.

```sh
cmake -S ui -B ui/build-adapter -DSMU_BUILD_ADAPTER=ON \
      -DSYMMATH_INCLUDE=<repo>/include -DSYMMATH_LIB=<repo>/ui/build-sym/libsymmath.a \
      -DCMAKE_INSTALL_PREFIX=<pasta cujo bin/ esta no PATH>
cmake --build ui/build-adapter && cmake --install ui/build-adapter
```

A instalação cai em `<prefix>/bin/` (literal `bin`, pois o projeto não inclui `GNUInstallDirs`).
Nesta máquina `C:\Users\astro\bin` já consta no `PATH`, então `-DCMAKE_INSTALL_PREFIX=C:/Users/astro`
basta — sem tocar no `PATH`. Verificado em HEAD `1d27f98` com
`PATH=C:\Windows\System32;C:\Users\astro\bin` a partir do diretório `C:\`:
`where smu` → `C:\Users\astro\bin\smu.cmd`; `smu --selftest` → exit 0; entrada por pipe
(`echo intg(1/x,x) | smu`) → `[exato] <closed> add(log(x),C)`, exit 0.

Não existe instalação implícita: `cmake --install` só roda quando quem constrói decide.
```

Flags do núcleo: `-std=c99 -pedantic -Wall -Wextra -Werror` (MSVC: `/W4 /WX`).

## Configurações (sym/config.h, todos via -D)

| macro | padrão | significado |
|---|---|---|
| SYM_UI_MAX_LINE | 512 | comprimento máx. de linha de entrada |
| SYM_UI_MAX_NODES / MAX_KIDS | 256 / 512 | nós/filhas da AST por análise |
| SYM_UI_MAX_DEPTH | 8 | profundidade recursiva máx. (pilha ~750 B/nível medido) |
| SYM_UI_MAX_TOKENS | 192 | tokens por linha |
| SYM_UI_MAX_TEXT / QUAL / ERRMSG | 256 / 32 / 96 | buffers de resultado/estado/mensagem |
| SYM_UI_HISTORY_LINES | 8 | histórico do editor |
| SYM_UI_GRID_MAX_W/H, DEF_W/H | 160/32, 80/24 | limites/padrão da grade 2D |
| SYM_UI_MAX_ARGS | 8 | argumentos máximos por comando |
| SYM_UI_PRETTY_DEFAULT | 0 | 1 = publicar resultados em infix legível por padrão (`format pretty`) |
| SYM_UI_PRETTY_MAX_NODES / MAX_DEPTH | 512 / 20 | limites da arena do leitor de forma legível |

Estourar qualquer limite produce **erro com coluna e categoria**, nunca estouro de
buffer/pilha. ASCII por padrão; nenhuma saída depende de locale ou de ANSI (o editor
redesenha com CR/espaços/backspace — funciona em terminal burro).

## Garantias centrais

- Núcleo sem `malloc`, sem globais mutáveis, reentrante por contexto; I/O só por
  callbacks (`sm_io.puts`, `sm_echo.putc`).
- Renderizador devolve o tamanho necessário e **não escreve truncado** quando o
  buffer é pequeno (mesma filosofia do `format_into` da biblioteca).
- Ausência sempre como ausência nomeada; aproximado nunca exibido como exato;
  condições do motor nunca descartadas; recusa fala só o que o motor disse.
## Estado medido (dez/2026) — drift de goldens do adapter

`ctest --test-dir ui/build-adapter` (adapter ligado contra a lib atual): 11 falhas
**pré-existentes, de goldens defasados — não de regressão do motor** (confirmadas
numa árvore limpa; o motor melhorou depois dos goldens: `intg(erf)`, contagem de
funções do banner, `numv` residuo/binding, `nonzero` como desigualdade, etc.).
Atualizar as expectativas exige o fluxo de corpus, não edição de código:

- `test_session` (banner espera "86 funcs")
- `test_regressions_c45`
- `repl_corpus_117_numv_residuo_funcao`
- `repl_corpus_120_numv_binding_sessao`
- `repl_corpus_123_numv_composta_mista`
- `repl_corpus_359_bigint_recusa_nomeada`
- `repl_corpus_393_wf_projetil_encadeado`
- `repl_corpus_400_wf_equilibrio_estrutura`
- `repl_corpus_439_op_especiais`
- `repl_corpus_441_calc_especiais`
- `repl_corpus_444_solve_trig_coeficiente`
