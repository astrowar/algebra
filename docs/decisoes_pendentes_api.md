# Decisões pendentes da API — impactos e efeito de longo prazo

> Registro unificado de pendências: `docs/PENDENCIAS.md` (D-01…D-14). Decisões — executor não decide.

> **Verificado em HEAD `32b52bad` (2026-12-25):** D-01…D-14 continuam
> pendentes de decisão do dono; os estados atuais descritos abaixo foram
> reconfirmados no código (ex.: construtores implícitos de `NumericValue`
> em `numeric_facade.hpp:35-42`; `limit_multivariate` stub `NotSupported` em
> `limit.cpp:216`; pontes `result_from_*` em `numeric/result.hpp`).
> Linhas citadas podem ter drifted desde a auditoria original — o estado
> qualitativo, não a linha exata, é o que vale.

Data: 19/dez/2026 · Origem: auditoria da API em 4 zonas (core, algebra/calculus,
solver/numeric/linalg/engine, umbrella) + lotes 1 (alinhamento header↔código) e 2
(unificação de ausência, parcial). Este documento **mapeia e analisa**; não decide.
Decisões marcadas como pendentes não são tomadas por executores (regra da casa,
`agents.txt` §9/4) — cada entrada termina com uma **recomendação não vinculante**.

> **Este documento é autossuficiente de propósito.** Ele será lido por uma IA (e por
> qualquer revisor) **sem acesso ao código-fonte**. Por isso a primeira metade explica
> o que é o projeto, o que é a API, os conceitos e os princípios, antes das decisões.
> Referências `arquivo:linha` são **evidências de onde verificar** quando o código
> estiver disponível — não são necessárias para entender o problema.

---

## 1. Contexto: o que é o projeto

**SymMath** é um sistema de **álgebra computacional simbólica (CAS)** em **C++23**,
na linhagem do Mathematica/Wolfram Language: em vez de só avaliar números, ele
manipula expressões matemáticas como árvores (símbolos, somas, produtos, potências,
funções) e tenta simplificar, derivar, integrar, fatorar e resolver equações de
forma **exata** — com racionais de precisão arbitrária (inteiros de muitos dígitos)
como núcleo de prova — e, quando a exata é impossível, **aproxima** com erro
declarado, nunca com valor inventado.

Exemplos do que a biblioteca faz (nomes reais da API):

```cpp
symmath::Expression x = symmath::symbol("x");
// Derivada: differentiate(pow(x, 2), x)  ->  2*x        (árvore, não número)
// Integral: integrate(sin(x), x)         ->  -cos(x)    (com status e condições)
// Fatorar:  factor(x*x - 1)             ->  (x - 1)*(x + 1)
// Raízes numéricas: n_roots(poly, x)    ->  raízes ± raio de erro, com status
```

**Consumidores reais** (todos importam para as decisões):

| Consumidor | Como usa a API | Sensibilidade |
|---|---|---|
| Testes da biblioteca (`tests/`, 30 alvos ctest) | Chamam as funções diretamente; **goldens** (saídas esperadas congeladas) nunca são editados para fazer um teste passar | Alta: mudar um retorno quebra pin/golden |
| REPL / UI (`ui/`, `examples/`) | Chamam a API e exibem o resultado **como texto** | Média: quebra de assinatura exige mexer no adaptador |
| Embarcado (ESP32, `examples/embedded_min`) | Perfil `SYMMATH_NO_IO` / sem exceções: sem streams, sem `throw` | Alta: qualquer função que dependa de I/O ou exceção precisa de alternativa |
| Consumidores externos futuros | Incluindo `include/symmath/symmath.hpp` (o "umbrella") | Alta: é a superfície pública prometida |

**Estado verificado na auditoria (19/dez/2026):** build verde; os 74 headers
públicos compilam isolados nas 4 configurações (normal, `SYMMATH_NO_IO`,
`SYMMATH_NO_EXCEPTIONS`, trace); o umbrella inclui 73/73 headers não-autorreferentes;
`ctest` passa 30/30. Os problemas encontrados **não são bugs de build** — são
inconsistências de contrato que só aparecem quando um consumidor novo tenta usar a
API sem conhecer a história interna.

## 2. Arquitetura: onde vive o quê

```
include/symmath/          <- SUPERFÍCIE PÚBLICA (headers). Só isto é API.
  symmath.hpp             <- umbrella: inclui todos os outros headers
  core/                   <- Expression (a árvore), números, falhas, hipóteses
  algebra/                <- expand, factor, simplify, polinômios, trig
  calculus/               <- differentiate, integrate, limit, series, vector_ops
  solver/                 <- solve, EDOs exatas, raízes, recorrências
  numeric/                <- cálculo aproximado (prefixo n_): n_roots, n_integrate,
                             n_ode_solve, n_value, NumericalResult
  linalg/                 <- matrizes, sistemas lineares, autovalores
  engine/                 <- regras de reescrita, padrões, composição
  inequalities/           <- desigualdades e transformações
src/                      <- IMPLEMENTAÇÃO (privada). Headers *_detail.hpp e
                             src/internal/* NÃO são API pública.
tests/ examples/ ui/      <- consumidores e verificação
```

**Direção de dependência:** `core` não conhece álgebra/cálculo; as camadas de
cima usam `core`. Um header público nunca deve incluir `src/internal/*` — quando
isso acontece, a fronteira pública vaza (decisão D-10).

## 3. Conceitos essenciais (vocabulário)

Sem estes termos, as decisões abaixo não se entendem:

- **Expression / Node**: toda matemática é uma `Expression` — uma árvore imutável
  de nós (`NodeType`: `Add`, `Mul`, `Pow`, `Fn`, `Symbol`, `Rational`…). A
  expressão nula `Expression()` é o "vazio" da linguagem: às vezes significa
  "ausência de resultado", às vezes é um sentinela com outro significado —
  essa ambiguidade é o tema central de várias decisões.
