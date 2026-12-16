# Domínio scenarios — Guia de Testes

Este guia documenta a família **`scenarios`** do registro `SYM_MATH_REGISTER(name, family, fn)`
(see `tests/CONVENTIONS.md`, R2). São os três arquivos que respondem a uma pergunta diferente da
pergunta matemática: **"alguém consegue *usar* esta API?"**.

## O que o domínio protege

Os testes de matemática (`math_*`, `corpus`) perguntam "o motor calcula certo?". Os cenários
perguntam outras três coisas, na ordem em que aparecem nos cabeçalhos dos próprios arquivos:

1. **Forma de contrato por símbolo público** (`api_shape_test.cpp`) — nomes e aridades existem,
   têm tipo, devolvem ausência/motivo coerente e não alteram seus argumentos (contrato funcional).
   Cabeçalho do arquivo: *"Testes de VIABILIDADE DA API … Verificam: nomes e aridades, encadeamento
   via operadores, representação das hipóteses, dump estrutural … e — o ponto central deste estágio —
   o contrato FUNCIONAL: nenhuma operacao altera seu argumento nem depende de estado global"*.
2. **Fluxo completo como um usuário faria** (`usage_scenarios_test.cpp`) — cabeçalho: *"aquele
   arquivo pergunta 'a API tem o formato certo e se comporta como função pura?'. Este pergunta
   'alguém consegue usar a API para resolver um problema real, do jeito que um usuário faria?'"*.
   O que fica fixado é o **contrato do fluxo**: quais tipos voltam, qual motivo estruturado vem junto,
   quais recusas aparecem e em que ordem as etapas são invocáveis.
3. **Usabilidade contra física/mathematics de verdade** (`physics_scenarios_test.cpp`) — cabeçalho:
   *"Objetivo diferente do api_shape_test: ali fixa-se contrato por símbolo; aqui valida-se USABILIDADE
   — dá para resolver um problema de verdade escrevendo código direto, sem olhar o header a cada linha?"*.
   Cada cenário tem três partes declaradas no próprio arquivo: construção pela superfície pública;
   verificação **independente** em aritmética comum local (M1); asserção sobre o que o produto devolve
   hoje, com ausência tendo motivo estruturado, nunca valor plausível (M3/A5).

Regra transversal dos três arquivos (comentário do `physics_scenarios_test.cpp`): onde o motor ainda
era stub ou continua ausente, o teste **não simula resultado** — registra a limitação e mantém a forma
esperada, "para que ligar o Algebra Engine quebre aqui antes de quebrar em produção".

## Tabela das suítes

| `SYM_MATH_REGISTER` | família | arquivo | alvo ctest | comando do alvo |
|---|---|---|---|---|
| `api_shape` | `scenarios` | `tests/api_shape_test.cpp` | `contract_api_shape` | `symmath_contract_api_shape api_shape` |
| `usage_scenarios` | `scenarios` | `tests/usage_scenarios_test.cpp` | `contract_usage_scenarios` | `symmath_contract_usage_scenarios usage_scenarios` |
| `physics_scenarios` | `scenarios` | `tests/physics_scenarios_test.cpp` | `contract_physics_scenarios` | `symmath_contract_physics_scenarios physics_scenarios` |

> **Rewrite status (post-`7febeaa`).** The three files above do not exist yet; their ctest targets are
> commented placeholders in `CMakeLists.txt` and keep the same names as anchors. Structure counts quoted
> below (52 `group(...)` calls, 58 test functions) and symbols that lived only inside the deleted
> `api_shape_test.cpp` — notably `shc205_apply_term_with_status_surface()` — describe the previous revision
> and must be re-derived from this document during the rewrite.

Detalhes de infraestutura (CMakeLists.txt):

* Os três alvos linkam o entry-point genérico `tests/runner_contract_tests.cpp` + **apenas** o TU
  daquele grupo; a seleção é por argv (`suite_main` em `tests/harness.hpp` casa nome OU família,
  correspondência exata — prefixo não é aplicado).
* Todos os três têm `FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO"`: uma falha de check ou
  uma exceção inesperada derruba o alvo.
* Eles integram a lista `SYMMATH_MODULE_TEST_TARGETS` usada pelo alvo `check`
  (`ctest -j<N>`), criado porque "cada teste paga ~0,4 s só de inicialização de processo".
* Motivo do split (comentário `[INFRA-TEST-SPEED]`): "Editar um arquivo do módulo M recompila/relinca
  SOMENTE o executável de M"; os nomes ctest `contract_<grupo>` são âncoras (R3) e permanecem.
* A suíte compila nos **dois modos** (`SYMMATH_NO_EXCEPTIONS` incluído): as verificações de entrada
  inválida usam `EXPECT_REJECT` (A2), que mede lançamento com exceção e registra a limitação sem ela.

Como rodar:

```bash
ctest --test-dir <build> -R contract_api_shape        # só este arquivo
ctest --test-dir <build> -R contract_                 # todo o grupo contract_* (inclui scenarios)
./symmath_contract_api_shape.exe scenarios            # filtro por FAMÍLIA funciona igual
```

---

# tests/api_shape_test.cpp — viabilidade da API (símbolo por símbolo)

Estrutura contada no arquivo: 52 chamadas `group(...)` em 58 funções de teste. O orquestrador
`symmath_suite_api_shape()` é uma **tabela de ponteiros**
(`const std::vector<void (*)()> suites{…}`) percorrida com `testing::run(...)`, seguida de
`shc205_apply_term_with_status_surface()` fora da tabela. Comentário: *"A suíte é uma TABELA de
ponteiros: o orquestrador fica curto (portão de comprimento) e a ordem dos grupos continua literal."*
**A ordem de execução é a da tabela, não a do arquivo** — várias funções aparecem no arquivo antes do
`test_calculus_surface` mas rodam depois dela conforme a lista.

`testing::run` isola exceção por grupo e imprime `ERRO NAO ESPERADO em [<grupo>]`; sem isso "uma
exceção derruba o processo sem dizer onde".

**Achado factual ao mapear o arquivo:** duas funções existem mas NÃO são invocadas pelo orquestrador —
`test_declared_symbol_coverage` (grupo `cobertura_simbolos_declarados`) e
`test_composition_noniterative_channel_surface` (grupo `composition_canal_falha_b11b`) estão definidas e
ausentes da tabela `suites`. Seus grupos portanto não executam em `contract_api_shape`; o pin citado na
ficha BUG-11b (`docs/TODO.md`: "pin api_shape \"composition_canal_falha_b11b\"") hoje só vale como código
dormiente. Registrar antes de qualquer edição — é decisão do dono remeter à tabela ou remover.

