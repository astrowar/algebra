# Domínio algebra — Guia de Testes

Guia da família **`algebra`**: os cinco arquivos sob `tests/` que testam manipulação simbólica algébrica
(~4.9k linhas). Serve para quem vai editar a camada algébrica saber **o que é promessa e o que é ausência
pinada** antes de mexer em qualquer regra.

O que a álgebra simbólica do SymMath garante aqui:

- **Expansão distributiva real** (`expand`/`expand_all`): abre produtos e potências inteiras em forma canônica
  polinomial coeficiente-a-coeficiente; formas fora do domínio (transcendentes, expoente negativo, expoente
  zero sem `Nonzero`) permanecem átomos honestos.
- **Fatoração sobre Q** (`factor`/`factor_list`/`factor_terms`/`factor_complete`): exata sobre os racionais —
  conteúdo GCD sai como escalar, fatores lineares ficam primitivos (sem frações internas) e o irredutível
  sobre Q permanece irredutível (sem palpite complexo). O canal adjunto `factor_report` nomeia toda classe de
  interrupção que antes se disfarçava de busca completa.
- **Camada racional exata** (`collect`, `coefficient`, `polynomial_quotient/remainder/gcd`, `together`,
  `apart`, `cancel`, `numerator/denominator`, `rational_equivalent`): aritmética racional EXATA — inteiro e
  racional comparam por igualdade estrutural, sem epsilon. Toda restrição de domínio (`x != 1` → `Nonzero(x-1)`)
  viaja como condição publicada.
- **`simplify`/`full_simplify`**: motor de candidatas ordenado por custo e determinístico (C1); quando o
  orçamento corta candidatas, o canal devolve AUSÊNCIA, não a entrada disfarçada de resposta convergida. Fusões
  de potências só disparam sob hipótese explícita.
- **Identidades trigonométricas/hiperbólicas**: piragóricas (circular e hiperbólica, nos quatro sinais), fórmulas
  de adição, redução de potência par, conversões exponenciais, valores especiais em múltiplos racionais de π,
  recíprocos-açúcar (`sec/csc/sech/csch`) e composições função∘inversa apenas no ramo principal declarado.
  Ausência ≠ palpite é a política dominante.

Todos seguem `tests/CONVENTIONS.md`: IDs de grupo `snake_case` ASCII (R1), nomes de suíte âncora (R2), esperado
calculado **por outro meio** (M1), tolerâncias canônicas do harness (M2), recusa/ausência como afirmação (M3),
forma × valor separados (M4).

## Tabela das suítes da família

Os cinco arquivos linkam num único binário `symmath_math_algebra` (`CMakeLists.txt`; o entry-point local
`tests/runner_math_algebra.cpp` seleciona pela linha `SYM_MATH_REGISTER`). Alvo ctest comum: **`math_algebra`**.

| Nome registrado | Arquivo | Alvo ctest | Report final |
|---|---|---|---|
| `algebra_expand_factor` | `tests/algebra_expand_factor_test.cpp` (679 l.) | `math_algebra` | `algebra-expand-factor valida` |
| `algebra_simplify_rational` | `tests/algebra_simplify_rational_test.cpp` (1392 l.) | `math_algebra` | `algebra-simplify-rational valida` |
| `algebra_trig_structural` | `tests/algebra_trig_structural_test.cpp` (796 l.) | `math_algebra` | `algebra-trig-structural valida` |
| `algebra_trig_identities` | `tests/algebra_trig_identities_test.cpp` (849 l.) | `math_algebra` | `MÓDULO TRANSCENDENTES OK` |
| `algebra_cases_c27` | `tests/algebra_part_substitute_c27_test.cpp` (211 l.) | `math_algebra` | `[cases-c27] parte/substituto tsv-27 verde` |

Rótulos impressos: `scenario("id", fn)` chama `group(id)` internamente, então o rótulo é o nome do cenário. Em
`algebra_trig_identities_test.cpp` cada bloco roda por `run(fn)` e chama `group("…")` próprio — o rótulo impresso
pode diferir do nome da função; este guia cita sempre o rótulo impresso.

## `tests/algebra_expand_factor_test.cpp`

**Propósito.** Expansão distributiva real e fatoração completa sobre Q, mais os canais de recusa derivados
(resultante, discriminante, square-free, `factor_report` com motivo nomeado). Fontes douradas do cabeçalho: matriz
`FORMULA_MANIPULATION_TEST_MATRIX.csv` (A01–A04), `expression_expand_tests.cpp` (E6-01..11, R27, R29/R31) e
`expression_collect_factor_tests.cpp` (E6-07/08/09/12, R32). Política do módulo: **tudo inteiro/racional EXATO**
— igualdade estrutural entre formas canônicas + `equivalent()`; validação independente por re-expansão; nenhum decimal.

Helpers que concentram o método: `check_form(produced, golden)` (as duas formas passam pelo mesmo pipeline canônico ⇒
identidade estrutural pós-`expand` é coeficiente-a-coeficiente, e `equivalent` amarra à entrada original) e
`check_factor_roundtrip(source)` (`expand(factor(x)) == expand(x)` **e** `equivalent` — a fatoração é julgada por
re-expansão, caminho independente).

### `expand_csv_a01_a02`

Primeira dupla da matriz dourada, que fixa o contrato básico de expansão.

| Entrada | Esperado | Por quê |
|---|---|---|
| `(x+1)*(x+2)` | `x^2+3*x+2` | A01: produto de dois lineares dá trinômio mônico |
| `(x+y)^3` | `x^3+3x²y+3xy²+y^3` | A02: binômio ao cubo via `canon_poly_mul` |
| idem expandido | tipo `Add` com exatamente 4 termos | estrutura do desenvolvimento, não só valor |
| `expand(expand(a02))` | idêntico à 1ª expansão | `expand` é idempotente em forma canônica |

### `expand_distributivo_e6`

Portagem dos casos E6 do repositório antigo — distributividade elementar com escalares (todos via `check_form`):
`5x*(x+1) → 5x²+5x`; `(x+1)*(x+1) → x²+2x+1`; `(x+y)*(x-y) → x²−y²`; `2*(x+y) → 2x+2y`; `(x−1)(x+1)(x²+1)+1 → x⁴`.
O último é o caso-chave: a telescopia `(x²−1)(x²+1)+1` precisa fechar em `x⁴` — prova que a expansão não perde nem
duplica termos.

### `expand_potencias_interiras`

Fronteira de domínio das potências — expoente zero, um, negativo e orçamento grande.

| Entrada | Esperado | Por quê |
|---|---|---|
| `(x+1)^0` sem hipótese | `≠ number(1)` | **DEC-09=A**: sem `Nonzero(x+1)` o kernel devolve AUSÊNCIA; a forma não colapsa |
| `(x+1)^0` com `nonzero(x+1)` | `== number(1)` | com a hipótese declarada o colapso é PROVADO e exato |
| `(x+1)^1` | permanece `expand(1+x)` | expoente unitário não inventa simplificação |
| `(x+1)^(-1)` | permanece `Pow`, base intacta | E6-06: expoente negativo não é polynomializável |
| `(x+y+z)^2` | `Add` com 6 termos | E6-03: trinômio gera os 6 monômios |
| `(x+1)^20` | `Add` com 21 termos + `equivalent` à origem | E6-11: dentro do orçamento, sem estouro |

### `expand_r27_produtos`

Regressões de valor do repositório antigo (R27) — produtos de potências mistas, onde sinal e coeficientes internos
costumavam se perder. Seis casos com pares simétricos deliberados (swap de expoentes 2/3 pega inversão de sinal
acidental): `(x+1)²(x-1)² → x⁴−2x²+1`; `(x+2)²(x-2)² → x⁴−8x²+16`; `(x+1)²(x-1)³ → x⁵−x⁴−2x³+2x²+x−1`;
`(x+1)³(x-1)² → x⁵+x⁴−2x³−2x²+x+1`; `(x+1)²(x-1)²(x+2) → x⁵+2x⁴−2x³−4x²+x+2`; `(2x+1)²(x-1)² → 4x⁴−4x³−3x²+2x+1`.

### `expand_sinais_e_mescla`

R29/R31 — o sinal atravessa parênteses aninhados e termos semelhantes se mesclam; é onde a normalização de `-` como
`mul(-1, …)` vazava. Sete casos: `a-(b-(c-d)) → a-b+c-d` (dupla negação); `1-(x+(y+z)) → -x-y-z+1`; `-(x²+1) → -x²-1`;
`-(x+1)(x-1) → 1-x²`; `x·-(x+1)+2x·-(x+1) → -3x²-3x`; `(x+1)(x-1)(x+2)(x-2) → x⁴−5x²+4`;
`(x²+x+1)(x²-x+1) → x⁴+x²+1`.

### `expand_all_e_hipoteses`

`expand_all` (recursivo) vs `expand` (um nível), e garantia de que hypotheses não quebram nada. `(x+1)((y+1)(z+1))`
abre em **8 monômios**; `expand_all` concorda com `expand` quando ambos cabem no orçamento; `expand((x+y)^3, positive(x))`
continua equivalente à origem; `sin(x)+x` permanece `Add` com 2 argumentos (forma transcendente fica como átomo honesto).

### `factor_diferenca_quadrados`

A03 da matriz e sua generalização multivariada/pesada. `x²−1` passa round-trip e `factor_list` contém `(x-1)` e `(x+1)`
exponente 1; `x²−y² = (x-y)(x+y)`; `4x²−9 = (2x+3)(2x−3)` (líder ≠ 1 — o conteúdo é respeitado). Julgamento por presença
de entrada com base *equivalente*, nunca por dump textual.

### `factor_trinomio_racional`

Trinômios com raiz racional, incluindo o requisito R32 de content-primitividade.

| Entrada | Esperado | Por quê |
|---|---|---|
| `x²−5x+6` | `(x-2)(x-3)` | raiz racional simples |
| `2x²+7x+3` | `(2x+1)(x+3)` | **R32**: conteúdo empurrado para os fatores lineares — primitivos, SEM frações internas |
| `6x²+7x+2` | `(2x+1)(3x+2)` | idem, dois líderes ≠ 1 |
| `x²−1/4` | round-trip estável | fração externa legítima (raízes racionais) |
| `(x+1)²` | uma entrada `(x+1)` com `exponent == 2` | multiplicidade preservada na lista |

### `factor_irredutiveis_degenerados`

O lado negativo do contrato — ausência ≠ palpite; aqui se prova que `factor` NÃO finge resultados. `factor(sin(x))`
devolve a forma intacta (E6-09); `x²−2` permanece irredutível com um único fator primitivo de expoente 1 (discriminante
8 não é quadrado perfeito ⇒ sem raiz racional); `factor(x²+1) ≠ (x+1)(x-1)` (não finge fatoração complexa); degenerados
`factor(0)=0`, `factor(1)=1`, `factor(x)=x`; `factor(-6(x+2))` não perde o sinal e preserva o valor; `6x²` tem lista não
vazia; `3x−7` permanece fator linear único.

### `factor_terms_a04`

A04 — extração de conteúdo comum (`factor_terms`), verificada por re-expansão. `6x²+9x` → `equivalent` à origem,
re-expansão idêntica coeficiente-a-coeficiente e forma `3x(2x+3)`; `factor_content_and_primitive` publica `content == 3` e
`primitive_part == 2x²+3x` (lista sem variável: só o conteúdo sai). Vizinhos: `xy+xz = x(y+z)` (GCD por potência com
variável mista) e `xy+w` NÃO extrai nada (GCD = 1 — termo sem `x` bloqueia).

### `ciclo_completo_e_pureza`

Fecha o ciclo `factor → expand` e prova o contrato C1 de imutabilidade. Quatro origens (`x²−1`, `2x²+7x+3`, `(x+y)³`,
`x⁴−4x²`) satisfazem `expand(factor(p)) == expand(p)`; em seguida `format((x+1)³)` é capturado, rodam-se 3×
`expand_all(factor(...))` e `factor_terms(...)`, e a string tem de continuar byte-idêntica (**C1**: pureza). Por fim
`factor_complete(2x²+7x+3)` devolve forma DIFERENTE da entrada — a decomposição completa sobre Q age de fato.

### `alg_budget_parcial_golds`

**[ALG-BUDGET-PARTIAL / COR-02]**: a correção em `expand_factor_detail` faz `factorize` devolver AUSÊNCIA quando o laço
de raízes morre por `canon_budget_spend` (antes: peças parciais eram publicadas como completas). Como a API pública não
expõe budget, pinam-se as **duas metades reversas** — casos viáveis continuam fatorando COMPLETO (o corte não pode regredir
o que cabe).

| Goldens | Esperado | Por quê |
|---|---|---|
| reconstrução manual | `x³−6x²+11x−6` → 3 entradas `(x-1)`,`(x-2)`,`(x-3)`; produto re-expandido ≍ canonicamente | fatoração montada À MÃO + multiplicação reversa (M1) |
| adversarial multifator | `∏_{i=1..8}(2^i·x − 3^i)` round-trip + os 8 fatores presentes | medido em 1498/65536 unidades: cabe no default; o canal de ausência não regride caso viável |
| multiplicidade pesada | `(2x−3)^12` com `exponent == 12` + round-trip | peso alto dentro do limite de `long long` ainda fatore completo |