- **FnKind**: enumeração das funções do catálogo (`Sin`, `Cos`, `Exp`, `Log`,
  `Erf`, `Floor`, `Sign`…). Fábricas como `sin(x)` constroem um nó `Fn`.
- **Assumptions**: hipóteses declaradas pelo chamador sobre símbolos e funções
  (`real(x)`, `positive(x)`, `integer(n)`). Convenção da casa ("A3"):
  `Assumptions` é parâmetro posicional **imediatamente antes** de `options`.
  Hipótese que não é declarada **não é presumida** — é o princípio "ausência
  sobre palpite" aplicado às hipóteses.
- **FailureKind**: enumeração única de motivos de falha com 4 valores:
  `None` (sucesso), `NotSupported` (a operação não cobre a forma),
  `InvalidArgument` (entrada fora do domínio), `ResourceLimit` (orçamento
  de tempo/nós estourado). Todo resultado estruturado deveria carregá-la.
  **Fronteira InvalidArgument × NotSupported** (verificada no código):
  `InvalidArgument` é violação de uma **pré-condição declarada** (ex.:
  entrada fora de `Q[v]`, o domínio declarado de `factor`/`collect`);
  `NotSupported` é **falta de capacidade** para uma entrada que está no
  domínio (ex.: método ainda não implementado). `outside_polynomial_domain`
  é, portanto, `InvalidArgument` — domínio declarado, não lacuna de motor —
  e o mapeamento é consistente em `factor`, `collect`, `gcd`, `rational`,
  `trig` e na matriz normativa.
- **FrontierReport**: struct `{Expression expression; FailureKind failure;
  const char* reason;}` — o canal "report" padronizado. Quando `failed()` é
  verdadeiro, `expression` **ecoa a entrada** (para o chamador recuperar a
  árvore) e **nunca** é um resultado matemático. Sucessão de nomes: `*_report`
  (ex.: `expand_report`, `polynomial_gcd_report`).
- **try_***: família separada de validação sem trap (retorna `bool`/`optional`
  + parâmetros de saída). **Não** é canal de fronteira — é acessório defensivo.
- **reject()**: entrada inválida — lança `std::domain_error` (ou aborta no
  perfil sem exceções). É o canal de "argumento inválido na construção", não
  de "a matemática não se resolveu".
- **Números — a torre**: `Integer` (inteiro arbitrário) ⊂ `Rational` (frações
  exatas) ⊂ `NumericValue` (variante exato-racional ou `double` aproximado,
  a "fachada" de números) ; `Numeric` (só `double`, legado do mundo
  aproximado); `GaussianValue` (racionais complexos `Q(i)`);
  `RationalInterval` (intervalo fechado em racionais). A existência de
  vários tipos para "número" é o pano de fundo de D-02/D-03.
- **Approximation / NumericalResult**: um valor aproximado carrega valor ±
  raio de erro e `NumericStatus` (sobre o método: `Converged`,
  `GoalNotReached`, …). `NumericalResult` é o contrato canônico de saída
  numérica (valor opcional + status + falha + avisos). As faces legadas
  (`FindRootResult`, `NIntegrationResult`, …) ainda têm seus próprios tipos
  ("witnesses") — D-11.
- **Options structs**: `IntegrateOptions`, `NumericOptions`, `OdeOptions`…
  agrupam tetos, políticas e tolerâncias. `ResourceLimits` é o orçamento
  genérico (nós, tempo, memória).
- **Stub**: função pública declarada cuja implementação ainda recusa tudo
  (`NotSupported`). Legítima se a recusa for nomeada; ilegítima se fingir
  que faz algo (ex.: parâmetro ignorado).
- **Aditivo-only**: regra da casa — headers públicos só ganham declarações
  novas; nada existente é alterado ou removido. Por isso várias decisões
  abaixo são "políticas" (exigem exceção deliberada), não tarefas.
- **Golden / pin**: saída esperada congelada em teste. Se um golden quebra
  por uma mudança, a mudança está errada — o golden não se edita.

## 4. Princípios da casa (já decididos — não são D-0x)

1. **Ausência sobre palpite**: recusar honestamente (`nullopt`, `NotSupported`,
   `Expression()` nulo com motivo) é resultado válido. Um valor fabricado ou um
   status mais forte do que o provado é defeito, mesmo com testes verdes.
2. **Aditivo-only** em headers públicos (ver acima).
3. **Ausência nomeada**: toda recusa carrega um motivo tipado (`FailureKind`)
   e, quando há literal canônico, um `reason` da matriz normativa
   (`core/failure_matrix.hpp`, append-only).
4. **`Assumptions` antes de `options`** (convenção A3).
5. **`try_*` ≠ `*_report`**: validação defensiva vs canal de fronteira.

## 5. O que os lotes 1 e 2 já resolveram (fora do escopo das decisões)

- **Lote 1 (alinhamento header↔código):** declarações de `erf`/`floor`/`sign`
  (existiam só na implementação); `operator^` com `long long`;
  `operator<<` guardado sob `SYMMATH_NO_IO`; documentação corrigida onde o
  código era a verdade (`differentiate`, `polynomial_*`, `factor_complete`,
  `function_expand`, `power_expand(bool)`, `limit`, `complex_expand`,
  `integrate_definite` — parâmetros que hoje não têm efeito passaram a dizer
  isso em vez de prometer). **Não** foi implementado comportamento novo:
  fazer `limit` usar `Assumptions` de fato é D-08.
- **Lote 2 (ausência, parcial):** `SeriesData::failure` tipado +
  `resolved()`; `SeriesSumOutcome::resolved()`; predicados `converged()` /
  `failed()` em 13 tipos de resultado; 4 canais `*_report` novos
  (resultante, discriminante, conjugado, módulo complexo). **Não** foi
  mudada a polaridade padrão de `failure` (D-01) nem migrado nenhum retorno
  para `NumericalResult` (D-11).