Observação factual: seis funções rodam **sem chamar `group(...)`** — `test_vector_channels_surface`,
`test_frontier_reports_des12f`, `test_abstract_function_surface_fase1`,
`test_frontier_reports_collect_simplify_des12f`, `test_dec15_provenance_surface` e
`test_algebra_fundamentos_road_surface`. Seus checks ficam atribuídos ao último grupo ativo no log.

### `simbolos` (`test_symbol_identity`)
Por quê: identidade atômica é a base de tudo — symbol tem nome, é distinguível de número e de produto.
Casos: `symbol("x")` → `is_symbol`; `"xy"` ≠ `x*y` → permanecem distintos; chamadas repetidas
→ `expr_equal` true ("symbol() determinístico (sem estado global)").

### `inteiros_arbitrarios` (`test_arbitrary_precision_integer`)
Por quê: D7 (inteiro arbitrário, opção B) mudou o teto do tipo; o bloco existe para validar contra
**oráculo independente** — a extensão `__int128` do compilador (silenciando `-Wpedantic` apenas no
bloco, "como já faz src/core/rational_value.cpp").
Casos (entrada → esperado → por quê):
* `LLONG_MAX * LLONG_MAX` → não cabe em `long long`, e o decimal bate **dígito a dígito** com `__int128`.
* `divmod` de 30 dígitos por 7919 → identidade `a = q*b + r`, resto `|r| < |b|`, e resto acompanha o
  sinal do **dividendo**.
* `gcd` coprimos/Euclidiano/`(0,0)`/sinais mistos → 1, 42, 0, valor absoluto ("convenção documentada").
* `+2^63` → sai por impressão decimal e `to_long_long()` é **recusado** (`EXPECT_REJECT`) — "converter
  +2^63 para long long lança em vez de truncar".
* Parsing: `from_decimal("")`, `"-"`, `"12a"`, `"+"` e `divmod(Integer{0})` → todos recusados.
* Pureza/imutabilidade: soma não altera operandos; `base.pow(3)`/`pow(4)` não contaminam a base;
  hash consistente para valores iguais.

### `numeros` / `construcao` / `funcoes` / `hipoteses`
Por quê: o dump canônico é o contrato de FORMA (M4/D4). Casos: `check_dump(N(3), "3")`,
`check_dump(1/X(), "mul(1,pow(x,-1))")` — divisão é representada como potências, não como nó novo;
`count_nodes(pow(add(x,1),3)) == 5`; `sqrt(x)` é `NodeType::Pow`; `pi()` é `Constant`. Em `hipoteses`:
consultas `has_positive/has_nonzero/has_real`, pureza (`with()` deixa a original intacta, conjunção
gera terceiro valor) e os dois pins DEC-01(B): `rational_equivalent(x/x, 1)` prova e publica
`Nonzero(x)`, enquanto `equivalent(x/x, 1)` **bool** mantém o contrato estrito D01 intacto.

### `contrato_stub` (`test_stub_contract`)
Por quê: o nome histórico é herdado da era esqueleto, mas o comentário declara a virada — *"Fase 3:
expand/factor/simplify racionais são REAIS — as assersões fixam valores dourados (fontes: CSV
A01–A07, algebra_old expression_expand/factor/collect), não mais identidade"*.
Casos: goldens extraídos para helpers (para caber no teto de corpo): `expand((x+1)^3)` = binomio à
mão; `factor(x²−5x+6)` = `(x−2)(x−3)` com round-trip exato; `trig_expand(sin(x+y))` (T01 da matriz
old); `trig_reduce(sin²)` → ângulo duplo; `numerator(1/x)==1 && denominator(1/x)==x` ([ALG-01/T01],
extração real). `[regressão API-apart]`: antes um pin fixava "apart recusa irredutível"; hoje
`apart(1/(x²−1))` fecha em `1/(2(x−1)) − 1/(2(x+1))` **por fatoração sobre Q**, conferido com
`rational_equivalent` contra a referência escrita à mão.

### `estrutura`
Por quê: endereçamento e substituição sem avaliação implícita. Casos: `length` conta fatores do
produto; `part(..., position(9))` fora de alcance → nulo; gr-F8: `substitute(x², x, 3)` → `pow(3,2)`
(aplica, não avalia) e `expand(substitute(x²−1, x, 1)) == 0` EXATO.

### `motor_e_status` (+ gate `catalog_synchrony_gate`)
Por quê: o transform precisa ter diagnóstico estável. Casos: três conjuntos predefinidos → 6 regras;
sem regra aplicável a forma é preservada e o motivo de parada é `FixedPoint` com nome estável;
`RuleResult` distingue "aplicada" de "não aplicada"; motivos incluem `cycle-detected` e `time-budget`;
`union_of` combina conjuntos disjuntos por RuleId. O gate de sincronia enum↔catálogo existe porque
*"adicionar um valor ao enum nao obriga a tocar o catalogo"* — ele exige nomes únicos e cobertura
mínima das famílias canônicas (`expand`, `factor`, `factor_terms_list`, …). Dentro dele rodam os pins
`[META-LEGACY]`: versão fixada em `0.3.0`, build não se declara mais esqueleto, `Operation::Expand` e
`Operation::Length` reportados funcionais por probe.

### `pureza`
Por quê: contrato funcional C1. Casos: `expand` não consome nem invalida o argumento (re-expansão
estável); chamada repetida determinística; contagem de nós comparada contra **valor independente**
(`count_nodes(X()) == 1`) — o comentário justifica: "`count_nodes(e) == count_nodes(e)` só prova que a
função é determinística — e mesmo assim trivialmente"; cadeia `factor(simplify(together(apart(...))))`
deixa `format(source)` idêntico.

### `semantica_tipada`
Por quê: "nada de strings na representacao". Casos: `rational(2,4)` armazenado reduzido; `rational(4,-2)`
com sinal no numerador; `fn_kind` é enumerador; `Expression()` padrão é nulo e custa zero nós.

### `funcoes_e_composicao`
Por quê: lambda/apply são VALORES (guardáveis, comparáveis). Casos: `apply_function` acrescenta o nó
Apply e o argumento sem reduzir; beta-reduction não existe nesse caminho (`!expr_equal(applied, 3²+1)`);
`map_terms/compose/fixed_point` com identidade devolvem a entrada; gr-F8: `expand(substitute(x²+x, x, 7))
== 56` EXATO e `substitute` é idempotente.