### `factor_report_interruption_shc195`

**[SHC-195/SHC-196]** canal de honestidade de interrupção: o irmão aditivo `factor_report` (padrão DES12-F) tem de
**nomear** toda classe de abort de varredura que antes se mascarava como busca completada sobre Q. O helper
`check_factor_report_abort_class` fixa quatro pins por classe: `failure == ResourceLimit`; `reason` literal esperado;
`.expression` ecoa a entrada recebida (**precedência D14** — sob recusa só `failure`/`reason` significam); e a API pura
mantém a reconstrução fiel pré-fix (`expand(factor(input) − input) == 0`).

| Caso | Motivo nomeado | Por quê |
|---|---|---|
| W-A09: `1.024e19·x² − 9` | `coefficient_outside_long_long` | coeficiente além da parede de `long long`; a fatoração exata existe mas a varredura aborta primeiro |
| W-A11: `(x−4000000000)²` expandido | `coefficient_outside_long_long` | termo constante 1.6e19 na mesma parede |
| cap-craft: `1440x² + x − 720720` | `root_candidate_cap_exceeded` | enumerações abaixo de todos os tetos, mas o produto de candidatos cruza `kMaxRootCandidates`; discriminante 4151347201 (= 1 + 4·1440·720720) não é quadrado perfeito |
| ceiling de enumeração: `1e18·x² − 9` | `divisor_enumeration_over_budget` | **[SHC-196]** exigiria ~1e9 tentativas; o teto declarado recusa com nome em vez de girar sem limite |
| acima do grau: `x^600 − 1` | `degree_ceiling_exceeded` | acima de `kMaxFactorDegree` (512): recusa pela parede `to_dense` |

Pins que NÃO podem regredir: **W-A13** (`x² + 963761198399·x − 963761198400`) agora **COMPLETA** pós-SHC-196 — com a
enumeração interligada-lazy a raiz verdadeira `x = 1` é descoberta enquanto os candidatos divisors ainda são gerados, antes
do cap; contrato = "varredura completada que reconstrói a entrada exatamente OU recusa nomeada". Fatoração ordinária
(`x²−5x+6`) reporta `failure=None` e `report.expression == factor(control)` byte a byte (acordo de canal, sem drift).
`x²+1` totalmente varrido é identidade honesta de classe-L (`failure=None`), não falha.

### `resultant_road008` e `resultant_recusas_road008`

Resultante sobre Q[x]; esperado escrito à mão pelas fórmulas clássicas (`Res = lc^deg·∏ g(αᵢ)`), com cruzamentos
algébricos independentes. Goldens: `Res(x−2, 3x+1) = 1¹·g(2) = 7`; `Res(3x+1, x−2) = −7` (**antisimetria de Sylvester**
`Res(g,f) = (−1)^{mn}Res(f,g)`); `Res(x²−1, x²−4) = (−3)(−3) = 9` (raízes ±1 substituídas); `(x−1)(x−2)` e `(x−2)(x−3)`
têm raiz comum ⇒ `Res = 0` PROVADO. Recusas honestas (`is_null()`): coeficiente `y` fora de Q[x], variável não atômica
(`x+1`) e grau zero (contrato exige grau ≥ 1 dos dois lados).

### `discriminant_road009`

Discriminante com duplo critério — fórmula fechada à mão **e** cruzamento com OUTRO mecanismo (`polynomial_gcd`:
`disc = 0 ⟺ gcd(f, f')` não trivial).

| Entrada | Esperado | Por quê |
|---|---|---|
| `x²−3x+2` | `disc = 1` | `b²−4ac = 9−8`, à mão |
| `2x²+3x+1` | `disc = 1` | líder ≠ 1 entra pela fórmula exata |
| `x³+2x+3` | `disc = −275` | cúbico reduzido: `−4p³−27q²` com `p=2,q=3` |
| `(x−1)²(x+1)` | `disc = 0` | raiz dupla ⇒ zero PROVADO |
| `gcd(x²−1, 2x)` | `1` constante | coprimos — casa com `disc = 1 ≠ 0` |
| `gcd((x−1)²(x+1), 3x²−2x−1)` | não trivial | derivada escrita à mão; casa com `disc = 0` |

Recusas: coeficiente fora de Q (`x² + y·x`) e grau < 2 (o contrato exige grau ≥ 2 — ausência, sem inventar convenção).

### `square_free_road010` e `square_free_content_recusas_road010`

Decomposição square-free sobre Q[x] com recomposição verificada por `expand` independente. `(x−1)²(x−2)³` devolve
`[(mult 2, x−1), (mult 3, x−2)]` com `failure == FailureKind::None`, cada fator confirmado por
`expand(fator − fator-esperado) == 0`, e `content · ∏ partes^mult − f` canonicamente zero. `x²−1` já é square-free ⇒ UMA
classe `(1, x²−1)` (refinar em irreduzíveis é papel de `factor`). Conteúdo: `4·(x−1)²` publica o escalar racional `4` em
campo separado e a recomposição fecha exata. Ausências: `sin(x)` ⇒ `NotSupported` (fora de Q[x]); constante `7` ⇒
`NotSupported` (nada a decompor).

### `square_free_lider_shc125`

**[SHC-125]** — auditoria ciclo-20 mediu decomposições falhas sob `failure=None` cuja RECOMPOSIÇÃO não fechava (produto =
`f/c` com `c ≠ 1`), na família "conteúdo-expandido == 1 ∧ líder ≠ ±1". Esperado INDEPENDENTE por família: multiplicidades
conforme o mapa `sympy sqf_list` (classes já batiam com sympy na medição) e campo `content` adicionalmente forçado
**NÃO-NULO** — era onde o escalar faltante morava no defeito. O helper `check_sqfree_recomposicao` afere três coisas por
caso: `failure=None` + vetor de multiplicidades; `content == escalar à mão (= ∏ líder^mult)`; recomposição exata.

| Caso | Mults | Content | Por quê |
|---|---|---|---|
| `(2x−1)²` / `(3x−1)²` / `(2x+3)²` / `((3/2)x−1)²` | `{2}` | `4` / `9` / `4` / `9/4` | líder inteiro ou racional elevado à multiplicidade |
| `(2x−1)^5` | `{5}` | `32` | multiplicidade alta |
| `(2x−1)³(3x+2)²` | `{2,3}` | `72` | dois líderes distintos |
| `(2x+1)²(3x+2)²` | `{2}` | `36` | casa **agrupa** por multiplicidade-exata: UMA classe de grau 2; escalar forçado = 4·9 |

Controle drift-zero: `(2x−1)` linear segue publicando `[(1, 2x−1)]` com `content` NULL (subtipo já-fechante estável
pré/pós-fix).

### `shc231_cross_stage_ceiling`

**[SHC-231]** teto de trabalho TOTAL entre estágios. Antes do fix o formato QA-adversarial congelava (>300 s; instrumentação
temporária localizou ~64 s numa única etapa deflacionada com ~3300 candidatas pesadas). A conta cobra de cada candidata
testada seu grau atual em TODOS os estágios de uma varredura; exceder o total declarado produz recusa nomeada, igual à
família SHC-195/196. Calibração no comentário do módulo: 512 unidades quebravam pins publicados; 8192 mantém todas as suítes
verdes e limita o formato-gelo do QA. Único bloco do arquivo que chama `group(...)` direto (sem `scenario`).

Casos: produto de 14 fatores lineares aleatórios determinísticos (xorshift semeado como `qa_trial9`) ⇒ `failure ==
ResourceLimit` e `reason == "total_scan_work_over_budget"` (n=14 calibrado por medição: alcança a recusa em ~6 s, enquanto
n=12 completa legitimamente). Pins de **caracterização drift-zero**: `x²−1` completa para sua forma montada honesta
(`mul(add(-1,x),add(1,x))` ou identidade fiel — nenhuma classe de interrupção) e `x³−1` completa com `failure == None`.

## `tests/algebra_simplify_rational_test.cpp`

**Propósito.** Goldens matemáticos reais sobre a camada canônica compartilhada (`internal/poly_canon`): grau/expoente,
coeficientes, `collect`, divisão polinomial, `gcd`, `together`/`apart`, `cancel` com domínio, `simplify`/`refine`/candidatos,
avaliação numérica grande, `rational_equivalent` (DEC-01(B)), canal guardado `GuardedExpression` (DEC-05/COR-05) e relatórios
de fronteira `*_report` (DES12-F). Fontes citadas: matriz CSV (A05, A06, A07, S01, S05, P01–P05),
`expression_collect_factor_tests` (E6-07/R30), `expression_simplify_tests`, `equality_rational_tests` (RF-01/02/06/07).

Validação INDEPENDENTE por substituição com aritmética racional **EXATA**: o arquivo implementa `evaluate_exact` (avaliador
próprio sobre `Rational`, recursivo em Rational/Symbol/Add/Mul/Pow) e `check_pointwise`, que reprova se qualquer lado não for
avaliável ou se os valores divergirem — tolerância zero (mission_rules §7). Isso é M1 literal: o esperado nunca vem da saída
do código sob teste. Cases marcados `integration-pending` exercitam o parceiro `algebra-expand-factor`; se falharem, reportar
— **nunca desabilitar o assert**.

### Núcleo polinomial legado (`cenarios_polinomios_legados`)

Cinco cenários que preservam a ordem legada; agrupados só para caber no teto de 30 linhas por função (gate
`function_length`).

#### `polinomios_grau_expoente` — `DegreeResult` carrega **três significados distintos**; nenhum grau pode ser fabricado.
`sin(x)+x` ⇒ `!is_polynomial && degree == -1` (P05); `x³+x` ⇒ `is_polynomial && !is_zero && degree == 3`; `0` ⇒ `is_zero &&
degree == -1` (grau inválido declarado, não "zero mágico"); `sqrt(x)` fora do domínio polinomial (expoente fraco);
`exponent(x³+x, x) == 3`; `exponent(7, x)` é `is_null()` — ausência explícita.

#### `coeficientes_regras` — P01/P02 + semântica multivariada de "coeficiente" e ausência onde a forma não encaixa.
`3x²+2x+1`: `coefficient(..., x, 2) == 3` (P01); `coefficient_list == [1,2,3]` (P02); sem ordem ⇒ coeficiente de `x¹` = 2;
coeficiente ausente ⇒ `NULL`, não zero mágico. `coefficient(xy+xz, x) ≡ y+z`. `coefficient_rules` produz 3 regras, uma por
monômio, expoentes alinhados à lista ordenada. Lista multivariada (`xy` quanto a `x`) declara ausência (vazia).

#### `collect_formas_e_sinais` — E6-07/R30: agrupamento canônico preservando o sinal.
`collect(xy+xz, x) ≡ x(y+z)`; `collect(x+3x, x) ≡ 4x`; **R30**: `collect(-(x²+1), x)` preserva o sinal e `check_pointwise`
confirma em `x=3` e `x=-2`. Fora do domínio polinomial, `~0.5·(x²+1)` é recusado por contrato e devolve a entrada — recusa
formalmente declarada como **Classe R** de `docs/reference/contrato_des12_identidade_vs_ausencia.md` §2.3. Efeito colateral
ASSUMIDO e matematicamente correto: `(x²+1)/2` É polinômio sobre Q (divisão por literal é aritmética em Q), logo `collect`
passa a recolhê-lo com forma coletada equivalente. `terms_list(x³+x).size()==2`, `monomial_list(x³+x).size()==2`.

#### `divisao_polimonial_e_gcd` — P04/P03, com a distinção "resto zero é resposta legítima, não ausência".
Quociente/resto de `(x²+1)/(x+1)` = `x−1`/`2`; `x³/x` = `x²` com resto `number(0)`; divisor não-polinomial (`sin(x)`) ⇒ par
`null` consistente; divisão por polinômio zero ⇒ ausência. `gcd(x²−1, x²−2x+1) ≡ x−1` (normalizado **mônico**); `gcd(x², x) ≡ x`;
operando não-polinomial ⇒ ausência.

#### `gcd_parametrico_alg02` — **[ALG-02]** `gcd` paramétrico sobre Q(parâmetros)[x]: coeficientes em Fração canônica de átomos
livres, normalização MÔNICA na variável principal, coprimos ⇒ `null` honesto (fonte: `docs/TODO.md` §INT-PAR linha `gcd`).
`gcd(x²−a², x−a) ≡ x−a`; `gcd(3(x−a), 2(x−a)) ≡ x−a` (conteúdo racional cai sob a convenção mônica); `gcd(x²−a², x²−ax) ≡
x−a`; `gcd(ax²−a, x−1) ≡ x−1` (parâmetro como conteúdo). Ausências: coprimos `gcd(x²+1, x−a)` ⇒ null; `gcd(x²−a², x−b)` ⇒ null.

### Divisão paramétrica `[ALG-05]`

Símbolos livres extras entram como COEFICIENTES (gate "só x" relaxado via `MonoKey`/`atom_key`). Cada caso recebe DUPLA
verificação por `check_division_identity`: (i) identidade euclidiana `num = q·den + r` provada por canonicalização e (ii)
substituição racional EXATA nos parâmetros, tolerância zero.