## Como ler

Cada decisão tem o mesmo esqueleto: **estado atual** (com evidência `arquivo:linha`),
**opções**, **impactos positivos/negativos** e **efeito de longo prazo**.
"Quebra" significa que um consumidor existente (inclusive testes e goldens do próprio
repositório) precisa mudar. Decisões que exigem alteração/removal são, portanto,
**decisões de política**, não tarefas de executor.

## Índice

| ID | Decisão | Natureza | Quebra se mudar |
|---|---|---|---|
| D-01 | Polaridade padrão de `FailureKind` nos tipos de resultado | contrato | sim |
| D-02 | Construtores implícitos de `NumericValue` | contrato | sim |
| D-03 | `Numeric` some da superfície (`F6`, união do `Node`) | representação | sim |
| D-04 | Tipos de expoente em `pow` | assinatura | sim |
| D-05 | Ordem de parâmetros e sentinelas de "desligado" | assinatura | parcial |
| D-06 | Canal de recusa por família (`*_report` vs campo tipado) | contrato | não (aditivo) |
| D-07 | Faces duplicadas: alias, deprecado ou implementar | política | sim (remover) |
| D-08 | `Assumptions` de fato consultadas | comportamento | sim (resultados) |
| D-09 | Build compartilhada (`SYMMATH_BUILD_SHARED`) | build | não |
| D-10 | `src/` no include path público | build | sim (consumidores internos) |
| D-11 | Migração das faces numéricas para `NumericalResult` | contrato | sim |
| D-12 | `limit_multivariate` e `factor_complete`: implementar ou retirar | capacidade | sim (retirar) |
| D-13 | Digitação de transcendentes compostos | capacidade | não (aditivo) |
| D-14 | Bases de índice (1-based vs 0-based) | contrato | sim |

---

## D-01 — Polaridade padrão de `FailureKind`

**Estado atual.** Resultados numéricos/linalg nascem com `failure = NotSupported`
(`numeric/roots.hpp:37,66`, `linalg/solve.hpp:46`, `numeric/ode.hpp:90`); resultados
simbólicos nascem com `failure = None` (`solver/solve.hpp:90,109`, `solver/ode_exact.hpp:93`).
Um `FindRootResult{}` default e um `SolutionSet{}` default afirmam coisas opostas, e
`failure == None` não pode ser usado uniformemente como "intocado".

**Risco semântico no lado simbólico (não só quebra de fonte).** Nem todo
retorno default-construído é "sem resultado": `identity_system_set`
(`src/solver/solve.cpp:127`) devolve `SolutionSet{}` com `status` no default
`Unknown` e `failure` **deliberadamente** `None` — "a entrada foi processável,
mas o resultado não fecha" (sistema identicamente satisfeito, sem canal de
família). Se o default virar `NotSupported`, esse caminho passa a se
apresentar como falha e qualquer consumidor que distingue "processável mas
não fechado" de "falhou" muda de comportamento — possivelmente quebrando
goldens (checklist, item 2). **Pré-condição de aprovação:** grep por
retornos default-construídos (`SolutionSet result;`, `X result;` sem
atribuição de `failure`) antes de mudar qualquer default; cada um precisa
de atribuição explícita.

**Contexto / exemplo.** `FindRootResult` é o tipo devolvido por `find_root` (busca
numérica de raízes); `SolutionSet` é o devolvido por `solve` (solução simbólica).
Um consumidor genérico que faz `if (resultado.failure == FailureKind::None)` para
decidir "deu certo" está certo num caso e errado no outro — e o erro é silencioso:
nenhum teste que só exercita um dos dois tipos percebe. A divergência nasceu
porque cada família foi escrita em épocas diferentes e nunca houve um default
único imposto.

**Opções.** (a) Manter a divergência documentada; (b) padronizar `NotSupported` em
todos (default = "não calculado"); (c) padronizar `None` em todos.

**Impactos.** (a) Zero custo imediato; o consumidor precisa saber, por tipo, qual é o
default — conhecimento tácito que a auditoria mostrou que nem a documentação cobre.
(b) Mais honesta: um resultado default-construído jamais se apresenta como sucesso.
(c) Mais perigosa: default-construir vira "sucesso" silencioso, o oposto do princípio
"ausência sobre palpite". **Longo prazo:** a divergência é a raiz de predicados
inconsistentes (`resolved()` de `IntegrationResult` vs `LimitResult` significam coisas
opostas). Padronizar agora custa uma rodada de testes; adiar custa que cada família
nova copie o default do vizinho errado.

**Reversibilidade/custo.** (b) é quebra de fonte para quem inicializa por agregado
posicional ou confia no default, **e** quebra semântica nos caminhos que
dependem do default `None` (ex.: `identity_system_set`, acima) — esses
precisam de `failure = FailureKind::None` explícito. (c) é quebra semântica
silenciosa. **Recomendação:** (b), em lote único com testes de default por
família **e** com o grep de retornos default-construídos como gate.

## D-02 — Construtores implícitos de `NumericValue`

**Estado atual.** `NumericValue(int/long long/Rational/double)` são implícitos
(`core/numeric_facade.hpp:35-42`), contra a disciplina "explícito somente" de `Numeric`,
`Integer` e `Expression`. `NumericValue(1.5)` vira `MachineReal` sem marca visível;
`Integer` → `Rational` → `NumericValue` converte em duas etapas de usuário.

**Contexto / exemplo.** `NumericValue` é o tipo que o `Node` da árvore guarda
internamente e que a fachada expõe ao usuário. Com construtores implícitos,
estes dois programas são indistinguíveis na sintaxe:

