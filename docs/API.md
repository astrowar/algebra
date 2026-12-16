# SymMath — Referência da API

**Estágio:** missão de implementação CONCLUÍDA (Fases 1–5) — todos os módulos matemáticos são
reais: núcleo numérico/estrutural (Fase 1), engine de reescrita (Fase 2), álgebra simbólica
(Fase 3) e cálculo (Fase 4) sobre a camada canônica compartilhada
`src/internal/poly_canon.{hpp,cpp}`; solver/linalg/numeric (Fase 5) com provas por posto,
Bareiss sobre Integer arbitrário, solve exato com deflação Ruffini e cotas `Rigorous` genuínas.
Stubs honestos residuais e gaps documentados: `IntegrateOverRegion` (gap de API), `solve` grau≥3
sem fatoração racional → `NotSupported`. Os valores dourados assertivos vivem em `tests/`
(core_integrity, engine_matching/rewriting, algebra_*, calculus_*, linalg, numeric_solver).
Este documento substitui integralmente a versão anterior
(arquivada em `docs/archive/API_v1_pre_reescrita.md`), que havia acumulado drift: falava de
`long long` no corpo numérico quando já há inteiros arbitrários, de exceções como único canal de
erro quando o padrão virou trap, e não mencionava orçamento de memória nem limites de identificador.

---

## 1. Como verificar tudo o que está escrito aqui

Nada neste arquivo deve ser aceito por credibilidade. Cada afirmação verificável tem comando:

```bash
cmake -S . -B build -G Ninja && cmake --build build -j6
ctest --test-dir build                     # suíte registrada (alvos de família + exemplos/demos)
grep -rn 'SYMMATH_API' include/            # superfície pública declarada, lida direto dos headers
nm --defined-only build/libsymmath.a | grep symmath   # símbolos efetivamente compilados
strip --strip-all <target> && size <target>.stripped  # medida de flash (declare artefato/toolchain)
```

**[Owner decision — tooling retired]** the scripts that used to be listed here (`regen_api_inventory.sh`,
`gen_api_surface.sh`, `mark_api.sh`, `api_coverage.sh`, `static_analysis.sh`, `hardened_build.sh`,
`sanitize_wsl.sh`, `size_report.sh`) were deleted together with the whole `tools/` tree: build tooling is
CMake-only and there is no Python in this project. Appendix **D** (symbol inventory) and **E** (real
signatures) are therefore edited BY HAND now; the canonical order when regenerating them manually is
appendix D first and appendix E last (E replaces from its marker to EOF, so E-before-D self-invalidates).
The corresponding ctest targets no longer exist.

Consequência deliberada de design: a prosa **não** lista assinatura por símbolo — esse papel migrou para
o Apêndice E, gerado. Assim o texto descreve contratos e medições (onde reside o juízo humano) e não
copia tipos (onde residem os fatos sujeitos a mudar). O invariante ficou em duas partes verificáveis:
todo símbolo tem assinatura gerada (E) e todo símbolo é exercitado por teste (`api_coverage.sh`).

### 1.1 A marca do que o usuário consome

Os Apêndices respondem "o que existe"; não respondem "o que é contrato público" — essa segunda
pergunta precisa estar no **código**, porque ferramenta externa (doxygen, linters de release, script
de empacotamento) nunca lê este arquivo.

Toda declaração pública consumida pelo usuário leva `SYMMATH_API` antes da assinatura
(`include/symmath/core/api.hpp`):

```cpp
SYMMATH_API Expression symbol(std::string_view name);
SYMMATH_API [[noreturn]] void reject(const char* context);
```

O que a marca faz e o que não faz:

* em build de biblioteca compartilhada vira `visibility("default")` — o símbolo é exportado;
* no alvo estático/header-only atual expande para **nada**: zero custo e zero tamanho (as medições
  do README e os alvos embarcados continuam válidas);
* `SYMMATH_STUB` separa o que já é resultado do que ainda devolve a própria entrada
  (`engine/status.hpp`), para a ferramenta reportar "N públicas, M esqueléticas" em vez de tratar
  as duas categorias como iguais.

Rastreio por ferramenta externa:

```bash
grep -rn 'SYMMATH_API' include/     # superfície declarada, sem passar pelas ferramentas do repo
# (o gate mark_api.sh saiu com tools/; marque manualmente: toda declaração pública leva SYMMATH_API)
```

Detalhe de implementação, campos privados e tipos auxiliares de diagnóstico **não** levam a marca: é
isso que os torna rastreáveis como internos. O teste `api_public_markers` falha se uma declaração
pública escapar sem marca.

### 1.2 Ordem estrutural total (o que dá base ao determinismo)

"Prometer forma canônica determinística" só significa algo se existir uma **relação total** sobre
árvores para desempatar. Hoje há trêsnoções distintas, e confundi-las é o erro:

| Relação | Responde | Onde vive |
| --- | --- | --- |
| `expr_equal` / `operator==` | "é a mesma árvore?" — sim ou não, sem ordem | `core/expression.hpp` |
| `compare_values` | "qual é menor matematicamente?" — com `NotComparable` explícito em complexos e genéricos | `core/equivalence.hpp` |
| `structural_order` / `structural_less` | "vem antes na ordem fixa?" — **-1, 0 ou +1 sempre**, nunca incomparável | `core/equivalence.hpp` |

`structural_order` percorre campos determinísticos (tipo, payload, filhos em ordem lexicográfica) e
por isso cobre todo par. É o que `candidate_forms` vai usar para desempatar formas de custo igual,
e o que permite ordenar coleções (`std::sort` com `structural_less`) sem chamar comparação N² vezes.

Duas consequências escritas de propósito, porque surpreendem:

* `expr_equal` ignora `numeric_payload`, `extended_kind` e `fn_identity`; `structural_order` **entra**
  com esses campos. Logo dois nós podem ser "iguais" para `==` e distintos para a ordem. Quem quer
  desempate estável usa `structural_order`; quem quer identidade usa `==`.
* A posição dos tipos vem da ordem de declaração de `NodeType`: estável dentro de um build, mas **não**
  é ABI. Nenhuma promessa de compatibilidade entre versões deve ser feita sobre valores absolutos
  dessa comparação — só sobre a consistência relativa.

Em `Numeric`, NaN ordena depois de todos os finitos e só é igual a si mesmo quando os bits coincidem:
portanto a relação continua reflexiva e transitiva, ao contrário do que aconteceria se NaN entrasse
numa comparação usual.

---

## 2. Princípios e política de falhas

| Invariante | Significado | Como se viola |
| --- | --- | --- |
| **C1 — puramente funcional** | sem estado global, sem parâmetro de saída, valores imutáveis, determinismo | função que escreve em lugar recebido, lê relógio ou usa registro global |
| **C2 — texto não é semântica** | nomes vivem em `Identifier`; strings aparecem só em formatação e diagnóstico | comparar expressões por dump; derivar tipo de string |
| **Sem ponto flutuante no núcleo** | o aproximado existe como tipo DISTINTO e opt-in (`Numeric`, nó `NodeType::Numeric`); cálculo exato nunca aceita `double` implicitamente | converter double em `Rational`; comparar aproximado sem tolerância |
| **Exception-free por padrão** | entrada inválida vira *trap*; exceções existem só para diagnóstico em host | lançar em caminho embarcado; exigir captura no contrato |

### Os quatro estados de "não produzi resultado"

Confundir estes casos foi o defeito mais citado nas revisões; hoje cada um tem canal próprio.

| Situação | Canal | Exemplo |
| --- | --- | --- |
| Nada foi construído | `Expression()` nulo | `part()` fora do alcance |
| Valor matematicamente indeterminado | nó `Extended` (`indeterminate()`) | `0/0`, `∞-∞` |
| Operação ainda não implementada | `FailureKind::NotSupported` + status estruturado | `solve`, `integrate`, `reduce_equations` |
| Recurso esgotado | `StopReason` + `FailureKind::ResourceLimit` | limite de nós, iterações, tempo, memória |
| Entrada inválida (erro de programa) | **trap**: aborta ou chama `SYMMATH_TRAP` | índice `0`, denominador zero, nome > 31 chars |

Precedência registrada (D20): quando `failure != None`, só ele é significativo — `stop_reason` descreve
por que o *motor* parou, e motor inexistente não "parou por falta de regras".

Recuperabilidade sem quebrar invariantes: quem precisa validar antes de construir usa os acessores
defensivos — `try_rational()`, `try_symbol_identity()`, `try_fn_kind()` — que devolvem `std::optional`
em vez de valor ambíguo. Inspeção direta é feita por `type()`.

---

## 3. Modelo de dados

### Expressão

`Expression` é um valor imutável que aponta para um nó compartilhado (`shared_ptr<const Node>`). O
tipo é um enumerador (`NodeType`), nunca uma string. Nós disponíveis: estruturais (`Add`, `Mul`, `Pow`,
`List`), atômicos (`Symbol`, `Constant`, `Rational`), funcionais (`Fn`, `Apply`, `Lambda`), operadores
(`Derivative`), relacionais/lógicos (`cond_equal/not_equal/less/greater/and/or/not`, via `FnKind`),
valores estendidos (`Extended`), forma inerte (`Hold`, `Inactive`), `Piecewise` e `RootOf`.

**Operando nulo é entrada inválida** (D17): construtores lançam/trapam. Ausência é coisa de *retorno*,
nunca de operando — essa linha separa "não tenho resultado" de "você me pediu algo malformado".

### Substituição posicional (`replace_part`) — semântica-canônica pós-SHC-150

`engine/patterns.hpp:replace_part(expr, index, substituto)` faz **substituição ÚNICA**: o índice
endereça UMA parte da árvore em pré-order e somente aquela parte é trocada. Isso vale inclusive sob
compartilhamento real de nós — como `Expression` aponta para um nó compartilhado (`shared_ptr<const Node>`),
um reuso do mesmo `NodePtr` em dois ramos NÃO acopla as trocas: cada ordinal endereça seu próprio
percorrido (SHC-150; medição-exata pinada em `tests/api_shape_test.cpp::shc156_sync_posicional`).
A face tipada D-index usa a base 1-based canônica da casa:

- `position(n)` ≡ face-legada no índice `n−1`; `position(1)` é a raiz;
- paridade por construção: `position(n)` ≡ `from_end(size+1−n)` (`from_end(1)` é a última parte);
- `all()`/`span()` são seleção múltipla — entrada inválida com recusa-nomeada (nunca uma das
  interpretações caladas); fora-do-alcance ou substituto-nulo → recusa tipada (canal único `reject()`).

**Contraste-explicito por design-distinto:** `replace_all`, `apply_at_levels` e `replace_at_levels`
**MANTÊM substituição-de-múltiplas-ocorrências** (análogos de `/.` e `Apply[...,levels]`) — não são
regressões da unicidade-acima; o par-de-contrastes está pinado na mesma suíte de testes.

### Números (`Rational` + `Integer`) — decisão D7

`Rational` guarda dois `Integer` normalizados: denominador positivo, mdc 1, zero com denominador 1.
`Integer` é implementação própria (base 2³², sinal separado, magnitude acumulada em 64 bits — que nunca
transborda). Consequências práticas:

* **não existe teto**: `rational(LLONG_MIN, -1)` vale `2^63`, não lança;
* conversão para `long long` é explícita (`to_long_long()`) e **lança/trapa** fora do intervalo, em vez
  de truncar;
* compararação é exata: `LLONG_MAX/3 < LLONG_MAX/2` funciona, coisa que `double` colapsaria.

### Torre numérica — decisão D28

| Nível | Representação | Situação |
| --- | --- | --- |
| `Integer` | classe própria base 2³² | pronto (D7) |
| racional | `Rational` = par `Integer/Integer` normalizado (`core/rational_value.hpp`) | pronto |
| real exato | racional **ou** irracional simbólico (`sqrt(2)`, `pi` como nós de expressão) | funciona; sem aproximação no núcleo |
| complexo | nó `Complex` com duas partes **reais**: `complex_number(re, im)` | pronto |
| aproximado | `Numeric` (double) como nó próprio, opt-in; intervalos racionais em `solver/numeric.hpp` | fronteira deliberada (D29) |

Não existe tipo `Real`: chamá-lo assim sugeriria precisão aproximada que não temos. O que existe é
"real exato", e ele já é representável pela árvore. Complexo imprime como `3+4i`; comparar complexo
com qualquer coisa devolve `OrderResult::NotComparable`, pois complexos não têm ordem total — devolver
`Less` seria mentira silenciosa.

Nome vive **dentro** do objeto, em buffer fixo de até `max_length = 31` caracteres: zero heap por
símbolo, tamanho previsível. Acima disso a construção é **recusada**, nunca truncada — truncamento
silencioso é a armadilha vista em CAS embarcados de calculadora. Procedência (`User`/`Generated`)
participa da igualdade e do ordenamento, e o marcador `'#'` pertence ao gerador: nomes de usuário que
o contenham são recusados na raiz do tipo. Isso torna impossível colidir `symbol("x#1")` com um token
de renomeação alfa.

### Custos medidos (não estimados)

| Grandeza | Valor | Observação |
| --- | --- | --- |
| `sizeof(Node)` | 192 B | carrega campos de todos os tipos → alvo da D11 |
| nó atômico com bloco de controle | ~210 B | `estimate_footprint()` |
| polinômio de 5 nós | ~1 KB | escala com a estrutura |
| código próprio no executável | 31 KB (~45%) | `nm --size-sort` |
| runtime C++ no executável | 38 KB (~55%) | template instantiations, CRT |

A segunda coluna é a que dói em MCU: contagem de nós **não** é orçamento de bytes, por isso
`ResourceLimits` ganhou `memory_budget_bytes` e `estimate_footprint()` passou a existir.

---

## 4. Orçamento de recursos e alvo embarcado

```cpp
struct ResourceLimits {
  long long recursion_depth = 256;
  long long iterations = 32;
  std::size_t max_nodes = 1024;
  std::chrono::milliseconds time_budget{0};   // 0 ⇒ sem relógio (determinismo garantido)
  std::size_t memory_budget_bytes = 0;        // 0 ⇒ sem teto (comportamento desktop)
  bool exceeds(std::size_t nodes) const;
  bool exceeds_memory(std::size_t estimated_bytes) const;
};
enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget, MemoryBudget };
```

Determinismo (C1) vale com `time_budget = 0`. Com relógio ligado, o resultado pode variar entre execuções
e **obrigatoriamente** reporta `StopReason::TimeBudget`.

### Tamanho real dos artefatos (MinSizeRel, Linux/WSL)

| Artefato | sem flags extras | + `--gc-sections` | com exceções (referência) |
| --- | --- | --- | --- |
| `symmath_demo` (legado; alvo fundido em `symmath_api_tour`) | 112 KB | **69 KB** | 133 KB |
| `symmath_usage_test` | 164 KB | 116 KB | 202 KB |
| `symmath_api_test` | 262 KB | 262 KB | 350 KB |