| Cenário | Quociente | Resto | Por quê |
|---|---|---|---|
| `divisao_exata_parametrica_alg05` | `(x²−a²)/(x−a)` → `x+a` | `0` | caso da spec; pontos `(5,3),(−2,7),(1/2,−4)` |
| `divisao_resto_nao_nulo_alg05` | `(x³+b)/(x−c)` → `x²+cx+c²` | `b+c³` | resto não-nulo; afere `grau_x(resto)=0 < grau_x(divisor)=1` (contrato euclidiano) |
| `divisao_constante_alg05` | `(2ax²+4ax+6)/2` → `ax²+2ax+3` | `0` | divisor constante com líder racional não anulável |

`divisao_parametrica_adversarial_alg05` — ausências honestas obrigatórias (a assinatura pública não transporta `Assumptions`;
ausência > palpite condicional): divisor `(ax+b)/(ax−1)` com líder anulável ⇒ ambos `null`; divisor constante paramétrico `a`
⇒ `null`; variável `y` ausente do divisor ⇒ `null`; `sqrt(x)` (expoente fraco) ⇒ `null`; resto com coeficiente `~0.5` (NS-05)
⇒ `null`; divisor canonicamente zero (`a−a`) ⇒ `null` (regressão estrutural).

### `collect`/`coefficient` paramétricos `[ALG-04]`

O comportamento auditado em `docs/TODO.md` §INT-PAR linhas 29–30 é DESIGN (corrigido na Fase 3); estes cenários PINAM o
comportamento real atual como goldens de regressão.

`collect_coeficiente_parametrico_alg04`: `degree(ax²+bx, x) == 2` apesar dos coeficientes simbólicos; `coefficient(quad, x)
== b` e `coefficient(quad, x, 1) == b` (ordem default = `x¹`); `coefficient(quad, x, 2) == a`; ordem 0 (constante ausente) ⇒
`NULL` e ordem 3 (acima do grau) ⇒ ausência; conferência numérica (`coeff(x²)` em `a=−3,b=5,x=7` vale `−3`);
`coefficient_list` mantém o perímetro univariado ⇒ lista vazia.

`collect_parametrico_alg04`: `collect(ax²+ax+bx, x) ≡ ax²+(a+b)x`; `collect(ax+bx, x) ≡ (a+b)x`; `collect(ax²+2ax², x) ≡
3ax²`; `collect((a+b)x−bx, x) ≡ ax` (cancelamento canônico); `collect(ax+y, x)` preserva o termo livre `y`; `collect(a/x, x)`
devolve a entrada (identidade honesta); conferência exata em dois pontos.

### `together_apart`

A05/A06/RF-06 — a assertion do CSV ("equivalent-on-original-domain") vira igualdade numérica exata nos pontos do domínio
comum. `together(1/x+1/y)` ≡ `(x+y)/(xy)` em `(2,3),(3,7),(5,−2),(1,1)`; `1/(1/x)` achata para `x` (RF-06);
`apart(1/(x(x+1)), x)` ≡ `1/x − 1/(x+1)` em `x = 2, −3, 1/2, 7`; `apart` sem variável detecta a única variável e coincide.
Recusas estruturais de **Classe R** (contrato des12 §2.1 — recusa formal, não lacuna não-declarada; o canal melhor para quem
precisa de domínio é `GuardedExpression`/`cancel_with_domain`): denominador quadrático irredutível, `1/(xy)` quanto a `x`
(fatoração multivariada) e `apart` de polinômio próprio — todas identity-by-refusal.

### `cancel_formas` e `dominio_guards`

A07 + RF-01/02/03 — a restrição original `x != 1` precisa viajar JUNTO da forma. Cancel: `(x²−1)/(x−1) ≡ x+1` (conferência
numérica fora do polo, `x=5` e `x=−4`); `(2x+2)/(x+1) == 2`. Domínio: `cancel_with_domain` devolve `x+1` **e** publica
`Nonzero(x−1)`; `domain_restrictions` reporta `x != 1` explicitamente; `x/x` carrega o witness `x != 0` (D01/S05);
`simplify(x/x)` SEM hipóteses mantém `x/x` (nenhuma validade nova silenciosa); `refine(x/x, nonzero(x)) == 1` (RF-02/03);
`refine(x/x, {})` mantém a forma (ausência honesta, nada de guard inventado).

### `simplify_identidades` (+ foldings embutidos)

S01 e o corpus portado de `expression_simplify_tests`; cada assert valida VALOR/FORMA canônica, não fidelidade de stub.
`simplify(x+x+2x) == 4x` (S01); foldings `x+0==x`, `0·x==0`, `1·x==x`, `x^1==x`, `2+3==5`, `2−3==−1`, `−(−1)==1`, `(x²)³==x⁶`,
`(2x)(4x)==8x²` (valor exato em `x=3`), `3xx ≡ 3x²`. Pins **DEC-09=A**: `simplify(x^0)` sem hipótese `≠ 1` e mesmo COM
`nonzero(x)` hoje permanece `≠ 1` — gap pinado honestamente porque `collect_canonical_transformation` fixa `Assumptions()`
vazias (canal de hypotheses de entrada ligado a DEC-05); o pin não foi enfraquecido para passar. Candidatas
`integration-pending`: existe candidata equivalente a `x²+3x+2` para `(x+1)(x+2)` (A01), ao binômio expandido para `(x+1)³`
(A02) e à fatorada `(x−2)(x−3)` para `x²−5x+6` (A03). `simplify(abs(x))` permanece `abs(x)`.

### `candidatos_criterio`

O motor de escolha tem contrato público — escopo nomeado, presets com conteúdo real, ordenação por custo crescente e cortes
por orçamento. `transformation_scope_name(Automatic) == "automatic"`; preset `Automatic` já traz transformações REAIS (não mais
vazio de stub); `Extended` é superset estrito usado por `full_simplify`. Internamente (`test_candidatos_ordem_limites`): geração
determinística (duas chamadas ⇒ mesmo tamanho e mesma primeira forma, C1); ordenadas por custo crescente com a melhor vencendo;
sem forma melhor a entrada vence (nada de reordenação arbitrária); `limits.max_nodes = 4` corta candidatas acima do orçamento;
lista própria SUBSTITUI o preset; critério alternativo `leaf_count_cost()` também escolhe `4*x`.

### `refine_hipoteses` e `refine_produto_quadrado_road001`

Regras seguras só quando a hipótese é declarada. S03 `refine(|x|, positive(x)) == x`; S04 `refine(sqrt(x²), positive(x)) == x`;
sem `positive(x)`, `sqrt(x²)` permanece (o certo seria |x| — hypothesis OBRIGATÓRIA); `refine(|x|, {})` não inventa
simplificação; RF-07 sob `Nonzero(x−1)` o `refine` reduz `(x²−1)/(x−1)` a `x+1`, e RF-01 sem hipótese a forma NÃO pode perder
a restrição. ROAD-001 (triagem roadmap v0.4 §2.1, `sqrt(x·x)` na forma PRODUTO) tem esperado construído POR DEFINIÇÃO (x>0 ⇒
raiz principal de x² é x), nunca da saída do motor: R01 `sqrt(x*x)`→`x` sob `positive(x)`; R02 outra variável (a família, não
só o caso pinado); R03 escala por fora `2·sqrt(x*x) = 2x`; recusas honestas R04 (sem `positive`), R05 (produto
não-quadrado-perfeito `x·y`) e R06 (expoente ímpar `x·x·x`).

### `gr_f4_f5_pipeline_nao_vazio`

Garante que o pipeline `expand∘factor∘simplify` não "fecha" por vacuidade. `cancel_with_domain` sempre registra restrição
(stub antigo devolvia vazio — gr-F4). GAP F4 fixado: `substitute`/`n_evaluate`/`simplify` tomam `Expression` puro, logo
não há ponto onde o `GuardedExpression` possa ser re-aplicado a jusante sem política nova. gr-F5: `expand((x+1)³) ≠ (x+1)³`;
`simplify(expanded)` preserva o valor e `expand(factor(p)) == p`; `factor((x+y)²−y²)` devolve forma DIFERENTE da entrada.

### `avaliacao_numerica_grande_d7`

T02/COR-03 (D7) — inteiro grande atravessa `n_evaluate` EXATO; a politicização numérica nunca contamina `Rational` com
`double`, mesmo fora do intervalo de `long long`. Com `big = 12345678901234567890123456789`: `big·big` permanece
`NodeType::Rational` sem decimal (D29) e bate com `big*big` calculado diretamente no teste (verificação independente);
`big² − big·big == 0` EXATO (tolerância zero, mission §7).

### `rational_equivalent` `[DEC-01(B)]`

Prova por FUNÇÃO RACIONAL no domínio comum, com restrições publicadas; dupla verificação — (i) TRUE pelo canal guardado e
(ii) avaliação numérica EXATA nos pontos racionais onde ambos os lados são definidos. D01/D04 permanecem NÃO-provados no
`equivalent()` BOOL público (pinado em `core_integrity_test`); este canal é porta ADICIONAL, nunca substituição.

- `rational_equivalent_dec01`: A05 `1/x+1/y ≡ (x+y)/(xy)` provado publicamente pela primeira vez (COR-04 destravado), com
  `Nonzero(x)`/`Nonzero(y)` publicados e conferência em 4 pontos; A06 `1/(x(x+1)) ≡ 1/x − 1/(x+1)` válido fora dos polos, com
  `Nonzero(x)`/`Nonzero(x+1)` publicados.
- `rational_equivalent_dominio_dec01`: A07 sob `Nonzero(x−1)`; D01 `x/x ≡ 1` provado NO DOMÍNIO COMUM com `Nonzero(x)`
  publicado enquanto `equivalent(x/x, 1)` bool permanece `false` (as duas portas coexistem); D04 `0·(1/x) ≡ 0` só sob `x≠0`,
  com o BOOL intacto.
- `rational_equivalent_ausencias_dec01`: `nullopt` explícito para `~0.5` vs `1/2` (NS-05), entrada malformada (Expressão nula)
  em qualquer lado, funções genuinamente distintas `1/x` vs `1/(x+1)` e identidade transcendental `sen²+cos² ≡ 1` (exige
  `trig_identities`). Pins positivos finos: átomo opaco `sin(x)/sin(x) ≡ 1` sob `Nonzero(sin(x))`; premissas propagam sem
  duplicação (`premissa ∪ restrições`, dedup ⇒ `size() == 1`).

### Canal guardado `[DEC-05 fase 1 / COR-05]`

`substitute`/`simplify` ACEITAM `GuardedExpression`, CONSUMEM as condições e REPROPAGAM a restrição na saída. Cada golden leva
dupla verificação: conteúdo REAL das condições + contraste numérico-exato ou com o caminho sem hypothesis.

- `cor05_substitute_viaja`: `substitute(cancel_with_domain(fraction), x, y)` aplica `y+1` e repropaga `Nonzero(x−1)` como
  `Nonzero(y−1)`; verificação independente (`y=4` dá exatamente 5, igual a `(x²−1)/(x−1)` em `x=4`); contraste: o caminho puro
  produz a mesma forma e não tem onde porter o domínio.
- `cor05_substitute_adversarial`: `x→1` sob `Nonzero(x−1)` ⇒ AUSÊNCIA explícita (`Nonzero(0)` colapsa); `x/x` sob `Nonzero(x)`
  conserva `Nonzero(y)` após renomear; `x→1/y` registra `Nonzero(y)` do denominador novo.
- `cor05_simplify_consume`: consome `Nonzero(x−1)` como PREMISSA (admite o cancelamento, S05) e repropaga o witness até a
  saída; o witness sobrevive a um SEGUNDO estágio guardado (`rename x→z`).
- `cor05_simplify_adversarial`: guard SEM condição ⇒ cancelamento segue vedado (S05/D01) e a saída ainda assim PUBLICA o
  denominador como testemunho; D01/D04 permanecem `false` no BOOL; GAP honesto fixado: consumidores PUROS a jusante
  (`expand`/compose/apply) não recebem o guard — transporte end-to-end é FASE 2 de DEC-05 (não se finge suporte).

### Fronteira de recusa `[COR-02]` e relatórios `[DES12-F]`

**[COR-02]** — quando a operação NÃO decide, o canal tem que DIZER isso. Dois cortes sound: `collect()` com variável que não
canonicaliza a um átomo passa a devolver AUSÊNCIA (alinhando com as irmãs `coefficient()`/`exponent()`), e
`simplify`/`full_simplify`/`best_candidate` sob `ResourceLimits` que CORTOU candidatas devolvem ausência em vez da entrada
disfarçada. A política anterior ("identidade honesta": `a/x`, `apart`/`factor` fora do domínio) NÃO muda.

`cor02_collect_variavel_invalida`: variável composta (`x+1`), LISTA e nula ⇒ AUSÊNCIA (antes identidade muda). Controles:
variável atômica continua coletando (equivalente, 2 termos) e o VALOR é preservado em pontos racionais exatos; pin intacto:
`collect(a/x, x)` continua devolvendo a identidade (decisão humana/DES).