### `padroes_e_regras`
Por quê: padrões como valor + matcher real. Casos: `_`, `___`, `_Add`, alternativas, opcionais;
predicados **nomeados** carregam identidade comparável (D9); decisão de três valores —
`pattern_equality(anon, anon)` → `Indeterminate`, identificado vs anônimo → `Indeterminate`, identidades
distintas → `Different` (nunca "diferente silencioso"); matcher real com ligações (`{p->x}` impresso pelo
formatador); `replace_all` estabiliza em ponto fixo; `replace_part(...,0,...)` troca a raiz;
`bound(p)` ausente devolve Expression nula e `pow(nulo, 2)` é RECUSADO ("NULO nunca entra como operando").

### `definicoes_e_avaliacao`
Por quê: `lhs -> rhs` (imediato) vs `lhs :> rhs` (atrasado) e tabela imutável. Casos: `rule_immediate`
independe das ligações; `rule_delayed` não executa antes do casamento; `with_rule` agrupa por símbolo
preservando ordem de tentativa; nos estruturais (`Pow`) nada despacha e o motor declara estabilização
honestamente. Nota registrada no código: a **invocação** do lado atrasado não é verificável enquanto o
dispatch não casa — o comentário marca onde o check nascerá.

### `avaliacao`
Por quê: cabeçalho tipado, retenção de argumentos por enumerador, atributos imutáveis, limites
centralizados. Casos: `expression_head` definido até para nó nulo; `HoldAll` consultável e não
atravessável por `evaluate_numeric`; `SymbolAttributes.with/without` puros; `ResourceLimits` detecta
estouro de orçamento com nome (`node-budget`).

### `operacoes_funcionais` / `apply` / `map_por_niveis` / `part_enderecos`
Por quê: listas como valores da AST; Map-atenta-elementos vs Apply-atenta-argumentos; níveis e endereços
são valores tipados. Casos relevantes: `nest_list` devolve inicial+n etapas (contrato n+1); `fold_left`
acumula sem simplificar; `apply_at_levels` com `LevelSpec{1,true}` vence a descida (raiz qualificada);
`map_thread` desalinhado → ausência (null); extração real gr-F3 — `position`, `from_end`, `all`, `span`
inclusivo, `span(2,1)` → seleção vazia (não erro), fora dos limites → ausência estruturada "nunca neutro
mágico", `part_path` aninhado e caminho que atinge átomo → ausência.

### `simplificacao_opcoes`
Por quê: custo/escopo/limites como valores montáveis. Casos: `node_count_cost` prefere forma menor e
não estoura com critério ausente; `with_penalty` altera o critério; preset `Extended` ⊃ `Automatic`;
`simplify(x²+2x+1)` troca pela forma mais barata **SEM mudar o valor** (`equivalent` true e árvore
diferente); `refine(sqrt(x²), positive(x)) == x`; geração de candidatas determinística.

### `contratos_feedback` / `contratos_pendentes_feedback` / `contratos_dos_feedbacks_anteriores`
Por quê: itens do feedback de revisão viraram contratos verificáveis (invariantes de construção 3.1,
cabecalho extensível D6, beta por `apply_term` D10, domínio junto do valor 3.5, resultados estruturados
5.2/5.3, três categorias de falha 3.3, despacho por definição 3.7, casos extremos de Index 5.5,
gerador D2). Casos-chave: `node_invariants_hold(rebuild(Pow,{X()}))` false (Pow com um operando viola);
`cancel_with_domain` devolve forma **+** `Nonzero(x-1)`; gerador produz `x#0`, `advance()` devolve
sucessor imutável e `generate()` **não** consome o gerador; colisão impossível por construção —
`EXPECT_REJECT(symbol("x#1"))` **e** `EXPECT_REJECT(Identifier{"x#1"})`, com justificativa explícita de
que o marcador é recusado na RAIZ do tipo e de que `EXPECT_REJECT` cobre os dois modos de compilação
(A2). No terceiro grupo: variantes defensivas (`try_rational` distingue "não é Rational" de "é zero"),
repin D7 — `2^63` "deixou de ser inrepresentável e passou a ser um número comum", então o que fica é
verificar que o valor saiu CERTO; comparação `LLONG_MAX/3 < LLONG_MAX/2` exigindo aritmética de 128
bits; `position/from_end(0|-1)` recusados; nomes reservados (`sin`, `add`, `pow`, …) recusados em
`custom_function`, com o catálogo derivado do mesmo switch que imprime ("uma única verdade sobre nomes").

### `calculus_superficie` (`test_calculus_surface`)
Por quê: superfície de Calculus do tutorial Wolfram; blocos grandes foram realocados para helpers
(`calculus_integrate_options_checks`, `xdo03_regiao_block`, `calculus_series_surface_checks`) para
respeitar o teto de linhas — comentários registram que statements foram movidos VERBATIM e na MESMA
ordem, "nenhuma verificacao/mensagem muda".
Casos: produto+cadeia `d(x·sen x²)` conferido por golden escrito à mão; ordem zero é identidade legítima
e ordem negativa em `differentiate` é recusada; `[L4] ∫x·sen(x²) = −cos(x²)/2 + C` por substituição
direta (o contrato antigo de ausência estava "matematicamente desatualizado"); repin `[DEF-EVAL]`
`∫₀¹x·sen(x²) = (1−cos1)/2`, conferido por u=x² à mão e SymPy; opções tri-estado
(`ConditionPolicy`/`ConstantPolicy`) com ausência honesta para `e^(x²)`; `[XDO-03]` integração iterada
fecha `1−cos(1)` por FTC-exata; divergência/condicional são estados nomeados; limite bilateral/direcional
com direcao enumerada; residual `O` é nó Fn com nome `"O"`; operador de derivação como valor
(`derivative(f,list(1))`, ordens recuperáveis, ordem total); pins `[META-LEGACY]`: `Differentiate` e
`Limit` são REAIS (probe medido).

### `lacunas_do_nucleo`
Por quê: revisar §A do núcleo apontou lacunas — valores estendidos, função indefinida, forma inerte,
casos condicionais. Casos: `+∞`/`−∞`/`Indeterminate` são `Extended` (fora de `Rational`);
`custom_function` usa `Identifier` e não polui o catálogo (`FnKind::None`); `inactive ≠ hold`;
`piecewise` com pares + padrão. Limitação registrada (D15): relações lógicas não existem em nível
`Expression`, então condições são funções com identidade atômica — "o que ja e verificavel".