Três leituras honestas daqui:

1. `--gc-sections` corta 39% onde há stubs não referenciados e **nada** nos testes — que exercitam tudo
   por construção. Não é defeito da ferramenta, é evidência do papel dela;
2. tirar exceções/RTTI vale ~24%, mas `.eh_frame` persiste (6,3 KiB): o resíduo vem do libstdc++, não
   nosso código;
3. `strip` leva 69 KB → 51 KB sem tocar em RAM — são tabelas de símbolos, ganho gratuito para flash.

O que ainda falta para ESP32 (registrado como D25/D26): alocador injetado, nó compacto com
identificadores internados, traversal iterativo com pilha limitada, relógio injetado e retirada de
`ostringstream` do caminho interno de formatação.

---

## 5. Build

| Opção | Default | Efeito |
| --- | --- | --- |
| `SYMMATH_ALLOW_EXCEPTIONS` | OFF | liga lançamentos **só para diagnóstico em host**; no caminho embarcado entrada inválida vira trap |
| `SYMMATH_EMBEDDED_FLAGS` | OFF | `-ffunction-sections`/`-fdata-sections` + `--gc-sections` (~40% menos binário) |
| ~~`SYMMATH_STRICT_CHECKS`~~ | REMOVIDA | a opção só registrava o gate `tools/static_analysis.sh`, que saiu com a árvore `tools/` (decisão do dono: build tooling é só CMake) |
| ~~`SYMMATH_SANITIZED_WSL`~~ | REMOVIDA | idem para o gate `tools/sanitize_wsl.sh`; sanitizers continuam disponíveis fora do ctest, compilando direto com `-fsanitize=address,undefined` |
| `SYMMATH_DEV_OPT` | OFF | builds de host/dev: `-O2` só nos TUs da lib (suíte medida 67→~37 s; docs/build_performance.md); ignorado no perfil embarcado |
| `SYMMATH_CCACHE` | OFF | usa ccache como launcher se encontrado (setup único à mão: `ccache --set-config base_dir=<abs>` + `hash_dir=false`; o script saiu com `tools/`) |
| `CHECK_JOBS` | núcleos lógicos (piso 4) | jobs usados pelo alvo `check` |

Modo sem exceções aplica `-fno-exceptions -fno-rtti` (GCC/Clang) ou `/GR-` (MSVC) e define
`SYMMATH_NO_EXCEPTIONS` publicamente, para que headers e testes saibam qual modo estão compilados.
Não há dependência real de RTTI no código (zero `typeid`/`dynamic_cast`).

Custo de ciclo medido: **~10 s** de build limpo completo (configure 2,3 s + compilação 6,2 s + suíte
1,7 s). Antes das otimizações eram ~30 s, sendo que os testes levavam 0,3 s — o peso estava em
verificações de consistência mal escritas (um grep por símbolo; um `awk` dentro de laço).

---

## 6. Testes

Dois binários, papéis distintos — não são redundantes:

| Binário | Pergunta que responde | Verificações |
| --- | --- | --- |
| `symmath_api_test` | a API tem a **forma** certa e é funcionalmente pura? | 479 |
| `symmath_usage_test` | alguém consegue **usar** a API num fluxo real? (20 cenários) | 125 |

O harness é compartilhado (`tests/harness.hpp`): contagem, `check`/`check_dump`, grupo corrente e
`run()`/`scenario()` isolando exceção por grupo. A macro `EXPECT_REJECT` é agnóstica ao modo de
compilação: verifica o lançamento quando há exceção e **registra a limitação** quando não há — nunca
simula cobertura.

Grupos de tripwire ficam em `limitacoes-conhecidas`, referenciando D3/D12/D4: falha ali significa
"decisão avançou", não "regressão introduzida".

Sanitização de memória real só existe em Linux (MinGW não traz runtimes de ASan; clang exige MSVC).
A detecção foi **provada** com bug injetado — overflow de heap reportado e exit ≠ 0 — porque exit code
limpo seria indistinguível de sanitizer desligado.

---

## 7. Decisões

Tabela condensada; a justificativa completa está em `docs/archive/API_v1_pre_reescrita.md` e no log do git.

| ID | Tema | Estado |
| --- | --- | --- |
| D7 | Corpo numérico | **resolvido**: `Integer` próprio, `Rational` sem teto |
| D8 | Erros | exceção → **trap por padrão** (D26); statuses estruturados continuam |
| D9/D10 | closures em padrões, função-valor | resolvidos (`NamedPredicate`, `apply_term`) |
| D11 | Internalizar `Node` + fábricas validadas | pendente — **pré-requisito** do alvo embarcado |
| D12 | Normalização na construção | pendente; escolha registrada foi "na construção", com exceção obrigatória de `Hold`/`Inactive` |
| D13–D16 | contexto de laço, motivos de parada, relacionais, cálculo de limites | registrados |
| D17–D21 | operandos nulos, colisões de nome, nomes reservados, precedência `stop_reason`/`failure`, validação de `Index` | resolvidos |
| D15 | Semântica dos relacionais | parcial: construção existe; faltam valor de verdade, dobra entre literais e impressão matemática |
| D22/D23 | tamanho base de enums; parâmetros simétricos | adiados por decisão registrada |
| D24 | Sanitização | resolvida via WSL, com detecção provada |
| D25 | Orçamento restrito | parcial: tetos de bytes + `estimate_footprint`; faltam arena/nó compacto/traversal iterativo |
| D26 | Exception-free | **resolvido**: padrão obrigatório; opção de diagnóstico em host |
| D27 | `Identifier` sem heap | parcial: buffer fixo e limite explícito resolvidos; `<sstream>` do formatador pendente |
| D28 | Torre numérica: `Integer` ⊂ racional ⊂ real exato ⊂ complexo | resolvido quanto à forma: nó `Complex` com **duas partes reais** (`complex_number(re, im)`), impressão `3+4i`/`3-4i` e colapso quando a parte imaginária é literal zero. "Real" aqui é EXATO — inclui irracionais simbólicos como `sqrt(2)`. Ordenação virou tipada (`OrderResult`): complexo devolve `NotComparable` porque não tem ordem total. Limite registrado: nada prova que as partes são reais — isso exige o motor de provas (D11/D15) | feito |
| D29 | Porta para valor aproximado (`Numeric`) | resolvido com fronteira explícita: `Numeric` guarda um `double`, construtor é `explicit` (nada de conversão implícita a partir de float), comparação exige tolerância NOMEADA — não há `operator==` justamente porque `0.1 + 0.2 != 0.3`. Na árvore vira nó `NodeType::Numeric` impresso como `~0.500000`, distinto de `Rational` exato. Operações exatas devem recusar operandos aproximados; enquanto são stub, a distinção é verificável pelo tipo do nó | feito |

---

## 8. Roteiro

Ordem depende de decisões abertas, não de preferências:

1. **D11** — internalizar `Node`, fábricas validadas, nó compacto com arena explícita e identificadores
   internados. Só 3 call sites fora do core dependem da forma atual, então é o momento mais barato;
2. **D7 já concluído** destrava coeficientes → passo 1 do roadmap: forma canônica de polinômio
   (monômio → mapa de coeficientes), que também tipa os parâmetros simétricos (D23);
3. **D12** — normalização na construção, com `Hold`/`Inactive` escapando por contrato;
4. **D15** — fechar semântica dos relacionais, pré-requisito do solver;
5. Algoritmos: `diff` (cadeia/produto/suma) → `series` → `limit` sobre série → `integrate`; depois
   solver linear exato, polinomial univariada, sistemas, transcendental.

Cada algoritmo entra com property test: `expand(factor(p)) ≡ p`, `diff(integrate(f,x),x) ≡ f`,
 completeza por Sturm. Property tests vieram junto do primeiro algoritmo real, não antes.

---

## Apêndice A — Mapeamento Wolfram → SymMath

| Wolfram | SymMath | Nota |
| --- | --- | --- |
| `Expand`, `Factor`, `Simplify` | `algebra/expand.hpp`, `factor.hpp`, `simplify.hpp` | opções espelham `Method`/`TransformationFunctions` |
| `Apart`, `Together`, `Cancel` | `algebra/rational.hpp` | `cancel_with_domain` devolve domínio junto |
| `D`, `Derivative` | `calculus/differentiate.hpp` | operador (`derivative_of`) e expressão (`differentiate`) separados |
| `Series` | `calculus/series.hpp` | ordem = primeiro expoente **omitido**; ponto aceita ∞ |
| `Limit` | `calculus/limit.hpp` | `LimitPoint`, direção tipada, variantes multivariada/aninhada |
| `Integrate` | `calculus/integrate.hpp` | `ConditionPolicy` com quatro comportamentos |
| `Solve`/`Reduce`/`FindInstance` | `solver/solve.hpp` | `Reduce` devolve afirmação lógica (`ReductionResult`) |
| `NSolve`/`FindRoot`/`NIntegrate` | `solver/numeric.hpp` | incerteza viaja em cotas racionais, não em float |
| `DSolve`, `DSolveValue` | **não existe** | ver "Equações diferenciais" abaixo: a escolha é deliberada |
| `NDSolve`, `NDSolveValue` | **fora de escopo** | EDO/EDP dependente do tempo pertence ao eixo numérico; hoje só existe `numeric::BoundedValue` |
| `NDEigensystem`, `NDEigenvalues` | **fora de escopo** | exige discretização (FEM/diferenças finitas), que nao é calculo simbolico exato |
| `Eigenvalues`, `Eigensystem` sobre matriz | `linalg/matrix.hpp` (parcial) | `Matrix` existe como valor; diagonalização ainda nao |
| `KroneckerDelta` | `piecewise` + `cond_equal` | delta é caso condicional, nao simbolo no catalogo |
| `HermiteH`, `ChebyshevU`, funcoes especiais | `custom_function(Identifier, …)` | identidade vem de token, nunca de texto (C2) |
| `Assuming` | `core/assumptions.hpp` | conjução tipada; disjunção vive em `cond_or` na AST |
| `Table`, `SparseArray`, `MatrixForm`, `Plot*`, `Animate` | — | construção estrutural usa `list`/`make_*`; impressao é so `format`; nao ha visualização por decisao |

### Equações diferenciais: o que este projeto decide nao ser

A superficie Wolfram trata EDO/EDP como uma pasta única (`DSolve` tenta analitico, cai para
`NDSolve`). Aqui a separação é por natureza, e cada metade tem dono diferente:

* o **simbolico** continua sendo arvore: `derivative_of(f, {n})` cria o nó `Derivative[n][f]` sem
  calcular nada, exatamente como `Inactive` faz com qualquer outra operacao. Um futuro `dsolve`
  devolve essa árvore marcada, nunca um closed form avaliado.
* o **numerico** mora em `solver/numeric.hpp` (e, na proposta em discussao, em `numeric/`), onde todo
  resultado carrega cota. Autovalor de problema diferencial (`NDEigensystem`) exige discretizacao,
  portanto e trabalho desse eixo — nao entra no nucleo exato.

Consequência prática para o oscilador quártico: a rota "expansão em base de Hermite + diagonalização"
é a que cabe aqui (matriz racional, entrada exata); a rota "resolver a EDO diretamente" nao tem
contraparte e nao deve ser simulada com stubs que devolvem a entrada.

### O que um futuro `dsolve` herdaria das paginas de DSolve/DSolveValue

Cinco decisoes ja tomadas la viram restricoes diretas sobre codigo ja existente:

| Comportamento da Wolfram | Contraparte neste projeto |
| --- | --- |
| `DSolve` devolve lista de regras e pode ter multiplas solucoes; `DSolveValue` devolve expressao unica | resultado estruturado com lista ordenada (como `SolutionSet`) mais projeção fina; nunca uma unica saida ambigua |
| solucao pode conter somas/integrais **`Inactive`** com constantes `K[1]`, `K[2]` | nó `NodeType::Inactive` ja existe, e constantes determinísticas vem do `IdentifierGenerator` (mesmo mecanismo de `C#n` em `IntegrationResult`) |
| a forma da saida depende da forma da funcao pedida (`u` -> funcao pura, `u[x]` -> expressão) | ja ha `lambda` (termo) e `apply_function` (aplicacao); o `dsolve` precisaria seguir a mesma regra em vez de inventar convenção |
| fronteiras sao equacoes em pontos (`u[x1] == a`, `u'[x2] == b`) | mesmas `cond_equal`/`Derivative[n][f]` ja usados por `solve`; nada de DSL paralelo |
| `N[DSolveValue[...]]` despacha para o numerico quando nao ha forma fechada | troca EXPLICITA de eixo (resultado carrega motivo), nunca fallback silencioso dentro do nucleo |

Fora do escopo declarado: DDE (historico `u[x /; x < x0]`), hibridas com `WhenEvent`, modelos de
transferencia/espaco-de-estado e regios para EDP. Uma pea que ENCAIXA e vale registrar: a Wolfram
aceita `u ∈ Vectors[n]` / `u ∈ Matrices[{m,n}]`, ou seja, incognita vetorial — que e exatamente o tipo
`linalg/Matrix` desta API, entao um sistema linear de EDOs vectoriais tem representacao tipada desde ja.


## Apêndice B — Inventário de arquivos

| Caminho | Papel |
| --- | --- |
| `include/symmath/core|algebra|engine|calculus|solver` | headers públicos (assinaturas no Apêndice E) |
| `src/**` | implementações reais em TODOS os módulos matemáticos (Fases 1–5); resta apenas o que está documentado como gap |
| `tests/api_shape_test.cpp` | contratos de forma e pureza (479 verificações) |
| `tests/usage_scenarios_test.cpp` | cenários de uso — 20 fluxos completos (125 verificações) |
| `tests/harness.hpp` | harness compartilhado, agnóstico ao modo de exceção |
| `examples/physics_throw.cpp` | formulação de problema físico + conferência externa |
| ~~`tools/*.sh`~~ | REMOVIDO por decisão do dono: verificações de inventário/assinaturas/cobertura/análise estática/sanitização/tamanho deixaram de existir como gate |

## Apêndice C — Proveniência

Assinaturas de cálculo foram extraídas de páginas da Wolfram via `curl` quando possível; o que veio de
memória está marcado como inferido no documento arquivado. Nenhum trecho de código de terceiros foi
copiado: as análises de CAS embarcado (MIT) ficaram no nível de ideias, registradas em D25/D25b, e as
páginas da Wolfram em Apêndice A.

---

<!-- MARCADORES DE APÊNDICES GERADOS: mantidos pelas ferramentas -->

---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---


---

## Apêndice D — Inventário completo de símbolos públicos