`cor02_simplify_truncamento_mascarado`: primeiro afere a EVIDÊNCIA do corte (com `max_nodes = 6` o orçamento realmente derruba
candidatas de `(x+1)⁸`); então `simplify` ⇒ AUSÊNCIA, nunca a entrada como resposta final, e `full_simplify`/`best_candidate`
propagam a mesma ausência (mesmo motor de escolha). Controle: sem aperto o caminho converge e mantém o valor em `x=2` exato.
Determinismo: duas chamadas idênticas produzem a mesma ausência (contrato puro, sem estado global).

O cenário `frontier_reports_collect_simplify_des12f` reúne as quatro frentes abaixo; o canal adjunto `*_report` devolve o MESMO resultado da API pura (delegação pinada) + motivo NOMEADO sob recusa; os pins
negativos mantêm o contrato R antigo EXPLICITAMENTE enquanto as APIs puras viverem.

| Frente | Sucesso | Recusa nomeada | Pin negativo (API pura) |
|---|---|---|---|
| `collect_report` | forma idêntica à API pura | `outside_polynomial_domain` (+ eco da entrada) | identidade honesta mantida |
| `collect_report`, variável | — | `non_atomic_variable` | variável composta segue AUSÊNCIA (COR-02) |
| `simplify_report` | espelha a API pura (L legítimo ⇒ `None`) | `candidate_search_truncated` (`ResourceLimit`, eco) | truncamento segue Ausência explícita |
| `simplify_report`, nulo | — | `null_expression` (`InvalidArgument`) | — |
| `full_simplify_report` | converge sem recusa, espelha a pura | — | — |

`frontier_reports_racionais_des12f` aplica a mesma política a `together_report`, `cancel_report` e `apart_report`: sucesso com
`failure == None`, `reason == nullptr` e `expression ==` o da API pura; recusas `not_rationalizable` (fora do domínio, em
`together` e `cancel`), `no_unique_symbol` (`1/(x+y)`), `numerator_not_univariate`, `pole_shape_unsupported` (polo repetido),
`variable_absent_from_denominator` — todas com `.expression` ecoando a entrada RECEBIDA (precedência D14). O gap medido no
contrato para `apart` foi RESOLVIDO pela fatoração sobre Q (regressão API-apart 35eaba5): desde DEC-12 a decomposição é
COMPLETA e inclui o quociente Q(x) — repin autorizado no lote da correção, pois as formas antigas cristalizavam o Q descartado
(`ALGN-R01/R02`): `apart((x²+1)/(x²+x))` tem dump `add(1,add(pow(x,-1),mul(-2,pow(add(1,x),-1))))` = `1 + 1/x − 2/(x+1)`,
conferido fora dos polos.

### `[regressão API-collect / API-apart]`

Casos nomeados pelo usuário ("pelo menos as APIs devem funcionar, como o collect/apart"), com vizinhos anti-SOLV-003. Dupla
verificação: pin estrutural (`check_dump` onde a forma É o contrato) + valor racional EXATO.

- `api_collect_agrupamento_real`: `collect(3x²+2xy+5x, x)` tem dump `add(mul(3,pow(x,2)),mul(add(mul(2,y),5),x))`;
  `collect(ax+bx, x)` → `mul(add(b,a),x)`; coeficiente unitário omitido (`ax²+x`, sem `mul(1,x)`); vizinho grau 3 com termo
  ausente preserva valores EXATOS em `x = 2, −3, 1/2`; `a/x` continua identidade honesta.
- `api_apart_fatoracao_q`: `1/(x²−1)` decompõe em polos simples via fatoração sobre Q — dump
  `add(mul(1/2,pow(add(-1,x),-1)),mul(-1/2,pow(add(1,x),-1)))`, valores exatos vs `1/(2(x−1))−1/(2(x+1))`; numerador não-trivial
  `(2x+3)/(x²−1) = 5/(2(x−1)) − 1/(2(x+1))`; grau 3 com TRÊS polos `1/(x³−x) = −1/x + 1/(2(x−1)) + 1/(2(x+1))`; polo REPETIDO
  `(x−1)²` fica fora da dobra de polos SIMPLES ⇒ identidade honesta (gap documentado); denominador escalado `2x−2` mantém valor exato.

### `[DEC-12]` Decomposição completa Q(x) + Σ Kᵢ/(x−rᵢ)

Cobertura da família inteira da divisão polinomial dentro do `apart`, com esperado calculado À MÃO por **cover-up em racionais
exatos** (independente do motor).

- `dec12_apart_quociente_cubico`: `(x³+2x+1)/((x−1)(x−2)(x+3))`. den = `x³−7x+6`; `num−den = 9x−5` ⇒ `Q=1`, `R=9x−5`; cover-up:
  `K(1) = (9−5)/((1−2)(1+3)) = −1`, `K(2) = (18−5)/((2−1)(2+3)) = 13/5`, `K(−3) = (−27−5)/((−3−1)(−3−2)) = −8/5`. Conferência
  externa no comentário: `x=4 ⇒ 1−1/3+13/10−8/35 = 73/42`, igual ao original. Igualdade exata em 5 amostras
  (`4, 5, −1, 0, 7/3`) + dump canônico.
- `dec12_apart_divisao_exata_e_negativa`: resto-zero ⇒ só `Q = x+1`, sem parcela fracionária (`(x²−1)/(x−1)`); quociente
  NEGATIVO `(-2x²+3x)/(x²−1) = −2 + 1/(2(x−1)) + 5/(2(x+1))` (pois `−2x²+3x = −2(x²−1) + 3x−2`, `R=3x−2`, `K(1)=1/2`,
  `K(−1)=5/2`; conferência `x=2 ⇒ −2/3`).
- `dec12_apart_propria_inalterada`: guards de não-regressão — fração PRÓPRIA segue idêntica ao comportamento anterior
  (`(3x+2)/((x−1)(x+2)) = 5/(3(x−1)) + 4/(3(x+2))`, nenhum Q inventado); overload de variável (`y`); numerador nulo mantém a
  recusa anterior (identidade da entrada recebida).

### Paridade de abstrações `[ABSTRACT / QV2-8 / ABSTRACT-S2F]`

Fatia QV2-8 (DEC-C=C1) — paridade sob hypothesis no canal `refine`/`hypothesis_rule` e a tabela do usuário para predicados
`even`/`odd`/`periodic`. Sem hypothesis NADA acontece (D-honesto: nenhuma propriedade é presumida).

- `abstract_paridade_even_fase1`: `refine(f(−x), even(f)) == f(x)`; e o caso **odd agora FLIPEA EXATO** ([ABSTRACT-S2F P4]):
  `refine(f(−x), odd(f)) == −f(x)` — a transformação sancionada pela hypothesis vence o empate de custo (decisão humana do
  revisor sobre `c19c8ff`, substituindo o pin antigo de manutenção canônica; ordenamento global intocado, preferência é LOCAL ao
  `refine`).
- `abstract_paridade_inercia_fase1`: sem hipótese `f(−x)` permanece INERTE, inclusive sob `positive(x)`; a regra NÃO vaza para
  funções nativas (`sin(−x)` intocado sob `real(x)`); dump determinístico dos predicados (`even(f())`, `odd(f(x))`,
  `periodic(f(),2)`).
- `abstract_s2f_periodic_fold`: `periodic(f,2)` faz `f(x+2) → f(x)` e o fold funciona em qualquer ordem de operandos (C1);
  `f(x+T/2)` NÃO muda e múltiplos `n·T` seguem AUSENTES até existir prova `integer(n)`.
- `abstract_s2f_parity_conflict`: contradição `even(f)+odd(f)` fica INERTE na API pura (nenhum fold escolhido em silêncio) e
  `simplify_report` publica a contradição NAMED (`InvalidArgument`, `reason == "parity_conflict_even_odd"`).

### Bloco `[BUG-19..BUG-22]` (via `cenarios_bug1920`)

Regressões dos bloqueadores upstream das EDOs com raízes; cada bug traz controles negativos provando onde a regra NÃO pode publicar.

- `bug19_simplify_expoente_fracionario`: antes, `full_simplify` reduzia inteiros (`x−x→0`) mas devolvia a entrada para `p−p`
  com expoente fracionário — a candidata canônica só passava pela camada POLINOMIAL, que recusa potências fracas. A correção
  rota pela forma racional canônica (`canon_rational_form`): átomos OPAcos + homomorfismo de substituição provam zero estrutural
  SEM hipótese alguma (sound). Casos: `x^(1/2)−x^(1/2) → 0`; `p−p → 0` para `p=y^(−1/2)`; `2*(1/2*p)−p → 0`; CONTROLE NEGATIVO
  `x^(1/2)−x^(1/3) ≠ 0`.
- `bug20_pow_aninhado_canonico`: `1/sqrt(y)` canoniza para `pow(y,−1/2)` porque o expoente externo é INTEIRO (fusão `(u^r)^n →
  u^{r·n}` sound sem hipótese, regra ratificada em `rat_of_pow`). CONTROLES: `(y^(1/2))^(1/2)` NÃO funde sem `positive(y)`
  (falsificável em ramos: `((-2)²)^(1/2) = 2 ≠ −2`); `refine((sqrt(y))², positive(y)) == y` continua como antes.
- `bug21_fusao_positivos`: fusão `base^a·base^b → base^{a+b}` com expoentes RACIONAIS SOMENTE sob `positive(base)` declarado
  (dentro de ℝ⁺ todas as convenções coincidem, logo a identidade é incondicional no domínio declarado). Casos:
  `x^(1/2)·x^(1/2) → x` (confirmada por mpmath dps60); `x^(1/2)·x^(1/2) − x → 0`; `y^(1/3)·y^(2/3) → y` (denominadores distintos
  fundem); `2·x^(1/3)·x^(2/3) → 2x`; `x^(1/2)·x^(−1/2) → 1` (soma zero; `x>0 ⇒ x≠0`); conferência numérica em `x=4`.
- `bug21_fusao_controles_negativos`: SEM hypothesis não funde (ramos/convenções); bases DISTINTAS jamais fundem (`√x·√y ≠ xy`);
  base `−x` com expoente 1/2 não funde mesmo sob `positive(x)`; expoente SIMBÓLOCO nunca funde; e o canal `nonzero` puro NÃO
  reabre a fusão (**DEC-09=A intocado** — assimetria deliberada).
- `bug22_fold_literal_zero`: fold LITERAL `pow(0, r) = 0` para `r` RACIONAL > 0 (`0^{p/q}=0` é incondicional para `p/q>0`,
  qualquer ramo): `pow(0,1/2) → 0`, `pow(0,3/2) → 0`. CONTROLES: `pow(0,−1)` NÃO publica valor; `pow(0,0)` NÃO colapsa para 1
  (DEC-13: `0⁰` recusado em toda parte); `pow(u,0)` com `u` livre segue intacto.

### Specs pendentes `[SHC-108-prep / SHC-111]`

Padrões-canônicos ESPERADO-FALHAR-ATE-LAND. Medição pré-lote (probes `evidence/probe_shc108b.*`, `evidence/probe_shc111.*`): substituir
raiz quadrática em polinômio deixa `pow(√d)²` NÃO-canonicalizado num único passe — PASSO-ÚNICO mantém o residual aberto
(`equivalent(residual,0) = FALSE`, honesto hoje) e PASSO-DOIS já fecha em 0; o fold existe, falta normalizar-antes-de-dobrar na
rota `poly_canon`. A flag `kShc108FoldLandado = false` torna (i)/(ii) pendentes: imprimem PENDENTE e NUNCA falham; no commit da
arbitragem flipam e viram assert-duro automaticamente.

- `shc108prep_residuo`: corpus de 7 raízes `r = m + s·√d` (`(0,1,2),(0,1,33),(2,1,5),(−3,1,7),(5,1,33),(1,2,2),(0,3,5)`)
  substituindo o mínimo-monico sobre Q `x² − 2m·x + (m² − s²d)` (montado à mão); spec (i)+(ii): o residual colapsa a zero EM UM PASSE.
- `shc108prep_honestidade`: caso-central `(5+√33)/2`; asserts-DUROS duráveis entre estados — (iii) o residual jamais se declara
  igual a literal NÃO-ZERO falso (`1, −1, 2, 66`), verde hoje-com-torre-aberta E pós-land com zero (ausência > suposição,
  DEC-04/DEC-10); (iv) determinismo C1 repetido → MESMA forma.
- `shc111prep_idempotencia`: reproduz as medições do auditor ciclo-18 — (C18-02) residual-charpoly de UMA passada mantém
  `pow(pow(33,1/2),2)` aberto; (C18-03) `full_simplify` NÃO-IDEMPOTENTE (¹=residual, ²=0); paridade quebrada: o publicador
  colapsa `(√33)²→33` enquanto `equivalent((√33)²,33)=FALSE` (o oráculo `equivalent` só-porta-poly é sistematicamente MAIS FRACO
  que o publicador — relação-D8 do c18). Specs pendentes: idempotência, residual-zero numa passada e PARIDADE oráculo-vs-publicador
  para `d ∈ {2, 33}`.
- `shc111prep_honestidade` (rótulo impresso do grupo `shc111prep_honestidade_c111`): espelho para `r⁻ = (5−√33)/2` — (iii) honestidade (residual nunca afirma valor falso entre
  `1, −1, 33, 66`) e (iv) determinismo C1 da cadeia.

## `tests/algebra_trig_structural_test.cpp`

