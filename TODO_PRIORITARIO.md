# TODO PRIORITÁRIO — Modularização Core/Frontend para ESP32

## Progresso (Fase 1 —落地 inicial)

**Feito e verificável (`ctest -N` = 96 testes; gates hygiene 7/7 verdes; tier completo com
`ALGEBRA_STRESS=1` = 2 766 checagens, 0 falhas):**

| Item | Estado |
| --- | --- |
| **P5 — erros estruturados** | `include/algebra/core/status.hpp`: `ErrorCode` (código de troca cross-módulo, estável), `Status`, `Result<T>` (value-or-reason sem exceções, funciona com payload move-only como `Expr`). Gate de teste `DEF-10` em `tests/expression_defensive_tests.cpp`. |
| **P4/P5 — mappings** | `to_error_code(UnknownReason)` (equality_types.hpp) e `to_error_code(SystemReason)` (systems.hpp): mapeamentos totais (-Wswitch impede reason novo sem mapping). Frontend continua dono do texto (`explain`/`render_trace`/`to_string`). |
| **P6 — split físico (parcial)** | `src/report/` + `src/main.cpp` → **`src/frontend/`** (`report_equality.cpp`, `report_systems.cpp`, `demo_main.cpp`). `ALGEBRA_REPORT_SRCS` → `ALGEBRA_FRONTEND_SRCS`. Gate `hygiene.ownership` atualizado (exenção agora é `src/frontend/`). Diretriz: TU de apresentação novo nasce em `src/frontend/`. |
| Umbrella | `<algebra/algebra.hpp>` Layer 0 inclui `core/status.hpp`. |
| **P3 — root store sem dependência** | `include/algebra/solve/root_store.hpp`: as raízes do solver vivem num array fixo NOSSO (`unique_ptr<Expr>[128]` + contagem + flag de recusa). O backend duplo via `__has_include(<etl/vector.hpp>)` foi REMOVIDO: um caminho só, decisão de build explícita, e o header público deixou de depender de um checkout externo existir. Capacidade derivada da policy do solver, recusa honesta via `bool`, API pública = pointer+len. Continua no budget por `<memory>` — sai quando os nós ganharem pool próprio. |
| **P3 — gate `hygiene.stl_core`** | `tests/check_core_stl.sh` + `tests/stl_budget_allow.txt`: nenhum header do Core pode incluir container/optional/memory/algorithms/coroutine STL (parser isento por definição, como nas strings; frontend também). Dívida congelada em **72 headers** — vetor dominância: 47×`<vector>`, 42×`<optional>`, 18×`<map>`, 9×`<memory>`, 7×`<set>`, 4×`<algorithm>`, 1×`<unordered_map>`, 1×`<coroutine>`. Violação nova falha, entrada obsoleta falha (mesma política das outras listas). Escopo: superfície de CONTRATO (headers); os corpos `.cpp` ficam fora porque a medição deu 164/191 arquivos — congelar esse número seria orçamento, não barreira. |
| **P3 — ExprCons sem STL** | `src/expr/expr_cons.cpp` dividido em `expr_cons_hash.cpp` + `expr_cons_table.cpp`: tabela de interning passou de `unordered_map<size_t, vector<const Expr*>>` + `vector<UExpr>` para slots de endereçamento aberto (hash ARMAZENADO no slot, verificação segue `structurally_equal`) + chunks de nós APPEND-ONLY (é isso que mantém os endereços devolvidos por `intern()` estáveis: crescer reescreve SLOTS, nunca nós). Tetos em `algebra_config.hpp` (`ALGEBRA_CONS_SLOT_BITS/MAX_SLOT_BITS/CHUNK_NODES`); esgotamento RECUSA (`nullptr`), nunca fusão fabricada. Alocação por `new (std::nothrow)` — o caminho do pool já devolve nullptr, então o core continua sem exceções (gate `hygiene.ownership`). `structural_hash` trocou `std::optional` por sentinela `kHashRefused` e o hash de folha por `SymbolId` (fora `std::hash<std::string>`). Header sai do budget: 72→71. |
| **Decisão ETL (2026-12-11)** | ETL REAL avaliado por spike e DESCARTADO como dependência. Evidências: compila com os flags do projeto inclusive `-fno-exceptions -fno-rtti`; `intrusive_list<Node, NodeLink>` exige o link como BASE do nó; `sizeof(etl::string<31>) = 64 B` inline; truncamento visível por padrão (`is_truncated()`). Motivo da rejeição: custo de dependência externa (checkout + knobs a pinar) contra ganho nenhum sobre os mecanismos que já existem aqui (slots de endereçamento aberto, arrays fixos, arena do symbol-store, buffers do chamador). Wiring `../etl` removido do CMakeLists. |
| **P4 — campaign matching/rewrite (2026-12-11)** | `Bindings = map<SymbolId, ...>`; toda cadeia de matchers toma `set<SymbolId>`; `Pattern::pattern_var_ids()`, `RewriteRule::var_ids` derivados na borda. Nomes imutáveis (`Rule/RewriteRule/RuleSet/RewriteContext::name`) viram `const char*` com dono explícito: `intern_ptr()` no store (arena de vida do processo). Diagnósticos de match: `MatchStop` codes no lugar de strings. Bug de toolchain encontrado no caminho: GCC 16.2 aceita `set<unsigned>{"u"}` e SEGFAULTA — call sites convertidos explicitamente. Ratchet: matching ×2 saíram do budget (39 arquivos, 157 usos). |
| **P1/P6 — contrato de módulos落地** | Headers privados (`*_detail.hpp`) reloados de `include/` para `src/<modulo>/` (7 move, 76 includes reescritos p/ include direto do .cpp); tipos trocados pela API/promovidos a públicos (`polynomial_types.hpp`, `solve_result.hpp`); forward declarations pontuais onde inline precisa de UM helper privado; **gate `hygiene.contract`** falha se detail existir em `include/` ou hpp público incluir detail. Auditoria por módulo: `tools/module_audit.py` — 27 módulos, 0 violações. |
| **P4 — identidade de símbolos (落地初)** | `include/algebra/expr/symbol_store.hpp`: folhas carregam `SymbolId` (uint32) — opaco, sem container, sem ponteiro emprestado, zero dangling. O registry global é o CONTEXTO que segura a memória de todo nome (encode/decode name↔id, dedup por conteúdo, teto `kMaxInternedSymbols`, nomes >31 chars RECUSADOS — nunca truncados). Handles: `Var`, `make_var()`, `Expr::as_var()`, `SameVar(a,b)` (comparação de inteiros). Gates `DEF-11`. Roadmap documentado: variáveis indexadas `X[i,j]` = ids compostos com banda própria (bit alto reservado) — `Var`/`SameVar` não mudam de contrato. |
| **Camadas: `algebra_core` + `algebra_frontend` (2026-12-11)** | Arvore dividida em `src/core/<modulo>/` e `src/frontend/<modulo>/` (parser, APIs que aceitam texto, report). Dois archives: `algebra_core` (todos os TUs de core) e `algebra_frontend` (linka o core); `algebra` continua sendo a uniao para os consumers existentes. Texto-IN moved para a fronteira: `make_axiom_from_text`, `simplify(e, assumptions)` e `refine()` tem DEFINICAO em `src/frontend/text_apis.cpp` / `refine.cpp` (declaracoes continuam nos headers publicos, que nao citam parser). Novo umbrella `<algebra/core.hpp>` + ctest `core.only` linkando SÓ `algebra_core`: internamento/nomes, expand, derivada e print em buffer do chamador provam que o core funciona sozinho e SEGURA os nomes. Gate novo `hygiene.layer` (core nao inclui a fronteira; core nao tem stream/console I/O — so snprintf em memoria). Inclui obsoletos removidos: parser em collect/simplify_fractions/solve_detail/simplify_context.hpp e `<cstdio>` em pool_alloc.cpp. |
| **P4 — dispatch por identidade no Core (2026-12-11)** | Comparação de nome por texto sai do core: `funclib::id_of/kind_of(SymbolId)/is_call` (cache lazy de id por Kind, resolvido uma vez; recusa-safe — `kNoSymbol` nunca casa) e `expr_core.hpp` dono dos literais restantes via `MathConst` (`pi/e/i`) e `CoreOp` (`conj/re/im`). 18 sítios migrados em `simplify.cpp`, `simplify_elementary.cpp` (que ainda construía um `std::string` do nome), `simplify_pi.cpp`, `expr_eval_2.cpp`, `expr_print_walk.cpp`, `formal.cpp`, `elementary_rules_1.cpp`, `simplify_elementary_3.cpp`; testes FL-06/FL-07 pinam o contrato. **Resta**: `src/integration/*` (módulo legado OFF por default — os literals morrem com ele) e `src/parser/parser_condition.cpp` (borda, isento); falta a barreira automática (gate `hygiene.core_names`, mesma política de ratchet). |