Generated historically by `tools/regen_api_inventory.sh` (script removed with `tools/`; maintained by hand now); not prose.
Membros aparecem como `Tipo::nome`. Campos de dados e enumeradores não são listados aqui:
existem só como ASSINATURA no Apêndice E.

`algebra/complex.hpp`

```
complex_abs
complex_conjugate
complex_expand
```

`algebra/expand.hpp`

```
expand
expand_all
```

`algebra/factor.hpp`

```
FactorEntry::FactorEntry
FactorTermsResult::FactorTermsResult
factor
factor_complete
factor_list
factor_report
factor_terms
factor_terms_list
```

`algebra/polynomial.hpp`

```
CoefficientRule::CoefficientRule
DegreeResult::DegreeResult
SquareFreePart::SquareFreePart
SquareFreeResult::SquareFreeResult
coefficient
coefficient_list
coefficient_rules
collect
collect_report
degree
exponent
monomial_list
polynomial_discriminant
polynomial_gcd
polynomial_quotient
polynomial_remainder
polynomial_resultant
square_free_decomposition
terms_list
```

`algebra/rational.hpp`

```
Assumptions
DomainRestriction::DomainRestriction
GuardedExpression::GuardedExpression
apart
apart_report
cancel
cancel_report
cancel_with_domain
domain_restrictions
rational_equivalent
together
together_report
```

`algebra/simplify.hpp`

```
Assumptions
SimplifyOptions
SimplifyOptions::SimplifyOptions
SimplifyOptions::node_count_cost
TransformationScope::TransformationScope
best_candidate
candidate_forms
default_transformations
full_simplify
full_simplify_report
refine
simplify
simplify_report
transformation_scope_name
```

`algebra/structural.hpp`

```
Replacement::Replacement
denominator
evaluate_numeric
first
last
length
numerator
part
part_path
substitute
```

`algebra/trigonometric.hpp`

```
exp_to_trig
function_expand
power_expand
trig_expand
trig_factor
trig_reduce
trig_to_exp
```

`calculus/differentiate.hpp`

```
DerivativeVectorResult::DerivativeVectorResult
DerivativeVectorResult::complete
DiffVar::DiffVar
Expression
derivative_of
derivative_orders
derive_vector
diff_var
differentiate
is_derivative_operator
mixed_partial_of
operator_form
total_order
try_derivative_orders
try_mixed_partial
```

`calculus/integrate.hpp`

```
AntiderivativeDomain::AntiderivativeDomain
ConstantPolicy::ConstantPolicy
IntegrateOptions::IntegrateOptions
IntegrationResult::IntegrationResult
IntegrationResult::needs_conditions
IntegrationResult::resolved
IntegrationResult::unverified
IntegrationStatus::IntegrationStatus
IteratedRange::IteratedRange
antiderivative_domain_name
constant_policy_name
integrate
integrate_definite
integrate_iterated
integration_status_name
```

`calculus/limit.hpp`

```
Direction::Direction
DirectionKind::DirectionKind
LimitOptions::LimitOptions
LimitPoint::LimitPoint
LimitResult::LimitResult
LimitResult::needs_conditions
LimitResult::resolved
LimitStatus::LimitStatus
LimitVectorResult::LimitVectorResult
LimitVectorResult::complete
direction_kind_name
limit
limit_multivariate
limit_nested
limit_point
limit_status_name
limit_vector
```

`calculus/series.hpp`

```
Expression
SeriesData::SeriesData
SeriesData::at_infinity
SeriesSumOutcome::SeriesSumOutcome
SeriesSumStatus::SeriesSumStatus
big_o
compose_series
has_residual_term
integrate_series
normal_series
number
series
series_coefficient
series_sum
taylor
truncate_to_order
```

`core/assumptions.hpp`

```
Assumption::Assumption
Assumptions::Assumptions
Assumptions::empty
Assumptions::has_decreasing
Assumptions::has_equal
Assumptions::has_even
Assumptions::has_increasing
Assumptions::has_injective
Assumptions::has_integer
Assumptions::has_nonzero
Assumptions::has_odd
Assumptions::has_positive
Assumptions::has_real
Assumptions::implies_positive
Assumptions::items
Assumptions::size
Assumptions::with
ConditionPolicy::ConditionPolicy
PredicateKind::PredicateKind
assumptions
condition_policy_name
conjunction
decreasing_on
equal
even
greater
increasing_on
injective
integer
less
nonzero
odd
periodic
positive
predicate_kind_name
real
```

`core/attributes.hpp`

```
Attribute::Attribute
SymbolAttributes::SymbolAttributes
SymbolAttributes::attributes
SymbolAttributes::empty
SymbolAttributes::has
SymbolAttributes::size
SymbolAttributes::with
SymbolAttributes::without
attribute_name
attributes
```

`core/complexity.hpp`

```
estimate_footprint
evaluate_cost
leaf_count_cost
long
node_count_cost
with_penalty
```

`core/constants.hpp`

```
euler
imaginary_unit
is_constant_named
pi
```

`core/equivalence.hpp`

```
EquivalenceQuery::EquivalenceQuery
OrderResult::OrderResult
compare_values
equivalent
order_result_name
structural_less
structural_order
```

`core/expression.hpp`

```
Expression
Expression::Expression
Expression::args
Expression::bool
Expression::fn_kind
Expression::is_null
Expression::node
Expression::numeric_payload
Expression::rational_value
Expression::symbol_identity
Expression::try_fn_kind
Expression::try_rational
Expression::try_symbol_identity
Expression::type
ExtendedKind::ExtendedKind
FnKind::FnKind
HoldKind::HoldKind
Node::Node
NodeType::NodeType
abs
abstract_function
add
apply_function
apply_to_args
approximate
arccos
arcsin
arctan
catalog_fn_names
complex_imaginary_part
complex_infinity
complex_number
complex_real_part
cond_and
cond_equal
cond_greater
cond_less
cond_not
cond_not_equal
cond_or
constant
cos
cosh
count_nodes
csc
csch
custom_function
custom_function_name
derivative_term
exp
expr_equal
expression_head
extended_kind_name
extended_kind_of
fn_kind_name
fn_kind_of
gamma
hold
hold_kind_name
hold_kind_of
inactive
indeterminate
is_approximate
is_complex_number
is_conditional
is_custom_function
is_derivative
is_extended
is_held
is_inactive
is_list
is_piecewise
is_root_object
lambda
list
log
make_add
make_fn
make_mul
make_pow
mul
negative_infinity
node_type_name
number
numeric_value_of
piecewise
positive_infinity
pow
rational
rebuild
root_of
sec
sech
sin
sinh
sqrt
symbol
tan
tanh
```

`core/failure.hpp`

```
FailureKind::FailureKind
FrontierReport::FrontierReport
FrontierReport::failed
failure_kind_name
is_failure
```

`core/format.hpp`

```
format
format_into
join
```

`core/head.hpp`

```
Head::Head
Head::functional
Head::functional_term
Head::kind
Head::structural
Head::structural_type
Head::symbolic
Head::symbolic_name
HeadKind::HeadKind
head
head_kind_name
```

`core/identifier.hpp`

```
Identifier::Identifier
Identifier::data
Identifier::empty
Identifier::generated
Identifier::length
Identifier::origin
Identifier::text
Origin::Origin
hash::hash
identifier_text
```

`core/identifier_generator.hpp`

```
IdentifierGenerator::IdentifierGenerator
IdentifierGenerator::advance
IdentifierGenerator::base
IdentifierGenerator::counter
IdentifierGenerator::generate
```

`core/index.hpp`

```
Index::Index
IndexKind::IndexKind
all
from_end
index_equal
index_kind_name
position
span
```

`core/integer.hpp`

```
Integer::Integer
Integer::abs
Integer::bit_length
Integer::divmod
Integer::fits_long_long
Integer::from_decimal
Integer::gcd
Integer::is_negative
Integer::is_zero
Integer::limbs
Integer::pow
Integer::sign
Integer::to_decimal
Integer::to_long_long
IntegerDivision::IntegerDivision
hash::hash
hash_integer
```

`core/node_invariants.hpp`

```
invariant_violation
node_invariants_hold
```

`core/numeric_value.hpp`

```
Numeric::Numeric
Numeric::approximately_equal
Numeric::compare
Numeric::is_finite
Numeric::is_zero
Numeric::to_string
Numeric::value
```

`core/rational_value.hpp`

```
Rational::Rational
Rational::denominator
Rational::is_integer
Rational::is_negative
Rational::is_one
Rational::is_zero
Rational::numerator
Rational::sign
hash::hash
igcd
```

`core/symbol.hpp`

```
is_constant
is_operator
is_rational
is_symbol
symbol_of
```

`core/trap.hpp`

```
reject
reject_overflow
```

`engine/composition.hpp`

```
CompositionOutcome::CompositionOutcome
CompositionOutcome::failed
Expression
apply_term
apply_term_with_status
bool
compose
compose_functions
compose_with_status
fixed_point
fixed_point_with_status
fold_left
fold_left_with_status
map_at_levels
map_terms
map_thread
nest
nest_list
nest_list_with_status
nest_while
nest_while_with_status
select_subexpressions
try_map_thread
try_select_subexpressions
```

`engine/definitions.hpp`

```
EvaluationStrategy::EvaluationStrategy
Expression
RewriteOptions::RewriteOptions
RewriteOutcome::RewriteOutcome
RewriteOutcome::failed
RewriteTable::RewriteTable
RewriteTable::empty
RewriteTable::rules_for
RewriteTable::size
RewriteTable::with_rule
definition_table
evaluation_strategy_name
rewrite
rule_delayed
rule_immediate
```

`engine/limits.hpp`

```
LimitExceeded::LimitExceeded
ResourceLimits::ResourceLimits
ResourceLimits::exceeds
ResourceLimits::exceeds_memory
default_limits
limit_exceeded_name
```

`engine/patterns.hpp`

```
MatchResult::MatchResult
MatchResult::bindings
MatchResult::bound
MatchResult::has
MatchResult::made_from
MatchResult::matched
MatchResult::unmatched
NamedPredicate::NamedPredicate
Pattern::Pattern
PatternEquality::PatternEquality
PatternKind::PatternKind
RewriteRule::Expression
RewriteRule::RewriteRule
alternative
any
apply_at_levels
bool
conditional
format
match
match_q
match_with_bindings
of_type
optional
pattern_equal
pattern_equality
pattern_equality_name
pattern_kind_name
replace_all
replace_at_levels
replace_part
satisfying
sequence_any
variable
```

`engine/rules.hpp`

```
Rule::Rule
RuleResult
RuleResult::RuleResult
RuleResult::not_applicable
RuleResult::produced
RuleSet::RuleSet
RuleSet::empty
RuleSet::rules
RuleSet::size
RuleSet::with_rule
StopReason::StopReason
TransformContext::TransformContext
TransformOptions::TransformOptions
TransformResult::TransformResult
TransformResult::converged
TransformResult::failed
algebraic_rules
complex_rules
polynomial_rules
rational_rules
special_function_rules
stop_reason_name
transform
transformation_rules
trigonometric_rules
union_of
```

`engine/status.hpp`

```
Operation::Operation
declared_operations
is_debug_stub_build
operation_is_stub
operation_name
symmath_version
```

`engine/traversal.hpp`

```
LevelSpec::LevelSpec
at_depth
every_level
first_level
including_root
level_spec_equal
```

`linalg/eigen.hpp`

```
EigenResult::EigenResult
Eigenpair::Eigenpair
characteristic_polynomial
eigensystem
```

`linalg/linear_programming.hpp`

```
ConstraintSense::ConstraintSense
LinearProgram::LinearProgram
LpResult::LpResult
LpStatus::LpStatus
VariableBounds::VariableBounds
constraint_sense_name
linear_programming
lp_status_name
```

`linalg/matrix.hpp`

```
Matrix::Expression
Matrix::Matrix
Matrix::at
Matrix::block
Matrix::cols
Matrix::diagonal
Matrix::empty
Matrix::from_function
Matrix::from_rows
Matrix::identity
Matrix::rows
Matrix::rows_data
Matrix::transpose
Matrix::try_at
Matrix::with_entry
MatrixReadReport::MatrixReadReport
MatrixReadReport::failed
commutator
dot
matmul
matrix_add
matrix_negate
matrix_power
matrix_scale
matrix_sub
matvec
to_expression
trace
try_matrix
try_matrix_report
```

`linalg/solve.hpp`

```
Consistency::Consistency
DetResult::DetResult
InverseResult::InverseResult
LUFactors::LUFactors
LinalgOptions::LinalgOptions
LinearSolution::LinearSolution
LinearSolution::unique
LinearSystem::LinearSystem
MatrixStatus::MatrixStatus
RowReduceResult::RowReduceResult
ZeroKind
ZeroKind::ZeroKind
coefficient_arrays
consistency_name
default_zero_test
determinant
inverse
linear_solve
lu_factor
lu_solve
matrix_status_name
row_reduce
zero_kind_name
```

`numeric/integrate.hpp`

```
NIntegrateOptions::NIntegrateOptions
NIntegrationResult::NIntegrationResult
Numeric
nintegrate
nintegrate_black_box
nintegrate_contour
```

`numeric/ode.hpp`

```
Interpolant::Interpolant
OdeMethod::OdeMethod
OdeOptions::OdeOptions
OdeRange::OdeRange
OdeSolution::OdeSolution
OdeSystem::OdeSystem
interpolate
ode_method_name
ode_solve_numeric
```

`numeric/optimize.hpp`

```
OptimizationResult::OptimizationResult
OptimizationScope::OptimizationScope
find_maximum
find_minimum
n_maximize
n_minimize
optimization_scope_name
```

`numeric/roots.hpp`

```
FindRootResult::FindRootResult
RootsResult::RootsResult
StartPoint::StartPoint
find_root
find_root_bracketed
nroots
nroots_system
```

`numeric/sum.hpp`

```
NSumOptions::NSumOptions
NSumResult::NSumResult
SumMethod::SumMethod
nproduct
nsum
number
sum_method_name
```

`numeric/value.hpp`

```
Approximation::Approximation
Approximation::exact
Approximation::trustworthy
BoundKind::BoundKind
ComplexApproximation::ComplexApproximation
Goals::Goals
NumericLimits::NumericLimits
NumericOptions::NumericOptions
NumericStatus::NumericStatus
NumericWarning::NumericWarning
bound_kind_name
n_value
numeric_status_name
numeric_warning_name
trusted_value
```

`solver/numeric.hpp`

```
BoundedRootsOutcome::BoundedRootsOutcome
BoundedValue::BoundedValue
approximation_of
bounded_roots
bounded_roots_outcome
bracketed_root
definite_integral
to_approximation
```

`solver/ode_exact.hpp`