**Propósito.** Trigometria/complexos vistos como TRANSFORMAÇÕES, mais a camada estrutural
(`numerator`/`denominator`/`part`/`substitute`/`n_evaluate`). Duas políticas de tolerância convivem: inteiro/racional
sempre EXATO; decimal/trig `tol_decimal` (1e-10); componentes complexas via `close_1e6` sobre `tol_complex`.

### `transformacoes_trig`

T01 da matriz antiga — expansão REAL de argumento soma, e a fronteira do que continua fiel. `trig_expand(sin(x+y)) == sin x·cos y
+ cos x·sin y`; `trig_expand(cos(x+y)) == cos x·cos y − sin x·sin y`; `trig_expand(sinh(x+y)) == sinh x·cosh y + cosh x·sinh y`.
Fiéis por contrato: `trig_factor(sin(x+y))` (fora do escopo), `trig_reduce(sin(x+y))` (fiel fora de potências pares),
`exp_to_trig(exp(x))` (não reconhecido — ausência honesta), `function_expand(gamma(x))`. Reduções Reais: `sen²x = (1−cos2x)/2` e
`senha²x = (cosh2x−1)/2`. Roundtrips Euler fecham nos dois sentidos (`sin`, e o hiperbólico `sinh`).

### `power_e_complex` (+ helpers de goldens)

TRG-01/T03 — expansão de potências GUARDADA por hypotheses demonstradas; sem prova, ausência honesta. Também fixa a política do
overload booleano. Dispara sob hipótese: `(xy)² → x²y²` sob positivity dupla; `(xy)³ → x³y³` sob `Integer(3)` (Inteiro declarado
distribui sem positividade); expoente simbólico com `Integer(n)` distribui; `(xy)^(1/2) → √x·√y` sob positivity. Ausências
determinísticas: `(-1·y)^a` intacto sem hipóteses; `(xy)^(1/2)` intacto; adversarial interessante — expoente literal `2` É inteiro
demonstrável, logo a guarda dispara SOZINHA mesmo sem positivity (`(-1·y)² = (-1)²·y²` é sound para todo `y`); `(x²)³` intacto sem
`positive(x)` e igual a `x⁶` sob ela (política conservadora). Superfície: `power_expand(sqrt(x²), false)` recusa condicional por
padrão. Complex: `complex_expand(3+4i)` é fiel e hipóteses viajam sem efeito colateral.

### `complex_aritmetica_literal`

Goldens de `COMPLEX_VALIDATION.md` (IDs citados por assert). Convenção de saída pinada em `src/algebra/complex.cpp`: `im != 0`
vira `complex_number(re, im)` com `im` o COEFICIENTE — mesma forma das partes de `quadratic_roots`.

| ID | Entrada | Esperado |
|---|---|---|
| CA01 / CA02 / CA03 | `(3+2i)+(1−4i)` / `(3+2i)−(1−4i)` / `(3+2i)·(1−4i)` | `4−2i` / `2+6i` / `11−10i` |
| CA04 | `(3+2i)/(1−4i)` | `−5/17 + 14i/17` (racionalização exata `(ac+bd)/(c²+d²) + ((bc−ad)/(c²+d²))i`) |
| CA07/REP05 · CA08/REP07 · CA09 · CA10 | `i+i` · `i²` · `1/i` · `(1+i)(1−i)` | `2i` · `−1` · `−i` · `2` |
| CD03 / REP01 | `(1+i)/(1−i)` · coerção `3+0i` | `i` (roundtrip via conj/norm²) · colapsa para `3` |

### `complex_potencias_e_simpl` (`complex_potencias_e_simplificacao`)

Potências inteiras por quadrados binários, expoente negativo por inversão e o ciclo de potências de `i` em expoentes grandes —
incluindo correções do repo antigo. `(3+2i)² = 5+12i` (CA06); `(1+i)^10 = 32i` (CP05); `(1+i)^(−10) = −i/32` (CP07); ciclo
`i^1000 = 1`, `i^1001 = i`, `i^1002 = −1`, `i^1003 = −i` (CP01–CP04); `i²+i⁴+i⁶+i⁸ = 0` (CS01: `−1+1−1+1`); `(1+i)² − 2i = 0`
(CS02: `2i − 2i`); INT03: substituir `x=2i` em `x²+1` dá `−3` após fechamento.

### `complex_conjugado`

Conjugado como transformação estrutural, incluindo distribuição quando nem tudo é literal fechável e ausência fora do alcance.
`conj(3+4i) = 3−4i` e involução `conj(conj(z)) = z` (CM01); coerção `conj(5) = 5`, `conj(3+0i) = 3` (REP01/CMP07), `3+0i`
colapsa para `3`; `conj(i) = −i`; CM04 `conj((1+2i)+(3−4i)) = conj(4−2i) = 4+2i` e `conj((1+i)²+i) = (1−i)²−i`; CM05
`conj((2+i)³·i) = (2−i)³·(−i)`. Ausência honesta: `complex_conjugate(x)` e `complex_abs(x)` para símbolo livre ⇒ nulo (sem
representação inerte, nada é fabricado).

### `complex_modulo`

Módulo exato quando quadrado perfeito e simbólico (definção clássica) quando não. `|−5| = 5` exato; `|3+4i| = 5` EXATO (CX-14);
`z·conj(z) = a²+b² = 25` (CM02); `|1+i| = sqrt(2)` (forma simbólica exata); `|i| = 1`; definição simbólica `|x+iy| = sqrt(x²+y²)`
sob a confiança D28 (par declarado real pelo chamador).

### `complex_hospital_host`

CP10 old (**CORRIGIDO** no preâmbulo do doc old: componentes não se trocam) com validação DUPLA — forma exata + conferência HOST
contra `std::complex<double>` com tolerância complexo 1e-6. `(2+3i)^5 = 122 − 597i`; as partes são lidas do resultado e comparadas
com o produto de cinco `std::complex<double>(2,3)` dentro de `close_1e6`.

### `partes_estruturais` (+ `test_extracao_fracao_goldens`)

**[ALG-01/T01 · GAP F3b/F3c]** EXTRAÇÃO REAL — `numerator`/`denominator` saem do normalizador único (`poly_canon`/`rf_from_expr`+
`rf_reduce`+`render_poly`). Polinômio é fração `E/1` exata; fora do domínio racional ⇒ NULL honesto (política F3c), nunca identidade
disfarçada. `(x²−4)/(x−2)` canonicamente cancela (gcd mônico de `rf_reduce`) ⇒ `numerator = x+2`, `denominator = 1` — a fração só
sobrevive quando NÃO há átomo comum. `(x+y)/(x+z)` não tem cancelamento possível ⇒ `denominator` devolve o FATOR `x+z` (não a
fração toda). Constante `1/2`: `numerator = 1/2`, `denominator = 1`. Polinômio `x+y`: `numerator = x+y`, `denominator = 1`.
`sin(x)+1` fora do domínio ⇒ ambos nulos. Golden `x/y`: `numerator == x`, `denominator == y`. Contrato de `index.hpp` (gr-F3):
`part(expr,pos(1))==x`, `part(expr,pos(2))==y`, `first/last` reais, posição 9 ⇒ ausência estruturada e
`EXPECT_REJECT(part(expression, position(0)))` — índice inválido lança na FÁBRICA, não no uso; `part_path` aninhado extrai em
profundidade e caminho que atinge nó atômico termina em ausência.

### `comprimento_e_substituicao`

`length`/`part`/`span`/`from_end` reais e `substitute` REAL sem avaliação implícita (pureza). `length(list(x,y)) == 2`, nó atômico
tem comprimento 0; roundtrip `length ↔ part`: todo índice `1..length` devolve parte não-nula (promessa de `length()` nunca falha,
F3); `span(2,3)` inclusivo e `from_end(1)` reais; `span(3,2)` invertido = seleção vazia tipada. Substituição: `substitute(x+1, x, y)
== y+1`; forma com lista de `Replacement` é executável; substituição PRESERVA forma sem avaliar (`x²−1` com `x→1` vira `1²−1`, não
0); múltiplas substituições aplicam SIMULTANEAMENTE (sem corrente `x→y→z`); payloads discriminantes sobrevivem ao rebuild
(`fn_identity` de `custom_function`).

### Avaliação `n_evaluate` (T02/COR-03, sete cenários)

Política completa documentada em `src/algebra/structural.cpp`. Cada caso numérico novo traz (a) assert exato quando
inteiro/racional e (b) verificação INDEPENDENTE — partição alternativa, valor de tabela à mão ou série calculada dentro do próprio
teste.

- `avaliacao_inerte`: a avaliação não atravessa a forma inerte (`hold(HoldKind::All,{x})`), símbolos livres permanecem simbólicos
  (sem estado global puxando valores) e hipóteses não mutam o comportamento observável.
- `avaliacao_inteiros_exatos` (cenário do grupo impresso; função `test_avaliacao_inteiros_exactos`): origem `expression_evaluate_tests.cpp` — `1+1 → 2`; `2+3·4 = 14` à mão (precedência real);
  `-(-(-1)) → −1`; `2−(−1) = 3`; independência: `(2+3)` e `(1+4)` convergem ao MESMO Rational; overload com `Assumptions` dobra
  literal puro igual.
- `avaliacao_fracoes_exatas`: `1/2 · 2/3 = 1/3` (redução gcd exige denominador 3); `(2/5)·(5/2) = 1` (independente); `1/(3/4) =
  4/3`; `(2/3)³ = 8/27`; `(2³)² = 64` (torre dobrada bottom-up); `2¹⁰ = 1024` com tipo `Rational` (inteiro jamais vira decimal,
  D29); expoentes negativos `(1/2)^(−2) = 4`, `2^(−2) = 1/4`.
- `avaliacao_especiais_exatos`: `sign(−5) = −1`, `|−7/2| = 7/2` (via `make_fn`, API pública); adversarial ao truncamento
  `floor(−7/2) = −4` (piso, não truncate) e independência via árvore diferente `floor(−14/4) = −4`; `floor(7/2) = 3`; C1:
  `(1+2)³·2 = 54` e `ev(ev(t)) == ev(t)`.
- `avaliacao_aproximada_1e10`: `sin(1) ≈ 0.8414709848078965` (tabela à mão) E confere com `taylor_sin_local` — série de Taylor
  LOCAL calculada no teste, para que a libm não seja testemunha; `exp(1) ≈ 2.718281828459045` confere com `taylor_exp_local`
  (`Σ xⁿ/n!`, resíduo < 1e-11 em x=1). Helper `near_approx` exige `is_approximate(value)` explicitamente.
- `avaliacao_promocao_sqrt`: exato ⊗ aproximado promove para approx explícito — `1 + ~0.5 = ~1.5` (nó DISTINCT, nunca `Rational`);
  `√2 ≈ 1.4142135623730951` verificado POR PROPRIEDADE (o quadrado devolve 2); `complex(1+2, 4) = 3+4i` EXATO (parte complexa
  dobra por dentro).
- `avaliacao_ausencias`: `5/0`, `log(0)`, `log(−1)` (fora do domínio real) e `arcsin(2)` (|x|>1) ⇒ AUSÊNCIA (`Expression()`),
  nunca exceção nem palpite; árvore com símbolo livre é IDENTIDADE por mais literais que contenha.
- `avaliacao_formas_intactas`: `pi` permanece folha intacta (não se fabrica valor no núcleo); `Hold` nunca é atravessado, mesmo
  puro; `gamma(3)` intacta mesmo sabendo que Γ(3)=2 (gap registrado); `0⁰` decisão adiada — intacto, nada de 1 silencioso.

### `dec06_acucar_sem_kind`

DEC-06=B — consequência estrutural documentada dos recíprocos-açúcar para matching/patterns: não existe `FnKind::Sec`, logo um
padrão por kind NÃO os vê como família própria. `sec(x)` é `NodeType::Pow` com `fn_kind() == None`; `csc/sech/csch` seguem a MESMA
convenção açúcar-over-reciprocal; o expoente canônico é exatamente `Rational(-1)` estável; adversarial: `sec²−tan²≠1` não é provado
(regra circular com recíproco fora do lote — ausência honesta).

### TRG-04: `trig_factor` e `function_expand` (quatro cenários)

Fatoração de anel sobre átomos trig e expansão real via machinery compartilhado. Dupla verificação por golden: estrutura canônica
pinada + verificação independente (expander pelo caminho distinto ou avaliação HOST `<cmath>` com tolerância 1e-10 da spec §7). O
helper `eval_host` avalia árvores limitadas a Symbol/Add/Mul/Pow(int)/Fn trig; qualquer forma fora do alcance devolve NaN (tratado
como ausência).

- `trg04_factor_real` — pins: `cos²x−sin²x = (sin x+cos x)(cos x−sin x)` (diferença de quadrados); `sen x·cos x + sen²x = sen x·
  (sen x+cos x)` (GCD de monômios); `senha²−cosh² = (sinh+cosh)(sinh−cosh)`; `tan²x−1 = (tan x−1)(tan x+1)`; conteúdo de Gauss
  preservado `3(sen x+cos x)`. Independência: `expand(trig_factor(p)) == expand(p)` (caminho distinto) e o fatorado bate com std
  trig em `x=0.7`/`1.9`; identidade por caminho distinto: o fatorado de `senha²−cosh²` vale `−1` em dois pontos.