**Restante (escopo honesto — não é uma sessão):**

- **P1/P2**: hierarquia formalizada como convenção de diretórios + gate de
  dependência direcional (hoje a direção existe e ARCHITECTURE.md §"Module map"
  a documenta, mas não há barreira automática entre camadas); APIs públicas por
  módulo já existem (api_gate isola cada header) — falta o contrato escrito por
  API (assinatura/erros/limites) num documento único. Dois buracos medidos:
  (i) `hygiene.contract` é baseado em NOMES (`*_detail*`/`*_internal*`), logo
  escapam ~15 headers que são máquina interna e morrem em `include/`
  (`solve/root_store.hpp`, `systems_bounds|linear|search.hpp`, `expr/expr_cons.hpp`,
  `matching/matching_ac.hpp`, `equality/equality_poly_tier.hpp`, `core/sort.hpp`,
  `domain/domain_eval.hpp`…) — a regra deveria ser por GRAFO de inclusão, não por
  nomenclatura; (ii) o diagrama atual não menciona frontend nem integration/
  integration_engine/funclib/formal/memory/trig/derivative, ou seja, não expressa
  a divisão Core/Frontend nem integração no topo (P8).
- **P3 — remover STL dos módulos Core** — estado por família:
  - FEITO: identidade de símbolos (registry sem <string>/<deque>/<unordered_map>,
    arena + hash estáticos com tetos em core/algebra_config.hpp);
  - O PRÓXIMO ALVO GRANDE (mecanismo definido, execução em etapas): a lista de
    filhos `args` em `Expr::Extra` é `std::vector<UExpr>` (173 sítios na árvore).
    Plano OURS (sem ETL), em três etapas verificáveis:
    (1) **pool de nós** em core/ — bump allocator sobre blocos C estáticos/lentos,
        no estilo já provado por `symbol_store.hpp` (blocos + cursor, esgotamento
        RECUSA, nunca crescimento silencioso). Sem pool não há onde morar um filho
        intrusivo/bounded: hoje cada nó é `unique_ptr<Expr>` + `unique_ptr<Extra>`;
    (2) **slice de filhos**: `ChildSlice` próprio sobre o pool — ponteiro + contagem
        (mesmo shape do contrato público já aceito nas roots, commit `0fae3bf`), com
        `size()/operator[]/begin/end/push_back` suficientes para migrar os 173 sítios
        quase mecanicamente. Capacidade por slice vem da policy, não de um chute;
    (3) varredura por módulo com o ratchet (`hygiene.core_stl`) caindo a cada lote —
        `<memory>`/`<vector>` saem de `expr.hpp`, depois `expr_cons`, `dense_poly`…
    Riscos honestos anotados: push_back passa a poder RECUSAR (sítios que ignoram o
    retorno precisam de caminho honesto); clones profundos e `structurally_equal`
    caminham nos slices; destruição é já iterativa em `Expr`.
  - SUPERFÍCIES DE APRESENTAÇÃO (`Expr::print/short_print/free_variables`
    devolvendo `std::string`) migram junto com P6: pertencem ao alvo frontend,
    não à biblioteca embarcada (precedente: camada report/ em src/frontend/).