```
OdeClass::OdeClass
OdeInitialValue::OdeInitialValue
OdeSpec::OdeSpec
SpecialFunction::SpecialFunction
SymbolicIvResult::SymbolicIvResult
SymbolicOdeResult::SymbolicOdeResult
is_special_function
ode_class_name
ode_solve_exact
ode_solve_ivp
special_derivative
special_function
special_function_kind
special_function_name
```

`solver/solve.hpp`

```
ClosedFormPolicy::ClosedFormPolicy
ProjectionStatus::ProjectionStatus
ReductionResult::ReductionResult
ReductionResult::resolved
SolutionSet::SolutionSet
SolutionSet::empty
SolutionSet::is_generic
SolutionSet::proven_empty
SolutionSet::size
SolveDomain::SolveDomain
SolveMode::SolveMode
SolveOptions::SolveOptions
SolveProvenance::SolveProvenance
SolveStatus::SolveStatus
closed_form_policy_name
find_instance
find_instance_with_status
reduce_equations
solve
solve_domain_name
solve_status_name
solve_values
solve_values_with_status
```

_Total de símbolos públicos listados: 663._

---

## Apêndice E — Assinaturas reais extraídas dos headers

Generated historically by `tools/gen_api_surface.sh` (script removed with `tools/`; maintained by hand now): these lines came from the
headers, não da memória. Comentários foram removidos; tipos, aridades e ENUMERADORES são os
reais. Membros aparecem sob o comentário do tipo dono; nada privado é listado.

### `algebra/complex.hpp`

```cpp
SYMMATH_API Expression complex_expand(const Expression& expression)
SYMMATH_API Expression complex_expand(const Expression& expression, const Assumptions& assumptions)
SYMMATH_API Expression complex_conjugate(const Expression& value)
SYMMATH_API Expression complex_abs(const Expression& value)
```

### `algebra/expand.hpp`

```cpp
SYMMATH_API Expression expand(const Expression& expression)
SYMMATH_API Expression expand(const Expression& expression, const Assumptions& assumptions)
SYMMATH_API Expression expand_all(const Expression& expression)
SYMMATH_API Expression expand_all(const Expression& expression, const Assumptions& assumptions)
```

### `algebra/factor.hpp`

```cpp
SYMMATH_API Expression factor(const Expression& expression)
SYMMATH_API Expression factor(const Expression& expression, const Assumptions& assumptions)
SYMMATH_API Expression factor_terms(const Expression& expression, const Expression& variable)
struct FactorEntry

// --- FactorEntry ---
  Expression base
  long long exponent = 1
SYMMATH_API std::vector<FactorEntry> factor_list(const Expression& expression)
SYMMATH_API Expression factor_complete(const Expression& expression)
SYMMATH_API Expression factor_complete(const Expression& expression, const Assumptions& assumptions)
struct FactorTermsResult

// --- FactorTermsResult ---
  Expression content
  Expression primitive_part
SYMMATH_API FactorTermsResult factor_terms_list(const Expression& expression)
SYMMATH_API FrontierReport factor_report(const Expression& expression)
SYMMATH_API FrontierReport factor_report(const Expression& expression,
  const Assumptions& assumptions)
```

### `algebra/polynomial.hpp`

```cpp
SYMMATH_API Expression collect(const Expression& expression, const Expression& variable)
SYMMATH_API Expression collect(const Expression& expression,
  const std::vector<Expression>& variables)
SYMMATH_API FrontierReport collect_report(const Expression& expression, const Expression& variable)
SYMMATH_API FrontierReport collect_report(const Expression& expression,
  const std::vector<Expression>& variables)
SYMMATH_API Expression coefficient(const Expression& expression, const Expression& variable)
SYMMATH_API Expression coefficient(const Expression& expression, const Expression& variable, long long n)
SYMMATH_API std::vector<Expression> coefficient_list(const Expression& expression,
  const Expression& variable)
struct CoefficientRule

// --- CoefficientRule ---
  std::vector<long long> exponents
  Expression coefficient
SYMMATH_API std::vector<CoefficientRule> coefficient_rules(const Expression& expression)
SYMMATH_API std::vector<Expression> monomial_list(const Expression& expression)
SYMMATH_API std::vector<Expression> terms_list(const Expression& expression)
struct DegreeResult

// --- DegreeResult ---
  bool is_polynomial = false
  bool is_zero = false
  long long degree = -1
SYMMATH_API Expression exponent(const Expression& expression, const Expression& variable)
SYMMATH_API DegreeResult degree(const Expression& expression, const Expression& variable)
SYMMATH_API Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
  const Expression& variable)
SYMMATH_API Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
  const Expression& variable)
SYMMATH_API Expression polynomial_gcd(const Expression& a, const Expression& b)
SYMMATH_API Expression polynomial_resultant(const Expression& a, const Expression& b,
  const Expression& variable)
SYMMATH_API Expression polynomial_discriminant(const Expression& poly, const Expression& variable)
struct SquareFreePart

// --- SquareFreePart ---
  long long multiplicity = 0
  Expression factor
struct SquareFreeResult

// --- SquareFreeResult ---
  Expression content
  std::vector<SquareFreePart> parts
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API SquareFreeResult square_free_decomposition(const Expression& poly,
  const Expression& variable)
```

### `algebra/rational.hpp`

```cpp
SYMMATH_API Expression together(const Expression& expression)
SYMMATH_API Expression apart(const Expression& expression)
SYMMATH_API Expression apart(const Expression& expression, const Expression& variable)
SYMMATH_API Expression cancel(const Expression& expression)
struct DomainRestriction

// --- DomainRestriction ---
  Expression condition
struct GuardedExpression

// --- GuardedExpression ---
  Expression expression
  Assumptions conditions
SYMMATH_API GuardedExpression cancel_with_domain(const Expression& expression)
SYMMATH_API FrontierReport together_report(const Expression& expression)
SYMMATH_API FrontierReport apart_report(const Expression& expression)
SYMMATH_API FrontierReport apart_report(const Expression& expression, const Expression& variable)
SYMMATH_API FrontierReport cancel_report(const Expression& expression)
SYMMATH_API std::optional<GuardedExpression>
  rational_equivalent(const Expression& lhs, const Expression& rhs,
  const Assumptions& premises = Assumptions())
SYMMATH_API std::vector<DomainRestriction> domain_restrictions(const Expression& original)
```

### `algebra/simplify.hpp`

```cpp
enum class TransformationScope
Automatic, Extended
SYMMATH_API const char* transformation_scope_name(TransformationScope scope)
SYMMATH_API std::vector<ExprFunction> default_transformations(TransformationScope scope)
struct SimplifyOptions

// --- SimplifyOptions ---
  SYMMATH_API ComplexityFunction cost = node_count_cost()
  std::vector<ExprFunction> transformations
  ResourceLimits limits
  TransformationScope scope = TransformationScope::Automatic
SYMMATH_API Expression simplify(const Expression& expression)
SYMMATH_API Expression simplify(const Expression& expression, const Assumptions& assumptions)
SYMMATH_API Expression simplify(const Expression& expression, const Assumptions& assumptions,
  const SimplifyOptions& options)
SYMMATH_API Expression full_simplify(const Expression& expression)
SYMMATH_API Expression full_simplify(const Expression& expression, const Assumptions& assumptions)
SYMMATH_API Expression full_simplify(const Expression& expression, const Assumptions& assumptions,
  const SimplifyOptions& options)
SYMMATH_API std::vector<Expression> candidate_forms(const Expression& expression,
  const Assumptions& assumptions,
  const SimplifyOptions& options)
SYMMATH_API Expression best_candidate(const Expression& expression, const Assumptions& assumptions,
  const SimplifyOptions& options)
SYMMATH_API Expression refine(const Expression& expression, const Assumptions& assumptions)
SYMMATH_API GuardedExpression simplify(const GuardedExpression& guarded,
  const Assumptions& premises = Assumptions())
SYMMATH_API FrontierReport simplify_report(const Expression& expression,
  const Assumptions& assumptions = Assumptions(),
  const SimplifyOptions& options = SimplifyOptions())
SYMMATH_API FrontierReport full_simplify_report(const Expression& expression,
  const Assumptions& assumptions = Assumptions())
```

### `algebra/structural.hpp`

```cpp
SYMMATH_API Expression numerator(const Expression& expression)
SYMMATH_API Expression denominator(const Expression& expression)
SYMMATH_API Expression part(const Expression& expression, const Index& index)
SYMMATH_API Expression first(const Expression& expression)
SYMMATH_API Expression last(const Expression& expression)
SYMMATH_API Expression part_path(const Expression& expression, std::initializer_list<Index> indices)
SYMMATH_API long long length(const Expression& expression)
struct Replacement

// --- Replacement ---
  Expression from
  Expression to
SYMMATH_API Expression substitute(const Expression& expression,
  const std::initializer_list<Replacement>& replacements)
SYMMATH_API Expression substitute(const Expression& expression,
  const std::vector<Replacement>& replacements)
SYMMATH_API Expression substitute(const Expression& expression, const Expression& from,
  const Expression& to)
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
  const std::initializer_list<Replacement>& replacements)
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
  const std::vector<Replacement>& replacements)
SYMMATH_API GuardedExpression substitute(const GuardedExpression& guarded,
  const Expression& from, const Expression& to)
SYMMATH_API Expression evaluate_numeric(const Expression& expression)
SYMMATH_API Expression evaluate_numeric(const Expression& expression, const Assumptions& assumptions)
```

### `algebra/trigonometric.hpp`

```cpp
SYMMATH_API Expression trig_expand(const Expression& expression)
SYMMATH_API Expression trig_factor(const Expression& expression)
SYMMATH_API Expression trig_reduce(const Expression& expression)
SYMMATH_API Expression trig_to_exp(const Expression& expression)
SYMMATH_API Expression exp_to_trig(const Expression& expression)
SYMMATH_API Expression function_expand(const Expression& expression)
SYMMATH_API Expression power_expand(const Expression& expression, const Assumptions& assumptions)
SYMMATH_API Expression power_expand(const Expression& expression, bool allow_conditional = false)
```

### `calculus/differentiate.hpp`

```cpp
struct DiffVar

// --- DiffVar ---
  Expression variable
  Expression order
SYMMATH_API inline DiffVar diff_var(const Expression& variable, const Expression& order = Expression())
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable)
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable,
  const Assumptions& assumptions)
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable, long long order)
SYMMATH_API Expression differentiate(const Expression& expression, std::initializer_list<DiffVar> variables)
SYMMATH_API Expression differentiate(const Expression& expression, const Expression& variable,
  const RewriteTable& user_rules)
struct DerivativeVectorResult

// --- DerivativeVectorResult ---
  std::vector<Expression> derivatives
  std::optional<std::size_t> blocked_at
  FailureKind failure = FailureKind::None
  SYMMATH_API bool complete() const
SYMMATH_API DerivativeVectorResult derive_vector(const Expression& vector_expression,
  const Expression& variable)
SYMMATH_API Expression derivative_of(const Expression& function_term, const std::vector<long long>& orders)
SYMMATH_API bool is_derivative_operator(const Expression& expression)
SYMMATH_API std::vector<long long> derivative_orders(const Expression& expression)
SYMMATH_API bool try_derivative_orders(const Expression& expression,
  std::vector<long long>& orders, FailureKind& failure)
SYMMATH_API long long total_order(const Expression& operator_expression)
SYMMATH_API ExprFunction operator_form(const Expression& operator_expression)
SYMMATH_API Expression mixed_partial_of(const Expression& function_term,
  const std::vector<DiffVar>& entries)
SYMMATH_API bool try_mixed_partial(const Expression& operator_expression,
  std::vector<DiffVar>& entries, FailureKind& failure)
```

### `calculus/integrate.hpp`

```cpp
enum class ConstantPolicy
NamedConstant, IndexedConstants, None
SYMMATH_API const char* constant_policy_name(ConstantPolicy policy)
enum class AntiderivativeDomain
Complex, Real
SYMMATH_API const char* antiderivative_domain_name(AntiderivativeDomain domain)
enum class IntegrationStatus
Unresolved,
  Closed,
  Conditional,
  ConditionalUnchecked,
  PrincipalValueOnly,
  Divergent,
  ProvenNonElementary,
  Unevaluated
SYMMATH_API const char* integration_status_name(IntegrationStatus status)
struct IntegrateOptions

// --- IntegrateOptions ---
  ConditionPolicy conditions = ConditionPolicy::Automatic
  ConstantPolicy constants = ConstantPolicy::NamedConstant
  AntiderivativeDomain domain = AntiderivativeDomain::Complex
  bool principal_value = false
  Assumptions assumptions
  ResourceLimits limits
struct IteratedRange

// --- IteratedRange ---
  Expression variable
  Expression lower
  Expression upper
struct IntegrationResult

// --- IntegrationResult ---
  Expression value
  IntegrationStatus status = IntegrationStatus::Unresolved
  Assumptions conditions
  bool has_free_constant = false
  IdentifierGenerator next_generator
  FailureKind failure = FailureKind::None
  SYMMATH_API bool resolved() const
  SYMMATH_API bool needs_conditions() const
  SYMMATH_API bool unverified() const
SYMMATH_API IntegrationResult integrate(const Expression& expression, const Expression& variable,
  const IntegrateOptions& options = {})
SYMMATH_API IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range,
  const IntegrateOptions& options = {})
SYMMATH_API IntegrationResult integrate_iterated(const Expression& expression,
  const std::vector<IteratedRange>& ranges,
  const IntegrateOptions& options = {})
```

### `calculus/limit.hpp`

```cpp
enum class DirectionKind
TwoSided, FromAbove, FromBelow, Complex, Angle
SYMMATH_API const char* direction_kind_name(DirectionKind kind)
struct Direction

// --- Direction ---
  DirectionKind kind = DirectionKind::TwoSided
  Expression angle
struct LimitPoint

// --- LimitPoint ---
  Expression variable
  Expression target
  Direction direction
SYMMATH_API inline LimitPoint limit_point(const Expression& variable, const Expression& target,
  Direction direction = {})
enum class LimitStatus
Exists, DoesNotExist, Bounded, Unknown
SYMMATH_API const char* limit_status_name(LimitStatus status)
struct LimitResult

// --- LimitResult ---
  Expression value
  LimitStatus status = LimitStatus::Unknown
  Assumptions conditions
  FailureKind failure = FailureKind::None
  SYMMATH_API bool resolved() const
  SYMMATH_API bool needs_conditions() const
struct LimitOptions

// --- LimitOptions ---
  ConditionPolicy conditions = ConditionPolicy::Automatic
  ResourceLimits limits
SYMMATH_API LimitResult limit(const Expression& expression, const LimitPoint& point,
  const Assumptions& assumptions = {}, const LimitOptions& options = {})
SYMMATH_API LimitResult limit_nested(const Expression& expression,
  const std::vector<LimitPoint>& points,
  const Assumptions& assumptions = {}, const LimitOptions& options = {})
SYMMATH_API LimitResult limit_multivariate(const Expression& expression,
  const std::vector<LimitPoint>& points,
  const Assumptions& assumptions = {},
  const LimitOptions& options = {})
struct LimitVectorResult

// --- LimitVectorResult ---
  std::vector<LimitResult> components
  std::optional<std::size_t> blocked_at
  FailureKind failure = FailureKind::None
  SYMMATH_API bool complete() const
SYMMATH_API LimitVectorResult limit_vector(const Expression& vector_expression,
  const LimitPoint& point,
  const Assumptions& assumptions = {},
  const LimitOptions& options = {})
```