```cpp
NumericValue a = 3;      // exato (Integer/Rational)
NumericValue b = 3.0;    // aproximado (double) — sem nenhuma marca visual
```

A diferença importa porque um resultado exato pode ser usado em prova e um
aproximado não — mas a API não deixa a distinção aparecer no código do
consumidor. É exatamente a classe de erro que o princípio "ausência sobre
palpite" (seção 4) quer eliminar.

**Impactos.** Manter: ergonomia máxima e a fachada é exatamente onde a conversão
parece natural. Tornar explícitos: fecha a promoção silenciosa exato→aproximado — a
classe de erro que a casa mais quer evitar (D29). **Longo prazo:** cada conversão
implícita nova (ex.: `float`, `std::string`) reabre a ambiguidade que o `int` já quase
causou; se a fachada for a porta única de números (contrato de `docs/api_map.md`), a
porta não pode ser a única sem trava.

**Reversibilidade/custo.** Quebra: todo `NumericValue x = 3;` e retorno implícito
em código interno. **Recomendação:** explícitos, com as fábricas `integer/rational/machine`
como caminho nomeado — mas só depois de D-03, para não pagar a migração duas vezes.

## D-03 — `Numeric` some da superfície (F6)

**Estado atual.** `Node` guarda `NumericValue` na união (F6, já em andamento:
`expression.hpp:238`); `Numeric` (double-only) ainda é tipo público visível, com
`numeric_value_of` e `try_numeric_payload` como pontes paralelas. Registrado como
"alavanca destrutiva pendente" em `docs/api_map.md`.

**Contexto / exemplo.** `Numeric` é o tipo "double puro" do mundo aproximado:
`Numeric{0.5}` carrega só um `double`. `NumericValue` é a união exato/aproximado:
`NumericValue(Rational{1, 2})` é exata, `NumericValue(0.5)` é aproximada. Hoje
as duas pontes coexistem: `numeric_value_of(expr)` devolve `Numeric`,
`NumericValue::to_double()` devolve o `double` — três rotas para o mesmo
valor. F6 já migrou o `Node` para guardar `NumericValue`; falta aposentar o
tipo `Numeric` visível.

**Impactos.** Concluir: uma única representação de número, fim da torre
`Integer ⊂ Rational ⊂ NumericValue` vs `Numeric`. Manter: `Numeric` continua sendo
o tipo de "aproximado puro" que alguns consumidores conhecem. **Longo prazo:** é a
decisão que mais reduz superfície — mas cada ponte adiada vira segunda verdade
(`numeric_value_of` vs `NumericValue::to_double` vs `try_numeric_payload`).

**Reversibilidade/custo.** Quebra de tipos públicos; exige auditoria de todos os
consumidores internos antes. **Recomendação:** concluir F6 antes de D-02 (ordem
inversa paga duas migrações da mesma fronteira).

## D-04 — Tipos de expoente em `pow`

**Estado atual.** Cinco grafias: `gaussian_pow(unsigned long long)`
(`core/gaussian_value.hpp:74`, comentário promete negativos, sem caminho),
`Integer::pow(unsigned)`, `RationalInterval::pow(long long)`, `pow(Expression, long long)`
e `pow(Expression, Expression)`.

**Contexto / exemplo.** `GaussianValue` é um número complexo exato de partes
racionais (`3 + 4i`). `gaussian_pow(z, n)` deveria aceitar `n` negativo
(inverso exato de `z ≠ 0`) — o comentário da função diz isso — mas a
assinatura usa `unsigned long long`, então o chamador nem consegue expressar
`(3+4i)^(-1)`. Pior: como o tipo não admite o caso de falha, a função
nunca devolve `nullopt`, mesmo prometendo. O código interno já tem a função
negativa (`gauss_pow_negative`), sem uso.

**Impactos.** Unificar em `long long` (com recusa nomeada p/ negativo onde não há
inverso): uma regra para "expoente inteiro". Manter: cada mundo tem seu teto
natural (`unsigned` para `Integer` é defensável). **Longo prazo:** `gaussian_pow`
hoje é o sintoma — o `std::optional` nunca é `nullopt` porque o tipo não admite a
ausência que o comentário promete.

**Reversibilidade/custo.** Quebra de sobrecargas; custo baixo isolado —
mas a forma da mudança importa: **adicionar** `long long` ao lado de
`unsigned long long` (respeitando aditivo-only) torna `gaussian_pow(z, 2)`
**ambíguo** — literal `int` converte para ambos com o mesmo rank — e o
programa deixa de compilar. **Substituir** `unsigned` por `long long` quebra
quem passa `unsigned long long`. As saídas que respeitam aditivo-only sem
ambiguidade são: (i) função com **nome novo** (ex.: `gaussian_pow_signed`),
(ii) template restrito a tipos inteiros com sinal (deduz `int` exatamente,
logo vence a sobrecarga `unsigned` por conversão). **Recomendação:** (i)
`gaussian_pow_signed` (ligando o `gauss_pow_negative` morto), sem tocar
`Integer::pow` — teto de `unsigned` ali é invariante, não acidente. O
`gaussian_pow` original vira candidato a D-07 (duplicata com futuro
comportamento definido) só depois que a versão assinada existir.

## D-05 — Ordem de parâmetros e sentinelas de "desligado"

**Estado atual.** Regra da casa: `Assumptions` imediatamente antes de `options`
(`core/failure.hpp`). Exceções: `transform` (`engine/rules.hpp:139`, options antes),
`series_sum` (hipóteses por último), `polynomial_quotient` (variável por último).
"Desligado" é codificado de quatro jeitos: `0` (`OdeOptions::max_steps`),
`-1` (`LevelSpec::depth`), `Expression()` (ponto de expansão = 0, `diff_var` ordem = 1)
e `std::nullopt` (`Goals`).

