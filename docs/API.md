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
cmake -S . -B build -G "MinGW Makefiles" && cmake --build build -j6
cmake --build build --target check          # suíte paralela (~1 s de trabalho)
bash tools/regen_api_inventory.sh --check   # Apêndice D em dia (símbolos)
bash tools/regen_api_inventory.sh --prose-check      # quantos símbolos a prosa cita
bash tools/gen_api_surface.sh --check       # Apêndice E em dia (assinaturas reais)
bash tools/mark_api.sh --check              # toda declaração pública carrega SYMMATH_API
bash tools/api_coverage.sh                  # todo símbolo exercitado por teste
bash tools/static_analysis.sh               # clang-tidy + baseline (opt-in no ctest)
bash tools/hardened_build.sh                # libstdc++ endurecida (_GLIBCXX_DEBUG)
bash tools/sanitize_wsl.sh                  # ASan/UBSan/LSan dentro do WSL
bash tools/size_report.sh                   # decomposição de tamanho (bloaty/size)
```

Os Apêndices **D** (inventário de símbolos) e **E** (assinaturas reais) são **gerados**: se um header
muda e o documento não, o cheque falha. É o mecanismo que impede o drift deste texto.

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
bash tools/mark_api.sh             # declarações públicas sem marca (falha no ctest)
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
| `SYMMATH_STRICT_CHECKS` | OFF | inclui clang-tidy com baseline no ctest (~12 s) |
| `SYMMATH_SANITIZED_WSL` | OFF | registra teste ASan/UBSan/LSan rodando no WSL |
| `SYMMATH_DEV_OPT` | OFF | builds de host/dev: `-O2` só nos TUs da lib (suíte medida 67→~37 s; docs/build_performance.md); ignorado no perfil embarcado |
| `SYMMATH_CCACHE` | OFF | usa ccache como launcher se encontrado (setup único: tools/setup_ccache.sh) |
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
| `tools/*.sh` | verificações: inventário, assinaturas, cobertura, análise estática, sanitização, tamanho |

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

## Apêndice D — Inventário completo de símbolos públicos

Gerado por `tools/regen_api_inventory.sh` via `tools/api_decls.awk`; não é prosa.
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

_Total de símbolos públicos listados: 662._