### `calculus/series.hpp`

```cpp
struct SeriesData

// --- SeriesData ---
  Expression expression
  Expression variable
  Expression expansion_point
  long long order = 0
  SYMMATH_API bool at_infinity() const
SYMMATH_API SeriesData series(const Expression& expression, const Expression& variable, long long order,
  const Expression& expansion_point = Expression())
SYMMATH_API SeriesData taylor(const Expression& expression, const Expression& variable, long long order)
SYMMATH_API Expression normal_series(const SeriesData& data)
SYMMATH_API Expression compose_series(const Expression& outer_series, const Expression& inner_series)
SYMMATH_API Expression truncate_to_order(const Expression& expression, const Expression& variable,
  long long order)
SYMMATH_API Expression big_o(const Expression& term, long long order)
SYMMATH_API bool has_residual_term(const Expression& expression)
SYMMATH_API SeriesData integrate_series(const SeriesData& data)
SYMMATH_API Expression series_coefficient(const SeriesData& data, long long k)
enum class SeriesSumStatus
ConvergedConditional, RefusedDivergent, RefusedOutOfFamily
struct SeriesSumOutcome

// --- SeriesSumOutcome ---
  Expression value
  SeriesSumStatus status = SeriesSumStatus::RefusedOutOfFamily
  FailureKind failure = FailureKind::NotSupported
  Assumptions conditions
SYMMATH_API SeriesSumOutcome series_sum(const Expression& term, const Expression& index,
  const Expression& lower = number(0),
  const Assumptions& hypotheses = {})
```

### `core/api.hpp`

```cpp
```

### `core/assumptions.hpp`

```cpp
enum class PredicateKind
Real, Integer, Positive, Nonzero, Greater, Less, Equal,
  Even, Odd, Periodic,
  Injective, Increasing, Decreasing
SYMMATH_API const char* predicate_kind_name(PredicateKind kind)
struct Assumption

// --- Assumption ---
  PredicateKind kind = PredicateKind::Real
  Expression subject
  Expression lhs
  Expression rhs

// --- Assumptions ---
  SYMMATH_API Assumptions() = default
  SYMMATH_API explicit Assumptions(std::vector<Assumption> items) : items_(std::move(items))
  SYMMATH_API Assumptions(std::initializer_list<Assumption> items) : items_(items)
  SYMMATH_API Assumptions with(const Assumption& item) const
  SYMMATH_API bool empty() const
  SYMMATH_API std::size_t size() const
  SYMMATH_API const std::vector<Assumption>& items() const
  SYMMATH_API bool has_real(const Expression& x) const
  SYMMATH_API bool has_integer(const Expression& n) const
  SYMMATH_API bool has_positive(const Expression& x) const
  SYMMATH_API bool has_nonzero(const Expression& x) const
  SYMMATH_API bool has_even(const Expression& f) const
  SYMMATH_API bool has_odd(const Expression& f) const
  SYMMATH_API bool has_injective(const Expression& f) const
  SYMMATH_API bool has_increasing(const Expression& f) const
  SYMMATH_API bool has_decreasing(const Expression& f) const
  SYMMATH_API bool has_equal(const Expression& lhs, const Expression& rhs) const
  SYMMATH_API bool implies_positive(const Expression& x) const
SYMMATH_API Assumptions conjunction(const Assumptions& a, const Assumptions& b)
SYMMATH_API Assumptions operator&&(const Assumptions& a, const Assumptions& b)
SYMMATH_API Assumption real(const Expression& x)
SYMMATH_API Assumption integer(const Expression& n)
SYMMATH_API Assumption positive(const Expression& x)
SYMMATH_API Assumption nonzero(const Expression& x)
SYMMATH_API Assumption even(const Expression& f)
SYMMATH_API Assumption odd(const Expression& f)
SYMMATH_API Assumption periodic(const Expression& f, const Expression& period)
SYMMATH_API Assumption injective(const Expression& f, const Expression& domain)
SYMMATH_API Assumption increasing_on(const Expression& f, const Expression& lo,
  const Expression& hi)
SYMMATH_API Assumption decreasing_on(const Expression& f, const Expression& lo,
  const Expression& hi)
SYMMATH_API Assumption greater(const Expression& lhs, const Expression& rhs)
SYMMATH_API Assumption less(const Expression& lhs, const Expression& rhs)
SYMMATH_API Assumption equal(const Expression& lhs, const Expression& rhs)
SYMMATH_API Assumptions assumptions(std::initializer_list<Assumption> items)
enum class ConditionPolicy
Automatic, Always, Never, RejectConditional
SYMMATH_API const char* condition_policy_name(ConditionPolicy policy)
```

### `core/attributes.hpp`

```cpp
enum class Attribute
HoldAll,
  HoldFirst,
  HoldRest,
  SequenceHold,
  Protected,
  Orderless,
  Flat,
  OneIdentity,
  NumericFunction,
  Listable
SYMMATH_API const char* attribute_name(Attribute attribute)

// --- SymbolAttributes ---
  SYMMATH_API SymbolAttributes() = default
  SYMMATH_API explicit SymbolAttributes(std::vector<Attribute> attributes)
  : attributes_(std::move(attributes))
  SYMMATH_API SymbolAttributes(std::initializer_list<Attribute> attributes) : attributes_(attributes)
  SYMMATH_API bool has(Attribute attribute) const
  SYMMATH_API SymbolAttributes with(Attribute attribute) const
  SYMMATH_API SymbolAttributes without(Attribute attribute) const
  SYMMATH_API const std::vector<Attribute>& attributes() const
  SYMMATH_API bool empty() const
  SYMMATH_API std::size_t size() const
SYMMATH_API SymbolAttributes attributes(std::initializer_list<Attribute> list)
```

### `core/complexity.hpp`

```cpp
SYMMATH_API using ComplexityFunction = std::function<long long(const Expression&)>
SYMMATH_API ComplexityFunction node_count_cost()
SYMMATH_API ComplexityFunction leaf_count_cost()
SYMMATH_API ComplexityFunction with_penalty(ComplexityFunction base,
  std::function<long long(const Expression&)> penalty)
SYMMATH_API long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression)
SYMMATH_API std::size_t estimate_footprint(const Expression& expression)
```

### `core/constants.hpp`

```cpp
SYMMATH_API inline Expression pi()
SYMMATH_API inline Expression euler()
SYMMATH_API inline Expression imaginary_unit()
SYMMATH_API bool is_constant_named(const Expression& expression, std::string_view name)
```

### `core/equivalence.hpp`

```cpp
struct EquivalenceQuery

// --- EquivalenceQuery ---
  Assumptions assumptions
  std::size_t max_nodes = 4096
SYMMATH_API bool equivalent(const Expression& left, const Expression& right)
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
  const Assumptions& assumptions)
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
  const EquivalenceQuery& query)
enum class OrderResult
Less, Equal, Greater, NotComparable
SYMMATH_API const char* order_result_name(OrderResult result)
SYMMATH_API OrderResult compare_values(const Expression& left, const Expression& right)
SYMMATH_API int structural_order(const Expression& left, const Expression& right)
SYMMATH_API bool structural_less(const Expression& left, const Expression& right)
```

### `core/expression.hpp`

```cpp
enum class NodeType
Rational,
  Symbol,
  Constant,
  Add,
  Mul,
  Pow,
  Fn,
  Lambda,
  Apply,
  Hold,
  List,
  Derivative,
  Extended,
  Piecewise,
  Inactive,
  RootOf,
  Complex,
  Numeric
enum class ExtendedKind
PosInfinity, NegInfinity, ComplexInfinity, Indeterminate
SYMMATH_API const char* extended_kind_name(ExtendedKind kind)
SYMMATH_API const char* node_type_name(NodeType type)
enum class FnKind
None,
  Sin, Cos, Tan,
  ArcSin, ArcCos, ArcTan,
  Sinh, Cosh, Tanh,
  Exp, Log, Gamma, Abs,
  Erf, Floor, Sign,
  EvEqual, EvNotEqual, EvLess, EvGreater, EvAnd, EvOr, EvNot,
  BigO
SYMMATH_API FnKind fn_kind_of(std::string_view name)
SYMMATH_API std::string_view fn_kind_name(FnKind kind)
SYMMATH_API std::vector<std::string_view> catalog_fn_names()
struct Node
using NodePtr = std::shared_ptr<const Node>
struct Node

// --- Node ---
  NodeType type = NodeType::Rational
  Rational rational
  Identifier symbol_id
  FnKind fn = FnKind::None
  Identifier fn_identity
  ExtendedKind extended = ExtendedKind::Indeterminate
  double numeric_payload = 0.0
  std::vector<NodePtr> args
  SYMMATH_API ~Node()

// --- Expression ---
  SYMMATH_API Expression() = default
  SYMMATH_API explicit Expression(NodePtr node) : node_(std::move(node))
  SYMMATH_API bool is_null() const
  SYMMATH_API explicit operator bool() const
  SYMMATH_API NodeType type() const
  SYMMATH_API Rational rational_value() const
  SYMMATH_API double numeric_payload() const
  SYMMATH_API Identifier symbol_identity() const
  SYMMATH_API FnKind fn_kind() const
  SYMMATH_API std::optional<Rational> try_rational() const
  SYMMATH_API std::optional<Identifier> try_symbol_identity() const
  SYMMATH_API std::optional<FnKind> try_fn_kind() const
  SYMMATH_API std::vector<Expression> args() const
  SYMMATH_API bool operator==(const Expression& other) const
  SYMMATH_API bool operator!=(const Expression& other) const
  SYMMATH_API const NodePtr& node() const
SYMMATH_API Expression symbol(std::string_view name)
SYMMATH_API Expression symbol(const Identifier& id)
SYMMATH_API Expression constant(std::string_view name)
SYMMATH_API Expression complex_number(const Expression& real_part, const Expression& imaginary_part)
SYMMATH_API Expression approximate(Numeric value)
SYMMATH_API bool is_approximate(const Expression& value)
SYMMATH_API Numeric numeric_value_of(const Expression& value)
SYMMATH_API Expression complex_real_part(const Expression& value)
SYMMATH_API Expression complex_imaginary_part(const Expression& value)
SYMMATH_API bool is_complex_number(const Expression& value)
SYMMATH_API Expression number(long long value)
SYMMATH_API Expression rational(long long numerator, long long denominator)
SYMMATH_API Expression number(const Integer& value)
SYMMATH_API Expression rational(const Integer& numerator, const Integer& denominator)
SYMMATH_API Expression make_add(const std::vector<Expression>& terms)
SYMMATH_API Expression make_mul(const std::vector<Expression>& factors)
SYMMATH_API Expression make_pow(const Expression& base, const Expression& exponent)
SYMMATH_API Expression make_fn(FnKind kind, const std::vector<Expression>& args)
SYMMATH_API Expression lambda(const std::vector<Identifier>& parameters, const Expression& body)
SYMMATH_API Expression apply_function(const Expression& function_term,
  const std::vector<Expression>& arguments)
enum class HoldKind
None, All, First, Rest
SYMMATH_API const char* hold_kind_name(HoldKind kind)
SYMMATH_API Expression hold(HoldKind kind, const std::vector<Expression>& arguments)
SYMMATH_API HoldKind hold_kind_of(const Expression& expression)
SYMMATH_API bool is_held(const Expression& expression)
SYMMATH_API Expression list(std::initializer_list<Expression> elements)
SYMMATH_API Expression list(const std::vector<Expression>& elements)
SYMMATH_API bool is_list(const Expression& expression)
SYMMATH_API Expression rebuild(NodeType head, const std::vector<Expression>& arguments)
SYMMATH_API Expression positive_infinity()
SYMMATH_API Expression negative_infinity()
SYMMATH_API Expression complex_infinity()
SYMMATH_API Expression indeterminate()
SYMMATH_API bool is_extended(const Expression& expression)
SYMMATH_API ExtendedKind extended_kind_of(const Expression& expression)
SYMMATH_API Expression custom_function(Identifier name, const std::vector<Expression>& arguments)
SYMMATH_API bool is_custom_function(const Expression& expression)
SYMMATH_API Identifier custom_function_name(const Expression& expression)
SYMMATH_API Expression abstract_function(const Identifier& name)
SYMMATH_API Expression inactive(const Expression& expression)
SYMMATH_API bool is_inactive(const Expression& expression)
SYMMATH_API Expression cond_equal(const Expression& left, const Expression& right)
SYMMATH_API Expression cond_not_equal(const Expression& left, const Expression& right)
SYMMATH_API Expression cond_less(const Expression& left, const Expression& right)
SYMMATH_API Expression cond_greater(const Expression& left, const Expression& right)
SYMMATH_API Expression cond_and(std::initializer_list<Expression> operands)
SYMMATH_API Expression cond_or(std::initializer_list<Expression> operands)
SYMMATH_API Expression cond_not(const Expression& operand)
SYMMATH_API bool is_conditional(const Expression& expression)
SYMMATH_API Expression root_of(const Expression& polynomial, long long index)
SYMMATH_API bool is_root_object(const Expression& expression)
SYMMATH_API Expression piecewise(const std::vector<Expression>& condition_value_pairs,
  const Expression& otherwise = Expression())
SYMMATH_API bool is_piecewise(const Expression& expression)
SYMMATH_API Expression derivative_term(const Expression& function_term,
  const std::vector<long long>& orders)
SYMMATH_API bool is_derivative(const Expression& expression)
SYMMATH_API Expression apply_to_args(const Expression& function_term, const Expression& target)
SYMMATH_API NodeType expression_head(const Expression& expression)
SYMMATH_API Expression add(std::initializer_list<Expression> terms)
SYMMATH_API Expression mul(std::initializer_list<Expression> factors)
SYMMATH_API Expression operator+(Expression a)
SYMMATH_API Expression operator-(Expression a)
SYMMATH_API Expression operator+(const Expression& a, const Expression& b)
SYMMATH_API Expression operator-(const Expression& a, const Expression& b)
SYMMATH_API Expression operator*(const Expression& a, const Expression& b)
SYMMATH_API Expression operator/(const Expression& a, const Expression& b)
SYMMATH_API Expression operator^(const Expression& a, const Expression& b)
SYMMATH_API Expression pow(const Expression& base, const Expression& exponent)
SYMMATH_API Expression pow(const Expression& base, long long exponent)
SYMMATH_API inline Expression operator+(long long a, const Expression& b)
SYMMATH_API inline Expression operator-(long long a, const Expression& b)
SYMMATH_API inline Expression operator*(long long a, const Expression& b)
SYMMATH_API inline Expression operator/(long long a, const Expression& b)
SYMMATH_API inline Expression operator+(const Expression& a, long long b)
SYMMATH_API inline Expression operator-(const Expression& a, long long b)
SYMMATH_API inline Expression operator*(const Expression& a, long long b)
SYMMATH_API inline Expression operator/(const Expression& a, long long b)
SYMMATH_API Expression sin(const Expression& x)
SYMMATH_API Expression cos(const Expression& x)
SYMMATH_API Expression tan(const Expression& x)
SYMMATH_API Expression exp(const Expression& x)
SYMMATH_API Expression log(const Expression& x)
SYMMATH_API Expression gamma(const Expression& x)
SYMMATH_API Expression abs(const Expression& x)
SYMMATH_API Expression sqrt(const Expression& x)
SYMMATH_API Expression sinh(const Expression& x)
SYMMATH_API Expression cosh(const Expression& x)
SYMMATH_API Expression tanh(const Expression& x)
SYMMATH_API Expression arcsin(const Expression& x)
SYMMATH_API Expression arccos(const Expression& x)
SYMMATH_API Expression arctan(const Expression& x)
SYMMATH_API Expression sec(const Expression& x)
SYMMATH_API Expression csc(const Expression& x)
SYMMATH_API Expression sech(const Expression& x)
SYMMATH_API Expression csch(const Expression& x)
SYMMATH_API bool expr_equal(const Expression& a, const Expression& b)
SYMMATH_API std::size_t count_nodes(const Expression& e)
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Expression& e)
```