**Contexto / exemplo.** São **quatro sentinelas diferentes**, não quatro
significados do mesmo valor: `0` (`OdeOptions::max_steps` = "sem teto"),
`-1` (`LevelSpec::depth` = "todos os níveis"), `std::nullopt` (`Goals` =
"ignorar") e `Expression()` — que por si só tem **três** sentidos: ponto de
expansão 0 (`series(e, x, 2, {})` = Maclaurin), ordem 1 (`diff_var(x, {})`)
e "ausência" em quase todas as outras funções. Um consumidor que lê a API
pela documentação precisa memorizar as convenções — e o pior caso é o
sentinela `Expression()`, porque o mesmo valor também significa "ausência"
em quase todas as outras funções.

**Impactos.** Padronizar a ordem: consumidores param de adivinhar posição por
família. Unificar sentinelas em `std::optional`/`std::nullopt` onde couber:
`Expression()` com três sentidos (0, ordem 1, ausência) é o footgun mais
barato de corrigir e o mais caro de deixar — `series(e, x, 2, {})`
significa Maclaurin, não "não especificado".
**Longo prazo:** cada opção nova em struct ad hoc (ex.: `TransformOptions` e
`RewriteOptions` duplicam o triplet `max_iterations/max_nodes/memory_budget_bytes`
em vez de reusar `ResourceLimits`) recria o problema.

**Reversibilidade/custo.** Reordenar parâmetros é quebra; trocar sentinelas é
quebra localizada. **Recomendação:** congelar a ordem em documento (já existe a
norma em `failure.hpp`), corrigir `transform` apenas com overload aditivo de
ordem nova, e tratar sentinelas família por família — nunca em lote global.

## D-06 — Canal de recusa por família

**Estado atual.** `FrontierReport` cobre algebra/calculus em parte; `SeriesData`
agora tem `FailureKind` tipado (lote 2); `differentiate_with_reason` é out-param
único; `SquareFreeResult` tem `failure` sem `reason`. Lotes 1–2 adicionaram
`polynomial_resultant_report`, `polynomial_discriminant_report`,
`complex_conjugate_report` e `complex_abs_report`. `docs/archive/MIGRATION.md` registra B4
(extensão do padrão DES12-F) como adiado.