### `solver_superficie`
Por quê: taxonomia da página de índice no eixo exato, com projeções. Casos: equações são `Expression`
(D15 fechado nesse nível) e o dump relacional é estável; `root_of` tem tipo próprio e invariante;
`x²−1` fecha em duas soluções sob domínio Real/Radicals com `failure == None`;
projeções `solve_values`/`reduce_equations`/`find_instance` espelham o núcleo; helper
`check_numeric_projection` fixa gap F10 fechado (duas testemunhas reais com cota provada + canal de
falha tipado).

### `limitacoes_conhecidas`
Por quê: comentário explícito — *"ESTAS ASSERCOES FIXAM LIMITACOES ATUAIS, nao contratos … falha aqui
significa 'decisao avançou', nunca 'regressao introduzida'"*. Casos: comutatividade provada pela forma
canônica (D3/D12 avançaram); `sqrt(x²)=x` vale sob `positive(x)` e **não** é afirmada sem hipótese.

### `cobertura_simbolos`
Why: every symbol declared in the header must be exercised. The gate that used to prove it
(`tools/api_coverage.sh`) was removed with the `tools/` tree; the requirement stands and is checked by hand.
Casos: catálogo completo fecha ida-e-volta nome↔enumerador (17 entradas); classificadores
(`is_constant`, `is_operator`, nomes de `NodeType`/`HeadKind`/`ExtendedKind`); constantes `e`/`i`;
`igcd` sem transbordar; `limit_nested`/`limit_multivariate` seguem o contrato de ausência; helper
`check_transcendental_roundtrips` inclui `[DEC-06=B]` — `sec/csc/sech/csch` são `pow(fn,−1)` "sem
enumerador novo", shape público é exatamente a convenção do header.

### `contratos_do_ultimo_ciclo`
Por quê: correções derivadas da revisão da documentação. Casos: ordem negativa recusada em
`differentiate` e `derivative_of` ("não vira integral silenciosamente"); variável composta
(`d/x² quanto a sen(x)`) → 0 pela regra do símbolo; `IntegrationResult` fora da tabela reporta
`NotSupported`; os quatro nomes de `ConditionPolicy` conferidos em tabela; helper
`check_bounded_value_conversion` (DEC-07=B) fixa `approximation_of ≡ to_approximation`, leitura
defensiva `trusted_value` devolvendo ausência tipada "sem zero mágico".

### `ordem_estrutural_total`
Por quê: comentário-dedicatório — *"candidate_forms promete desempate determinístico, e
deterministicidade só significa algo se existir uma RELAÇÃO TOTAL sobre árvores. compare_values é
numérico (NotComparable na maior parte dos casos) e expr_equal responde só sim/não — daí
structural_order()"*. Casos: reflexividade/antissimetria/transitividade numa amostra de 15 formas
(inclui token gerado, aproximado, NaN, `root_of`); ausência ordena antes de tudo e nulos empatam entre
si; racionais de 30 dígitos comparam por valor exato; payload aproximado entra na ordem (enquanto
`==` estrutural ignora — descompasso **documentado, não bug silencioso**); identidade compara por texto
com origem como desempate; ordenar é independente da ordem de entrada ("base do desempate auditável").

### `fronteiras_de_contratos`
Por quê: ambiguidades resolvidas por tipo precisam de fronteira testada. Casos: `proven_empty()` —
conjunto não-vazio nunca é ausência provada; `Complete`+sem falha+vazio = insatisfazível PROVADO,
distinguível de `Unknown` ("lista vazia sozinha não prova nada"); `compose_functions(outer, inner)`
deixa inner interno na árvore; `nest_list` em n=0 devolve 1 item; `series(..., order 0)` aceito e
order negativa recusada ("fase 4b: sem Laurent"); quociente polinomial com líder simbólico → AUSÊNCIA
("condição viaja depois"), resto de divisão exata → zero legítimo.

### `matrizes_como_valores`
Por quê: retangularidade na construção, índice base 1, imutabilidade. Casos: `from_rows` irregular e
coordenada 0/fora → recusa; `try_at` → ausência; `with_entry` não toca a origem; traço de I₂ é
`add(1,1)` — *"a soma so colapsa quando houver forma canonica"*; repin ROAD-002/SYM-005: `matmul` aplica
fold canônico estrutural e `A·I` preserva entradas; nó autodescritivo [BUG-07]: matriz vira
`Matrix(r,c,dados)` com `try_matrix` reconstruindo e recusa para escalar/larguras irregulares;
`from_function` visita cada célula uma vez.

### `exatismo_versus_ponto_flutuante`
Por quê: cabeçalho explica o experimento e sua fronteira — iteração `x ← frac(3/2·x)` partindo de 1;
"Não ha como comparar o trajeto EXATO com double hoje … Entao este grupo fixa o que JA e verificável".
Casos: 1000 passos exatos permanecem em `[0,1)`; denominador cresce ~1 bit/passo (63/97/501/1001 bits
medidos); `2^63 → to_long_long()` recusa; sensibilidade dentro do double — 1 ULP vira diferença visível
em ≤60 passos, argumentando "por que 'Converged' sem cota seria mentira".

### `eixo_numerico_declarado`
Por quê: comentário — *"o que existe é TIPO e motivo estruturado. Estes testes fixam as garantias que
já valem (defaults coerentes, ausência explícita, traps) sem fingir algoritmo"*. É o maior grupo do
arquivo. Casos: nomes diagnósticos de todos os enums novos (`BoundKind`, `NumericStatus`, `SumMethod`,
`OdeMethod`, `Consistency`, `MatrixStatus`, `ConstraintSense`, `LpStatus`); `Approximation` sem
`BoundKind` não se declara utilizável, cota zero com prova = EXATO; defaults coerentes entre os dois
orçamentos de recursão; quadratura converge com cota `Estimated`; EDO fora do escopo RK4 → ausência com
motivo; interpolação fora dos nós é recusada ("extrapolar em silêncio"); `default_zero_test` decide
literal e devolve `Unknown` para símbolo; escada F8 de unicidade; MAT-01 — LP com bounds fecha
`Infeasible` **provado** via fase 1 (pin que era de ausência); linalg decide Bareiss/det/inverse/eig
exatos em grau 2.