### `core/failure.hpp`

```cpp
enum class FailureKind
None,
  NotSupported,
  InvalidArgument,
  ResourceLimit
SYMMATH_API const char* failure_kind_name(FailureKind kind)
SYMMATH_API bool is_failure(FailureKind kind)
struct FrontierReport

// --- FrontierReport ---
  Expression expression
  FailureKind failure = FailureKind::None
  const char* reason = nullptr
  SYMMATH_API bool failed() const
```

### `core/format.hpp`

```cpp
SYMMATH_API std::string format(const Expression& expression)
SYMMATH_API std::string format(const Assumption& assumption)
SYMMATH_API std::string format(const Assumptions& assumptions)
SYMMATH_API std::size_t format_into(const Expression& expression, char* buffer, std::size_t capacity)
SYMMATH_API std::size_t format_into(const Assumptions& assumptions, char* buffer, std::size_t capacity)
SYMMATH_API std::string join(const std::initializer_list<Expression>& expressions,
  const std::string& separator = "\n")
#ifdef SYMMATH_NO_IO
  #else
  SYMMATH_API std::ostream& operator<<(std::ostream& os, const Expression& expression)
```

### `core/head.hpp`

```cpp
enum class HeadKind
Structural, Symbolic, Functional

// --- Head ---
  SYMMATH_API Head() = default
  SYMMATH_API static Head structural(NodeType type)
  SYMMATH_API static Head symbolic(Identifier symbol)
  SYMMATH_API static Head functional(Expression term)
  SYMMATH_API HeadKind kind() const
  SYMMATH_API NodeType structural_type() const
  SYMMATH_API Identifier symbolic_name() const
  SYMMATH_API Expression functional_term() const
  SYMMATH_API bool operator==(const Head& other) const
  SYMMATH_API bool operator!=(const Head& other) const
SYMMATH_API Head head(const Expression& expression)
SYMMATH_API std::string_view head_kind_name(HeadKind kind)
```

### `core/identifier.hpp`

```cpp
enum class Origin
User, Generated

// --- Identifier ---
  static constexpr std::uint16_t max_length = 31
  SYMMATH_API Identifier() = default
  SYMMATH_API Identifier(std::string_view text, Origin origin = Origin::User)
  SYMMATH_API bool empty() const
  SYMMATH_API Origin origin() const
  SYMMATH_API bool generated() const
  SYMMATH_API std::uint16_t length() const
  SYMMATH_API std::string_view text() const
  SYMMATH_API const char* data() const
  SYMMATH_API friend bool operator==(const Identifier& a, const Identifier& b)
  SYMMATH_API friend bool operator!=(const Identifier& a, const Identifier& b)
  SYMMATH_API friend bool operator<(const Identifier& a, const Identifier& b)
SYMMATH_API std::string_view identifier_text(const Identifier& id)
template <>
  struct hash<symmath::Identifier>

// --- hash ---
  SYMMATH_API std::size_t operator()(const symmath::Identifier& id) const noexcept
```

### `core/identifier_generator.hpp`

```cpp

// --- IdentifierGenerator ---
  SYMMATH_API IdentifierGenerator() = default
  SYMMATH_API explicit IdentifierGenerator(Identifier base, unsigned long long counter = 0)
  SYMMATH_API const Identifier& base() const
  SYMMATH_API unsigned long long counter() const
  SYMMATH_API Identifier generate() const
  SYMMATH_API IdentifierGenerator advance() const
```

### `core/index.hpp`

```cpp
enum class IndexKind
Position, FromEnd, All, Span
SYMMATH_API const char* index_kind_name(IndexKind kind)
struct Index

// --- Index ---
  IndexKind kind = IndexKind::Position
  long long start = 0
  long long stop = 0
SYMMATH_API inline Index position(long long n)
SYMMATH_API inline Index from_end(long long n)
SYMMATH_API inline Index all()
SYMMATH_API inline Index span(long long from, long long to)
SYMMATH_API bool index_equal(const Index& left, const Index& right)
```

### `core/integer.hpp`

```cpp
struct IntegerDivision

// --- Integer ---
  SYMMATH_API Integer() = default
  SYMMATH_API explicit Integer(long long value)
  SYMMATH_API explicit Integer(long long magnitude, bool negative)
  SYMMATH_API static Integer from_decimal(std::string_view digits)
  SYMMATH_API bool is_zero() const
  SYMMATH_API bool is_negative() const
  SYMMATH_API int sign() const
  SYMMATH_API std::size_t limbs() const
  SYMMATH_API int bit_length() const
  SYMMATH_API bool fits_long_long() const
  SYMMATH_API long long to_long_long() const
  SYMMATH_API Integer operator-() const
  SYMMATH_API Integer operator+(const Integer& other) const
  SYMMATH_API Integer operator-(const Integer& other) const
  SYMMATH_API Integer operator*(const Integer& other) const
  SYMMATH_API IntegerDivision divmod(const Integer& divisor) const
  SYMMATH_API Integer operator/(const Integer& divisor) const
  SYMMATH_API Integer operator%(const Integer& divisor) const
  SYMMATH_API Integer abs() const
  SYMMATH_API Integer pow(unsigned exponent) const
  SYMMATH_API friend Integer gcd(Integer a, Integer b)
  SYMMATH_API std::string to_decimal() const
  SYMMATH_API friend bool operator==(const Integer& a, const Integer& b)
  SYMMATH_API friend bool operator!=(const Integer& a, const Integer& b)
  SYMMATH_API friend bool operator<(const Integer& a, const Integer& b)
  SYMMATH_API friend bool operator<=(const Integer& a, const Integer& b)
  SYMMATH_API friend bool operator>(const Integer& a, const Integer& b)
  SYMMATH_API friend bool operator>=(const Integer& a, const Integer& b)
#ifdef SYMMATH_NO_IO
  #else
  SYMMATH_API std::ostream& operator<<(std::ostream& os, const Integer& value)
#endif
  SYMMATH_API std::size_t hash_integer(const Integer& value) noexcept
struct IntegerDivision

// --- IntegerDivision ---
  Integer quotient
  Integer remainder
template <>
  struct hash<symmath::Integer>

// --- hash ---
  SYMMATH_API std::size_t operator()(const symmath::Integer& value) const noexcept
```

### `core/node_invariants.hpp`

```cpp
SYMMATH_API bool node_invariants_hold(const Expression& expression)
SYMMATH_API const char* invariant_violation(const Expression& expression)
```

### `core/numeric_value.hpp`

```cpp

// --- Numeric ---
  SYMMATH_API Numeric() = default
  SYMMATH_API explicit Numeric(double value) : value_(value)
  SYMMATH_API double value() const
  SYMMATH_API bool is_zero() const
  SYMMATH_API bool is_finite() const
  SYMMATH_API bool approximately_equal(Numeric other, double tolerance = 1e-12) const
  SYMMATH_API int compare(Numeric other, double tolerance = 1e-12) const
  SYMMATH_API Numeric operator+(Numeric other) const
  SYMMATH_API Numeric operator-(Numeric other) const
  SYMMATH_API Numeric operator*(Numeric other) const
  SYMMATH_API Numeric operator/(Numeric other) const
  SYMMATH_API std::string to_string(unsigned decimals = 6) const
inline constexpr double kDefaultTolerance = 1e-12
inline constexpr double kDisplayDecimals = 6
```

### `core/rational_value.hpp`

```cpp

// --- Rational ---
  SYMMATH_API Rational() = default
  SYMMATH_API Rational(const Integer& numerator)
  SYMMATH_API Rational(const Integer& numerator, const Integer& denominator)
  SYMMATH_API explicit Rational(long long value)
  SYMMATH_API explicit Rational(long long numerator, long long denominator)
  SYMMATH_API const Integer& numerator() const
  SYMMATH_API const Integer& denominator() const
  SYMMATH_API bool is_zero() const
  SYMMATH_API bool is_one() const
  SYMMATH_API bool is_negative() const
  SYMMATH_API bool is_integer() const
  SYMMATH_API int sign() const
  SYMMATH_API friend bool operator==(const Rational& a, const Rational& b)
  SYMMATH_API friend bool operator!=(const Rational& a, const Rational& b)
  SYMMATH_API friend bool operator<=(const Rational& a, const Rational& b)
  SYMMATH_API friend bool operator>(const Rational& a, const Rational& b)
  SYMMATH_API friend bool operator>=(const Rational& a, const Rational& b)
  SYMMATH_API friend bool operator<(const Rational& a, const Rational& b)
SYMMATH_API Integer igcd(const Integer& a, const Integer& b)
#ifdef SYMMATH_NO_IO
  #else
  SYMMATH_API std::ostream& operator<<(std::ostream& os, const Rational& value)
template <>
  struct hash<symmath::Rational>

// --- hash ---
  SYMMATH_API std::size_t operator()(const symmath::Rational& value) const noexcept
```

### `core/symbol.hpp`

```cpp
SYMMATH_API bool is_symbol(const Expression& expression)
SYMMATH_API bool is_constant(const Expression& expression)
SYMMATH_API bool is_rational(const Expression& expression)
SYMMATH_API bool is_operator(const Expression& expression)
SYMMATH_API Identifier symbol_of(const Expression& expression)
```

### `core/trap.hpp`

```cpp
SYMMATH_API [[noreturn]] void reject(const char* context)
SYMMATH_API [[noreturn]] void reject(std::string_view context)
SYMMATH_API [[noreturn]] void reject_overflow(const char* context)
```

### `engine/composition.hpp`

```cpp
SYMMATH_API using ExprFunction = std::function<Expression(const Expression&)>
SYMMATH_API using ExpressionPredicate = std::function<bool(const Expression&)>
SYMMATH_API using ExprBinary = std::function<Expression(const Expression&, const Expression&)>
SYMMATH_API using ExprMultiFunction = std::function<Expression(const std::vector<Expression>&)>
SYMMATH_API ExprFunction apply_term(const Expression& function_term)
SYMMATH_API Expression map_terms(const Expression& expression, ExprFunction function)
SYMMATH_API Expression map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels)
SYMMATH_API Expression compose(const Expression& expression,
  const std::initializer_list<ExprFunction>& steps)
SYMMATH_API ExprFunction compose_functions(ExprFunction outer, ExprFunction inner)
SYMMATH_API Expression nest(const Expression& expression, long long times, ExprFunction function)
SYMMATH_API std::vector<Expression> nest_list(const Expression& expression, long long times,
  ExprFunction function)
SYMMATH_API Expression nest_while(const Expression& expression, ExpressionPredicate keep_going,
  ExprFunction function)
SYMMATH_API Expression fold_left(const Expression& initial, const std::vector<Expression>& elements,
  ExprBinary operation)
SYMMATH_API Expression fixed_point(const Expression& expression, ExprFunction function)
SYMMATH_API std::vector<Expression> select_subexpressions(const Expression& expression,
  ExpressionPredicate predicate)
SYMMATH_API Expression map_thread(ExprMultiFunction function,
  const std::initializer_list<Expression>& operand_lists)
struct CompositionOutcome

// --- CompositionOutcome ---
  Expression expression
  bool converged = false
  long long steps_used = 0
  FailureKind failure = FailureKind::None
  const char* reason = nullptr
  SYMMATH_API bool failed() const
SYMMATH_API CompositionOutcome fixed_point_with_status(const Expression& expression,
  ExprFunction function)
SYMMATH_API CompositionOutcome nest_while_with_status(const Expression& expression,
  ExpressionPredicate keep_going,
  ExprFunction function)
SYMMATH_API bool try_map_thread(ExprMultiFunction function,
  const std::initializer_list<Expression>& operand_lists,
  std::vector<Expression>& results, FrontierReport& report)
SYMMATH_API bool try_select_subexpressions(const Expression& expression,
  ExpressionPredicate predicate,
  std::vector<Expression>& matches, FrontierReport& report)
SYMMATH_API CompositionOutcome compose_with_status(const Expression& expression,
  const std::initializer_list<ExprFunction>& steps)
SYMMATH_API CompositionOutcome nest_list_with_status(const Expression& expression, long long times,
  ExprFunction function, std::vector<Expression>& history)
SYMMATH_API CompositionOutcome apply_term_with_status(const Expression& function_term,
  const Expression& argument)
SYMMATH_API CompositionOutcome fold_left_with_status(const Expression& initial,
  const std::vector<Expression>& elements, ExprBinary operation)
```

### `engine/definitions.hpp`