**Contexto / exemplo.** Quando `expand(e)` não consegue expandir, ela devolve
`e` de volta — "nada mudou". Isso é legítimo (a operação procurou e não
achou nada), mas é **indistinguível** de "a operação recusou por falta de
regras". `expand_report(e)` resolve: devolve `{expressão, FailureKind::None,
nullptr}` quando é identidade legítima, e `{e, InvalidArgument,
"outside_polynomial_domain"}` quando é recusa. A decisão é: quantas faces
ganham esse irmão `*_report`, e quais ganham apenas um campo `failure` no
próprio tipo de resultado?

**Impactos.** `*_report` em tudo: um único sufixo, um único shape. Campo tipado
(`failure` no próprio resultado): sem duplicar o tipo de resultado para cada
operação. **Longo prazo:** a escolha define se "ausência" é propriedade da
operação ou do canal — misturar os dois é o que gerou os quatro canais de hoje.
Regra sugerida: operações que devolvem `Expression`/vetor puro ganham `*_report`;
operações que já devolvem struct ganham `failure` + `resolved()`/`failed()`.

**Reversibilidade/custo.** Aditivo puro. **Recomendação:** adotar a regra acima
como norma e completar o sweep por família (prioritário: `factor_list`,
`coefficient*`, `trig_*`, `series` via `SeriesData` já feito).

> **Nota de verificação (D-06).** O exemplo acima usa `InvalidArgument` para
> `"outside_polynomial_domain"` e isso foi **verificado como correto**: o
> mapeamento é consistente em todo o código e na matriz normativa (ver
> fronteira na seção 3). Não é erro a corrigir — é o domínio declarado
> `Q[v]` sendo violado, não uma forma fora da capacidade do motor.

## D-07 — Faces duplicadas: alias, deprecado ou implementar

**Estado atual.** `simplify`/`full_simplify` (idênticos com `transformations`
explícitas), `expand`/`expand_all`, `series`/`taylor` (alias literal),
`match`/`match_q` (duplicata exata, `engine/patterns.hpp:134`), `bracketed_root`/
`find_root_bracketed`, `OdeClass`/`OdeFamily` e `OdeMethod`/`OdeSolutionMethod`
(taxonomias paralelas de ODES).

**Contexto / exemplo.** `OdeClass` e `OdeFamily` são duas enumerações
independentes que classificam equações diferenciais: ambas têm valores como
`Separable` (separável) e `ConstantCoefficients` (coeficientes constantes),
mas com nomes e membros ligeiramente diferentes. Quem escreve código novo
precisa escolher uma das duas — e as faces simbólicas de EDO usam uma, as de
família usam a outra. `match` e `match_q` são o caso degenerado: duas
funções com assinaturas idênticas que fazem exatamente a mesma coisa.

**Impactos.** Deprecar: limpa a superfície sem remover (respeita aditivo-only),
mas o código duplicado permanece e os dois caminhos podem divergir de novo.
Manter como aliases documentados: zero custo, custo de descoberta permanente.
**Longo prazo:** cada duplicata é um lugar onde uma correção futura só é aplicada
numa das faces — `match_q` já é o exemplo de duplicata sem razão.

**Reversibilidade/custo.** Remover é quebra. Deprecado com `[[deprecated]]`
**não é neutro**: gera warning em todo chamador, e se o CI passar a usar
`-Werror` (hoje o CMake não usa), o build de quem ainda chama a face quebra.
A classificação "aditivo" portanto depende da política de warnings — e
`match_q` hoje não tem chamadores em `src/`/`tests/` (só a definição e o
nome em `engine/status.cpp`), o que reduz o risco, mas não zera. **Regra
única (resolve a contradição com D-12):** deprecate apenas duplicatas
**exatas e sem futuro** de comportamento (`match_q`); faces com capacidade
pendente (`factor_complete`) **nunca** são deprecadas — são mantidas na
superfície com recusa nomeada (D-12). **Recomendação:** `[[deprecated]]` com
prazo declarado só para `match_q`, após confirmar que nenhum consumidor
interno o chama; manter `series`/`taylor` (alias nomeado é ergonomia, não
duplicata); unificar `OdeClass`/`OdeFamily` só com desenho — não por renomeio.

## D-08 — `Assumptions` de fato consultadas

**Estado atual.** `limit`, `complex_expand(expr, Assumptions)`, `power_expand(bool)`
e `ConstantPolicy` em `integrate_definite` aceitam o parâmetro e não o usam
(lote 1 apenas documentou isso). `power_expand(expr, bool allow_conditional)`
não tem diferença de comportamento em relação a `Assumptions{}`.

**Contexto / exemplo.** `(x*y)^p = x^p * y^p` só vale sob hipóteses (ex.:
`x` e `y` positivos, ou `p` inteiro). `power_expand(expr, assumptions)` já
tem a guarda demonstrável; `power_expand(expr, true)` deveria permitir
condicionais — mas hoje, mesmo com `true`, ele chama o mesmo caminho com
`Assumptions{}` vazio, ou seja, **nada muda**. O chamador que passa `true`
crê que autorizou algo que a biblioteca não fez. O lote 1 apenas corrigiu a
documentação para dizer isso explicitamente.

**Impactos.** Implementar: as faces passam a significar o que prometem; o custo é
motor (regras condicionadas em `limit`, guards reais em `power_expand`) e risco
de mudar resultados pinados em goldens. Manter como no-op documentado: honesto,
mas cada overload com `Assumptions` vira uma armadilha de "parece que funciona".
**Longo prazo:** se a decisão for "aceitar e ignorar", a regra da casa precisa
dizer isso — hoje a convenção A3 (assumptions antes de options) implica uso.

**Reversibilidade/custo.** Implementar muda resultados (quebra semântica);
remover o parâmetro é quebra de assinatura. **Recomendação:** implementar por
família, começando por `power_expand` (guarda já existe no caminho
`Assumptions`); para `limit`, declarar explicitamente no header que o canal
ainda não é consultado até o motor de hipóteses chegar.

## D-09 — Build compartilhada (`SYMMATH_BUILD_SHARED`)

**Estado atual.** A macro nunca é definida: `CMakeLists.txt` não tem
`BUILD_SHARED_LIBS`, `install()` ou `export()`. Definir a macro hoje quebra a
compilação (60 erros na auditoria original; contagem não re-medida) (`SYMMATH_API` sobre `using` alias em 8 sítios,
`complexity.hpp:16`, `engine/composition.hpp:31`).

**Contexto / exemplo.** `SYMMATH_API` é a macro que marca uma declaração como
superfície pública e, em build compartilhada, controla a visibilidade do
símbolo na biblioteca (DLL/SO). Hoje ela expande para nada (build estática),
portanto é só uma etiqueta. Se alguém definir `SYMMATH_BUILD_SHARED` para
testar, o compilador gera 60 erros — porque a macro foi colocada até em
`using` aliases e membros de dados, onde uma atribuição de visibilidade não
faz sentido. Ou seja: o caminho compartilhado está documentado, mas nunca
foi exercitado.

**Impactos.** Habilitar: consumidores fora do processo (UI, embarcado, FFI)
passam a linkar uma DLL/SO; o custo é corrigir a macro (marcador separado para
aliases/campos) e adicionar alvo `BUILD_SHARED_LIBS`. Manter estática: zero
custo, e a macro é código morto que finge ser contrato (`api.hpp:10-22`).
**Longo prazo:** se a UI e o embarcado forem a frente de crescimento, a decisão
adiada cobra juros: cada `SYMMATH_API` novo sobre alias quebra o build
compartilhado que ainda ninguém testa.

**Reversibilidade/custo.** Aditivo. **Recomendação:** ou corrigir a macro e
adicionar um alvo de teste compartilhado ao ctest, ou remover a promessa do
header e documentar "estático/header-only" como decisão — código morto não é
neutro.

## D-10 — `src/` no include path público

**Estado atual.** `CMakeLists.txt:178`: `target_include_directories(symmath PUBLIC
... ${CMAKE_CURRENT_SOURCE_DIR}/src)` expõe `src/internal/*` e detail headers a
consumidores. `src/core/identifier.hpp` é um arquivo de 0 bytes que sombreia
`include/symmath/core/identifier.hpp` por resolução de include citado.

**Contexto / exemplo.** Em C++, `#include "internal/walk.hpp"` a partir de
um consumidor externo resolve se o diretório `src/` está no include path —
por isso `PUBLIC` vaza implementações. **Atenção ao argumento do arquivo
vazio:** um include entre aspas procura primeiro o diretório do arquivo que
inclui; depois segue a ordem dos `-I`. Sozinho, `src/` não resolve
`"identifier.hpp"` a partir de fora de `src/core/` — o sombreamento só
acontece se o consumidor escrever `"core/identifier.hpp"` **e** `src/` vier
antes de `include/symmath` na ordem dos `-I`. É um risco condicional, não
uma garantia: vale reproduzir antes de usá-lo como justificativa. A
recomendação de `PRIVATE` se sustenta sem esse argumento. Nada nos headers
públicos usa `src/internal/` — foi verificado na auditoria — então a
exposição é puramente acidental.

**Impactos.** Mudar para `PRIVATE`: consumidores passam a ver só `include/`
(que é o que os headers públicos realmente usam). **O risco mais provável
não é externo: são os próprios testes.** Verificado: 8 arquivos de `tests/`
incluem headers internos ou `*_detail.hpp` (`internal/stack_budget.hpp`,
`internal/poly_canon.hpp`, `internal/nonzero_canon.hpp`, `calculus/calc_detail.hpp`,
`calculus/integ_radical.hpp`) — são pins deliberados de comportamento
interno sem face pública equivalente, e `PRIVATE` quebra a compilação deles.
**Longo prazo:** enquanto `src/` for público, qualquer header interno vira
superfície acidental, e o umbrella deixa de ser "o ponto único de entrada".

**Reversibilidade/custo.** Quebra só de quem inclui internos (não é API) —
mas inclui a própria suíte de testes. **Recomendação:** `PRIVATE` na
biblioteca + dar aos alvos de teste um `target_include_directories(... PRIVATE src)`
próprio (preserva os pins internos sem expor `src/` ao mundo), após grep em
`tests/`, `examples/` e `ui/` — não só fora de `src/`. Apagar o
`identifier.hpp` vazio é higiene, não pré-condição.

## D-11 — Migração das faces numéricas para `NumericalResult`

**Estado atual.** `NumericalResult` é o contrato canônico (`numeric/result.hpp`),
mas as pontes cobrem só `FindRootResult`, `RootsResult`, `NIntegrationResult`,
`OptimizationResult` e `NSumResult`; `results_from_roots` mantém só a **primeira**
raiz. `Approximation` não-opcional (zero-mágico) convive com
`std::optional<Approximation>` em `NumericalResult`. Registrado como alavanca
destrutiva em `docs/api_map.md`.

**Contexto / exemplo.** `n_roots(poly, x)` devolve `RootsResult` (vetor de
raízes + completude + status); `find_root` devolve `FindRootResult`;
`n_integrate` devolve `NIntegrationResult`. Cada um tem seu próprio shape
de "sucesso", mesmo que todos sejam cálculos numéricos escalares. A ponte
`results_from_roots` converte para o contrato único `NumericalResult` — mas
mantém só a primeira raiz, porque `NumericalResult` carrega um único valor.
O chamador que usa a ponte precisa inventar o `NumericStatus` quando parte
de um `Approximation` cru.

**Impactos.** Migrar: um único shape (valor opcional + status + failure +
avisos) para todo cálculo escalar. Manter: cada família mantém seu witness e o
adaptador UI consome por texto. **Longo prazo:** sem migração, `NumericalResult`
continua aspiracional e cada ponte nova exige o chamador inventar `NumericStatus`
(o header admite isso em `result.hpp:92-94`) — a ponte vira segunda verdade.

**Reversibilidade/custo.** Quebra de retornos; o lote 2 já adicionou predicados
`converged()`/`failed()` para reduzir o salto. **Recomendação:** migrar família
por família, com ponte aditiva primeiro e troca de retorno só depois de um ciclo
de testes verdes em ambos os canais.

## D-12 — `limit_multivariate` e `factor_complete`: implementar ou retirar

**Estado atual.** `limit_multivariate` é stub permanente `NotSupported`
(`src/calculus/limit.cpp:216`); `factor_complete` delega a `factor` sem
extensão algébrica (`src/algebra/factor.cpp:178`). Ambos estão documentados
como GAP após o lote 1.

**Contexto / exemplo.** `limit(f, {x -> 0, y -> 0})` (limite simultâneo em
dois pontos) **não** é o mesmo que calcular os dois limites iterados: uma
função pode ter limites iterados iguais e ainda não ter limite simultâneo.
Por isso `limit_multivariate` recusa com `NotSupported` — implementá-lo
errado publicaria um resultado plausível e falso. `factor_complete(x² - 2)`
deveria devolver `(x - sqrt(2)) * (x + sqrt(2))`, mas o motor só fatora
sobre racionais, então devolve `x² - 2` como `factor` faz.

**Impactos.** Implementar: fecha duas faces públicas que hoje só recusam.
`limit_multivariate` exige detecção de caminho simultâneo (não se deduz de
iterados); `factor_complete` exige construir radicais nos fatores.
**Longo prazo:** stub permanente na superfície pública é dívida que cresce com
a documentação — cada referência a ele em exemplo/demonstração reforça uma
promessa vazia.

**Reversibilidade/custo.** Retirar é quebra e viola aditivo-only; implementar é
trabalho de motor, não de API. **Recomendação:** manter na superfície com
recusa nomeada até haver desenho — **em especial `factor_complete`, que não
deve ser deprecado** (regra única de D-07: só duplicatas exatas sem futuro
são deprecadas; faces com capacidade pendente ficam). `limit_multivariate` é
o primeiro candidato a remoção *se* o dono aceitar exceção aditivo-only para
stub declarado — e mesmo assim só depois de uma decisão explícita de que a
forma simultânea está fora do escopo do projeto, não por "está stub há
tempo demais".

## D-13 — Digitação de transcendentes compostos

**Estado atual.** `numv` digita só π/e isolados; `numv(cos(pi/4))`,
`numv(2*pi*sqrt(5)/7)`, `pi*pi` recusam (`docs/design_falhas.md` D7, adiado).
Compor exigiria reabrir a borda `numeric_from_expression`.

**Contexto / exemplo.** `numv` é a operação que digita (aproxima numericamente)
constantes simbólicas: `numv(pi)` devolve `3.14159265...` com erro declarado.
Hoje só funciona com π e e isolados; `numv(cos(pi/4))` — que qualquer usuário
espera ser `0.7071...` — é recusado. O contorno é calcular à mão com racionais,
mas isso é exatamente a fricção que o `numv` deveria eliminar.

**Impactos.** Implementar: elimina a maior fricção numérica dos workflows.
Manter: a recusa é honesta e o contorno racional existe. **Longo prazo:** é a
decisão que mais afeta o uso diário (não a arquitetura); adiar custa fricção
constante, não dívida estrutural.

**Reversibilidade/custo.** Aditivo (novas formas aceitas, nenhuma assinatura
muda). **Recomendação:** implementar quando D-03 (F6) estabilizar a borda
numérica — compor sobre uma representação em transição paga o custo duas vezes.

## D-14 — Bases de índice

**Estado atual.** `Matrix::at`/`block` são 1-based, explicitamente
(`linalg/matrix.hpp:54`). `interpolate(..., component)`, `BvpCondition::component`
e `OdeCrossing::event_index` não declaram a base (a última é 0-based por
convenção).

**Contexto / exemplo.** Em `Matrix::at(row, col)`, `at(1, 1)` é o primeiro
elemento — 1-based, como em planilhas. Em `interpolate(solution, component,
point)`, `component` não diz se `0` é o primeiro componente ou se é inválido.
`OdeCrossing::event_index` é 0-based só por convenção interna. Um off-by-one
nesse tipo de API não gera erro de compilação: gera o valor do componente
errado, silenciosamente.

**Impactos.** Declarar e fixar: elimina off-by-one silencioso. Trocar para
1-based em tudo: alinha com `Matrix`, mas muda valores passados por
consumidores. **Longo prazo:** índices sem base declarada são erros que testes
de "funciona no caso feliz" não pegam.

**Reversibilidade/custo.** Declarar é aditivo; trocar é a **pior quebra
possível**: `event_index` é `std::size_t`, então trocar 0-based → 1-based
não gera erro de compilação em nenhum lugar e o consumidor passa a ler o
evento **errado em silêncio** — exatamente o risco que este item aponta.
Não há flag, warning ou teste de "funciona no caso feliz" que pegue isso
sem auditoria manual de todos os produtores/consumidores. **Recomendação:
"não fazer" a troca.** Declarar a base em cada header agora e fixar
`event_index` como 0-based por contrato; uniformidade 1-based só seria
reaberta como decisão separada, com inventário completo de produtores e
consumidores — nunca como preferência estética do dono.

---

## Dependências entre decisões

- **D-03 antes de D-02 e D-13**: representação de número primeiro, conversão
  e digitação depois.
- **D-06 antes de D-11**: definir o canal de recusa antes de trocar retornos.
- **D-09 antes de D-10**: exportar a superfície certa antes de restringir o
  include path.
- **D-08 antes de D-07**: não deprecate uma face que ainda pode ganhar
  comportamento (ex.: `power_expand(bool)`).
- **D-01 pode ser feito a qualquer momento** e desbloqueia predicados
  consistentes em D-11.

## Decisões registradas fora deste documento

Não duplicadas aqui, apenas apontadas: **OAD-104 a OAD-107** (gate transcendental
vs opt-in PV, contrato de `locate_ode_events`, vacuidade de `recurrence_verified`,
família `(0 = C#1)` — `docs/audit_ode_cycle.md`); **SER-RAD** (raio de
convergência de `series_sum` — `series.hpp`); **B2** (`try_numeric_payload` —
`docs/archive/MIGRATION.md`); **DEC-35** (enums append-only); **D6/D7/D8** de
`docs/design_falhas.md` (teto de dígitos em `number_from_text`, digitação
composta, dualidade CMD × expressão).

## Checklist e decisões já tomadas

## Como avaliar uma proposta (checklist para o revisor)

Antes de aprovar qualquer mudança nas decisões acima, verificar:

1. **Quem quebra?** Liste os consumidores afetados (testes, REPL/UI, demos,
   embarcado) e confirme que o custo está no escopo da decisão — não "depois".
2. **Há golden/pin que muda?** Se sim, a mudança é provavelmente errada
   (regra: golden nunca se edita para passar).
3. **É aditivo?** Se exige alterar/remover uma declaração pública, é decisão
   de política (dono), não tarefa — registre e pare.
4. **A ausência continua nomeada?** Nenhuma mudança pode transformar uma
   recusa tipada em `Expression()` nulo silencioso ou em valor fabricado.
5. **O perfil embarcado (`SYMMATH_NO_IO`, sem exceções) continua compilando?**
   Verificado na auditoria por TU isolado em cada header.
6. **A recomendação deste documento é vinculante?** Não. Ela é a posição do
   auditor, com a evidência à vista; o dono pode decidir o oposto com a mesma
   informação — o que não se pode é decidir sem a informação.

## Decisões já tomadas (não são D-0x)

- **Ausência sobre palpite**: recusar honestamente (`nullopt`, `NotSupported`,
  `Expression()` nulo com motivo) é resultado válido; um valor fabricado ou um
  status mais forte do que o provado é defeito, mesmo com testes verdes. Foi
  isso que motivou a correção de `numeric_div` (UB + zero silencioso) já
  commitada (`1e5501f`).
- **Aditivo-only** em headers públicos: novas declarações entram; nada
  existente muda ou sai sem decisão de política explícita.
- **`Assumptions` antes de `options`** (convenção A3): as exceções
  conhecidas à ordem de `Assumptions`/`options` são **duas** — `transform`
  (options antes de assumptions) e `series_sum` (hipóteses por último) —
  decisão D-05, não precedente. `polynomial_quotient` (variável por último)
  é um desvio de outra ordem (posição da variável), sem `Assumptions`
  envolvido.
- **`try_*` ≠ `*_report`**: validação defensiva sem trap vs canal de
  fronteira. Confundir os dois recria a ambiguidade que D-06 quer resolver.
- **`RootIsolationResult` é o modelo** de refusal tipado espelhado em
  `FailureKind`: o padrão a copiar quando uma família nova ganhar canal de
  recusa (D-06).