- `trg04_factor_adversarial` — `sen x+cos x` irredutível ⇒ fiel; `gamma(x)` não é superfície trig ⇒ fiel; `x²−y²` pertence a
  `factor()` (aqui fica fiel); `1/sen x` fora do domínio polinomial ⇒ fiel; `sin(x)^n` com expoente simbólico não polynomializa
  (DEC-09) ⇒ fiel. Contraste por ARBITRAGEM (decisão A): a forma sai como PRODUTO de anel e NÃO colapsa — o colapso de ângulo-duplo
  tem porta estabelecida em `simplify`/`trig_reduce`/`refine` e `trig_factor` não cria segunda porta para a mesma identidade.
- `trg04_function_expand_real` — `function_expand(sin(x+y)·cos(x+y))` abre nos quatro termos cruzados por fórmulas de adição +
  distribuição; `function_expand(sin(x+y))` pela fórmula; `(cos x+sen x)²` distribui sobre a forma expandida. Independência host: em
  `(x,y)=(0.3,0.7)` vale `sen(1)·cos(1)`; em `x=0.4`, `(cos+sen)²`.
- `trg04_function_expand_adversarial` — especiais fiéis (`gamma`), sem superfície trig a expansão fica fiel (distribuição genérica
  não é contrato aqui), `sqrt(sin x)` intacto, expoente simbólico DEC-09 não expande.

### `cor02_complex_expand_truncamento`

**[COR-02]** truncamento de `complex_expand` NÃO pode publicar normalização parcial. Antes, acima do teto o percurso era
interrompido e publicava a árvore com `i²` ainda não reduzido (medido: 1 nó `Pow` por reduzir em profundidade 140 e 200); agora é
AUSÊNCIA. Expectativa escrita À MÃO: `i²` vale −1, logo a pilha de `n` fatores é `(−1)·x·…·x` — montada SEM usar `complex_expand`
(comparação estrutural independente). Dentro do orçamento: profundidade 5 fecha `i²=−1` e devolve `−x⁵` exato; profundidade 20
fecha por EQUIVALÊNCIA matemática (oráculo independente nº2) e `count_unreduced_i_squares == 0`. Adversarial: profundidade 140
(`> 128`, teto declarado) e 200 ⇒ `is_null()` determinístico (puro, C1); entrada nula segue sendo ausência (contrato pré-existente
intacto).

### `trg_recomposicao_pitagorica`

**[regressão API-trig_reduce]** recomposição de somas pós-redução — cada potência par vira meia-ângulo e a SOMA é recomposta via
normalização canônica sobre átomos opacos, só quando o node-count cai ESTRITAMENTE (princípio candidata-menor). `sen²x + cos²x`
recomposta em `1` EXATO (caso nomeado pelo usuário/demo); `cos²x − sen²x` → `cos(2x)`; hiperbólicas seguem a mesma regra de sinal
(família EQU-HYP): `sinh²−cosh² → −1`, `sinh²+cosh² → cosh(2x)`. Anti-colapso-falso: ângulos DISTINTOS não dobram — `sen²x + cos²y
≠ 1`, com dump canônico `add(mul(1/2,cos(mul(2,y))),mul(-1/2,cos(mul(2,x))),1)` preservando os dois átomos. Controle: potências
ISOLADAS mantêm a forma meia-ângulo pinada (recomposição só toca somas).

### Specs pendentes `[SHC-093A-prep]` (três grupos)

Serve BOTH vencedores da arbitragem pendente (fatia-i opção-A do SHC-093 e R2/S2 do design SHC-103). RED medido pré-spec
(`evidence/probe_shc093a.*`): HOJE os nós Complex são OPACOS à expansão geral MESMO COM PARTES RACIONAIS — `(1+i)+(1−i)` não fecha e
`equivalent((1+i)(1−i),2) = FALSE`; com radicais idem. Esperados INDEPENDENTES por caso: fórmula à mão validada em python/Fraction
— `z = a + b√d·i ⇒ z + c̄z = 2a` EXATO e `z·c̄z = a² + d·b²` EXATO (zero estimativa flutuante). Flag `kComplexCollapseLandado =
false`: hoje imprime PENDENTE e nunca falha; no commit do colapso arbitrado flipa e vira assert-duro automaticamente.

- `shc093a_prep_colapso`: corpus de 16 casos `z = re + coef·√rad·i`, cada um com (i) FECHO-aditivo `z + c̄z = 2·re` EXATO e (ii)
  NORMA-consistente `z·c̄z = re² + rad·coef²` EXATO.
- `shc093a_prep_honestidade`: asserts-duros duráveis — enquanto opaco (estado-intermediário sob QUALQUER rota) nenhuma publicação
  afirma valor FALSO (`sum ≠ 3`, `prod ≠ 4` para `z = 1+√2·i`) e o produto conjugado nunca se confunde com `z·z`. Nota
  anti-duplicação: o truncamento de orçamento NÃO é re-pinado aqui — COR-02 já o pina no cenário irmão acima nesta mesma suíte.
- `shc093a_prep_determinismo`: C1 — três repetições produzem MESMAS formas para `z = 2+√3·i`; assert-duro, vale hoje e sob qualquer vencedor.

## `tests/algebra_trig_identities_test.cpp`

**Propósito.** Camadas de fábricas + identidades + expansões transcendentes: testes DOURADOS da especificação
`docs/TODO.md` §COB-06 nível T, com VERIFICAÇÃO DUPLA — (a) asserts simbólicos via `equivalent()`/igualdade estrutural/`check_dump`
e (b) verificação numérica independente contra `std::sin/cos/tanh/...` do host com `kTrigTol = tol_decimal` (1e-10). Origem: matriz
antiga `FORMULA_MANIPULATION_TEST_MATRIX.csv` (T01, S02) e níveis 04/10 da proposta adaptada. Ilha numérica independente:
`neval(expr, x, y)` avalia em `double`; `safe_points() = {0.3, −1.1, 2.0}` são os pontos racionais seguros por família (domínios
respeitados). Cada bloco roda por `run(fn)`; o rótulo impresso é o `group(...)` interno.

### `fabricas_transcendentes`

As fábricas públicas tipadas precisam produzir exatamente o nó de catálogo e bater com a stdlib. `sinh/cosh/tanh/arcsin/arccos/arctan`
produzem `Fn(Sinh)`, `Fn(Cosh)`, ...; `check_dump(sinh(x),"sinh(x)")` e `check_dump(arctan(y),"arctan(y)")` provam que o formatador
usa o nome de catálogo; `fn_kind_of` fecha ida e volta ("sinh"→`Sinh`, "arcsin"→`ArcSin`). Numericamente `sinh/cosh/tanh` batem com
o host nos três pontos seguros; `arcsin`/`arctan` em `−0.5` e `0.3` (domínio de `arcsin`: |x| < 1).

### `valores_especiais`

Tabela de valores exatos em pontos notáveis, com um gap honesto explicitado. Provados via `equivalent`: `sin(0)=0`, `cos(0)=1`,
`tan(0)=0`, `exp(0)=1`, `log(1)=0`, `log(e)=1`, `sinh(0)=0`, `cosh(0)=1`, `tanh(0)=0`, `arctan(0)=0`, `arcsin(0)=0`. Gap:
`arccos(0) ≠ 0` (o valor é π/2 e a tabela estrutural ainda não cobre esse ponto).

### `identidades`

Piragóricas e relações básicas provadas por `equivalent()`, com adversariais de ausência. Positivos: `sen²x+cos²x = 1` (T008);
`sen²x = 1−cos²x`; `tan = sin/cos` (destrava o gap de `∫tan`); `cosh²x−sinh²x = 1`; `tanh = sinh/cosh`; `sinh`/`cosh` pelas definições
exponenciais (`½(eˣ ∓ e⁻ˣ)`). Adversariais (ausência de prova é resposta honesta): `tan ≠ sin`, `sinh ≠ cosh`, `tanh ≠ tan`,
`sen²+cos² ≠ 2`.

### `trg05_pitagorica_hyperbolica`

**[TRG-05/U5]** piragórica hiperbólica `cosh² → 1+sinh²`. Origem: `docs/archive/notes_unit5_design.md:18` (falta registrada) + forma
fechada de `∫cosh²dx` da família G&R 2.414 (primitiva conferida à mão por diferenciação). `cosh²x = 1 + senh²x` e universalidade em
argumento composto (`cosh²(x+y) = 1+sinh²(x+y)`); conferência analítica por derivação: `d/dx[(x + sinh x·cosh x)/2] ≡ cosh²x`
(comprovada por `differentiate` + `expand`); conferência numérica com o host. Adversariais que delimitam a regra: NÃO dispara em
`sinh²`; expoente ÍMPAR `cos³x` permanece fiel; expoente não-literal (`cosh(x)^x`) não dispara — a piragórica só casa em base
`Fn Cos/Cosh` com expoente LITERAL 2.

### `identidades_log`

Regras logarítmicas condicionais — cada uma dispara somente sob a hypothesis declarada. `log(ab) = log a + log b` sob `positive(b)`
(sem hypothesis NÃO dispara); `log(a^r) = r·log a` sob `positive(a)`; `log(exp x) = x` sob `real(x)`; `exp(log x) = x` sob
`positive(x)`; base negativa nunca decompõe (domínio honesto).

### `inversas_trig`

Composições diretas (função∘inversa) versus reversas — as diretas são incondicionais ou semi-condicionais, as reversas exigem escolha
de ramo. `tan(arctan x) = x` incondicional; `sin(arcsin x) = x` e `cos(arccos x) = x` sob `−1<x<1` declarado (`greater`/`less`); sem
bounds a composição NÃO dispara; e a composta inversa (`arcsin(sin x) = x`) permanece NÃO-provada (exige escolha de ramo — tratado no
grupo DEC-04 abaixo).

### `expansoes` (dois blocos com o mesmo rótulo impresso)

`test_expansao_adicao` — T01: `trig_expand(sin(x+y))` é a forma exata `sin x·cos y + cos x·sin y`; conferência host em `(x, y=x+0.4)`
para `sin`, `cos` e `sinh(a+b)`; `trig_expand(gamma(x))` permanece fiel. `test_reducao_e_conversoes` — `trig_reduce(sin²x)` é a forma
exata `(1−cos2x)/2` (conferida com o host); `trig_reduce(sinh²x) = (cosh2x−1)/2` também conferida; expoente ímpar (`sin³x`)
permanece fiel; `trig_to_exp(sinh/cosh)` confere numericamente e os roundtrips `exp_to_trig(trig_to_exp(sin x)) == sin x` e o
hiperbólico `cosh` fecham estruturalmente.

### `simplificacao`

Integração identities↔simplify/refine — o critério de custo decide quando a identidade vale a pena. `simplify(sen²+cos²) == 1` (S02,
custo menor vence); `simplify(cosh²−sinh²) == 1`; `simplify(tan(x))` permanece `tan(x)` (reescrever como sin/cos custaria mais —
node_count); `refine(log(exp x), real(x)) == x`; `refine(log(2x), positive(x))` devolve forma não-nula e continua equivalente sob as
hypotheses.

### `dominio_recusas`

Fronteira de domínio e recusas honestas. `EXPECT_REJECT(rational(1, 0), …)` — denominador zero é recusado na fábrica (A016). Conversão
para os imaginários exige Complex completo: `sqrt(-1) ≠ i` aqui (gap documentado). Adversarial: somas distintas permanecem distintas.
Numeric aproximado fica FORA do normalizador racional (ilha opt-in D29): `~0.5 ≠ 1/2` na prova exata. Conferências host nos pontos
seguros: `sen²+cos²=1`, `tan=sin/cos`, `cosh²−sinh²=1`, e `log(2x)`/`log a + log b` em `{0.3, 1.7}` (domínio do log: x > 0).

### `dec06_fabricas_acucar`

**[DEC-06=B]** recíprocos trig/hiperbólicos como AÇÚCAR estrutural: fábricas `sec/csc/sech/csch` sobre `pow(fn,−1)` SEM enumerador
novo em `FnKind`. Asserts estruturais EXATOS (açúcar ≡ pow por construção), impressão estável pinada e conferência numérica
independente. `sec(x) == pow(cos x,−1)`, `csc(x) == pow(sin x,−1)`, `sech(y) == pow(cosh y,−1)`, `csch(y) == pow(sinh y,−1)`. O nó é
`Pow` com `fn_kind() == None` — NÃO há kind dedicado (matching por kind não distingue `sec` de qualquer `pow(cos,−1)` estruturalmente
igual: gap aceito por DEC-06=B). Impressão canônica pinada: `check_dump(sec(x),"pow(cos(x),-1)")` e `check_dump(csch(y),"pow(sinh(y),-1)")`
— "sec" não existe no catálogo, logo o parser round-trip permanece honesto. O CATÁLOGO não mudou: `fn_kind_of("sec"/"csch")` cai em
`FnKind::None` e a varredura de `catalog_fn_names()` confirma que recíprocos não entraram. Conferência host: `sec/csc/sech/csch`
batem com `1/cos`, `1/sen`, `1/cosh`, `1/senh` nos pontos seguros (sem polos).

### `dec06_pitagorica_reciproca`