### `multiplas_solucoes_com_stub`
Por quê: cabeçalho-longo enumera as três coisas fixáveis antes do algoritmo: FORMA (SolutionSet é lista
ordenada de linhas com uma ligação por incógnita), ORDEM DETERMINÍSTICA (via `structural_order`) e
AUSÊNCIA vs MULTIPLICIDADE. As soluções são **fixtures escritas à mão**, marcadas como tal. Casos:
alinhamento linha×incógnita; substituição linha a linha nunca produz ausência; embaralhar+normalizar
coloca `−1` primeiro; `solve` é puro (duas chamadas idênticas); `x²−1` fecha em `{-1,1}` REAL; linhas
repetidas não são fundidas pelo container ("colapsar aqui perderia multiplicidade real").

### `cobertura_simbolos_declarados`
Por quê: tipos de resultado construídos diretamente (defaults dos chamadores) e métodos de consulta que
antes eram alcançados só indiretamente. Casos: `CoefficientRule`, `FactorEntry`, `DomainRestriction`,
`TransformOptions` (max_iterations 32), `LimitOptions`; `Rational::is_one/is_integer` olhando
denominador; `Numeric::compare` com tolerância nomeada (nem tudo vira igual); `Node` nu expõe payload;
`Head` estrutural/funcional/simbólico "não finge ser estrutural".

### `formatacao_decimal`
Por quê: cabeçalho — substituir `"%.*f"` por aritmética inteira só é defensável com as bordas fixadas;
"se um dia voltar o snprintf como caminho principal, alguém precisa ver isto falhar primeiro". Três
helpers (corpo ≤15 linhas por faixa, FLG-01). Casos: zero com casas; sinal antes dos dígitos; casa zero
suprime separador; `1/3` truncado; arredondamento atravessa a unidade (`0.9999999 → 1.000000`);
NaN/±inf rotulados; dump mantém `~` distinguindo aproximado de exato; `format_into(Assumptions)` casa
com `format`.

### Pins de superfície additivos (lotes recentes)
Estes grupos seguem o padrão declarado nos comentários: **"surface exercita, módulo julga"** — o esperado
matemático vive no módulo dono e aqui só entram nomes, aridades, dumps e recusas nomeadas.

| grupo | lote citado | o que fixa |
|---|---|---|
| *(sem `group`)* `test_vector_channels_surface` | N4=A, XDO-01/XDO-02 | canais vetor: um item por elemento do List; entrada sem List → `InvalidArgument` estruturado; lista vazia → completo, zero componentes |
| *(sem `group`)* `test_frontier_reports_des12f` | DES12-F | sucesso espelha a API pura byte-a-byte; recusa NAMED (`not_rationalizable`, `no_unique_symbol`); [SHC-195] `factor_report` espelha `factor()` nos dois overloadings |
| *(sem `group`)* `test_abstract_function_surface_fase1` | [ABSTRACT] QV2-7..10 | fábrica `F()` com identidade, zero args, fora do catálogo; colisão com `sin` RECUSADA |
| *(sem `group`)* `test_frontier_reports_collect_simplify_des12f` | DES12-F sub-lote L2 | `collect_report` variável composta → `non_atomic_variable`; `simplify_report` entrada nula → `null_expression` |
| `dec33_o1_function_predicate_surface` | DEC-33 Q1/Q4 | append-only de `PredicateKind` (Periodic=9, Injective=10, Increasing=11, Decreasing=12); claim global SEM escopo recusado nomeadamente |
| *(sem `group`)* `test_dec15_provenance_surface` | DEC-15 / BUG-17 | `solve_values_with_status`/`find_instance_with_status` publicam status além do valor (prova × recusa × busca parcial) |
| *(sem `group`)* `test_algebra_fundamentos_road_surface` | ROAD-007..010 | det simbólico por cofatores; resultante/discriminante conferidos **à mão**; `SquareFreeResult.parts` tipadas |
| `series_integracao_surface` | SER-CROSS-I / SER-COEFF | `integrate_series` sobe ordem em +1 com residual `O(x⁵)`; `series_coefficient(-1)` recusado |
| `series_sum_surface` | DEC-32 / SER-SUM | três `SeriesSumStatus` na ordem autorizada; divergente → `value` NULO "jamás número"; família fora → `RefusedOutOfFamily` |
| `derivative_orders_canal` | BUG-05b/DEC-24(3) | `try_derivative_orders` lê ordens exatas com `failure == None` |
| `ode_exact_superficie` | EDO-006.1/.5 | classe com nome estável; `y'=x` resolve com prova de resíduo; canal IVP com `determined`/`inconsistent` distintos |
| `special_function_superficie` | EDO-008 | descritor consultável; `special_derivative` aplica a regra do descritor; classe `SpecialODE` (Bessel) com prova de resíduo |
| `composition_canal_falha` | BUG-11 (=F13)/DEC-24(5) | `*_with_status` reportam sucesso explícito e recusas nomeadas (`map_thread_operand_not_a_list`, `select_null_expression`) |
| `composition_canal_falha_b11b` | BUG-11b | contagem de passos exata; `compose_empty_step_list`, `nest_list_negative_times`, `fold_left_null_operation` |
| `bridge_matriz_autodescritiva` | BUG-07 (=F9) | `try_matrix_report` nomeia List-sem-tag em vez de reler calado; publica matriz da forma autodescritiva |
| `replace_part_d_index` | BUG-07 | `replace_part(Index)`: base 1 canônica, `position(1)` é a raiz, `from_end(1)` conta do fim |
| `bug05c_canal_parciais_mistas` | BUG-05c (=F6/c) | parciais mistas legíveis por `try_mixed_partial`; operador só-de-ordens recusado |
| `odo_rmult_enum_append_only` | EDO-R-MULT / DEC-35 | **REGRA-PIN-ATÓMICO**: legados 0..6 bit-a-bit intactos e os sete nomes kebab congelados — "string pública é âncora citada por docs/tests (R3/R4)" |
| `dec48_matrix_arithmetic_surface` | DEC-48 censo #1 | `matrix_add/sub/scale/negate/commutator`: nomes e aridades (REGRA-PIN-ATÓMICO com o header) |
| `shc156_sync_posicional` | SHC-156 sync pós-SHC-150 | DAG compartilhado: troca posicional-única por ordinal NÃO toca o irmão reusante; paridade `Position(n) ≡ FromEnd(size+1−n)`; contraste — `replace_all` mantém substituição MÚLTIPLA por design-distinto |
| `shc205_apply_term_surface` | SHC-205 | `apply_term_with_status` abaixo do teto beta reporta sucesso com a forma observável; keeps the public symbol referenced by a test (the coverage gate that used to enforce it left with `tools/`) |