```cpp
enum class EvaluationStrategy
Sequential, LeftmostOutermost, LeftmostInnermost
SYMMATH_API const char* evaluation_strategy_name(EvaluationStrategy strategy)
SYMMATH_API RewriteRule rule_immediate(RuleId id, Pattern left, const Expression& replacement)
SYMMATH_API RewriteRule rule_delayed(RuleId id, Pattern left,
  std::function<Expression(const MatchResult&)> builder)

// --- RewriteTable ---
  SYMMATH_API RewriteTable() = default
  SYMMATH_API RewriteTable with_rule(const Identifier& subject, RewriteRule rule) const
  SYMMATH_API std::vector<RewriteRule> rules_for(const Identifier& subject) const
  SYMMATH_API bool empty() const
  SYMMATH_API std::size_t size() const
SYMMATH_API RewriteTable definition_table(std::initializer_list<std::pair<const Identifier&, RewriteRule>> initial)
struct RewriteOptions

// --- RewriteOptions ---
  EvaluationStrategy strategy = EvaluationStrategy::Sequential
  long long max_iterations = 32
  std::size_t max_nodes = 1024
  bool stop_on_first_match = false
struct RewriteOutcome

// --- RewriteOutcome ---
  Expression expression
  std::vector<RuleId> applied
  long long iterations = 0
  bool stabilized = false
  FailureKind failure = FailureKind::None
  SYMMATH_API bool failed() const
SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table)
SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table,
  const RewriteOptions& options)
SYMMATH_API RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table,
  const RewriteOptions& options, LevelSpec levels)
```

### `engine/limits.hpp`

```cpp
struct ResourceLimits

// --- ResourceLimits ---
  long long recursion_depth = 256
  long long iterations = 32
  std::size_t max_nodes = 1024
  std::size_t memory_budget_bytes = 0
  SYMMATH_API bool exceeds(std::size_t nodes) const
  SYMMATH_API bool exceeds_memory(std::size_t estimated_bytes) const
enum class LimitExceeded
None, RecursionDepth, Iterations, NodeBudget, MemoryBudget
SYMMATH_API const char* limit_exceeded_name(LimitExceeded reason)
SYMMATH_API ResourceLimits default_limits()
```

### `engine/patterns.hpp`

```cpp
enum class PatternKind
Any, OfType, Variable, Conditional, Alternative, OptionalPart, SequenceAny, Satisfying
SYMMATH_API const char* pattern_kind_name(PatternKind kind)
struct Pattern
using PatternPtr = std::shared_ptr<const Pattern>
SYMMATH_API using PatternTest = std::function<bool(const Expression&)>
struct NamedPredicate

// --- NamedPredicate ---
  Identifier id
  PatternTest test
struct Pattern

// --- Pattern ---
  PatternKind kind = PatternKind::Any
  NodeType target = NodeType::Rational
  Identifier name
  std::vector<Pattern> parts
  PatternTest test
  Identifier predicate_id
  Expression fallback
SYMMATH_API Pattern any()
SYMMATH_API Pattern of_type(NodeType target)
SYMMATH_API Pattern variable(Identifier name)
SYMMATH_API Pattern conditional(Pattern inner, const NamedPredicate& predicate)
SYMMATH_API Pattern alternative(std::initializer_list<Pattern> branches)
SYMMATH_API Pattern optional(Pattern inner, Expression fallback)
SYMMATH_API Pattern sequence_any()
SYMMATH_API Pattern satisfying(const NamedPredicate& predicate)
SYMMATH_API bool pattern_equal(const Pattern& left, const Pattern& right)
enum class PatternEquality
Equal, Different, Indeterminate
SYMMATH_API const char* pattern_equality_name(PatternEquality equality)
SYMMATH_API PatternEquality pattern_equality(const Pattern& left, const Pattern& right)

// --- MatchResult ---
  SYMMATH_API MatchResult() = default
  SYMMATH_API static MatchResult unmatched()
  SYMMATH_API static MatchResult made_from(std::vector<std::pair<Identifier, Expression>> bindings)
  SYMMATH_API bool matched() const
  SYMMATH_API bool has(const Identifier& name) const
  SYMMATH_API Expression bound(const Identifier& name) const
  SYMMATH_API const std::vector<std::pair<Identifier, Expression>>& bindings() const
SYMMATH_API std::string format(const MatchResult& result)
SYMMATH_API bool match(const Expression& expression, const Pattern& pattern)
SYMMATH_API MatchResult match_with_bindings(const Expression& expression, const Pattern& pattern)
SYMMATH_API bool match_q(const Expression& expression, const Pattern& pattern)
struct RewriteRule

// --- RewriteRule ---
  RuleId id = 0
  Pattern left
  SYMMATH_API std::function<Expression(const MatchResult&)> right
  bool delayed = false
SYMMATH_API Expression replace_all(const Expression& expression,
  const std::initializer_list<RewriteRule>& rules)
SYMMATH_API Expression replace_part(const Expression& expression, long long index,
  const Expression& replacement)
SYMMATH_API Expression replace_part(const Expression& expression, const Index& index,
  const Expression& replacement)
SYMMATH_API Expression apply_at_levels(const Expression& function_term, const Expression& expression,
  LevelSpec levels)
SYMMATH_API Expression replace_at_levels(const Expression& expression,
  const std::initializer_list<RewriteRule>& rules,
  LevelSpec levels)
```

### `engine/rules.hpp`

```cpp
using RuleId = unsigned
struct TransformContext

// --- TransformContext ---
  Assumptions assumptions
  long long iteration = 0
  std::size_t nodes = 0
struct RuleResult

// --- RuleResult ---
  bool applied = false
  Expression expression
  SYMMATH_API static RuleResult not_applicable()
  SYMMATH_API static RuleResult produced(Expression value)
SYMMATH_API using RuleFunction = std::function<RuleResult(const Expression&, const TransformContext&)>
struct Rule

// --- Rule ---
  RuleId id = 0
  RuleFunction apply

// --- RuleSet ---
  SYMMATH_API RuleSet() = default
  SYMMATH_API explicit RuleSet(std::vector<Rule> rules) : rules_(std::move(rules))
  SYMMATH_API RuleSet with_rule(Rule rule) const
  SYMMATH_API const std::vector<Rule>& rules() const
  SYMMATH_API std::size_t size() const
  SYMMATH_API bool empty() const
SYMMATH_API RuleSet algebraic_rules()
SYMMATH_API RuleSet polynomial_rules()
SYMMATH_API RuleSet rational_rules()
SYMMATH_API RuleSet trigonometric_rules()
SYMMATH_API RuleSet complex_rules()
SYMMATH_API RuleSet special_function_rules()
SYMMATH_API RuleSet union_of(const RuleSet& left, const RuleSet& right)
SYMMATH_API RuleSet operator|(const RuleSet& left, const RuleSet& right)
SYMMATH_API RuleSet transformation_rules(std::initializer_list<RuleSet> sets)
struct TransformOptions

// --- TransformOptions ---
  long long max_iterations = 32
  std::size_t max_nodes = 1024
  bool cycle_detection = true
enum class StopReason
FixedPoint,
  MaxIterations,
  NodeLimit,
  RecursionLimit,
  CycleDetected,
  TimeBudget,
  NoRules
SYMMATH_API const char* stop_reason_name(StopReason reason)
struct TransformResult

// --- TransformResult ---
  Expression expression
  long long iterations = 0
  std::size_t nodes = 0
  StopReason stop_reason = StopReason::NoRules
  FailureKind failure = FailureKind::None
  std::vector<RuleId> applied
  SYMMATH_API bool converged() const
  SYMMATH_API bool failed() const
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules)
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules,
  const TransformOptions& options)
SYMMATH_API TransformResult transform(const Expression& expression, const RuleSet& rules,
  const TransformOptions& options, const Assumptions& assumptions)
```

### `engine/status.hpp`

```cpp
enum class Operation
Expand,
  ExpandAll,
  Factor,
  FactorTerms,
  FactorList,
  FactorComplete,
  FactorTermsList,
  Simplify,
  Refine,
  CandidateForms,
  BestCandidate,
  FullSimplify,
  Together,
  Apart,
  Cancel,
  DomainRestrictions,
  Collect,
  Coefficient,
  CoefficientList,
  CoefficientRules,
  MonomialList,
  TermsList,
  Exponent,
  Degree,
  PolynomialQuotient,
  PolynomialRemainder,
  PolynomialGcd,
  Numerator,
  Denominator,
  Part,
  First,
  Last,
  PartPath,
  Length,
  Substitute,
  TrigExpand,
  TrigFactor,
  TrigReduce,
  TrigToExp,
  ExpToTrig,
  FunctionExpand,
  ComplexExpand,
  PowerExpand,
  MatchQ,
  ReplaceAll,
  ReplacePart,
  ReplaceAtLevels,
  HeadOf,
  Hold,
  IsHeld,
  MapAtLevels,
  MapThread,
  ApplyToArgs,
  ApplyAtLevels,
  RebuildNode,
  Nest,
  NestList,
  NestWhile,
  FoldLeft,
  CollectSubexpressions,
  MapTerms,
  ComposeFunctions,
  DerivativeOperator,
  IsDerivative,
  DerivativeOrders,
  TotalOrder,
  OperatorForm,
  ExtendedValue,
  CustomFunction,
  InactiveTerm,
  PiecewiseTerm,
  DifferentiateMixed,
  LimitNested,
  LimitMultivariate,
  IntegrateIterated,
  Solve,
  SolveValues,
  ReduceEquations,
  FindInstance,
  NRoots,
  RootOf,
  NIntegrate,
  Differentiate,
  IntegrateWithOptions,
  IntegrateOverRegion,
  Integrate,
  DefiniteIntegral,
  Limit,
  TaylorSeries,
  NormalSeries,
  ComposeSeries,
  HasResidualTerm,
  SeriesExpansion,
  EvaluateNumeric,
  Transform
SYMMATH_API const char* symmath_version()
SYMMATH_API bool is_debug_stub_build()
SYMMATH_API std::vector<Operation> declared_operations()
SYMMATH_API const char* operation_name(Operation operation)
SYMMATH_API bool operation_is_stub(Operation operation)
```

### `engine/traversal.hpp`

```cpp
struct LevelSpec

// --- LevelSpec ---
  long long depth = -1
  bool include_self = false
SYMMATH_API inline LevelSpec every_level()
SYMMATH_API inline LevelSpec including_root()
SYMMATH_API inline LevelSpec at_depth(long long depth)
SYMMATH_API inline LevelSpec first_level()
SYMMATH_API bool level_spec_equal(const LevelSpec& left, const LevelSpec& right)
```

### `linalg/eigen.hpp`

```cpp
struct Eigenpair

// --- Eigenpair ---
  Expression value
  long long algebraic_multiplicity = 1
  std::vector<Vector> eigenspace_basis
struct EigenResult

// --- EigenResult ---
  std::vector<Eigenpair> pairs
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API EigenResult eigensystem(const Matrix& matrix,
  ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects)
SYMMATH_API Expression characteristic_polynomial(const Matrix& matrix, const Expression& variable)
```

### `linalg/linear_programming.hpp`

```cpp
enum class ConstraintSense
AtLeast, Equal, AtMost
SYMMATH_API const char* constraint_sense_name(ConstraintSense sense)
struct VariableBounds

// --- VariableBounds ---
  long long variable_index = 0
  Expression lower
  Expression upper
struct LinearProgram

// --- LinearProgram ---
  Vector cost
  Matrix constraints
  Vector rhs
  std::vector<ConstraintSense> senses
  std::vector<VariableBounds> bounds
  bool assume_nonnegative = true
enum class LpStatus
Optimal, Infeasible, Unbounded, Unknown
SYMMATH_API const char* lp_status_name(LpStatus status)
struct LpResult

// --- LpResult ---
  Vector solution
  Expression objective
  LpStatus status = LpStatus::Unknown
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API LpResult linear_programming(const LinearProgram& program,
  const LinalgOptions& options = {})
```

### `linalg/matrix.hpp`

```cpp
using Vector = std::vector<Expression>

// --- Matrix ---
  SYMMATH_API Matrix() = default
  SYMMATH_API static Matrix from_rows(const std::vector<Vector>& rows)
  SYMMATH_API static Matrix from_function(long long rows, long long cols,
  const std::function<Expression(long long, long long)>& build)
  SYMMATH_API static Matrix identity(long long size)
  SYMMATH_API static Matrix diagonal(const Vector& entries)
  SYMMATH_API long long rows() const
  SYMMATH_API long long cols() const
  SYMMATH_API bool empty() const
  SYMMATH_API Expression at(long long row, long long column) const
  SYMMATH_API std::optional<Expression> try_at(long long row, long long column) const
  SYMMATH_API Matrix with_entry(long long row, long long column, const Expression& value) const
  SYMMATH_API Matrix block(const Index& rows, const Index& columns) const
  SYMMATH_API Matrix transpose() const
  SYMMATH_API const std::vector<Vector>& rows_data() const
SYMMATH_API Expression to_expression(const Matrix& matrix)
SYMMATH_API std::optional<Matrix> try_matrix(const Expression& value)
struct MatrixReadReport

// --- MatrixReadReport ---
  std::optional<Matrix> matrix
  FailureKind failure = FailureKind::None
  const char* reason = nullptr
  SYMMATH_API bool failed() const
SYMMATH_API MatrixReadReport try_matrix_report(const Expression& value)
SYMMATH_API Matrix matmul(const Matrix& left, const Matrix& right)
SYMMATH_API Vector matvec(const Matrix& matrix, const Vector& vector)
SYMMATH_API Expression dot(const Vector& left, const Vector& right)
SYMMATH_API Expression trace(const Matrix& matrix)
SYMMATH_API Matrix matrix_power(const Matrix& matrix, long long exponent)
SYMMATH_API Matrix matrix_add(const Matrix& left, const Matrix& right)
SYMMATH_API Matrix matrix_sub(const Matrix& left, const Matrix& right)
SYMMATH_API Matrix matrix_scale(const Expression& scalar, const Matrix& matrix)
SYMMATH_API Matrix matrix_negate(const Matrix& matrix)
SYMMATH_API Matrix commutator(const Matrix& left, const Matrix& right)
```

### `linalg/solve.hpp`