Piragórica EXTENDIDA a formas com recíproco, derivada da identidade hiperbólica já presente (`cosh²−sinh²=1`) dividida por `cosh²`.
Sem resposta pré-programada: a prova sai do motor via `equivalent()`. `tanh²x = 1 − sech²x` e a forma colapsada `sech²x + tanh²x = 1`.
Adversariais: `tanh² ≠ 1 + sech²` (sinal trocado não prova) e GAP DEC-06: `tan² = sec² − 1` NÃO é provado (piragórica circular com
recíproco fora do lote — não há regra circular sobre `pow(cos,−2)`). Convenção de domínio já existente no repo pinada aqui:
`sec(x)·cos(x) = 1` sob convenção de polos-excerados (herda a política racional-exata `x·x⁻¹≡1` da U7b). Gap herdado: `sqrt(4) ≠ 2`
não dobra (ramos/raízes fora do escopo). Conferência host: `tanh²` e `sech²`.

### `dec04_ramos_principais`

**[DEC-04=B / TRG-02]** composições função∘inversa no RAMO PRINCIPAL. Origem: `INVERSE_TRIG_VALIDATION.md` §3/§24 (reverse
compositions exigem interval restrictions; "should not automatically simplify without sufficient assumptions"). Intervalos principais
ABERTOS (endpoints fora: a API não tem desigualdade não-estrita — gap). Dupla verificação: prova sob hypotheses explícitas + AUSÊNCIA
sem elas; adversariais de intervalo errado/par trocado (regra D3). Provas: `arcsin(sin x) = x` sob `−π/2<x<π/2`; `refine` aplica a
mesma regra; `arctan(tan x) = x` sob o mesmo intervalo (polos excluídos pelo intervalo aberto); `arccos(cos x) = x` sob `0<x<π` —
**repin DEC-58**: o helper `acos_interval()` mudou de `hi = 2π` para `hi = π` porque o consumidor descreve "sob 0<x<π" e o guarda
exigia `hi == 2π` estruturalmente, logo toda publicação anterior era INSOUND; agora helper e descrição dizem a mesma coisa. Ausências
garantidas: sem hypothesis as três composições ficam ausentes. Adversariais: `x ∈ (2,3)` fora do ramo principal ⇒ ausente; `arccos`
com intervalo `(−π/2,π/2)` NÃO dispara; `arcsin∘cos` e `arctan∘sin` (pares trocados) não têm regra de ramo; só lower bound não basta
(intervalo fechado exigiria `<=`).

### `dec04_arccos_repin_negativos`

**[SHC-086 · repin-R2-integral DEC-58]** — os negativos discriminantes: o que o laudo celebrava como refutado-exato vira AUSÊNCIA-TIPADA
sob o MESMO par de hypotheses `(0,2π)` que antes publicava-e-provava TRUE. `arccos(cos(3π/2)) = 3π/2` vira ausência: refutado
`[exact]` — `cos(3π/2)=0 ⇒ arccos(0)=π/2 ≠ 3π/2` (coeficiente 3/2 ≠ 1/2 em Q). `arccos(cos(5π/4)) = 5π/4` também ausente
(`[numeric-evidence tol 1e-12: cos(5π/4) = −√2/2 ⇒ arccos = 3π/4]`). Conferência com o host usando π do host (constante
`3.14159265358979323846`, independente do motor — M1): `acos(cos(3π/2)) = π/2` e `acos(cos(5π/4)) = 3π/4` dentro de `kTrigTol`. Borda
`x = π`: a identidade VALE na borda (`[numeric-evidence]` host) — a ausência vem da API sem `≤`, não da matemática (fronteira DEC-58:
aberta, consistente com as irmãs arcsin/arctan). GAP borda-aberta: símbolo sob apenas `(0,+∞)` fica ausente.

### `dec04_arccos_repin_familia`

Garantir que a regra cobre a FAMÍLIA (ângulo genérico em `(0,π)`), não só a instância-testada `x`, e que a ausência permanece onde o
alvo é trocado. `arccos(cos(x²)) = x²` fecha sob hipótese ACERCA DO PRÓPRIO ÂNGULO (`0 < x² < π`). Negativos: wrapper trivial
`add(x,0)` ⇒ AUSÊNCIA honesta (a regra estrutural casa com o ângulo ESCRITO; sem normalização prévia não publica ≠ valor errado —
medido); hipóteses em `x` NÃO bastam para ângulo `x²` (alvo trocado); símbolo-sem-hypothesis permanece ausente (D3); múltiplo concreto
de `2π` nunca fecha por esta regra (corpus de borda).

### `dec04_verificacao_numerica`

Conferência numérica independente nos host libs — dentro dos intervalos a identidade confere; FORA dela o host confirma que quebra (a
ausência é factual, não conveniência). Dentro: `asin(sin p) = p` e `atan(tan p) = p` para `p ∈ {−1.4, −0.3, 0.7, 1.4}`; `acos(cos p) = p`
para `p ∈ {0.4, 1.5, 2.9}`. Fora (erro > `kTrigTol`, confirmando a quebra): `arcsin(sin 3) ≠ 3` (3 ∉ intervalo), `arccos(cos 3.5) ≠ 3.5`
(3.5 > π), `atan(tan 3.5) ≠ 3.5` (polo em π/2).

### `dec04_convencao_log_potencias`

Convenção ÚNICA de ramo principal estendida (coerência DEC-04 item 3) — as regras condicionais de log/potências já pressupõem o ramo
principal (corte em `(−∞,0]`, guards `real`/`positive`); aqui ficam PINADAS com goldens + dupla verificação, sem machinery novo.
`log(exp x) = x` sob `real(x)` (ausente sem — ramo complexo é CPL-02); `exp(log x) = x` sob `positive(x)`; `log(a^r) = r·log a` sob
`positive(a)` com expoente fracionário. Repin DEC-40 · BUG-SHC-037: o pin que antes amarrava o colapso INCONDICIONAL `(e^t)^r → e^{rt}`
só em comentário agora tem prova exata — `Log(e^t) = t − 2πik`, logo `z = 3πi` dá `e^{3πi} = −1` (correto: `(−1)^{1/2} = i`), enquanto
o colapso publicava `e^{3πi/2} = −i` (troca de sinal; para `Im(t) ∈ (π,3π]` o LHS é `−RHS`). Portanto `r` NÃO-inteiro agora exige
`real(t)`; sem declaração ⇒ AUSÊNCIA honesta (o refiner não tem canal `FailureKind`: guardar = recusar). Expoente INTEIRO segue ungated
(`(e^z)² = e^{2z}`). Adversarial: `sqrt(x²) = x` SEM hypothesis fica ausente (o certo seria |x|) e fecha sob `positive(x)`. O helper
`dec04_host_confere` acrescenta a dupla numérica `(e^x)^(1/2) = e^{x/2}` e `log(x^(1/2)) = ½·log x` em `x ∈ {0.3, 1.7}` (extraído só
para caber no teto de 30 linhas).

### `trg03_valores_especiais`

**[TRG-03]** aritmética de constantes opacas π — valores especiais. Contrato: `docs/solver_engine_prep_f2.md` §2 (TRG-03 é o PRIMEIRO
sub-lote da F2, decisão do usuário). Tabela ESTRUTURAL para ângulo `k·(π/2)`, `k ∈ ℚ`, sobre o átomo OPACO `pi()` — matching contra os
terminais canônicos (padrão DEC-04=B, `inverse_composition_rule`). Polos (tan em ímpares de π/2) e `k` fora da tabela = AUSÊNCIA HONESTA.
Goldens STRUCTURAIS via `equivalent()`: nunca decimais (DES-11 pendente: `n_value` recusa amostrar π).

- `trg03_positivos`: `sin(pi/2)=1`, `sin(−pi/2)=−1`, `cos(pi)=−1`, `cos(pi/2)=0`, `tan(pi/4)=1`, `cos(0)=1`, `sin(pi)=0`, `tan(0)=0`,
  `tan(−pi/4)=−1`.
- `trg03_periodo_e_forma_expandida`: `sin(5pi/2)=1` e `cos(3pi/2)=0` (extensão trivialmente sound por aritmética modular de `k`:
  períodos 2π para sen/cos, π para tan); `pi/2+pi/2 = pi` (regressão: o canon polinomial top-level já colapsa) e `sin(pi/2+pi/2) =
  sin(pi) = 0` (cobertura da forma DENTRO de Fn).
- `trg03_negativos_ausencia_honesta`: cada pin compara com o valor MATEMATICAMENTE verdadeiro que fica FORA da tabela inicial, provando
  que ele NÃO dobra — `sin(pi/3) ≠ √3/2`; `tan(pi/2)` permanece ausente como 1 E como 0 (polo honesto); `sin(pi/5) ≠ √(10−2√5)/4`.
  Precedente da casa citado no código: o golden "sqrt(4)=2 não dobra" de `test_dec06_pitagorica_com_reciproco`.

### `equ001_colapso_circular`, `equ001_colapso_hiperbolicas`, `equ001_colapso_numerico`

Grupo EQU-001 — colapso de SINAIS das piragóricas ao quadrado. Origem: regressão EQU-001/EQU-HYP, auditoria de soundness
(auditoria de soundness + `failures.jsonl` @47e1016 — ambos removidos com `docs/audit/**` por decisão do
dono; o achado permanece descrito aqui): a ramificação circular de `collapse_hit` devolvia 1 para
TODAS as combinações de sinal (linhas 705-706 inalcançáveis) e o `return doubled` hiperbólico caía errado em `(−,+)` e `(−,−)`. Regras
corretas nos 4 sinais:

| Tipo | Combinação | Resultado |
|---|---|---|
| circular | `+sen² +cos²` / `−sen² −cos²` | `1` / `−1` |
| circular | `+sen² −cos²` / `−sen² +cos²` | `−cos(2t)` / `+cos(2t)` |
| hiperbólica | `+cosh² +sinh²` / `−cosh² −sinh²` | `cosh(2t)` / `−cosh(2t)` |
| hiperbólica | `+cosh² −sinh²` / `−cosh² +sinh²` | `1` / `−1` |

FAMÍLIA DE PERMUTAÇÃO: cada identidade é provada nas DUAS ordens de operandos — o par canônico nunca deve mudar o resultado do colapso,
e a assimetria era parte do defeito. Adversariais: nenhuma combinação mista pode reclamar 1 (`sen²−cos² ≢ 1`, `−sen²+cos² ≢ 1`,
`−sen²−cos² ≢ 1`; nas hiperbólicas `−cosh²+sinh² ≢ 1` e `−cosh²−sinh² ≢ 1`). O terceiro grupo (`equ001_colapso_numerico`) confere as
oito combinações com o host nos pontos seguros. O struct compartilhado `Equ001Atoms` concentra os átomos (a construção repetida ficaria
>30 linhas por função).

### `gap_s_roundtrip_angulos_escalados` e `gap_s_recusas_honestas_escalado`

**SHC-GAP-S** — round-trips de ângulos CIRCULARES escalados. Esperado derivado À MÃO pela identidade de Euler, incondicional em ℂ para
`k` inteiro literal: `(e^{iku} − e^{−iku})/(2i) ≡ sin(k·u)` e `(e^{iku} + e^{−iku})/2 ≡ cos(k·u)` — sem hipótese de
ramo/periodicidade, é exatamente a definição de sen/cos. Verificação dupla no padrão do TU: igualdade estrutural (contrato de FORMA, D4)
+ conferência numérica contra o host (M1/M2). Positivos: roundtrip fecha para `sen(2x)`, `cos(3x)` (`k` inteiro viaja no ângulo), borda
`k=1` com variável renomeada (`sin(y)` — byte-fiel ao roundtrip pré-fix), escala negativa `sen(−2x)` (sinal do `k` viaja estruturalmente)
e ângulo composto `sen(2·(y+1))`. Controles intra-família: os hiperbólicos que já funcionavam NÃO podem regredir (`cosh(2x)`,
`sinh(3y)`). Conferência host nos pontos seguros.

Recusas (M3 — recusa é AFIRMAÇÃO): ângulo `a·x` com átomo livre não é escala racional, logo o strip não raspa nada (`k` fica estrutural
1) e a identidade de Euler vale para TODO expoente complexo — o roundtrip fecha como `sin(a·x)`, idêntico ao PRE-fix (linha simbólica do
corpus de drift byte-a-byte igual nas duas libs); escala fracionária `x/2` fora da família inteira ⇒ AUSÊNCIA nomeada (não chute); escala
zero degenerada ⇒ recusa (nunca colapso ad-hoc do coeficiente); e o caso mais fino — o par euler `(e^{2ix} + e^{−2ix})` SEM o fator `1/2`
vale `2·sen(2x)`, não `sen(2x)`, portanto a guard `coefficient == 1/2` tem de continuar barrando mesmo com `k` inteiro válido (prova de
que o fix NÃO faz colapso ad-hoc por conveniência).

### `bug_msq_*` (estabilidade, controles de regras irmãs e pino DEC-54-R1)