---

# tests/usage_scenarios_test.cpp — fluxos de uso ponta a ponta

Suíte registrada como `usage_scenarios`, família `scenarios`. Cada cenário roda dentro de
`scenario(nome, corpo)`, que chama `group(nome)` e captura exceção inesperada informando o cenário
(mesma lógica de `run`, adaptada aos dois modos de compilação). Cabeçalho do arquivo é a declaração de
intenção citada na introdução, incluindo a "consequência honesta": os cenários fixam o CONTRATO DO
FLUXO; "quando um algoritmo real entrar, o que muda aqui é só o lado 'esperado futuro' … nada de
estrutura muda".

Ordem literal do orquestrador (`symmath_suite_usage_scenarios`), com o porquê de cada cenário:

### `cinematica_1d`
Fluxo mínimo completo: montar `h(t)=15+20t−5t²`, derivar, achar o apogeu, avaliar. Esperado:
`differentiate` real → `20−10t` (fase 4a, conferido por `equivalent` contra fórmula escrita à mão);
`solve(v=0)` → `t=2` com `SolveStatus::Complete`; referência exata `Integer{2}` disponível no núcleo
(D7). Por quê: provar que a cadeia "modelo físico → resposta" é executável sem olhar o header.

### `pipeline_de_fracao`
`apart → together → cancel_with_domain` sobre `(x²−1)/(x−1)`. Esperado: pipeline devolve expressão,
nunca nulo; condições viajam no mesmo valor (`Assumptions`), "sem saída lateral"; `factor_terms_list`
separa conteúdo 6 e primitivo `x²`; `degree` reporta grau ou declara explicitamente que não é
polinômio.

### `expand_fator_roundtrip`
O "teste de aceitação do passo 1 do roadmap": `(x+1)³ → expand → factor` executável ponta a ponta.
Comentário declara o gate futuro: quando houver forma canônica (D12) e fatoração real, a linha passa a
ser `equivalent(factor(expand(p)), p)`; hoje só se fixa que o loop é executável.

### `regras_de_usuario`
Usuário define regras sem registro global. Esperado: tabela construída POR VALOR (`with_rule` copia);
regras indexadas por símbolo e isoladas; motor conta passadas executadas; conclusão limpa não carrega
falha estruturada; `LevelSpec` (`at_depth(1)`) parametriza o percurso sem alterar a tabela —
"separação onde/quais".

### `padroes_tres_valores`
Predicados com identidade: `pattern_equality(named, named)` não é `Different`; fecho sem identidade
devolve `Indeterminate`, "nunca 'diferente' silencioso". Por quê: casar sem identidade comparável é a
fonte clássica de matching errado.

### `renomeacao_alfa`
Aplicar lambda à variável em conflito exige renomear. Esperado: `lambda` tipada; tokens GERADOS
(`x#0`, `x#1`) diferem do símbolo original e saem de gerador determinístico sem estado global;
`EXPECT_REJECT(symbol("x#1"))` — "usuário não consegue escrever o marcador do gerador (colisão
impossível)".

### `caminhos_de_erro`
Divide recusa e estado: `EXPECT_REJECT(position(0))` (lança na construção, "não falha depois"),
`custom_function("sin")` (nome reservado), `add({X(), Expression()})` (ausência é retorno, não
operando), `differentiate(x,x,-1)`. Entrada válida mas não suportada sai como ESTADO: repin `[CPL-08]`
— `sin(x)/x` agora TEM método (esmagamento estrutural por fator principal), `Exists` com valor 1 e
`FailureKind` não fabricado. Fecha com `ResourceLimits` padrão sem relógio → "determinismo garantido
(C1)".

### `formas_inertes`
`hold` preserva forma sem avaliar; `inactive` é nó próprio cujo dump revela o involucro
("transparência para diagnóstico"); `piecewise` aceita pares, e pares incompletos são recusados na
construção.

### `inteiros_grandes`
Magnitude fora de 64 bits circulando pelo fluxo algébrico (D7): `-2^63` ainda cabe em `long long`;
coeficiente grande entra na árvore normal; fração própria mantida EXATA e "normalização não colapsa
fracamente" a fração.

### `caminho_numerico`
Incerteza no TIPO, não em float solto: `bracketed_root` de `x²−2` converge com `BoundKind::Rigorous`
(prova junto à estimativa); varredura fabrica dois intervalos reais; integral numérica reporta
`Estimated` — "nunca Rigorous fingido".

### `hipoteses_e_politicas`
Política viaja com a chamada, "sem configuração global": `ConditionPolicy::RejectConditional` +
`Assumptions` alimentam `integrate`; ausência de implementação vem como motivo estruturado;
`reduce_equations` devolve afirmação lógica coerente com `cond_*`.

### `series`
Ponto finito vs infinito como metadado (`expansion_point` mutável de propósito, com NOLINT explicando);
fase 4b: `normal_series` devolve a Maclaurin de `eˣ` sem residual (golden à mão `1+x+x²/2+x³/6`);
`truncate_to_order` mantém só expoentes < ordem e deduplica o `O` já presente.

### `projecoes_do_solver`
Um núcleo, três projeções sobre `x²−1`: `solve` fecha exatamemte, `solve_values` projeta `{-1,1}`,
`find_instance` devolve testemunha real, `reduce_equations` usa o MESMO vocabulário de status.

### `derivada_como_valor`
Operador diferencial como VALOR: `derivative_of`, `derivative_term`, `total_order`,
`derivative_orders`; derivada mista soma as ordens. Cenário também exercita OS DOIS caminhos de
core/trap.hpp: `reject()` (parâmetro mal-formado) e `reject_overflow()` (`Integer*Integer → to_long_long`
recusa em vez de truncar) — "ambos são verificados aqui, não apenas mencionados".

### `pureza_sob_uso`
Três rodadas de pipelines pesados (`expand/simplify/factor`, `truncate/taylor`, `map_terms`) deixam
`format(source)` e a contagem de nós idênticos — "sem cache mutável implícito".

### `orcamento_embarcado`
Preço de memória ANTES de gastar: nó atômico custa >100 bytes ("não é 'um nó grátis'"), expressão
ausente custa 0, literal ~2^80 cobra o excedente, footprint escala com a estrutura; teto de memória é
detectado antes da alocação e a comparação não é off-by-one; motivo tem diagnóstico próprio
(`memory-budget`); `0` = sem teto, comportamento desktop preservado.