```cpp
enum class ZeroKind
Zero, NonZero, Unknown
SYMMATH_API const char* zero_kind_name(ZeroKind kind)
SYMMATH_API ZeroKind default_zero_test(const Expression& value)
SYMMATH_API using ZeroTest = std::function<ZeroKind(const Expression&)>
struct LinalgOptions

// --- LinalgOptions ---
  ZeroTest zero_test = default_zero_test
  ResourceLimits limits
enum class Consistency
Consistent, Inconsistent, Unknown
SYMMATH_API const char* consistency_name(Consistency consistency)
struct LinearSolution

// --- LinearSolution ---
  Vector particular
  std::vector<Vector> null_space
  long long rank = 0
  Consistency consistency = Consistency::Unknown
  Expression conditions
  FailureKind failure = FailureKind::NotSupported
  SYMMATH_API bool unique() const
struct LUFactors

// --- LUFactors ---
  Matrix lower
  Matrix upper
  std::vector<long long> permutation
  Expression conditions
  FailureKind failure = FailureKind::NotSupported
struct RowReduceResult

// --- RowReduceResult ---
  Matrix rref
  std::vector<long long> pivot_columns
  Expression conditions
  FailureKind failure = FailureKind::NotSupported
struct LinearSystem

// --- LinearSystem ---
  Matrix a
  Vector b
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API LinearSolution linear_solve(const Matrix& matrix, const Vector& rhs,
  const LinalgOptions& options = {})
SYMMATH_API LUFactors lu_factor(const Matrix& matrix, const LinalgOptions& options = {})
SYMMATH_API LinearSolution lu_solve(const LUFactors& factors, const Vector& rhs)
SYMMATH_API RowReduceResult row_reduce(const Matrix& matrix, const LinalgOptions& options = {})
SYMMATH_API LinearSystem coefficient_arrays(const std::vector<Expression>& equations,
  const std::vector<Expression>& unknowns)
enum class MatrixStatus
Invertible, ConditionallyInvertible, Singular, Unknown
SYMMATH_API const char* matrix_status_name(MatrixStatus status)
struct InverseResult

// --- InverseResult ---
  Matrix value
  Expression conditions
  MatrixStatus status = MatrixStatus::Unknown
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API InverseResult inverse(const Matrix& matrix, const LinalgOptions& options = {})
struct DetResult

// --- DetResult ---
  Expression value
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API DetResult determinant(const Matrix& matrix, const LinalgOptions& options = {})
```

### `numeric/integrate.hpp`

```cpp
struct NIntegrateOptions : NumericOptions

// --- NIntegrateOptions ---
  std::vector<Expression> breakpoints
struct NIntegrationResult

// --- NIntegrationResult ---
  Approximation value
  NumericStatus status = NumericStatus::NotConverged
  std::vector<NumericWarning> warnings
  long long evaluations = 0
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API NIntegrationResult nintegrate(const Expression& integrand,
  const std::vector<IteratedRange>& ranges,
  const NIntegrateOptions& options = {})
SYMMATH_API NIntegrationResult nintegrate_black_box(
  const std::function<Numeric(const std::vector<Numeric>&)>& sample,
  const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options = {})
SYMMATH_API ComplexApproximation nintegrate_contour(const Expression& integrand,
  const Expression& variable,
  const std::vector<Expression>& waypoints,
  const NIntegrateOptions& options = {})
```

### `numeric/ode.hpp`

```cpp
struct OdeSystem

// --- OdeSystem ---
  std::vector<Expression> equations
  std::vector<Expression> conditions
  std::vector<Expression> unknowns
  Expression variable
struct OdeRange

// --- OdeRange ---
  Expression lower
  Expression upper
enum class OdeMethod
Auto, Adams, BDF, ExplicitRungeKutta, ImplicitRungeKutta, Extrapolation,
  AdaptiveRungeKutta, RungeKuttaFehlberg45
SYMMATH_API const char* ode_method_name(OdeMethod method)
struct OdeOptions : NumericOptions

// --- OdeOptions ---
  OdeMethod method = OdeMethod::Auto
  long long difference_order = 0
  long long max_steps = 0
  std::optional<Rational> starting_step
  std::optional<Rational> max_step
  std::optional<Rational> abs_tol
  std::optional<Rational> rel_tol
struct Interpolant

// --- Interpolant ---
  std::vector<Rational> nodes
  std::vector<std::vector<Approximation>> values
  std::vector<std::vector<Approximation>> derivs
struct OdeSolution

// --- OdeSolution ---
  std::vector<Interpolant> branches
  NumericStatus status = NumericStatus::NotConverged
  Rational reached
  long long steps = 0
  long long evaluations = 0
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API OdeSolution ode_solve_numeric(const OdeSystem& system, const OdeRange& range,
  const OdeOptions& options = {})
SYMMATH_API Approximation interpolate(const Interpolant& solution, long long component,
  const Rational& point)
```

### `numeric/optimize.hpp`

```cpp
enum class OptimizationScope
Local, GlobalAttempt
SYMMATH_API const char* optimization_scope_name(OptimizationScope scope)
struct OptimizationResult

// --- OptimizationResult ---
  Approximation value
  std::vector<ComplexApproximation> point
  OptimizationScope scope = OptimizationScope::Local
  NumericStatus status = NumericStatus::NotConverged
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API OptimizationResult find_minimum(const Expression& objective,
  const std::vector<StartPoint>& starts,
  const std::vector<Expression>& constraints = {},
  const NumericOptions& options = {})
SYMMATH_API OptimizationResult n_minimize(const Expression& objective,
  const std::vector<Expression>& variables,
  const std::vector<Expression>& constraints = {},
  const NumericOptions& options = {})
SYMMATH_API OptimizationResult find_maximum(const Expression& objective,
  const std::vector<StartPoint>& starts,
  const std::vector<Expression>& constraints = {},
  const NumericOptions& options = {})
SYMMATH_API OptimizationResult n_maximize(const Expression& objective,
  const std::vector<Expression>& variables,
  const std::vector<Expression>& constraints = {},
  const NumericOptions& options = {})
```

### `numeric/roots.hpp`

```cpp
struct RootsResult

// --- RootsResult ---
  std::vector<ComplexApproximation> roots
  std::vector<long long> multiplicities
  std::vector<std::vector<ComplexApproximation>> points
  bool complete = false
  NumericStatus status = NumericStatus::NotConverged
  FailureKind failure = FailureKind::NotSupported
struct StartPoint

// --- StartPoint ---
  Expression variable
  Expression start
struct FindRootResult

// --- FindRootResult ---
  std::vector<ComplexApproximation> point
  NumericStatus status = NumericStatus::NotConverged
  long long iterations = 0
  long long evaluations = 0
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API RootsResult nroots(const Expression& polynomial, const Expression& variable,
  ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects,
  const NumericOptions& options = {})
SYMMATH_API RootsResult nroots_system(const std::vector<Expression>& polynomials,
  const std::vector<Expression>& variables,
  const NumericOptions& options = {})
SYMMATH_API FindRootResult find_root(const std::vector<Expression>& equations_or_functions,
  const std::vector<StartPoint>& starts,
  const NumericOptions& options = {})
SYMMATH_API FindRootResult find_root_bracketed(const Expression& function, const Expression& variable,
  const Rational& lower, const Rational& upper,
  const NumericOptions& options = {})
```

### `numeric/sum.hpp`

```cpp
enum class SumMethod
Auto, Direct, EulerMaclaurin, WynnEpsilon, AlternatingSigns
SYMMATH_API const char* sum_method_name(SumMethod method)
struct NSumOptions : NumericOptions

// --- NSumOptions ---
  SumMethod method = SumMethod::Auto
  long long explicit_terms = 15
  bool verify_convergence = true
struct NSumResult

// --- NSumResult ---
  Approximation value
  SumMethod method_used = SumMethod::Auto
  bool convergence_verified = false
  NumericStatus status = NumericStatus::NotConverged
  std::vector<NumericWarning> warnings
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API NSumResult nsum(const Expression& term, const Expression& index, const Expression& first,
  const Expression& last, const Expression& step = number(1),
  const NSumOptions& options = {})
SYMMATH_API NSumResult nproduct(const Expression& factor, const Expression& index,
  const Expression& first, const Expression& last,
  const Expression& step = number(1),
  const NSumOptions& options = {})
```

### `numeric/value.hpp`

```cpp
enum class BoundKind
Rigorous, Estimated, Unknown
SYMMATH_API const char* bound_kind_name(BoundKind kind)
enum class NumericStatus
Converged,
  GoalNotReached,
  EvaluationLimit,
  RecursionLimit,
  NonIntegrableSingularity,
  StepTooSmall,
  Diverged,
  NotConverged
SYMMATH_API const char* numeric_status_name(NumericStatus status)
enum class NumericWarning
InteriorSingularity,
  GoalAboveWorkingPrecision,
  ConvergenceNotVerified,
  ExtrapolationUsed,
  SlowConvergence
SYMMATH_API const char* numeric_warning_name(NumericWarning warning)
struct Approximation

// --- Approximation ---
  Rational value
  Rational error
  BoundKind bound = BoundKind::Unknown
  SYMMATH_API bool trustworthy() const
  SYMMATH_API bool exact() const
SYMMATH_API std::optional<Rational> trusted_value(const Approximation& approximation)
struct ComplexApproximation

// --- ComplexApproximation ---
  Approximation re
  Approximation im
struct Goals

// --- Goals ---
  std::optional<long long> precision_digits
  std::optional<long long> accuracy_digits
struct NumericLimits

// --- NumericLimits ---
  long long min_recursion = 0
  long long max_recursion = 256
  long long max_evaluations = 100000
  ResourceLimits resources
struct NumericOptions

// --- NumericOptions ---
  long long working_digits = 16
  Goals goals
  NumericLimits limits
  bool record_trace = false
SYMMATH_API Approximation n_value(const Expression& expression, long long digits,
  const Assumptions& assumptions = {})
```

### `solver/numeric.hpp`

```cpp
struct BoundedValue

// --- BoundedValue ---
  Expression midpoint
  Expression lower
  Expression upper
  bool converged = false
  FailureKind failure = FailureKind::NotSupported
  NumericStatus status = NumericStatus::NotConverged
  BoundKind bound = BoundKind::Unknown
SYMMATH_API std::vector<BoundedValue> bounded_roots(const std::vector<Expression>& equations,
  const std::vector<Expression>& unknowns)
SYMMATH_API BoundedValue bracketed_root(const Expression& equation, const Expression& unknown,
  const Expression& initial_estimate)
SYMMATH_API BoundedValue definite_integral(const Expression& expression, const Expression& variable,
  const Expression& from, const Expression& to)
struct BoundedRootsOutcome

// --- BoundedRootsOutcome ---
  std::vector<BoundedValue> roots
  NumericStatus status = NumericStatus::NotConverged
  FailureKind failure = FailureKind::NotSupported
SYMMATH_API BoundedRootsOutcome bounded_roots_outcome(const std::vector<Expression>& equations,
  const std::vector<Expression>& unknowns)
SYMMATH_API Approximation approximation_of(const BoundedValue& bounded)
SYMMATH_API Approximation to_approximation(const BoundedValue& bounded)
```

### `solver/ode_exact.hpp`

```cpp
enum class OdeClass
Unspecified,
  DirectIntegrate,
  Separable,
  FirstOrderLinear,
  ConstantCoefficients,
  SpecialODE
SYMMATH_API const char* ode_class_name(OdeClass kind)
struct OdeSpec

// --- OdeSpec ---
  OdeClass kind = OdeClass::Unspecified
  long long order = 1
  Expression fx
  Expression gy
  Expression px
  Expression qx
  std::vector<Expression> coeffs
  Expression variable
  Expression unknown
  Expression parameter
struct SymbolicOdeResult

// --- SymbolicOdeResult ---
  Expression family
  bool implicit_form = false
  std::vector<Identifier> constants
  std::vector<Expression> singular
  SolveStatus status = SolveStatus::Unknown
  Assumptions conditions
  FailureKind failure = FailureKind::None
  bool residual_verified = false
struct OdeInitialValue

// --- OdeInitialValue ---
  long long order = 0
  Expression point
  Expression value
struct SymbolicIvResult

// --- SymbolicIvResult ---
  Expression solution
  Expression general
  bool determined = false
  bool inconsistent = false
  Assumptions conditions
  FailureKind failure = FailureKind::None
enum class SpecialFunction
None, BesselJ, BesselY, ModifiedBesselI, ModifiedBesselK
SYMMATH_API const char* special_function_name(SpecialFunction kind)
SYMMATH_API Expression special_function(SpecialFunction kind, const Expression& order,
  const Expression& argument)
SYMMATH_API bool is_special_function(const Expression& expression)
SYMMATH_API SpecialFunction special_function_kind(const Expression& expression)
SYMMATH_API Expression special_derivative(const Expression& expression,
  const Expression& variable)
SYMMATH_API SymbolicOdeResult ode_solve_exact(const OdeSpec& spec)
SYMMATH_API SymbolicIvResult ode_solve_ivp(const OdeSpec& spec,
  const std::vector<OdeInitialValue>& conditions)
```

### `solver/solve.hpp`

```cpp
enum class SolveMode
Generic, Complete
enum class SolveDomain
Complex, Real, Integer
SYMMATH_API const char* solve_domain_name(SolveDomain domain)
enum class SolveStatus
Complete, Generic, BranchLimited, Unknown
SYMMATH_API const char* solve_status_name(SolveStatus status)
enum class ClosedFormPolicy
Radicals, RootObjects
SYMMATH_API const char* closed_form_policy_name(ClosedFormPolicy policy)
struct SolveOptions

// --- SolveOptions ---
  SolveMode mode = SolveMode::Complete
  SolveDomain domain = SolveDomain::Complex
  ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects
  ResourceLimits limits
struct ReductionResult

// --- ReductionResult ---
  Expression statement
  SolveStatus status = SolveStatus::Unknown
  Assumptions conditions
  FailureKind failure = FailureKind::None
  SYMMATH_API bool resolved() const
struct SolutionSet

// --- SolutionSet ---
  std::vector<std::vector<Replacement>> solutions
  SolveStatus status = SolveStatus::Unknown
  Assumptions conditions
  FailureKind failure = FailureKind::None
  SYMMATH_API bool empty() const
  SYMMATH_API std::size_t size() const
  SYMMATH_API bool is_generic() const
  SYMMATH_API bool proven_empty() const
SYMMATH_API SolutionSet solve(const std::vector<Expression>& equations,
  const std::vector<Expression>& unknowns,
  const Assumptions& assumptions = {}, const SolveOptions& options = {})
enum class ProjectionStatus
Values, ProvenEmpty, NotSupported, Partial
struct SolveProvenance

// --- SolveProvenance ---
  ProjectionStatus status = ProjectionStatus::Partial
  FailureKind failure = FailureKind::None
  Assumptions conditions
SYMMATH_API std::vector<std::vector<Expression>> solve_values(const std::vector<Expression>& equations,
  const std::vector<Expression>& unknowns,
  const Assumptions& assumptions = {},
  const SolveOptions& options = {})
SYMMATH_API std::vector<std::vector<Expression>> solve_values_with_status(
  const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
  const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance)
SYMMATH_API ReductionResult reduce_equations(const std::vector<Expression>& equations,
  const std::vector<Expression>& unknowns,
  const Assumptions& assumptions = {},
  const SolveOptions& options = {})
SYMMATH_API std::optional<std::vector<Replacement>> find_instance(
  const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
  const Assumptions& assumptions = {}, const SolveOptions& options = {})
SYMMATH_API std::optional<std::vector<Replacement>> find_instance_with_status(
  const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
  const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance)
```