- **P4 integral**: eliminar `std::string` das superfícies core — identidade de
  símbolos JÁ migrada (ids); restam as superfícies que ainda aceitam/entregam
  `std::string` (parse keys, Assignment de sistemas, funclib) e o sweep de
  chamadores que解码am nomes (`name()` segue disponível para apresentação,
  marcado como tal).
- **Regra de propriedade de texto (firmada 2026-12-11)**: o CORE não possui
  texto — no máximo `const char*` apontando para storage ESTÁTICO (literais)
  ou para a arena do symbol-store (vida do processo); jamais ponteiro para
  local/temporário (órfão). As fronteiras SEGURAM os ponteiros/strings:
  parser (entrada: texto→ids/árvore) e frontend/report (saída: árvore/códigos→
  texto). Gate `hygiene.core_strings` com ratchet: violação nova falha, entrada
  obsoleta falha; dívida atual congelada em tests/string_budget_allow.txt (**39
  arquivos**, conferidos em `sh tests/check_core_strings.sh`; parser isento por definição).
- **Contagem dos números deste doc**: todos vêm de comando, não de digitação
  (`sh tests/check_core_strings.sh`, `sh tests/check_core_stl.sh`, `ctest -N`,
  `python tools/module_audit.py`). Atualização 2026-12-11 corrigiu três valores que
  tinham decaído: strings 56→39, suíte 91→93, sítios de `args` 177→173.
- **Gates rodam só onde há sh/bash**: `find_program(ALGEBRA_SH_EXECUTABLE)` fecha os
  cinco gates; sem shell no PATH eles NÃO são registrados (só um STATUS), e o workflow
  `.github/workflows/ci.yml` está desabilitado (`ci.yml.disabled`). Logo a barreira é
  local, não automática em CI — aceite de P1/P6 pendente.