### `impressao_sem_alocacao`
Formatador de visor de calculadora (A4/D2): `format_into` devolve tamanho exigido; capacidade 0 serve
para sondar; buffer insuficiente NÃO produz output parcial silencioso; buffer exatamente dimensionado é
aceito (off-by-one do terminator); string terminada corretamente "para uso em C seguro".

### `armadilhas_de_cas_embarcado`
Cabeçalho cita a origem: "Revisão do código de um CAS de calculadora (symbolic4, MIT) revelou padrões
que este projeto precisa ter como GARANTIA testada, não como intenção". Quatro pinos: (a) nomes têm
limite EXPLÍCITO `Identifier::max_length` — acima disso é RECUSADO, nunca truncado em silêncio;
(b) ordenação exata — inteiros além da precisão de double e duas frações próximas distinguíveis "double
colapsaria as duas em 1.0"; (c) igualdade sem efeito colateral (predicados não têm propriedade de
memória); (d) normalização não destrói a entrada (`expand`/`simplify` devolvem valor novo).

### `torre_numerica`
Modelo de números: complexo é par de REAIS exatos (inclui `sqrt(2)`); dump `3+4i`, `3-4i` e imaginário
zero colapsa para o real; partes acessíveis por função dedicada e não-complexo devolve ausência "em vez
de lixo"; ordenação tipada — complexo devolve `NotComparable` "em vez de order mentirosa"; D17 vale
também para complexo (parte nula recusada); nome reservado `complex` recusado em `custom_function`.

### `valor_aproximado`
"A única porta de entrada de double (D29)": `Numeric` carrega o double; a fronteira é visível —
`0.1+0.2 != 0.3` e o tipo NÃO esconde isso atrás de `==`; comparação exige tolerância explícita
(`approximately_equal` com 1e-20 recusa); `to_string(4)` com precisão declarada; na árvore o valor é
ilha aproximada (`is_approximate`, dump `~0.500000`) e `numeric_value_of` de não-aproximado devolve
neutro, não lixo.