**BUG-MATCH-SQUARED-LIFETIME** (segunda manifestação de edo009f1). RED medido (`evidence/exec-match-squared/REPORT.md`): pré-fix,
`match_squared` guardava ponteiros para o buffer do temporário de `flatten_mul` e dereferenciava após a destruição — UB lido sob
alocador de quarentena (bloco não-vivo em `trig_identities.cpp:765`). O input é a FORMA exata que exercita o frame: `Add` com termos
`Mul(coef, Fn²)`, o shape que `root_multiplicity → full_simplify` injeta. Estabilidade (grupo `bug_msq_estabilidade_do_shape_que_abortava`):
`2·sen²x + 3·cos²x` roda `full_simplify` 50× e permanece igual (chacoalha o estado do alocador); coeficientes não-unitários ⇒ ausência
honesta de colapso; negativo discriminante — a vizinha `3·sen² + 3·cos²` NÃO COLAPSA (permanece igual à entrada): a piragórica
exige coeficiente unitário, logo não há fusão indevida para `3` nem para forma colapsada alguma.

Controles de regras irmãs (`bug_msq_controles_de_regras_irmas`): o colapso piragráfico exercitado pelo MESMO frame precisa continuar
disparando pós-fix (prova de que o fix não matou a técnica) — `sen²+cos²=1` colapsa e `−sen²+cos²` colapsa para `cos(2x)` (ramo de sinal
misto). Conferência numérica: `2sen²+3cos²` e `cos(2x)` batem com o host.

O terceiro grupo (`bug_msq_dec54r1_pino_discrimina_apenas_com_quarentena_dev_ou_asan`) declara OBRIGATORIAMENTE seu alcance
(DEC-54-R1 opção (a)): só vira GATE discriminante sob (i) build quarentena-dev (o mesmo mecanismo que mediu o RED original de 7a583f7)
ou (ii) sanitizer externo detectado via `__SANITIZE_ADDRESS__`/`__has_feature(address_sanitizer)`. Em MinGW/UCRT puro o alocador padrão
PRESERVA bytes liberados, o loop passa MESMO com o bug reinstalado — cobertura-de-aparencia NÃO vale como prova de ausência de UAF fora
dessas condições (`evidence/investigate-uaf/REPORT.md`, seção RED/GREEN). Sem sanitizer, o grupo imprime `[AVISO-DECLARADO]` dizendo isso na
própria execução.

### `shc087_exp_prod_multi_base_funde_sem_busy_loop`

**SHC-087 / DEC-58-B** — pino regressivo do busy-loop em `exp_arg_add`. RED pré-fix medido (`evidence/exec-shc087/RED_pre.txt`): `refine`/
`equivalent` de `Mul` com ≥2 fatores `Exp` de bases estruturalmente distintas congelava em RC=124 (~10 s, processo isolado). Esperados
`[exact]` pela lei de expoentes `e^x·e^y = e^{x+y}` em todo ℂ (contrato incondicional declarado na fonte), conferidos independentemente
por `evidence/exec-shc087/verify_shc087.py`. Casos: `refine(e^x·e^y) == e^(x+y)`; `equivalent(e^x·e^y, e^(x+y))` PROVA a identidade (a rota
`trig_id_rewrite` também congelava pré-fix); negativo discriminante `e^x·e^y ≠ e^{x−y}` — a fusão NÃO prova igualdade falsa vizinha;
tripla mista `e^x·e^x·e^y → e^{2x+y}`; coeficiente fracionário `e^x·e^{x/2} = e^{3x/2}` continua fechando; controle mesma-base drift-zero
`e^x·e^x → e^{2x}`; e `Add` no topo intocado (fora da regra de produto).

## `tests/algebra_part_substitute_c27_test.cpp`

**Propósito.** `[cases-c27]` conversão-a-regressão das linhas machine-readable de `evidence/briefs/reports/shc_cycle_027_cases.tsv` (+ mapa
`shc_cycle_027_structural_part_substitute_map.md`) para a família algebra. Regra da missão §8 (precedente-canônico `c7ec028`/`[cases-c16]`):
cada linha foi MEDIDA LOCALMENTE pré-conversão contra a lib PRISTINA (`git archive HEAD` em `base/`, probes `evidence/exec-cases-c2731/probe_c31.*`)
— os pins asserts o MEDIDO, nunca o assumido. Recusas-honestas/gaps são pinados como AUSÊNCIA-DOCUMENTADA-do-estado-medido-hoje;
expansão-legítima-futura exige repin deliberado.

Linhas NÃO convertidas (motivo no cabeçalho e em `docs/regressoes_cases_c27_c31.md`): V2_pod-position/fromend/-neg (CRASH exit=127 — chamar
`select_part` com Index POD inválido ABORTA o processo nos dois perfis; nenhum cenário ctest-safe até o land do guard SHC-154); V1_P1b/P1c
(unicidade-posicional já pinada em `engine_rewriting_test.cpp:373-440`, pins `shc150_*` vivos — não-duplicar); V1_P5 parcial (part_path
intermediário-nulo já pinado em `api_shape_test.cpp:767-768`); V3_replace_all-chain (zona-paralela SHC-152, apenas referência-comparativa).

### `cases_c27_ponto_conteudo`

V1_P1/V1_P8/V1_P7 — match-por-CONTEÚDO é sonoro; imutabilidade e payloads ok. `substitute(x*y + (x*y)^1, x, z)` produce
`"add(mul(z,y),pow(mul(z,y),1))"`: TODAS as ocorrências trocadas por conteúdo (ReplaceAll coerente; a mecânica-defeito-SHC-150 de
endereçamento-ponteiro NÃO vive nesta fronteira — medido, mapa §Técnica-0). V1_P8a: substituição NÃO muta a entrada (imutável-compartilhado).
V1_P8b: substituto-sem-ocorrência devolve a MESMA árvore (fast-path changed-flag).

### `cases_c27_payloads`

V1_P7 — igualdade-estrutural-COMPLETA com payloads discriminantes. `custom_function("q")(x) ≠ builtin sin(x)` (`fn_identity` discrimina);
`approximate(0.5) ≠ approximate(0.25)` (compara por BITS bit a bit — payload discriminator completo); consequência na fronteira: trocar
`x→z` atinge AMBOS os nós mas preserva identidades — `substitute(q(x)+sin(x), x, z)` produce `"add(q(z),sin(z))"` (corrabora card
ABSTRATAS-S2b fechado).

### `cases_c27_single_pass`

V1_P2/P3/P4 — semântica-single-pass documentada-AUSENTE na fronteira (SHC-160/SHC-159). V1_P2 (GAP-DOC SHC-160): a ponte-vetorial é
single-pass first-match-wins — `substitute(x+1, {{x,y},{y,z}})` produce `"add(y,1)"`: o símbolo-reinserido permanece STALE e o header NÃO
declara isso (gap-informacional pinado como estado-medido-hoje; declaração-additiva ou normalização = decisão-do-dono). Controle medido na
mesma execução: chamadas SEQUENCIAIS convergem para o ponto-fixo (`add(z,1)`) — divergência-de-família determinística. V1_P3: o lado `to`
nunca é re-descido contra as próprias regras — `substitute(x+1, x, x*y)` produce `"add(mul(x,y),1)"` (comportamento documentado-em-comentario-interno
em `structural.cpp:50-52`, sonoro). V1_P4 (OBS SHC-159): `Replacement.from` nulo é identidade-SILENCIOSA **sem canal** — pinado como
estado-medido-hoje (recusa-nomeada-upfront seria a paridade-da-casa; expansão exige repin deliberado).

### `cases_c27_canais_nulos`

V2 — canais-nulos da família-substituição (SHC-159; o modo ME registra limitação). `EXPECT_REJECT(substitute(x+y, x, Expression{}), ...)`:
o reject-do-núcleo (`construção inválida: operando nulo em substitute`) VAZA pela face-pURA — `domain_error` nomeado no host; em
`NO_EXCEPTIONS` é ABORT-do-processo exit=127 medido nos DOIS cycles c27+c29, por isso fora de ctest por design (o macro registra a
limitação no perfil embarcado sem fingir; a face-pura deveria recusar-nomeada-upfront como `replace_part(:424/:431)`). V2_null-to-top:
`substitute(x, x, NULL)` devolve `Expression()` nulo SILENCIOSO — ausência indistinguível de resposta legítima (AMBOS os perfis medidos
idênticos, probe `evidence/exec-cases-c2731/ne_probe.*`); `replace_part` RECUSA-nomeada o input equivalente (paridade-de-canais é o gap registrado).

### `cases_c27_guarded_sonoro`

V1_P6 canal-GUARDED — colapso-Nonzero ✓ / denominador ✓ / malformado ✓. A hipótese usa o MESMO operador-do-caso-tsv (`x−1` na
forma-canônica-medida `add(x,mul(-1,1))` — constructores-planos dariam outro nó; pins asserts o MEDIDO). `Nonzero(x−1)` + `x→1`:
ponto-caído-DENTRO-do-domínio-vetado ⇒ `Guarded{nulo,vazio}` — AUSÊNCIA explícita (canonicalização correta da base em `canon_polynomial`;
header DEC-05 honrado no caminho-Nonzero). `x→1/y`: denominadores novos registrados como `Nonzero(y)` adicionais — cobertor-de-denominadores
sonoro ("quem entra com domínio sai com domínio"). `Guarded{nulo,vazio}` + substituição ⇒ permanece AUSÊNCIA (malformado entra ausente, sai
ausente — sem canal inventado).

### `cases_c27_guarded_positive`

V1_P6b canal-GUARDED Positive — S2-MASKING SHC-158 aguarda arbitragem-do-dono. Padrão-canônico ESPERADO-FALHAR-ATE-LAND (`ba34044`/
`kClusterDefinedLandado` + prep-mesa2): (a) baseline-DURO do comportamento MEDIDO-hoje (drift-visível) e (b) propriedade-pós-arbitragem
que imprime PENDENTE e NUNCA falha enquanto `kShc158ColapsoLandado == false`. Flips possíveis (decisão do dono, mapa §Técnica-1):
generalizar `condition_collapsed` via `canon_para` TODOS os predicados OU estreitar o texto-do-header ("p.ej." ⇒ Nonzero-only); ambos
transformam a publicação-atual.

(a) Baseline-duro do MEDIDO-HOJE: `Positive(x−1)` + `x→1` PUBLICA `expr=add(1,1)` junto com a condição `Positive(add(1,mul(-1,1)))` (=
`Positive(0)`, hipótese FALSA no ponto) SEM qualquer sinal — regressão visível se o site mudar. (b) Propriedade COMUM aos vencedores: sob
QUALQUER decisão, consumidor gateando por condições nunca recebe domínio-insatisfatível-silencioso: ou AUSÊNCIA (colapso-generalizado) ou
condição coerente-com-o-ponto (re-avaliada). Hoje nenhuma das duas vale; o flip é `kShc158ColapsoLandado = true` no commit-da-arbitragem.

### `cases_c27_bordas_part`

V1_P5 — bordas-de-part conformes-ao-contrato `index.hpp`. Árvore usada: `x+y+z` (forma MEDIDA-no-probe). `position(9)` fora do alcance ⇒
ausência estruturada; `span(2,1)` com `stop < start` ⇒ lista-VAZIA estruturada (`"list()"` — o guard local `start<1`/`stop>size` pega
negativos também; a face `part` é SONORO onde o POD-literal aborta, cf. omissões do cabeçalho); `span(1,2)` válido devuelve os nós
ENDEREÇADOS compartilhados (`"list(add(x,y),z)"` — leitura pura, forma-medida-na-mesma-árvore-aninhada-do-probe).

## Notas transversais (vale para os cinco arquivos)

1. **Ausência é AFIRMADA, não subproduto (M3).** Três jeitos de pinar: retorno `is_null()`/`nullopt`/`Expression()`; struct com status
   nomeado (`SquareFreeResult.failure`, `FrontierReport.failure` + `reason`, `DegreeResult.is_polynomial/is_zero`); e `EXPECT_REJECT` para
   entrada inválida. Onde existe canal de procedência, o teste afirma o canal — não só a vacuidade.
2. **Esperado por outro meio (M1)** aparece em quatro formatos: à mão (racionais, cover-up, discriminantes), stdlib do host
   (`std::sin/cos/tanh/std::complex`), séries/avaliação locais (`taylor_sin_local`, `taylor_exp_local`, `evaluate_exact` racional) e
   caminhos-distintos (`expand(factor(x))`, recomposição `content·∏partes^mult`, permutação de operandos).
3. **Flags de "esperado-falhar-até-land"** (`kShc158ColapsoLandado`, `kShc108FoldLandado`, `kComplexCollapseLandado`): specs
   canônico-independentes que imprimem PENDENTE e nunca falham; no commit da arbitragem do dono a flag flipa e o mesmo assert vira duro,
   sem reedição do TU.
4. **Determinismo C1 é contrato testável:** repetição produz a MESMA forma/string (pins em `ciclo_completo_e_pureza`,
   `cor02_simplify_truncamento_mascarado`, `shc108prep_*`, `shc111prep_*`, `shc093a_prep_determinismo`, `bug_msq_*`).
5. **Pins negativos coexistem com os positivos:** cada canal novo (`*_report`, `rational_equivalent`, `GuardedExpression`) vem acompanhado
   de pin da API pura antiga (`PIN NEGATIVO old-contract`), para que a transição de contrato fique explícita e não silenciosa.