- **P6 integral**: targets CMake separados `algebra_core` / `algebra_frontend`
  (hoje é um só archive com as fontes de frontend isoladas em src/frontend/ e
  removíveis via ALGEBRA_WITH_REPORT=OFF — que JÁ é o modo embedded-core hoje,
  MAS com um buraco honesto: com OFF a suíte NÃO é registrada ("suite not
  registered (needs report text)"), então o modo embarcado compila sem nenhum
  teste. Falta uma suíte core-only que não dependa de texto de report.)
- **P7**: medir footprint embutido após P3/P4 (needs toolchain ESP32 real).
- **P8**: integração simbólica já é folha (integra() só é chamada de fora);
  falta reordenar includes internos se a hierarquia virar gate automático.

---

## Objetivo

Dividir o projeto em **Core** e **Frontend**, onde:

- **Core** roda em qualquer plataforma, incluindo **ESP32** → código econômico
  em ROM/RAM, sem STL, sem strings de erro.
- **Frontend** consome as APIs públicas do Core e é responsável por renderizar
  texto, erros amigáveis, CLI/TUI/relatórios.

---

## Tarefas prioritárias

### P1 — Hierarquia de módulos

Criar uma hierarquia clara de camadas, com dependências apenas de baixo para cima:

1. **Camada base / infra mínima**
   - tipos numéricos (`NumValue`, `Number`, `Variable`)
   - containers bounded (próprios, sobre C — sem dependência externa)
   - allocations, limites, utilidades internas

2. **Expressões e parser mínimo**
   - construção de `Expr`
   - parser básico compatível com Core

3. **Motor de transformação**
   - simplify
   - expand
   - replace
   - canonicalize

4. **Solvers e igualdade**
   - equality/check_equality
   - solve_systems
   - validação/diagnóstico estruturado

5. **Integração simbólica**
   - módulo de mais alto nível da hierarquia
   - integra() deve ser um consumidor das camadas inferiores

6. **Frontend**
   - CLI/TUI/renderers
   - montagem de mensagens
   - saída textual

Regra: nenhum módulo pode depender de um módulo de nível superior.

Aceite:
- diagrama oficial da hierarquia no repositório;
- imports direções permitidas verificáveis;
- build separando core e frontend.

---

### P2 — APIs públicas estáveis

Definir APIs públicas por que os outros módulos vão chamar.

Criar/API contract explícita para:
- parse
- simplify
- expand
- replace
- canonicalize
- check_equality
- solve_systems
- integrate
- inspect/debug (somente leitura)

Cada API deve ter:
- assinatura estável;
- contrato de erro via enum/struct;
- sem dependência de string para controle lógico;
- exemplos simples de uso por outro módulo interno ou frontend.

Aceite:
- documento de API pública;
- headers públicos organizados;
- gate de isolamento testando só o que é público.

---

### P3 — Remover STL dos módulos Core

**Decisão (2026-12-11): sem dependência externa.** Containers bounded são NOSSOS,
construídos sobre recursos próprios + C. O ETL real foi avaliado por spike e
DESCARTADO (ver tabela "Decisão ETL" acima).

Alvos prováveis — cada um já tem precedente dentro do repo:
- vector  -> array fixo + contagem explícita e recusa visível (`RootStore`), ou
  pointer+len entregue pelo chamador (roots do solver, commit `0fae3bf`);
- unordered_map -> tabela de endereçamento aberto com hash ARMAZENADO no slot
  (`ExprCons`, novo); slots estáticos quando o teto é conhecido (`symbol_store`);
- optional -> sentinela quando o domínio permite (`kHashRefused`) ou `Result<T>`
  de `core/status.hpp`;
- string -> fora do Core (gate `hygiene.core_strings`); nomes = `SymbolId` + arena;
- sort/search -> um corpo só, type-erased (`core/sort.hpp`, −72% de texto de sort).

Regras:
- Core não inclui STL;
- STL permitida somente em Frontend/tools/tests, se necessário;
- política documentada.

Aceite:
- grep de includes STL no Core falha se voltar;  <!-- feito: hygiene.core_stl (ratchet, 72 headers) -->
- build core-only sem STL;
- benchmarks antes/depois.

---

### P4 — Remover strings do Core

Substituir uso de std::string/wstring no Core por char* apenas quando for realmente
necessário na borda, e preferencialmente nem isso no núcleo matemático.

Política:
- lógica não usa string como representação principal;
- nomes podem usar view/identificadores compactos;
- diagnóstico interno vira struct/enum;
- frontend converte enums/códigos em strings para exibição.

Aceite:
- zero std::string no Core;
- erros retornam códigos;
- testes cobrem tradução frontend->texto.

---

### P5 — Erros via structs/enums

Definir esquema de erro estruturado no Core.

Exemplo conceptual:
```cpp
enum class AlgebraError {
    Ok,
    InvalidInput,
    UnsupportedExpression,
    DepthLimitExceeded,
    ResourceBudgetExceeded,
    NotImplemented,
    RefusedByMath,
    InternalInvariantViolation
};
```

Com struct opcional de detalhe mínimo, ex.:
```cpp
struct AlgebraResult<T> {
    AlgebraError error;
    T value;
};
```

ou Result + ErrorInfo com campos tipados (não string).

Aceite:
- APIs públicas retornam resultado estruturado;
- frontend monta mensagem final;
- nenhuma decisão lógica depende de substring.

---

### P6 — Divisão Core vs Frontend

Separar fisicamente o repositório/build:

- `core/` ou `src/core/` + `include/algebra/core/`
- `frontend/` ou `tools/frontend/`
- targets CMake distintos:
  - algebra_core
  - algebra_frontend

Core não liga para frontend.
Frontend depende do Core.

Aceite:
- build do Core isolado;
- frontend demo funcionando;
- CI valida os dois alvos.

---

### P7 — Otimização para ESP32

Garantir que o Core rode em ESP32 com orçamento restrito.

Ações:
- revisar tamanho binário;
- eliminar exceções/RTTI do Core, se aplicável;
- evitar alocações dinâmicas desnecessárias;
- usar fixed buffers/pools próprios;
- reduzir footprint de diag/snapshot;
- medir RAM peak;
- definir perfis `-DALGEBRA_EMBEDDED=ON`.

Aceite:
- mapa de bins por módulo;
- RAM máxima medida;
- build embarcado verde;
- documentação atualizada em TODO_TAMANHO_ESP32.md.

#### CORRECAO de uma tese deste doc (2026-12-11, medida) — maps NAO se duplicavam por TU

A tese "cada `std::map<std::string,X>` custa sua copia de _Rb_tree/introsort" está
PARCIALMENTE FALSA e foi testada com o handle `ConstraintMap` (EqualityContext::symbols
virou handle opaco em `equality/constraint_map.hpp`, storage em src/equality/):

| | .text linkado | _Rb_tree/map | vector helpers |
| --- | --- | --- | --- |
| antes do handle | 1531.7 KB | 402.6 KB / 462 sym | 303.3 KB / 181 |
| depois | **1540.6 KB (+8.9)** | 408.1 KB / 466 | 263.8 KB / 177 |

Leitura honesta:
- O linker JA dedupava as instanciaes de `_Rb_tree`: 324 simbolos, apenas **9 assinaturas
  distintas** (108 KB numa so familia de chave-string, 50.8 KB em map<string,...>). O que
  existe nao é copia por TU — sao FUNCOES MEMBRO inline que cada caller insere no proprio
  objeto (`find`, `operator[]`, iteradores). Um handle PIMPL nao remove isso enquanto o
  header `<map>` continua visivel aos demais sítios.
- Por isso a migracao PARCIAL custou +8.9 KB (TU nova + sondas nos call sites) sem
  devolver nada: o premio so aparece quando TODOS os containers daquela familia passam
  pelo handle, ou melhor, quando a chave-de-texto some (`SymbolId`).
- A duplicacao REAL esta onde o baseline ja apontava por outro motivo: **701 funcoes
  `[clone .isra]` = 391.1 KB**, corpo de funcoes inlinadas reemitidas por TU. Isso e
  template/corpo-em-header, nao container. Mover corpos para .cpp (como
  Condition::free_variables) ataca essa classe.

Conclusao operativa: handles opacos servem ao CONTRATO (header publico sem STL, gate
verde, budget caindo); PARA TEXTO ELES NAO SAZEM BINARIO. Quem reduz .text é (1) sair do
header inline, (2) eliminar chave-de-texto, (3) consolidar corpos de funcao quentes.

#### Handle opaco: um container, UMA TU (2026-12-11 — mecanismo novo do repo)

Problema medido: templates instanciam POR TU e o linker não funde os clones
`[clone .isra.N]`. Migrar `std::sort` para `core/sort.hpp` ajudou (-26.3 KB) mas
deixou 3 cópias do próprio corpo (~53 KB), porque sort.hpp ainda é template em header.

Mecanismo: **handle opaco com storage numa única TU**.
`include/algebra/core/key_list.hpp` declara `detail::KeyList` — classe sem STL, sem
`std::string` (parâmetros/observadores são `std::string_view`), com iterador opaco
(range-for continua funcionando) e `unique_ptr<Impl>` lazy. A definição do `Impl`
(vetor + sort + comparação) existe em **`src/core/key_list.cpp`, e só lá**: todos os
módulos emitem a MESMA chamada, então o linker linka UM corpo.

Regra que isso Establish no repo: *STL fica confinado à TU do container; headers
públicos carregam handles.* Gate compatible por construção (`hygiene.core_stl` olha
headers; `.cpp` de container pode usar vetor).

Sites migrados nesta rodada: domain key, simplify_term key_parts, product_pairs
flat_mul_key, integration_subst terms/factors, gcd_checked vars, e
`Condition::free_variables()` — que era INLINE num header público (instantanciava em
todo includer) e agora vive em src/condition/.

Efeito medido no exe linkado:

| Marco | .text | Δ acumulado |
| --- | --- | --- |
| baseline doc | 1636.8 KB | — |
| após `sort_asc` | 1610.5 KB | −26.3 KB |
| após KeyList + free_variables fora do header | **1531.7 KB** | **−105.1 KB (−6.4%)** |

`__introsort_loop<vector<string>>`: 6 cópias → 2 restantes (as duas vêm de quem ainda
entrega `vector<string>` por valor: `Expr::free_variables()` e afins). Corpo próprio:
1 cópia por tipo de elemento. Próximo passo natural: o mesmo handle para
`EqualityContext::symbols` (`map<string, vector<Constraint>>`, família _Rb_tree de
402.6 KB) — rekeyar por `SymbolId` ou empacotar num handle opaco.

#### Re-medição (2026-12-11, pós ExpressCons/sort — `nm --print-size` no exe linkado)

Baseline do bloco abaixo: **.text 1636.8 KB**. Depois da campanha de sort
(`core/sort.hpp::sort_asc` absorvendo os sítios que ordenavam `vector<string>`):

| Grandeza | Antes | Depois | Δ |
| --- | --- | --- | --- |
| `.text` do exe | 1636.8 KB | **1610.5 KB** | **−26.3 KB (−1.6%)** |
| `__introsort_loop` | 7× (117.7 KB), 6 idênticas de `vector<string>` | 4× (59.4 KB) | −58.2 KB |
| corpo próprio `sort_detail::range<std::string>` | — | **3 cópias (~53 KB)** | ★ novo problema |

★ Conclusão honesta: migrar para o corpo próprio NÃO collapsed as instanciações —
GCC/MinGW emite uma cópia por TU e o linker não funde os clones (`[clone .isra.N]`).
Ganho líquido veio só das cópias STL que saíram. Para colher o restantes é preciso
**um corpo só de verdade**: entrada não-template com dispatch por tipo
(`sort_asc_generic(base, count, elem_size, cmp)` numa TU) ou instânciação explícita
única por tipo de elemento. Estimativa do resíduo: ~50 KB (~3% do .text).

Outros números medidos no mesmo exe: `_Rb_tree`/map 405.8 KB em 462 símbolos,
vector helpers 229.6 KB (164×), string helpers 144.0 KB (111×) — continua valendo a
tese do bloco antigo: rekeyar containers por `SymbolId` colapsa instanciações.

#### Findings de medição (2026-12-11, `tools/bin_code_hogs.py` + `tools/bin_size.py`)

Medição no binário LINKADO (`algebra_demo.exe`, pós-dedup COMDAT — o número
honesto; o archive de 10 MB infla por cópias por-TU):

- **.text real do consumidor: ~1.637 KB** (+42 KB rdata). O `.data` de imagem
  é zero (registry vai pra flash-grátis em ELF/.bss; no PE host fica como
  seção zero-preenchida — 99,99% zeros verificados byte a byte).
- **Distribuição do .text linkado:**
  - 23% core/expr/numeric — operadores `NumValue` (~80–147 KB cada no archive:
    `dv/mul/ml/pl`) carregam Int/Rational/Complex/__int128 juntos em todo caller;
  - **22% STL/runtime templates** ★ maior alavanca já medida: 6× ~19.4 KB de
    `__introsort_loop` duplicados — UM POR cada `std::map<std::string,X>` distinto
    (systems/equality/rewrite...). Cada container rekeyado por SymbolId colapsa
    N instanciações em 1: a campanha name→id É otimização de tamanho;
  - 11,6% free functions/API; 7,1% polynomial; 6,6% simplify; 6,5% equality;
    5,4% elementary; restantes <4% cada.
- **Funções individuais quentes:**
  - `detail::expr::evaluate_impl` — 35 KB, maior função sozinha: separar cold
    paths (Complex/poison/overflow) do hot path Int/Rational (`noinline`);
  - `check_equality` pipeline — 20,9 KB;
  - tiers/rules ~16–17 KB cada (try_polynomial_tier, context_rules_pass,
    eval_call) — aceitável.
- Registry de símbolos: footprint configurável via macros de
  `core/algebra_config.hpp` (SLOT_BITS/BLOCK_COUNT) — perfil ESP32 não toca código.

Ações derivadas (ordenadas por valor):
1. Campanha name→SymbolId nos containers restantes (systems → equality → rewrite):
   meta directly em KB de .text via dedupe de instanciações STL;
2. Split quente/frio de `evaluate_impl` e dos operadores `NumValue`;
3. Re-medir com `tools/bin_code_hogs.py` após cada passo (baseline acima é o
   ponto de comparação); toolchain xtensa real continua sendo o aceite final.

---

### P8 — Integração simbólica como topo da hierarquia

Consolidar integration como camada mais alta:

- reorganizar engine/integration_engine como consumidor de:
  - expr core
  - rules
  - matching
  - simplification
  - numeric utilities

Não criar atalhos para baixo na hierarquia.

Aceite:
- integração depende só de APIs internas definidas;
- refactor sem regressão funcional;
- suíte verde.

---

## Ordem de execução recomendada

1. P1 — hierarquia e fronteiras
2. P2 — APIs públicas
3. P6 — split físico core/frontend
4. P3 — remover STL do Core
5. P4/P5 — remover strings e padronizar erros
6. P8 — integração simbólica no topo
7. P7 — ajuste fino ESP32

---

---

## Próximo incremento (2026-12-11) — fila atual, com critério de aceitação

Estado de partida verificado: `ctest -N` = **96** verdes em Release, Debug puro e
`ALGEBRA_TINY_REGISTRY=ON`; tier completo (`ALGEBRA_STRESS=1`) = **2 766 checagens, 0 falhas**;
7 gates hygiene verdes; árvore limpa. Sem sanitizer runtime neste host (MinGW GCC 16.2 não
traz `libasan`/`libubsan`; sem clang/MSVC) — o substituto é `_GLIBCXX_DEBUG` + assertions +
stack protector, também verde.

### Feito nesta sessão (evidência nos commits)

| Item | Evidência |
|---|---|
| Registry de símbolos: orçamento simbólico | `-DALGEBRA_TINY_REGISTRY=ON`: `.data` 1 075,78 KB → 7,59 KB; exe −35,3% |
| Core dispatcha por `SymbolId`, não por texto | 115 sítios `kind_of(name())` → `kind_of(sym_id())`; FL-06/07 |
| Donos de nome explícitos | `funclib::id_of/kind_of/is_call`, `MathConst`, `CoreOp`, `const_name()` |
| Módulo de integração legado removido | 7 235 linhas; CLI portado para o Engine v2 |
| Camadas físicas + dois archives | `src/core/**` → `algebra_core`; `src/frontend/**` → `algebra_frontend`; `<algebra/core.hpp>` |
| Provas de que o core funciona sozinho | ctest `core.only` linkando SÓ `algebra_core` (nomes, expand, derivada, print em buffer) |
| Gates novos | `hygiene.layer` (sem parser/fronteira no core, sem I/O de dispositivo), `hygiene.core_text` (ratchet 107 arquivos / 431 linhas) |
| Vocabulário padrão aquecido | `funclib::warm_standard_vocabulary()` (boot-time, idempotente, reporta recusas) |
| Lookup sem inserir | `find_symbol(std::string_view)` — pré-requisito das comparações por id |
| Gate de limite de linhas verde | `tools/bin_sections.cpp` dividido (parser x relatório) em vez de congelar orçamento |

### Fila (ordenada por valor/risco)

> **Executado 2026-12-11 — item 1 FECHADO**: as 30 comparações por nome de
> `solve`/`matching`/`eliminate` + `dense_poly.hpp` viraram comparações de id (`find_var` uma
> vez na borda, depois `Var::matches(sym_id())`). Decisões: assinaturas INTERNAS recebem
> `Var` (as públicas continuam aceitando texto e resolvem no topo);
> `DensePoly::from_expr` divide entrada de texto do núcleo por identidade (`from_expr_id`,
> `Var` inválido = alvo não fixado); o caminho linear de sistemas saiu de
> `map<std::string,…>` para slots indexáveis; `find_symbol` passou a espelhar `intern_name`
> (inclusive o nome vazio). Barreira: gate novo **`hygiene.core_identity`** (ratchet; os 12
> arquivos / 15 sítios restantes congelados em `tests/core_identity_allow.txt`, com plano por
> família escrito lá). Testes: DEF-12. Suíte verde em Release E Debug com `-Werror`.
>
> Duas correções achadas no caminho: **(a)** `tests/check_core_text.sh` existia mas NUNCA foi
> registrado no CMakeLists — o doc dizia "7 gates verdes" quando eram 6; hoje são 9 gates
> registrados. **(b)** o volume de mensagem no core estava subcontado: medido por literal de
> frase são 22 arquivos / 239 linhas (não "125/80") — ver `CORE_TEXT_INVENTORY.md` §5 e o gate
> novo **`hygiene.core_messages`**. Também saiu o único sítio que MANIPULAVA texto para
> recuperar estrutura (`equality_axiom_premiss.cpp` usava `print().substr(name.size()+1)`):
> `str_op` no core está em zero. Ferramenta de medição: `tools/text_sites.py --count-all`.

1. ~~Comparar IDs nas 30 comparações por nome restantes~~ — **feito** (ver acima). A mesma
   classe continua em outras famílias, todas listadas no ratchet: `FunctionAxioms::name`
   (rules/equality), parâmetro `func` (elementary/trig), `expr_shape::as_apply`,
   `formal::is_apply`, `manipulation::{collect,coefficient}`, `derivative`.
2. **Campanha Monomial → SymbolId: FEITA (2026-12-11).** `Monomial = map<SymbolId,int64>`;
   `MonomialLess` monta a lista de variaveis explicitamente (`VarOrder`, buffer inline de 8)
   e ordena por nome via `var_less`/`main_variable` — a prioridade alfabetica vive numa unica
   funcao, entao decodificar continua sendo excecao documentada. Fronteiras: `find_symbol()`
   uma vez em `coefficient`/`coefficient_list`/`exponent` e `Context::var_sym()` no engine;
   decodificacao só ao reconstruir árvores. Medido (baseline = HEAD anterior, mesma máquina):
   STL/runtime no exe linkado 259,4 KB → 237,0 KB; polynomial 114,8 → 105,5 KB; runtime do
   gcd_bench dentro do ruído (4,51 → 4,38 ms); budget core_text 103/407 → 88/357.
   Restam POR DECISÃO (não por esquecimento): `Assignment`/boxes de systems,
   `DensePoly::var`, `ScalarPowers::powers`, aliases de rewrite.
2b. **CÓPIAS REDUNDANTES — primeira leva FEITA (2026-12-11).** Os operadores `NumValue`
    eram definidos DENTRO da classe: uma cópia por TU que os usava. Medido antes/depois
    (`tools/code_by_module.py`, build Release):

    | grandeza | antes | depois |
    |---|---|---|
    | archive .text dos alvos de lib | 2 718,7 KB | **2 163,3 KB** (−555 KB) |
    | corpos redundantes cross-TU | 698,8 KB | **219,1 KB** |
    | `.text` do exe linkado (soma dos módulos) | ~1 462 KB | ~1 390 KB (−72 KB) |
    | core/expr+numeric no exe | 375,3 KB | **328,0 KB** |
    | simplify no exe | 95,6 KB | **72,8 KB** |
    | gcd_bench deg100 / deg50 | 4,38 / 1,35 ms | **4,04 / 1,17 ms** |

    Mecanismo: declarar em `num_value.hpp` e definir UMA vez em
    `src/core/numeric/num_value_ops.cpp` (precedente: `core/key_list.hpp` →
    `src/core/key_list.cpp`). Corpos movidos verbatim; só `promote`/`Kind`/`check_*`
    passaram a ser qualificados (escopo, não semântica). Barreira nova:
    **`hygiene.header_bodies`** (31 headers / 183 definições inline congeladas).

    Restante medido: `.text.unlikely` ×142 em 25 módulos (~71 KB), `Parser::term()`
    9,5 KB ×6 dentro do próprio parser, membros especiais de
    `Condition`/`EqualityResult`/`EqualityContext` (vector/map/string gerados por TU)
    e `sort_detail::range<std::string>` 18 KB — este último morre com as chaves-de-texto.
3. **`hygiene.core_text`: queimar o orçamento → menor** (hoje 88 arquivos / 357 linhas, após
   os itens 1–2) — ordem sugerida dentro dele: containers com chave-de-texto restantes
   (elementary 22, systems 21+headers 21) e chaves inteiras na canonicalização
   (`sort_key`/`num_key` montam `"v:" + nome`), que además é o dominador de runtime de
   `PROFILING.md`. Critério: cada TU migrado sai da lista (entrada obsoleta já falha o gate,
   então a queda é forçada).
2c. **EXPR: de OOP para DADOS + FUNÇÕES — FASE 1 FEITA, PLANO DAS DEMAIS (2026-12-11).**

    `Expr` era o último tipo com comportamento relevante: op/filhos/payload já são dados
    públicos, mas os predicados e consultas eram MÉTODOS. Fase 1 executada nesta sessão:

    | feito | evidência |
    |---|---|
    | predicados viraram funções livres | `expr_is_zero/is_one/is_neg_one/is_number/is_var/as_var/too_deep` em `include/algebra/expr/expr_predicates.hpp`; corpos em `src/core/expr/expr_accessors.cpp` e `expr_ops_walks.cpp` |
    | call sites reescritos por ferramenta, não à mão | **98 substituições** via `tools/rewrite_member_calls.py` (reconhece o receptor; RECUSA em vez de adivinhar) |
    | adaptador de posse declarado UMA vez | sobrecargas `(const UExpr&)`: a árvore vive num unique_ptr; transformar cada sítio em `*e` só espalharia ruído |
    | limite de linhas cobrou na hora | os predicados saíram do `expr.hpp` para header próprio (voltou a <200 linhas) |
    | arquivo fora do padrão consertado | `expr_cons_table.cpp` estava em latin-1 → UTF-8 |

    Estado medido (`tools/member_scan.py`): restam **7 métodos declarados** em `Expr`, todos os
    quais exigem estado privado ou são apresentação:

    ```
    evaluate() print() short_print() clone() free_variables() depth()   ← fases 2–5 abaixo
    adopt_children()  (private) — O FUNIL DE MOVIMENTO dos filhos (P3): a troca de backend é
                        um ponto só; vira função livre quando o pool de nós existir
    ```

    Plano das fases seguintes, com custo MEDIDO de call sites (grep, não estimativa):

    | fase | alvos | call sites | risco | critério de aceite |
    |---|---|---|---|---|
    | 2 | `depth()` → `expr_depth(e)` | 20 | baixo | suíte idêntica; nenhum método de consulta restante |
    | 3 | `free_variables()` → `expr_free_variables(e)` | 18 | baixo (devolve texto: borda de apresentação — ver §G do inventário) | idem |
    | 4 | `evaluate()` → `expr_evaluate(e)` | 63 | médio (caminho quente; fazer junto o split quente/frio de `bin_code_hogs.py`) | medição de .text antes/depois |
    | 5 | `print()/short_print()` → impressão em buffer do chamador | 443 + 2 | ALTO (apresentação: candidato natural à fronteira, como report/) | frontend renderiza; core devolve buffer/código |
    | 6 | `clone()` → `expr_clone(e)` | 503 | ALTO em volume, mecânico | ferramenta + suíte verde |
    | — | FACTORIES (`Expr::add/mul/variable/…`) | 578 sítios | — | **FICAM**: são construtores de dado, não comportamento OOP. Renomear é cosmético. |

    Regra firmada: **nenhum método novo em `Expr`**. O que precisar de `adopt_children`/`extra`
    fica documentado como machinery de representação (funil P3), não como API de objeto.

3. **Códigos em vez de frases no core** — número corrigido: **22 arquivos / 239 linhas**
   (gate `hygiene.core_messages`); concentração: `proof_verify_1` 44, `equality_check_1` 42,
   `expr_eval_2` 31, `elementary_tier` 24. `core/status.hpp` + `UnknownReason`/`SystemReason`
   já existem; falta o frontend traduzir. Critério: nenhuma frase em header público (hoje: 4
   frases em `equality_types.hpp`, `systems_normalize.hpp`, `status.hpp`);
   `explain`/`render_trace` continuam entregando o mesmo texto aos consumidores.
4. **Assinaturas por id em `derivative_detail`** — ainda recebe `std::string name` e compara
   (`name == "acot"` etc.). Aliases em português (`acot`) precisam de dono declarado no
   `funclib` (tabela de aliases) antes de virarem Kind.
5. **Teto do registry para o alvo real** — medir `reg.count` máximo do workload escolhido e
   fixar `ALGEBRA_SYMBOL_CAPACITY` (64 pode ser apertado;candidatos 512/4096). Confirmar no ELF
   esp-idf se o registro cai em `.bss` lá (no host GCC ele fica em `.data`, ver
   `SIZE_PROFILER_BLOATY.md` §2).
6. **Fechar a lacuna de teste diferida** — 109 checks permanecem deferidos mesmo com stress
   (maioria: "needs unevaluated Integral/Derivative nodes"). Ou implementam o nó não avaliado
   ou saem da matriz com motivo escrito.
7. **Sanitizers de verdade** — instalar clang ou MSVC na máquina de teste; até lá o registro
   é "ASan indisponível no host", não "sanitizado".

## Critério global de pronto

O trabalho estará completo quando:

- existir hierarquia explícita e respeitada;
- houver APIs públicas documentadas;
- Core compilar sem STL e sem strings;
- erros passarem por enum/struct;
- frontend renderizar tudo externamente;
- Core buildar para ESP32 dentro do orçamento;
- toda suíte existente continuar verde;
- gates defensivos cubram a nova fronteira.