### `abstract_paridade_superficie_qv2_8`
Superfície da fatia QV2-8: `even/odd/periodic` declarando sobre função abstrata ou aplicada
(`periodic` guarda T no campo `lhs` existente — "zero struct nova"); `has_even` casa entre formas
aplicada/abstrata; recusas nominais `[ABSTRACT-S2F P1/P4]`: paridade sobre símbolo comum (colisão com
inteiros pares), predicado contra identidade de catálogo (`sin` é ímpar — "contradizer identidade
conhecida jamais calada"), período zero e negativo recusados.

---

# tests/physics_scenarios_test.cpp — problemas físicos de verdade

Registrado como `physics_scenarios`, família `scenarios`. Estrutura declarada no cabeçalho (três partes
por cenário: construção pública, verificação INDEPENDENTE, asserção sobre o que o esqueleto devolve
hoje). Helper local `close(left, right, relative)` faz comparação relativa — *"os valores de referência
vêm de fórmulas fechadas calculadas neste arquivo, independentemente do SymMath"* (M1 na prática).

### `lancamento_vertical`
Entrada: `h0=12`, `v0=25`, `g=9.81` escritos como `number`/`rational` (nada de float na árvore).
Esperado: `h(t)` é soma tipada; `differentiate` devolve expressão; ordem zero é identidade legítima;
referência física calculada fora (`t_apogeu=v0/g`, `h_max=h0+v0²/2g`, queda
`(v0+√(v0²+2gh0))/g`) é internamente coerente; `solve(h=0)` devolve o PAR de raízes radicales EXATAS
(Fase 5a); ordem negativa em `differentiate` é recusada. Por quê: a física é conferida por fora porque,
na época do cenário, differentiate/solve eram esqueleto.

### `periodo_de_mola`
`T = 2π√(m/k)` construído com constante exata do núcleo; estrutura conferida (Mul, ≥4 nós) e o valor
numérico fica do lado da verificação independente (`2π√(2/50) ≈ 1.2566370614`; o comentario explicita que
`√(2/50)=0.2` exato → conferido, não presumido). Extra: `compare_values(1/2, 2/3)` ordena por valor
exato e complexo×símbolo devolve `NotComparable` — "resposta explícita, não palpite".

### `juros_compostos`
`A = P(1+r/n)^(nt)` com expoente inteiro — caso onde o núcleo é exato. Montante comparado contra o
valor financeiro de referência; e sem simplificação `1+r` continua árvore, o que o comentário declara:
"registrar isso evita esperar forma canônica cedo demais".

### `area_sob_parabola`
Integral definida numérica de `x²` de 0 a 3: convergida com intervalo preenchido (Simpson ligado),
cota estimada ≤1e-7, valor dentro de `[9−1e-7, 9+1e-7]` (M-HOST). Referência `∫₀³x²dx = 9` conferida
por fora; e a árvore simbólica continua imprimível (`format(pow(x,2)) == "pow(x,2)"`).

### `serie_de_taylor`
Metadados da consulta (`variable`, `order`) e residual tipado; fase 4b: `normal_series(series(eˣ,x,4))`
é REAL e bate com a Maclaurin dourada à mão `1+x+x²/2+x³/6` — "sem inventar termos".

### `limite_classico`
Repin `[CPL-08]`: `sin(x)/x → 1` resolvido por esmagamento estrutural, `failure == FailureKind::None`,
`resolved()` true; direção tipada `0+` também vale; a referência numérica é conferida fora.

### `sistema_linear_2x2`
Matriz imutável + Cramer em aritmética exata local: det=5, `x=7/5`, `y=6/5`. Esperado:
`linear_solve` prova posto total e consistência (Fase 5a) com valores EXATOS; `inverse` prova
invertibilidade (det≠0); `transpose` devolve valor novo sem tocar a origem.

### `identidades_polinomiais`
Coeficientes e grau pela API; `degree` "responde com struct, jamais com bool mudo"; coeficiente real via
camada canônica; substituição estrutural (gr-F8): colocar `x=4` dentro do produto troca o símbolo sem
avaliar aritmética; divisão polinomial exata `x²/x = x`.

### `conversao_angular`
Meio giro como `rational(1,2)·pi`; referência `π/2` conferida numericamente; hipótese de positividade
consultável. Registro honesto importante: `nonzero(0)` NÃO é recusado hoje — "a fábrica assume que a
validação semântica é do motor. Registrar isso aqui evita que alguém leia a API e conte com rejeição
que não existe".

### `progressao_geometrica`
`nest_list`/`nest` pela superfície funcional (contrato n+1); forma fechada `S=(1−r⁴)/(1−r)=15/8`
conferida fora; contagem REAL de nós da soma parcial (9 nós) — comentário explicita a aritmética da
contagem; ordem estrutural mantém determinismo de desempate.

### `numeros_complexos`
Consumidor externo da API de complexos, com conferência independente contra `std::complex<double>`:
`|3+4i|=5` EXATO (CX-14 old); `(3+4i)²` fecha com tolerância canônica `tol_complex` (M2);
`z·conj(z)=|z|²=25` comuta após fechamento (CM02/CX-14 old).

### `cilindro_plano_inclinado`
Tradução passo-a-passo da referência Mathematica do usuário (citada integralmente no comentário):
kinetic/potential/lagrangiana/momento/hamiltoniano/equações/DSolve. Convênio documentado: `x'[t]` entra
como átomo dedicado `xd` e o DSolve é DECOMPOSTO em integrações manuais, pois "a API ainda não tem
funções de tempo x[t]/ODE simbólica". Os esperados foram derivados À MÃO e aqui são CONFERIDOS por
`equivalent()` e amostragem numérica dupla. Sub-blocos:
* `cilindro_momentum` — `D[L,xd] = (3/2)m·xd`.
* `cilindro_isolar_velocity_gap` — **[F1 sub-lote, missao_solver_engine]** gatilho do plano FECHADO:
  `Solve[p=(3/2)m v, v]` devolve Replacement único sob `Nonzero(lider)` publicada (grau-1 paramétrico
  F1-2; DEC-09=A coerente). Verificação POR PROVA racional (`rational_equivalent`), porque
  "equivalent() público é apenas estrutural e não fecha formas distintas"; resíduo `(3/2)m·root − p ≡ 0`
  também por prova — exemplo vivo de A5/M3.
* `cilindro_hamiltoniano` — `H = pv − L|_{xd=2p/3m} = p²/(3m)+mg(L−x)sinθ`, conferido e de novo após
  `full_simplify` (o `FullSimplify` da referência).
* `cilindro_equacoes_hamiltonianas` — `x'=∂H/∂p=2p/(3m)` e `p'=−∂H/∂x=mg sinθ`.
* `cilindro_solucao_com_pins` — DSolve decomposto: `C→0` codifica `x(0)=0, p(0)=0`; resíduos por
  `differentiate` reconfirmam as EOs sobre as soluções encontradas.
* `cilindro_amostragem_numerica` — pinos concretos (m=3, g=981/100, θ≈π/6 com precisão explícita) contra
  aritmética local `std` com tolerância 1e-10; mais a aceleração `(2/3)g sinθ` emergindo da diferença
  segunda de `x_ref` — "cilindro SÓLIDO rolando sem escorregar"; e `x(0)=p(0)=0`Zero na avaliação.

### `oscilador_anarmonico_perturbativo`
Cenário OSC-PT (teoria de perturbação). Comentário-dedicatório declara a referência DERIVADA À MÃO e
"verificada independentemente antes de pinar (NUNCA lookup na saída do produto)":
`H = −(ħ²/2m)d²/dx² + ½mω²x² + λx⁴` com energias até 2ª ordem em λ —
`E0 = ħω(n+½)`, `E1 = +(3λħ²)/(4m²ω²)(2n²+2n+1)` (⟨n|x⁴|n⟩ = (3/4)(2n²+2n+1) por álgebra de escadas),
`E2 = −(λ²ħ³)/(8m⁴ω⁵)(34n³+51n²+59n+21)`. Papel dos pinos: coeficientes `3/4` e `−1/8` e inteiros das
séries entram como RACIONAIS/INTIROS EXATOS (zero float na camada simbólica). Sub-blocos:
* `osc_pin_niveis` — parâmetros livres NÃO colapsam em número (`try_rational()` nullopt, "sem palpite");
  goldens à mão sobre denominador único 20000 = 8·50², tabela literal `{10279, 31335, 53285, 75925,
  99051, 122459}` **e** Horner inteiro devem concordar com a avaliação — igualdade racional EXATA,
  `BoundKind::Rigorous` com erro zero ("nenhum float no caminho").
* `osc_pin_anarmonicidade` — λ>0 abre os níveis além de `ħω` e alarga espaçamentos com n, conferido em
  inteiros (`gap > 20000 ⟺ gap > 1`) e pela ordem real EXATA dos valores avaliados.
* `osc_pin_gap_integrais` — GAP 1 (DES): `∫₋∞^∞ e^(−x²)` com bordas infinitas fora de Q →
  `NotSupported` declarado e aproximado não confiável; "nunca palpite π̂".
* `osc_pin_gap_hermite` — GAP 2 (DES): `HermiteH` ausente do catálogo nativo ⇒ a base φ_n só entra como
  `custom_function` opaca; pin de ausência, "não simulada".
* `osc_pin_gap_autovalores` — GAP 3 (DES): a rota por matriz hamiltoniana em diferenças finitas morre
  aqui; `eigensystem` publica só charpoly fechado e a companheira de `t⁵−t−1` (irredutível: candidatos
  racionais ±1 falham, `p(1)=p(−1)=−1`) devolve AUSÊNCIA honesta; o charpoly foi verificado à mão em
  `t ∈ {−1,0,2}` via `n_value`.

---

## Como estender estes arquivos (regras aplicáveis)

* Grupo novo: adicionar `group("<familia>_<tema>")` snake_case ASCII (R1); contexto humano vai no
  comentário acima do bloco e nas descrições de check (R6).
* Arquivo novo `<familia>_<tema>_test.cpp` só quando o tema não tem dono claro; ao criar, listar no
  `add_executable` do binário certo no `CMakeLists.txt` e registrar com `SYM_MATH_REGISTER` no fim
  (R2). Nomes de alvo ctest `contract_*` são estáveis (R3).
* Esperado sempre calculado POR OUTRO MEIO (M1) e tolerâncias só pelas constantes do harness
  (`tol_decimal` 1e-10, `tol_numeric` 1e-7, `tol_complex` 1e-6 — M2); forma → `check_dump`, valor →
  comparação com tolerância (M4).
* Entrada inválida → `EXPECT_REJECT` sempre (A2); ausência afirmada com o canal de status/procedência
  correspondente (M3/A5).
* Regra correlata: corpo ≤30 linhas (`tests/CONVENTIONS.md`; o gate automático saiu com `tools/`) — é o motivo explícito
  de vários grupos extraírem blocos para helpers neste arquivo.