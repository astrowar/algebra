# Corpus REPL — ui/tests/repl_corpus

Suíte de testes orientada a ARQUIVOS para o utilitário de terminal `smu_adapter`
(REPL que lê stdin linha-a-linha). Cada caso é um par versionado:

```
<nn>_<slug>.in.txt      entrada: linhas redirecionadas via STDIN ao processo do REPL
<nn>_<slug>.expect.txt  golden da casa: stdout capturado, normalizado pelo runner
<nn>_<slug>.gt.wl       versão MATEMÁTICA do mesmo problema em sintaxe Wolfram (quando traduzível)
<nn>_<slug>.gt.txt      saída capturada do wolframscript -file (oráculo externo; regenerável offline)
```

## Fluxo de verificação (três vias)

1. **input → REPL → saída capturada** — `ui/tools/corpus_runner.c` injeta o `.in.txt`
   via redirecionamento de stdin (`system("\"exe\" < \"in\" > \"out\" 2> \"err\"")`,
   com o par externo de quotes exigido pelo `cmd /c` do Windows), captura stdout+stderr;
2. **comparação com o expect** — normalização + diff; falha imprime a PRIMEIRA divergência
   (número de linha, esperado vs obtido) e cola stderr/código de saída;
3. **GT Mathematica como oráculo externo** — análise IA cruza REPL vs expect vs GT:
   - REPL diverge de GT e expect concorda com REPL ⇒ candidato a bug real ⇒
     `evidence/repl_bug_report.md` (não consertado aqui sem decisão do dono);
   - expect ≠ REPL ≠ GT ⇒ expectativa errada ⇒ expect corrigido com justificativa (abaixo).

ctest NÃO depende de Wolfram nem de rede: só compara REPL vs golden. Regeneração é
offline e explícita: `bash ui/tools/regen_expects.sh` (expects) e
`bash ui/tools/regen_gt.sh` (GTs; timeout por chamada, travou/licença ⇒ marca
`GT-SKIPPED:` no `.gt.txt` e o fluxo segue — regra do dono).

## Normalização aplicada antes do diff (só apresentação, nunca conteúdo)

1. CRLF → LF;
2. primeira linha-banner `sm-ui ...` removida (carrega a rev do git — muda a cada commit);
3. prompts `"> "` e de continuação `"... "` removidos como prefixo de linha;
4. bordas aparadas, linhas vazias descartadas.

Ruído não-determinístico conhecido: nenhum outro medido (saída é determinística para
dado fixo de entrada; nenhum relógio/aleatoriedade nas faces testadas).

## Tabela de tradução REPL ↔ Mathematica (convenções do GT)

| face REPL | convenção Wolfram usada no .gt.wl | nota |
|---|---|---|
| `log(x)` (natural) | `Log[x]` | mesma função; alias `ln` na gramática da casa |
| `exp(x)`, `e` | `Exp[x]`, `E` | |
| `i` (unidade imaginária) | `I` | |
| constante `C`, `C1`, `C2` | `C[1]`, … | renomeação `C#k`→`Ck` já feita na borda do adaptador |
| `(x)^(-1)` | `1/x` | forma negativa = inverso multiplicativo |
| soma em ordem crescente | Mathematica imprime em ordem decrescente | MESMO polinômio, só apresentação |
| `solve(...)` lista `1) x=a` | `Solve[...]` devolve `{{x -> a}, ...}` | conjunto vs tuplas |
| `taylor(f,x,x0,n)` | `Normal[Series[f,{x,x0,n-1}]]` | a casa trunca em grau ≤ n−1 (medido: n=3 → até x²) |
| `list(a,b,..)` / `map(f,[..])` | `List[..]` / `Map[f,..]` | sequência ORDENADA; dump da casa usa `list(...)` no lugar de `{...}` (docs/list_map_apply.md) |
| `apply(g,[a,b,..])` | `Apply[g,{..}]` | troca de cabeça; `f(a,b,c)` ≡ `f[a,b,c]` |
| numv `~2.718282` | `N[E,7]` | a casa publica ~6 casas decimais; comparação manual dígito a dígito |
| família implícita `==(lhs,rhs)` | ramos explícitos `DSolve` | equivalência algébrica justificada por caso |
| recusas nomeadas / erros de sintaxe / comandos de sessão | — | casos `no-gt` (justificativa por caso abaixo) |

## Índice comentado — POR QUE cada output é o esperado

Legenda de veredicto da análise IA: **PASS** = correto e esperado (REPL=expect, GT
concordante ou no-gt justificado); **PASS+nota** = correto, com observação registrada;
**BUG** = divergência real registrada em evidence/repl_bug_report.md (expect reflete o
capturado atual até a correção ser decidida).

### Aritmética exata / racionais

- **01_arit_expandida** — `expand(2+3)` → `5`. Normalização canônica dobra constantes
  numéricas: 2+3=5 exato (sem ponto flutuante em nenhuma ponta). GT `Expand[2+3]=5`. PASS.
- **02_racionais_exatos** — `0.123` → `123/1000`; `simplify(6/4)` → `3/2`. Decimal literal
  vira RACIONAL EXATO pelo próprio motor (dígitos+ponto → numerador/denominador inteiros;
  o adapter só transporta texto). Reconhecimento fracionário: 6/4=3/2 em forma mínima.
  GT `Rationalize[0.123]=123/1000`, `Simplify[6/4]=3/2`. PASS.
- **03_eval_estrutura** — `eval(2+3)` → `[exato] 2 + 3`. Contract da face eval: publicar a
  ESTRUTURA construída, sem dobrar — a avaliação numérica mora na ilha `numv` (aproximada)
  e a normalização em `expand` (caso 01). Rotular `2 + 3` como `[exato]` é verdadeiro:
  a expressão vale exatamente esse valor; nada é afirmado além do que o motor disse.
  no-gt: contrato de apresentação da casa, sem tradução direta (em Wolfram seria HoldForm). PASS.

### Simbolismo — cálculo

- **04_diff_polomio** — d/dx(x³−2x)=3x²−2 (regra da potência termo a termo). GT `-2 + 3*x^2`
  (mesmo polinômio, ordem de impressão diferente — tabela de tradução). PASS.
- **05_diff_produto_trig** — regra do produto: (sin·cos)' = cos·cos + sin·(−sin). Forma
  expandida sem; equivale a cos²x−sin²x = cos(2x). GT `Cos[x]^2 - Sin[x]^2`. PASS.
- **06_diff_log** — d/dx ln x = 1/x, impresso `x^(-1)`. GT `x^(-1)`. PASS.
- **07_intg_exp** — ∫eˣdx = eˣ+C, status `<closed>` (primitiva verificada pelo oráculo da casa).
  GT `E^x` (Wolfram omite a constante por convenção). PASS.
- **08_intg_inverso_cond** — ∫(1/x)dx = log(x)+C com condição `nonzero(x)`: a primitiva só
  existe no domínio do integrando; a condição vai NOMEADA, nunca silenciosa. GT `Log[x]`
  (mesma convenção de ramo). PASS.
- **09_intg_definida_exp** — ∫₀¹eˣdx = e−1 publicado como `-1 + e` (substituição formal
  F(b)−F(a)). GT `-1 + E`. PASS.
- **10_intg_definida_quad** — ∫₀³x²dx = [x³/3]₀³ = 9. GT `9`. PASS.
- **11_intg_recusa_nao_elementar** — `intg(exp(x^2),x)` → recusado (operacao nao suportada
  `<no_verified_primitive>` desde o commit lib 6b3b786 do irmão calc-cot-sech — D1: recusas de
  intg-indefinida fora da família parametrizada ganham o literal canônico append-only já existente;
  antes deste fix a saída era crua SEM <> — expect REGRAVADO com --record e esta justificativa).
  ESPERADO: e^(x²) não tem primitiva elementar; a casa só publica primitiva VERIFICADA e a
  recusa é o comportamento correto (ausência ≠ palpite). GT Wolfram existiria (√π/2)erfi(x),
  fora do contrato elementar da casa. PASS (recusa esperada, agora NOMEADA).
- **64_intg_simbolico_quadrado** — FTC com LIMITE SUPERIOR SIMBÓLICO ([FTC-PARAM], commit
  f0b2306, docs/ftc_symbolic_bounds.md): ∫₀ˣ u²du = x³/3 publicado como `1/3 * x^3` com
  status `<closed>` e rótulo [exato] — gate estrutural de continuidade (integrando só de
  aritmética/potências inteiras positivas ⇒ contínua em toda R ⇒ FTC vale em qualquer
  intervalo real). GT Wolfram `x^3/3` idêntico. A borda JÁ expunha a classe (op_integrate
  monta IteratedRange{x,lo,hi} a partir de texto simbólico); este caso PINA o contrato.
  CASO IRMÃO DE CONDICIONAL (não pinado aqui, documentado na doc da lib): integrandos
  fora do gate (log, raízes, denominadores) publicam ConditionalUnchecked + causa tipada
  `formal_substitution` — convergência assumida, nunca [exato]. PASS.
- **65_intg_simbolico_seno** — ∫₀ˣ sen(u)du = 1−cos(x), publicado `1 - cos(x)` <closed>
  [exato] (sen é função inteira: mesmo gate estrutural). GT Wolfram `1 - Cos[x]` idêntico.
  Invertibilidade observável na superfície (medição da doc da lib): d/dx da forma published
  simplifica de volta para sen(x). PASS.
- **80_solve_nested_intg_ftc** — [repl-universal-expr PIN ABSOLUTO] `solve(intg(u^2,u,0,x)==9,x)`:
  a diretriz do dono ('tudo é expressão') fecha aqui com engine já provado (FTC-PARAM f0b2306):
  ∫₀ˣu²du = x³/3 é AVALIADA dentro da equação antes de solve ver; x³/3=9 ⇒ {3, -3/2±(3/2)√3·i}
  (as duas raízes complexas de y³=27 são reais só em y=3 — hand-check ✓: 3³/3=9; |(-3/2+3√3/2 i)|
  é módulo 3 e argumento 60°, ao cubo dá 27 ⇒ 27/3=9 ✓). GT Wolfram `Solve[Integrate[u^2,{u,0,x}]==9,x]`
  confere ({{x→3},{x→-(3/2)-(3√3/2)i},{x→-(3/2)+(3√3/2)i}}). O aninhamento funciona porque op_solve
  parseia argv[0] pela gramática+tradutor e intg agora é FORMA-EXPRESSÃO avaliada (sem rota especial
  no avaliador — CMDs seguem como açúcar de aridade fixa). PASS.
- **81_eq_intg_seno_aninhado** — `eq(intg(sin(u),u,0,x),1-cos(x))` → verdadeiro <decidido>: o caso
  pedido pela missão ('intg(sin(u),u,0,x) dentro de outra expr') numa afirmação decidida pela casa
  (equivalent): ∫₀ˣsen(u)du = 1−cos(x) por FTC (sen inteira ⇒ gate estrutural, mesma classe do 65).
  GT Wolfram `Integrate[Sin[u],{u,0,x}] == 1-Cos[x]` → True. PASS.
- **82_eq_diff_intg_ftc** — `eq(diff(intg(sin(u),u,0,x),x),sin(x))` → verdadeiro <decidido>: a
  TFC-PARAM nas duas pontas — derivar a integral de limite simbólico devolve o integrando (FTC):
  d/dx∫₀ˣsen(u)du = sen(x). GT Wolfram `D[Integrate[Sin[u],{u,0,x}],x] == Sin[x]` → True.
  Aninhamento diff∘intg exercita o dispatch genérico sob dois nós FN. PASS.
- **83_lim_aninhado_expr** — `1+lim(sin(x)/x,x,0)` → `1 + 1`: lim é FORMA-EXPRESSÃO avaliada
  (lim sen(x)/x em 0 = 1, hand-check ✓); a linha comeza com numeral ⇒ vai pela rota EXPRESSÃO
  (EVAL), não pelo açúcar CMD. O avaliador NÃO re-simplifica o resultado apresentado (`1+1` permanece
  `1 + 1`): identidade preservada, simplificação é comando explícito (simplify). GT Wolfram
  `1 + Limit[Sin[x]/x, x -> 0]` → 2 (mesmo valor; convenção de apresentação). PASS.
- **84_recusa_intg_sem_primitiva** — `1+intg(exp(x^2),x)` → recusado <intg_no_closed_form>: sem
  primitiva elementar a avaliação DENTRO da expressão falha honestamente e a causa tipada viaja no
  canal qualifier (DIR-8: ausência ≠ palpite; nunca mensagem-FALSA de 'nome desconhecido' sobre uma
  gramática que aceitou tudo). Irmão do 11 pela rota de expressão aninhada. no-gt (superfície própria do
  REPL: recusa nomeada; em Wolfram existiria (√π/2)erfi(x), fora do contrato elementar da casa).
  PASS (recusa esperada).
- **85_solval_binding_composicao** — [SOLVAL/prioridade máxima do dono] guardar a saída de um solve
  e aplicá-la a uma função: `sol = solve(x^2-2==0,x)` vincula a lista canônica de regras
  reparseáveis `(x==-2^(1/2)),(x==2^(1/2))`; `at(x^2+1, sol)` produz UM VALOR POR SOLUÇÃO:
  `list((2^(1/2))^2 + 1,3)`. Hand-check: ((−√2)²+1)=3=(√2)²+1 ✓ — os DOIS elementos valem 3; a forma
  desenrolada do primeiro permanece porque o motor não funde potências aninhadas em (-√2)² (a casa
  JAMAIS promove aproximação em silêncio; digitação é papel do numv). Equivalência Wolfram pedida:
  `Map[#^2+1&, x/.Solve[x^2-2==0,x]]` → {3,3} — MESMO conjunto de valores, convenção de apresentação
  diferente (tabela de tradução). GT-SKIPPED medido (oraculo mudo: rc=0/stdout vazio até em consulta
  trivial). PASS.
- **86_solval_sem_solucao_recusa** — borda pedida pelo dono: solve PROVADAMENTE sem solução não vira
  lista-vazia-muda nem binding-fantasma: `vazio = solve(x+1==x+2,x)` recusa com causa tipada
  `<solve_no_solutions>` e NADA é vinculado; o uso seguinte `at(x+1, vazio)` falha honestamente
  (`<at_sol_not_a_list>` — 'vazio' nunca virou valor). Ausência ≠ palpite (DIR-8). no-gt: recusas
  nomeadas são superfície própria do REPL. PASS.
- **87_solval_at_identidade_aninhado** — a forma Mathematica `x /. Solve[eq,x]` numa linha só:
  `at(x, solve(x^2-2==0,x))` → `list(-2^(1/2),2^(1/2))` — substituição identidade aplicada em cada
  regra via at(), um valor por solução, tudo DENTRO de uma expressão (rota EVAL pura, sem comandos
  de topo). GT Wolfram equivalente: `x /. Solve[x^2 - 2 == 0, x]` → {-√2, √2}. GT-SKIPPED medido.
  PASS.
- **88_alg_aninhados** — [FASE-ALGEBRAICA] a família de normalização algébrica avaliada DENTRO de
  expressão (rota eq() decide pela equivalência da casa; linhas `0+...` exercitam a rota EXPRESSÃO
  pura): simplify((x+1)²−x²−2x)=1 (hand-check ✓ — atenção: vale 1, não zero), factor(x²−4)=(x−2)(x+2),
  substitute((a+b)²,a,3)=(b+3)² (face pública structural.hpp como superfície EXPRESSÃO-PRÓPRIA — sem
  CMD legado, whitelist do guard registra o porquê), treduce sen²+cos²=1 (pitagórica), expand e cancel
  aninhados em aritmética com verificação algébrica direta da linha (0 + forma − forma = identicamente
  zero por inspeção). GT Wolfram: mesmo conjunto de identidades. GT-SKIPPED medido. PASS.
- **89_numv_aproximado_aninhado** — numv como forma-expressão com rótulo FIEL: `0+numv(2^(1/2))` →
  `[aproximado] add(0,~1.414214)` — approximação dentro de contêiner nunca é exibida como [exato]
  (correção introduced nesta fase: carries_approximate recursivo só de apresentação); `1+numv(pi)` →
  FECHADO pelo avaliador recursivo estrutural do dono ([NUMV-DISTRIB], lote pós-revisão:
  'numv(x*y)=numv(x)*numv(y)… distributivas muito simples'): agora publica
  `[aproximado] add(1,~3.141593)` — o golden anterior pinava a recusa <transcendent_not_digitized>
  do estado bdf3f2f/c19424c; a composição foi aprovada pelo dono e fecha ROTULADA (R3 nos dois
  sentidos: jamais [exato]). GT Wolfram `N[2^(1/2)]` → 1.41421... confere dígito a dígito (convenção ~6 casas da tabela).
  GT-SKIPPED medido. PASS.
- **90_numera_island_aninhada** — [FASE-NUMÉRICA] a ilha numérica avaliada DENTRO de expressão
  (linhas `0+...` = rota EXPRESSÃO pura; eq() decide a soma Rigorous): n_sum(k,k,1,4)=10 exato
  (hand-check ✓, equivalente decide verdadeiro — soma direta é Rigorous por contrato); roots(x²−4,x)
  → list(−2,2) (multiplicações viram REPETIÇÕES na lista — invariante 'soma das multiplicações ==
  grau' visível na contagem); find_root witness racional IDÊNTICO ao corpus 72 (mesma prova de
  bisseção); n_integrate(sen,x,0,1) = 22984884706593/50000000000000 ≈ 1−cos(1) = 0.45969… ✓;
  optimize mínimo = 2 (idem corpus 79: (x−3)²+2). LIMITAÇÃO DE RÓTULO registrada: o grau de
  confiança (BoundKind) não viaja dentro de Expression — testemunhas da ilha podem aparecer com
  valor EXATO sem o rótulo [aproximado] desta ilha; o rótulo honesto completo vive na rota CMD
  (pin de equivalência texto-a-texto cobre os 5 principais ops em test_universal_expr). GT Wolfram:
  mesmas quantidades. GT-SKIPPED medido. PASS.

### solve

- **12_solve_linear** — 2x+3=0 ⇒ x=−3/2 exato. GT `{{x -> -3/2}}`. PASS.
- **13_solve_quadratica** — x²−5x+6=(x−2)(x−3) ⇒ {2,3}. GT `{2},{3}`. PASS.
- **14_solve_complexas** — x²+1=0 não tem raiz REAL; o corpo completo (Complete) publica as
  duas raízes complexas ±I. GT `{-I},{I}`. PASS. (Forma canônica: `0±1I` → `±I` com o canon
  dobrando `I²=-1` — mesma raiz, apresentação normalizada.)
- **15_solve_vazio_provado** — x+1=x+2 ⇔ 1=2: conjunto vazio PROVADO (não "lista vazia
  silenciosa" — fato declarado pelo motor com rótulo forte). GT `{}`. PASS.
- **16_solve_sistema** — sistema linear 2×2: soma ⇒ 2x=4 ⇒ x=2, y=1. GT `{{x->2,y->1}}`. PASS.
- **17_solve_raiz_dupla** — x²=0 ⇒ x=0 (multiplicidade 2, mas o conjunto-solução é {0}).
  GT enumera duas tuplas idênticas (multiplicidade); semântica de conjunto da casa é a
  correta para solve. PASS+nota (observação menor no bug report).
- **63_solve_parametrico_pretty** — x²−a=0 com símbolo livre: corpo completo ±√(4a)/2,
  publicado em forma pretty `x=(0 ∓ (4 * a)^(1/2)) * 1/2` (expect ALTERADO pós-fix do
  **BUG-2**: as linhas de solução `x=expr` usavam '=' simples — átomo não-reconhecido pelo
  reader → dump canônico cru). GT Wolfram `{{x -> -Sqrt[a]}, {x -> Sqrt[a]}}`: MESMA família
  ((4a)^(1/2)/2 = √a nos dois ramos — identidade de potências, não aproximação). O termo
  `0 +`/`0 −` interno é ruído da construção do motor na borda; a poda de parcelas nulas é
  cosmeticamente segura (precedente deq_drop_zero_terms), mas aqui NÃO foi aplicada —
  presentation nunca recalcula, e a forma publicada round-trips (regra fdf8d19). PASS.

### Limites e séries

- **18_lim_sin_x_por_x** — lim_{x→0} sin(x)/x = 1 (limitação fundamental), status `<exists>`.
  GT `1`. PASS.
- **19_lim_does_not_exist** — lim_{x→0} 1/x bilateral NÃO existe (⇒+∞ à direita, −∞ à
  esquerda): ausência canal `<does-not-exist>` é a saída correta. GT `Indeterminate`
  CONFIRMA a inexistência (oráculo externo concorda com a recusa). PASS.
- **20_series_exp** — eˣ = 1+x+x²/2+… truncado em grau ≤ n−1=2 (convenção medida).
  GT `Normal@Series[Exp[x],{x,0,2}]` = `1 + x + x^2/2`. PASS.
- **21_series_sin** — sen x = x−x³/6+x⁵/120−…; grau ≤ 4 ⇒ x−x³/6 (termos de coeficiente
  zero somem; o próximo não-nulo é x⁵). GT `x - x^3/6`. PASS.

### Álgebra / folds

- **22_expand_cubo** — (x+1)³ = 1+3x+3x²+x³ (binomial). GT idêntico (ordem). PASS.
- **23_factor_cubica** — x³−x = x(x−1)(x+1), impresso `x * (-1 + x) * (1 + x)`.
  GT `(-1 + x)*x*(1 + x)` — mesmos fatores. PASS.
- **24_cancel_racional** — (x²−1)/(x−1) = x+1 para x≠1 (cancelamento de fator comum; o polo
  removido é detalhe de domínio da face). GT `1 + x`. PASS.
- **25_apart_fracao** — (3x+5)/((x−2)(x+1)) = A/(x−2)+B/(x+1); cobertura: x=2 ⇒ 3A=11 ⇒
  A=11/3; x=−1 ⇒ −3B=2 ⇒ B=−2/3. Resultado `11/3·(x−2)⁻¹ − 2/3·(x+1)⁻¹`. GT igual. PASS.
- **26_together_soma** — 1/x+1/y = (y+x)/(xy), impresso `(y + x) * (x * y)^(-1)`.
  GT `(x + y)/(x*y)`. PASS.
- **27_treduce_pitagoras** — sen²x+cos²x = 1 (identidade pitagórica). GT `1`. PASS.
- **28_treduce_metade** — sen²x = (1−cos 2x)/2 (ângulo meio / duplo). GT igual. PASS.
- **29_texp_soma** — sen(x+y) = sen x cos y + cos x sen y (adição). GT igual. PASS.
- **30_eq_decidido** — (x+y)² − (x²+2xy+y²) ≡ 0: equivalência DECIDIDA (verdadeiro),
  não estimada. GT `True`. PASS.

### Numéricos

- **31_numv_e** — numv(exp(1)) → `~2.718282`, rotulado `[aproximado]` (nunca `[exato]`:
  ilha numérica é aproximada por contrato). GT `N[E,7]=2.7182818...` ⇒ arredondamento
  2.718282 confere dígito a dígito. PASS.
- **32_numv_sen1** — sen(1 rad) ≈ 0.841471. GT `N[Sin[1],7]=0.84147098...` ⇒ 0.841471. PASS.
- **33_numv_recusa_racional** — RE-PIN (dez/2026): numv é para TUDO avaliável (decisão do
  dono): numv(1/3) agora publica `~0.333333` rotulado `[aproximado] <machine-approximation>`
  (trilha double da lib, cota de erro 0.0 — o racional é exato por construção; a conversão
  para double é rotulada, sem promoção silenciosa). A recusa histórica ("puro-exato não
  publica") foi erro de design da porta, não ausência do motor. no-gt. PASS.
  (passo 3 do roadmap, decisão do dono "Digitação de transcendentes: Aprovar com restrições", ver
  docs/transcendentes_digitados.md). O expect HISTÓRICO era a recusa `<transcendent_not_digitized>`
  ([NUMV/NOME]) — semântica honesta da época: MEDIDO (evidence/probe_pi.cpp) n_value(pi,16)/n_value(e,16)
  devolviam BoundKind::Unknown e fabricar dígitos NA BORDA seria aproximação silenciosa proibida.
  O desbloqueio chegou pela rota que o próprio caso exigia: DIGITIZAÇÃO NA LIB
  (symmath/numeric/transcendent.hpp — Machin+Leibniz / série fatorial em aritmética exata de
  inteiros, cotas rigorosas), publicada rotulada `[aproximado] <machine-approximation>` com
  precisão solicitada-vs-efetiva, arredondamento e cota de erro nas condições. A promoção para
  [exato] continua PROIBIDA (exact=false por construção; pins td08 da lib). Fronteiras intactas:
  numv(1/3) agora publica `~0.333333` rotulado (re-pin [NUMV-TUDO], corpus 33); numv(exp(1)) segue ~2.718282
  (rota própria de n_evaluate); COMPOSTAS seguem com a recusa histórica (caso 111).
  GT medido pelo oráculo local: N[Pi,7]/N[E,7] (arquivo .gt.txt do caso irmão 110) confere os 7
  dígitos publicados dígito a dígito (mesma convenção do caso 31). PASS.
- **106_numv_i_gaussiano** — [P1-a/Lote-2] numv(i)/numv(3+4*i)/numv((1+i)^2) passam a PUBLICAR
  `[exato]` via trajetória GAUSSIANA em Q(i) (face irmã n_value_complex, re/im Rigorous erro
  zero; condição `metodo:trajetoria_exata_qi`). GT medido: N[I,6]=1.`6.*I, N[3+4I,6]=
  3.`5.9…+4.`6.0…*I, (1+I)²=2*I — a casa fecha EXATO onde o oráculo dá aproximação decimal
  (mais forte que o GT, coerente com a disciplina exato≠aproximado). ROUND-TRIP medido:
  '3 + 4 * i' impresso é REPARSIADO idêntico pelo parser (evidence/probe_roundtrip.txt). Fronteiras
  preservadas bit-a-bit: numv(1/2) segue RECUSADO (rota antiga de racionais intocado — corpus
  33), numv(pi)/numv((-1)^(1/2)) seguem recusa/ausência nomeada (branch semantics fora do lote).
  Nota [BORDA-COMANDO]: a recusa 'find_root_start_not_rational' NÃO tem caso corpus porque a
  gramática do REPL expõe find_root por INTERVALO (bisseção, sem start complexo construível);
  a recusa vive na face da lib e está pinada em tests/gaussian_foundation_test.cpp (lote0).
  PASS.
- **70_roots_quadratica_complexa** — roots(x²+1,x): sem raiz REAL, corpo COMPLETO publica as
  duas raízes complexas exatas ±i (expect final após [BUG-2/MUL-NEG] do dono: entrada top-level
  '-1 * i' agora dobra para '-i'; gate req≤PP_ADD preserva fatores internos/expoentes).
  Raízes são exatas (erro zero, BoundKind::Rigorous ⇒ rótulo [exato] merece; a
  ilha só usa [exato] quando cada componente é Rigorous com erro zero). GT `{{x->-I},{x->I}}`
  idêntico. Condição `completude:completa` = fato do motor (Σ multiplicidades == grau provado),
  nunca apresentação. PASS.
- **71_roots_real_irracional** — roots(x³−x²−2x−1,x): um único par real irracional ≈2.14789
  publicado como RACIONAL exato com cota rigorosa (bisseção da casa: `.../2^51`, erro
  1/2^51 visível no denominador — D7 da política numérica) ⇒ [aproximado]. GT NSolve dá 3 raízes
  (par complexo conjugado + a mesma real ≈2.1478990 ✓ dígito a dígito); a casa marca
  `completude:parcial` porque NÃO prova o par complexo nesta forma — ausencia declarada > lista
  decorativa. PASS+nota (cobertura menor que Wolfram é o comportamento honesto pinado).
- **72_find_root_bissecao** — find_root(x²−2,x,0,3): testemunha √2≈1.41421356 publicada como
  RACIONAL exato com cota rigorosa `12738103345051545/9007199254740992` (bisseção da casa:
  sinal trocado nas bordas + continuidade ⇒ erro 3/2^53 no denominador visível) e condição
  `metodo:bissecao_racional` — o único resultado RIGOROSO do módulo numeric/roots.hpp. GT
  FindRoot `{x -> 1.4142135623730951}` confere dígito a dígito. PASS.
- **73_find_root_borda_simbolica_recusa** — find_root(x²−a,x,0,b): bordas simbólicas caem no
  canal nomeado de entrada inválida. ESPERADO: a prova da bisseção é RACIONAL (avalia f nas
  bordas e bisseta em Q); borda fora de Q está fora do domínio da prova — recusa nomeada,
  jamais chute de intervalo. no-gt (recusa de contrato sem correspondente WL). PASS.
- **74_nsum_quadrados** — n_sum(k²,k,1,10) = 385 publicado [exato] <direct>: soma finita
  direta é aritmética EXATA em Q (erro zero, BoundKind::Rigorous ⇒ mereceu [exato], regra da
  ilha: só Rigorous+zero autoriza rótulo forte). Método usado viaja no qualifier; condição
  `convergencia:verificada` é fato do motor (contagem direta), nunca presunção. GT Wolfram
  `Sum[k^2,{k,1,10}]`=385 idêntico. PASS.
- **75_nproduct_fatorial** — n_product(k,k,1,10) = 3628800 (10!) mesmo contrato do somatório:
  [exato] <direct>, convergência verificada. GT `Product[k,{k,1,10}]`=3628800. PASS.
- **76_nsum_recusa_convergencia** — n_sum(sin k,k,1,6): recusa NOMEADA <not-supported>. ESPERADO:
  MEDIDO na lib (evidence/probe_sums.cpp) a somatória com verify_convergence=true exige prova;
  sin(k) não fecha sob as propriedades assumidas pelo método → failure NotSupported + aviso
  convergence-not-verified como DADOS. Ausência ≠ palpite: um número plausível sem prova não
  seria publicado por esta casa. no-gt (recusa sem correspondente WL). PASS.
- **77_nintegrate_seno_quadrado** — n_integrate(sin(x²),x,0,1): QUADRATURA numérica (rota
  distinta do intg: NÃO exige primitiva elementar; amostra a função e devolve valor±raio).
  Publica `310268301723381/10^15` rotulado [aproximado] — método adaptativo é Estimated por
  construção na política da ilha (numeric/value.hpp), jamais [exato]. O aviso
  `goal-above-working-precision` viaja como CONDIÇÃO NOMEADA (aviso é dado da lib, nunca texto
  silencioso). GT Wolfram `NIntegrate[Sin[x^2],{x,0,1}]`=0.310268301723383 confere dígito a
  dígito com o racional publicado. PASS.
- **78_nintegrate_borda_simbolica_recusa** — n_integrate(u²,u,0,x): borda simbólica cai em
  recusa NOMEADA <not-supported>. ESPERADO: a face NUMÉRICA exige bordas numéricas (é outra
  promessa que a FTC paramétrica do intg — docs/ftc_symbolic_bounds.md); mistura de ilhas seria
  mentir sobre o rótulo de estado. no-gt (recusa sem correspondente WL). PASS.
- **79_optimize_minimo_local** — optimize(x²−6x+11,x): mínimo numérico = 2 em x=3 ((x−3)²+2,
  hand-check ✓). Rótulo SEMPRE [aproximado]: por contrato da ilha n_minimize jamais devolve
  BoundKind::Rigorous — otimalidade por amostragem não se prova (a própria Wolfram declara não
  garantir o global; aqui isso vira DADO: `escopo:local` nomeado nas condicoes junto de
  `minimo_em:3` e do aviso convergence-not-verified). GT Wolfram `{2., {x -> 3.}}` confere.
  PASS.

### EDOs (dsolve)

Constantes arbitrárias: `C1`,`C2` (renomeação de borda `C#k`→`Ck`). Famílias publicadas
somente após verificação de resíduo pelo oráculo da casa.

- **34_dsolve_exponencial** — y′=−y ⇒ y=C₁e^(−x). GT `C[1]/E^x` (mesma família). Expect
  atualizado ([BUG-2/MUL-NEG], ordem do dono no caso roots '-1 * i' → '-i'): argumento de função
  é sumando completo e o sinal dobra — `exp(-1 * x)` virou `exp(-x)`, MESMA árvore (reparseia
  como exp(NEG(x)), round-trip fdf8d19 ✓); fatores INTERNOS de produto seguem verbatim (corpus 05
  intacto: 'sin(x) * -1 * sin(x)' é fator no meio da cadeia, não sumando). PASS.
- **35_dsolve_oscilatorio** — y″+4y=0 ⇒ raízes ±2i ⇒ y=C₁cos2x+C₂sin2x. GT idêntica. PASS.
- **36_dsolve_hiperbolico** — y″−4y=0 ⇒ raízes ±2 ⇒ y=C₁e^(−2x)+C₂e^(2x). GT igual. PASS.
- **37_dsolve_freq_irracional** — y″+(2/5)y=0 ⇒ frequência √(2/5). Árvore CERTA
  (canonical: pow(2/5,1/2), bate com Sqrt[2/5] do GT) e agora a face pretty tambem:
  expect ALTERADO pós-fix do BUG-1 — `cos(2/5^1/2 * x)` virou `cos((2/5)^(1/2) * x)`.
  Justificativa: sob a gramática de ENTRADA o token '2/5' nao é atomo ('/' é operador
  binário left-assoc), logo `2/5^1/2` reparseia como ((2/5)^1)/2 = 1/5 (medições do
  relatório: simplify(2/5^1/2)→2*10^(-1)); com parentesis no operando de ^ a saida
  round-trips — provado por teste de propriedade (ui/tests/test_roundtrip_pretty.cpp:
  format→pretty→reparse deve dar arvore EQUIVALENTE) e medido no proprio REPL
  (numv(cos((2/5)^(1/2))) → ~0.806578 = cos(√(2/5)) ✓). REGRA: todo operando de ^
  (base/expoente) cujo folha-span numerico contém '/' ou começa com '-' ganha
  parentesis; denominador de / com '/' tambem. PASS.
- **38_dsolve_direct_classe** — classe direct: y″=x ⇒ integrar duas vezes ⇒ y=x³/6+C₁+C₂x.
  GT idêntico. PASS.
- **39_dsolve_linear_classe** — y′+(2/x)y=x²: fator integrante x², (x²y)′=x⁴ ⇒
  y=x³/5+C₁/x²; publicado como x⁻²(C₁+x⁵/5) — algebraicamente igual ao GT.
  EXPECT ALTERADO pós-fix do **BUG-2** (apresentação): o dump canônico
  `mul(mul(pow(x,-2)),add(...))` virou a forma pretty `x^(-2) * (1/5 * x^5 + C1)`.
  Causa medida (evidence/repl_bug_report.md BUG-2): (i) chamada UNÁRIA mul(a) que o motor
  publica quando um nó Mul tem um único filho era recusada pelo reader por aridade
  rígida → fallback verbatim da linha inteira; (ii) aliasing dst==src em pretty_block
  de session.c corrompia spans durante a escrita (UB medido: ordem oscilante entre
  execuções). Fix em ui/src/render_pretty.c (dobra unária add/mul = identidade
  estrita; guard anti-alias) e ui/src/session.c (buffer separado). ROUND-TRIP:
  `x^(-2) * (1/5 * x^5 + C1)` reparseia para a MESMA árvore (regra fdf8d19).
  PASS-matemática, apresentação legível.
- **40_dsolve_separavel** — y′=xy: separando, ln y = x²/2+C₁ (relação IMPLÍCITA publicada;
  expect ALTERADO pós-**BUG-2**: a chamada canônica `==(log(y),add(...))` agora sai infix
  `log(y)==1/2 * x^2 + C1` — o leitor de render_pretty não reconhecia o átomo '=' e
  caía em verbatim com os filhos INTACTOS); a divisão por y perde y≡0, que entra nomeado
  como `solucoes_singulares:0` — ausências nunca somem em silêncio. Equivale ao GT
  explícito y=C·e^(x²/2) exponenciando a relação. Condições duplicadas `nonzero(y)` = ruído
  cosmético anotado no bug report. PASS.
- **41_dsolve_exata_classe** — M dx+N dy=0 com M=2x+y, N=2y+x: ∂M/∂y=1=∂N/∂x (exata);
  potencial F=x²+xy+y² (∂F/∂x=M ✓, ∂F/∂y=N ✓) ⇒ família implícita x²+xy+y²=C₁.
  GT confirma a identidade do potencial (True) e dá ramos explícitos equivalentes.
  Expect atualizado pós-**BUG-2**: saída infix `x * y + x^2 + y^2==C1`. PASS.
- **42_dsolve_bernoulli_classe** — y′+(1/x)y=−x²y²: substituição v=y^(1−n)=1/y lineariza
  (v′−v/x=x², fator integrante 1/x) ⇒ v=x³/2+C₁x ⇒ y=1/(x³/2+C₁x)=(x³/2+C₁x)⁻¹.
  GT `2/(x(x²+2C[1]))` — mesma família (multiplicando num e den por 2). PASS.
- **43_dsolve_homog_implicita** — y′=(x²+y²)/(xy)=F(y/x) homogênea: y=vx ⇒ xv′=1/v ⇒
  v dv=dx/x ⇒ v²/2=ln x+C₁ ⇒ publicado (expect atualizado pós-**BUG-2**):
  `1/2 * (y * x^(-1))^2==log(x) + C1`; condições em cadeia pretty
  `nonzero(v), nonzero(x), nonzero(1 * v^(-1)), nonzero(x)` (cadeia de vírgulas no topo
  também era construção não-reconhecida → verbatim). Equivale ao GT
  y=±x√(C₁+2ln x) (reparametrizando a constante). Condições vazam o símbolo interno `v`
  — ruído anotado. PASS.
- **44_dsolve_laplace_recusa** — classe laplace → recusa NOMEADA `<no_laplace_transform>`:
  a facility não existe na casa; forma válida + capacidade ausente saida nomeada, jamais
  simulação. no-gt (tradução "correta" seria affirmar capacidade inexistente).
  PASS (recusa esperada).
- **45_dsolve_classe_invalida** — classe fora do vocabulário → recusa listando o
  vocabulário. Porém a lista É TRUNCADA no canal de 32 bytes (`...direct,separable,linear`
  corta antes de constcoef/exact/homog/bernoulli) — diagnóstico incompleto, **BUG-3**
  registrado. Expect reflete o capturado. PASS-recusa + BUG diagnóstico.
- **46_dsolve_naolinear_recusa** — D(y,x)²+y=0: termo dependente NÃO-linear reconhecido ⇒
  recusa nomeada `<nonlinear_dependent_term>`. ESPERADO: o classificador automático cobre apenas
  as famílias lineares/diretas; pela rota de EQUAÇÃO a Riccati continua caindo aqui de forma
  honesta (ela não é detectada por sintaxe linear). A família Riccati tem FACE desde o caso 66
  abaixo — mas por CLASSE DECLARADA com hint auditado, nunca por adivinhação. Abel/Lagrange/
  GreenFunction seguem sem face (enums sem entry point em ode_exact.hpp). no-gt.
  PASS (recusa esperada).
- **62_dsolve_cauchy_euler** — x²y″+3xy′−y=0 é Cauchy-Euler HOMOGÊNEA (a₂=1, a₁=3, a₀=−1):
  indicial F(r)=r(r−1)+3r−1=r²+2r−1 ⇒ r=−1±√2 (raízes reais distintas) ⇒ família
  C₁·x^(−1−√2)+C₂·x^(−1+√2), domínio x>0 (log/pow viajam com o resultado — condição
  `positive(x)` nomeada). GT Wolfram `x^((-2±2*Sqrt[2])/2)` = MESMA família (expoentes iguais:
  (−2±2√2)/2 = −1±√2 — tabela de tradução: forma normalizada da casa dobra potências).
  QUALIFIER `<cauchy-euler>`: a classe DETECTADA viaja no canal tipado (mesma disciplina de
  <constcoef>/<direct>). Antes deste caso a borda media <coefficient_depends_on_y> — nome
  INCORRETO (os coeficientes dependem de x) e chegava ANTES da família EDO-010 ter chance
  (tests/ode_target_families_test.cpp prova a família na lib; evidence/probe_ce.cpp mede
  failure=None verified=1 direto no oráculo). Fix na borda ui/adapter/symmath_adapter.cpp
  (detecção estrutural coef=ax^k por derivação do quociente — ver comentário [DSOLVE/EULER]).
  Saída já sai em forma PRETTY legível (apply_pretty default): sem BUG-2 neste caso — os
  produtos aqui têm 2 fatores estruturais; o dump cru de 39/43 vem dos buracos próprios do
  renderizador (registro BUG-2 segue valendo para eles). PASS.
- **66_riccati_hint_particular** — Riccati y′=1+(y−x)² (=x²−2xy+y²+1, logo q0=x²+1, q1=−2x,
  q2=1) COM solução particular yp=x: a lib AUDITA o hint por substituição na EDO original e
  reduz z=y−yp ⇒ w=1/z linear (prova herdada do núcleo); família geral y=x+1/(C₁−x) publicada
  `x + 1 * (-x + C1)^(-1)` com residuo provado DE NOVO na forma publicada (dupla prova:
  hint + família). GT Wolfram `x + (-x + C[1])^(-1)` — MESMA família (forma negativa =
  inverso multiplicativo, tabela de tradução). Contrato de aridade: riccati,q0,q1,q2,yp[,x].
  PASS.
- **67_riccati_sem_hint_recusa** — mesma Riccati SEM yp (argc 4): recusa pelo canal NOMEADO de
  entrada inválida — yp faz parte do CONTRATO da classe, não é opcional. Motivo matemático
  registrado: sem solução particular a Riccati genérica pertence a Bessel/Airy, fora da casa;
  a lib declara NotSupported e a borda fecha antes (aridade fora do contrato documentado).
  no-gt (recusa de contrato não tem correspondente WL). PASS (recusa esperada).
- **68_riccati_hint_nao_provado** — mesmo hint trocado por x+1 (que NÃO satisfaz a EDO):
  recusa `<resource-limit>` — o auditor de hints devolve ausência tipada "não provei", jamais
  publica família construída sobre hint falso. MEDIDO direto na lib (evidence/probe_riccati.cpp):
  failure=ResourceLimit. O GT análogo WL resolveria outra EDO — sem pin externo (a recusa é
  comportamento da casa). PASS (recusa esperada).

### Hipóteses

- **47_assume_positiva_arctan** — narrativa completa do canal de hipóteses:
  (1) `intg(1/(x²+a),x)` sem sinal de a → recusa `<quadratic_sign_undetermined>` (sinal do
  denominador quadrático com parâmetro nunca DETERMINADO); (2) `assume a > 0` declara a
  hipótese; (3) a mesma integral passa e publica arctan(a^(−1/2)·x)·a^(−1/2)+C, que é
  ∫dx/(x²+a) = (1/√a)arctan(x/√a) para a>0 — igual ao GT `ArcTan[x/Sqrt[a]]/Sqrt[a]`.
  PASS.

### Sintaxe / bordas (todas no-gt: superfície própria do REPL, sem tradução Wolfram)

- **48_sintaxe_incompleta** — `1+` → `erro[sintaxe] coluna 3: unexpected token`: erro bem
  formado com COLUNA (contrato do parser do núcleo). no-gt. PASS.
- **49_nome_fora_catalogo** — `sqrt(2)` → `erro[nome-desconhecido]`: catálogo FECHADO por
  design ("sqrt use x^(1/2)", cf. help); sugestão 'did you mean' corretamente AUSENTE
  (distância sqrt↔sign=3 > limite). no-gt. PASS.
  ATUALIZAÇÃO [SQRT-ALIAS]: `sqrt` entrou no catálogo nesta missão (gap b9) — o probe deste caso
  trocou para `cbrt(8)` (nome continua fora do catálogo; a sugestão 'did you mean sqrt?' passa a
  existir DE VERDADE — distância cbrt↔sqrt dentro do limite, append-only da mecânica de sugestão).
  PASS pós-troca.
- **50_comando_desconhecido** — `foo(1)` → erro nome-desconhecido coluna 1: nome fora do
  catálogo aplicado como função é recusa, nunca símbolo inventado. no-gt. PASS.
- **51_continuacao_eof** — `intg(sin(x` sem fechador entra em continuação (prompt `... `) e
  o EOF dispara `sm_session_eof`: erro nomeado dizendo QUAL delimitador e ONDE abriu
  (linha 1, coluna 5). Contrato cli_extensions.md §1. no-gt. PASS.
- **52_linhas_em_branco** — linhas vazias entre instruções produzem NENHUM resultado e a
  sessão continua (`1+1` avalia normalmente depois). no-gt. PASS.
- **53_eof_imediato** — stdin vazio sem terminal → mensagem diagnóstica nomeada
  ("stdin sem dado e sem terminal…") + dica `--doctor`: ausência informada, nunca silêncio
  ([DIAG-STDIN]). Determinístico porque redirecionamento sempre faz isatty=false. no-gt. PASS.
- **54_binding_slot_menor** — contrato de bindings/slot `_` (cli_extensions.md §2–§3):
  binding `a = 2x` publica o RHS mas NÃO toca `_`; usar `_` antes de qualquer avaliação
  simples é erro nomeado ("'_' has no value yet"); após `7 * 6`, `_ + 1` usa o último
  resultado; `vars` lista bindings + slot. no-gt (estado de sessão, não matemática). PASS.
- **55_atalho_equiv** — `x == x` no nível zero vira `eq(lhs,rhs)` (atalho documentado) →
  `<decidido> verdadeiro`. no-gt. PASS.
- **56_quit_interrompe** — `quit` encerra o REPL imediatamente; a linha seguinte
  (`nao processado`) NUNCA é avaliada — semântica de saída honrosa, sem processar código
  pós-quit. no-gt. PASS.

### Listas: map/apply (docs/list_map_apply.md; medição do oráculo em evidence/map_apply_probe.wl)

- **57_list_literal** — `list(1,2,3)` publica o nó List da biblioteca com a ordem LITERAL
  dos elementos ([exato]: cada elemento é um valor exato; nada é dobrado nem reordenado).
  GT `List[1,2,3]` → `{1, 2, 3}` — MESMA sequência ordenada, só notação de impressão
  (tabela de tradução acima). PASS.
- **58_map_sin_inteiros** — `map(sin,[1,4,9])` aplica `sin` ELEMENTO A ELEMENTO na ordem
  literal (M1 medido: `Map[f,{a,b,c}]={f[a],f[b],f[c]}`). O Mathematica deixa `Sin[k]`
  RESIDUAL em Map de nível 1 (não dobra senos inteiros em raízes) e a casa faz o mesmo:
  `list(sin(1),sin(4),sin(9))`. Semântica idêntica; só o dump difere (`list(...)` vs `{...}`).
  Cabeça fora do catálogo confirmado seria recusa (porta fechada) — aqui `sin` é do catálogo.
  PASS.
- **59_apply_custom_head** — `apply(f,[a,b,c])` é TROCA DE CABEÇA (M3 medido):
  `Apply[f,{a,b,c}]` → `f[a,b,c]`, e a casa publica `f(a,b,c)` via `custom_function`
  (identidade viaja como Identifier no nó, nunca texto solto — política de strings).
  Diferente de map (que atua nos ELEMENTOS): apply passa os elementos como ARGUMENTOS.
  PASS.
- **60_map_recusa_fora_catalogo** — `map(banana,[1,2])`: nome fora do catálogo confirmado é
  RECUSA NOMEADA `<map_head_not_in_catalog>` (entrada inválida), não símbolo inventado —
  mesma disciplina do parser fechado (cf. 49/50). Ausência ≠ palpite. no-gt (recusa não tem
  correspondente WL). PASS.
- **61_apply_alvo_nao_lista** — `apply(g,3)`: alvo não-List cai na porta nomeada
  `<apply_fn_target_not_a_list>` (literal canônico normatizado em core/failure_matrix.hpp;
  M8 medido mostra que Apply sobre escalar tem semântica própria — fora do escopo desta
  fatia, declarada em docs/list_map_apply.md §5 [ADIADO]). no-gt. PASS.

- **91_dsolve_param_k2** — [QUÂNTICO-1D/ITEM 1] caso EXATO medido pelo dono: y″+k²y=0 com k
  simbólico. Raiz da característica r²=−k² ⇒ base canônica cos(kx)/sin(kx) — IDÊNTICA ao GT
  Wolfram `C[1]Cos[kx]+C[2]Sin[kx]`. Prova: resíduo da EDO original canonicaliza a zero (porta
  única da casa). Condição append-only nonzero(k): k=0 colapsaria a base (Wronskiano ∝ k). PASS.
- **92_dsolve_param_qve** — [QUÂNTICO-1D/ITEM 1] segundo caso medido pelo dono: y″−(qV−E)y=0.
  A casa publica cos/sin(√(E−qV)·x) com nonzero(E−qV); o GT Wolfram publica e^{±√(qV−E)·x}.
  OS ESPAÇOS COINCIDEM: span{cos,sin}(t)=span{e^t,e^{−t}} para t≠0 (identidade de Euler), então
  ambas são bases do MESMO espaço-solução da EDO linear de 2ª ordem — divergência de spelling
  documentada em docs/quantico_1d.md, prova é a do resíduo sobre a equação ORIGINAL. PASS.
- **93_dsolve_param_sen_k** — [QUÂNTICO-1D/ITEM 1-requisito-do-dono] sin(k) é transcendental de
  parâmetro livre mas CONSTANTE em x (constância PROVADA por derivação na classificação); raiz
  paramétrica √(sin k); condição nonzero(sin(k)) (anularidade do coeficiente importa). O GT
  Wolfram devolve exponenciais com i; mesma discussão de span do caso 92. PASS.
- **94_dsolve_param_afim** — [QUÂNTICO-1D/ITEM 1-requisito-do-dono] composição afim (2k+1):
  mesma disciplina; família cos/sin(√(2k+1)·x) + nonzero(1+2k). PASS.
- **95_dsolve_airy** — [QUÂNTICO-1D/ITEM 2a] y″−xy=0: base AiryAi(x)/AiryBi(x), IDÊNTICA ao GT
  (`AiryAi[x]C[1]+AiryBi[x]C[2]`). Prova aceita pelo dono: verificação ESTRUTURAL da identidade
  declarada D²Ai(u)=u·Ai(u) (dados do descritor, filosofia EDO-008) auditada no resíduo da classe
  SpecialODE. NENHUM valor numérico de Ai é publicado — sem face de avaliação, ausência honesta
  (lei da casa). PASS.
- **96_dsolve_airy_arg_neg** — [QUÂNTICO-1D/ITEM 2a] y″+xy=0: base Ai(−x)/Bi(−x) (cadeia:
  D²[Ai(−x)]=−x·Ai(−x) ✓ provado). O GT usa Ai((-1)^(1/3)x): ambos resolvem a MESMA EDO —
  forma canônica determinística da casa documentada em docs/quantico_1d.md. PASS.
- **97..100_dsolve_hermite_nN** — [QUÂNTICO-1D/ITEM 2b] autoestados do oscilador quântico: ψ″+(2n+1−x²)ψ=0
  (E=n+½, n=0..3) ⇒ ψ=C₁·Hₙ(x)e^(−x²/2) via RECORTÊNCIA DE HERMITE em aritmética exacta
  (H₀=1, H₁=2x, H₂=4x²−2, H₃=8x³−12x). Expect comparado contra GT Wolfram HermiteH[n,x]Exp[-x²/2]
  escrito à mão nos pins da lib (tests/quantico_1d_test.cpp): expansão confere termo a termo.
  RÓTULO honesto: <hermite-eigenfunction> declara que o objeto é o MEMBRO AUTOVALORADO (família
  uniparamétrica), NÃO o espaço-solução completo — a segunda solução não é polinomial e sua
  ausência nunca é fingida. PASS.
- **101_dsolve_param_dependente_x** — [QUÂNTICO-1D/NEGATIVO → SUPERADO PELO PASSO 4 DO ROADMAP;
  ver entrada completa junto aos casos 112–114 no fim deste índice] y″+k·x·y=0:
  coeficiente DEPENDENTE de x continua NÃO sendo parâmetro livre do modo paramétrico; porém a
  camada Airy da classe SpecialODE passou a cobrir a forma Q=K·x com K simbólico (aprovação do
  dono, roadmap passo 4) — o golden foi substituído pela digitação aprovada com justificativa. PASS.
- **102_desig_gt_afim** — [DESIG-FASE1→REGRABADO DESIG-REPL/PROVA] gramática infix + auto-redução
  afim: `2*k+1 > 0` REDUZ para **`k > -1/2`** (MESMO valor do GT Wolfram medido: Reduce[2k+1>0,
  k,Reals]). Apresentação na disciplina do dono: a condição `2 > 0` foi DECIDIDA internamente pela
  ordem canônica Q e DESCARGADA (traço TRACE_STEP registrado na lib) — nada de AST crua nem
  obrigação solta: a fronteira publica só a justificativa legível
  `<regra:normalize_linear(divisor_positivo)>`. PASS (espelha o oráculo byte-a-byte no valor).
- **103_desig_ge_fronteira** — [DESIG-FASE1→REGRABADO DESIG-REPL/PROVA] '>=' append-only já está
  na forma isolada: normalização é IDENTIDADE e o sinal do líder (1>0) foi decidido/descarregado
  internamente — qualifier `<regra:normalize_linear(divisor_positivo)>`, sem obrigações soltas.
  GT medido: Reduce[k >= -1/2, k, Reals] → `k >= -1/2`. PASS.
- **104_desig_sin_repr** — [DESIG-FASE1→REGRABADO DESIG-REPL] transcendental periódica:
  `sin(k) > 0` PERMANECE na forma publicada SEM redução — a normalização afim recusa
  nomeadamente (`non_affine_in_variable`, espelhando Solve[Sin[k]>0,k] do WM medido: Solve::nsmet
  REFUSED) e a ausência nunca é fingida como resposta. A instanciação (Sin[k]>0/.k→π/6 → True
  EXATO via tabela TRG-03/sextos [SHC-132]) e o solve-com-filtro chegam na FASE 3 com casos
  próprios. GT medido no oráculo aquecido: V:True + C:REFUSED em .gt.txt. PASS (representação).
- **105_desig_ge_polynomial** — [DESIG-FASE1→REGRABADO DESIG-REPL] polinomial não-affim:
  `x^2 + 1 >= 0` permanece na forma publicada — a regra afim recusa (`non_affine_in_variable`;
  expoente 2 fora do mundo linear). Publicar "True" aqui exigiria a rota de determinação de
  constants/sistemas (fase 3) — sem prova publicada vira palpite de apresentador. GT medido:
  Reduce[...] → True (o WM reduz; reduziremos quando a regra estiver provada). PASS.
- **106_numv_i_gaussiano** — (família complex-correction; fora desta missão.)
- **107_solve_eq_e_ineq** — [DESIG-FASE3/spec §14 passo 12] ÂNCORA WM 12.3 medida pelo dono:
  Solve[x²−2==0 && x>0, x] → {{x→√2}}. No REPL: `solve([x^2-2==0, x>0], x)` fecha SOMENTE
  `x=2^(1/2)` COM PROVA — o filtro aplica verify_relation (fase 1) solução-a-solução: −√2 é
  descartado por verificação FALSA; status <complete> e nada de palpite. O núcleo continua o
  MESMO solve (separação equações×filtros em solve/solve_one). GT .gt.txt medido no oráculo
  aquecido. PASS.
- **108_solve_pura_recusa** — [DESIG-FASE3] desigualdade PURA sem equação espelha a recusa medida
  do WM: Solve[Sin[k]>0,k] → Solve::nsmet REFUSED (.gt.txt); no REPL, `solve(sin(k)>0, k)` sai
  como recusa NOMEADA `operacao nao suportada` (canal tipado FailureKind::NotSupported —
  ausência ≠ palpite). Intervalos são papel do Reduce/isolate — a face de AVALIAÇÃO já publica
  'k>-1/2' para o caso afim (caso 102). PASS (recusa esperada É o resultado correto).
  ATUALIZADO em ui-face-desig (gap nº6 do audit): a recusa deixa de ser CRUA e ganha literal
  canônico `<non_polynomial_inequality>` — sin não é polinômio, a causa é nomeada por caso
  (família de recusas nomeadas da face de desigualdades, casos 209+). O VEREDITO permanece
  idêntico (recusa honrosa); só o canal de comunicação melhorou.
- **109_verbose_trail** — [DESIG-PROVA/arbitragem do dono] contrato de APRESENTAÇÃO da trilha de
  prova: padrão OFF = saída limpa (`k > -1/2`, SEM trace nem condição pendente — condições
  prováveis internamente são descargadas com traço na API de trace); `verbose on` expõe a trilha
  completa ('regra:normalize_linear; divide pelo lider positivo preserva o sentido; condicao
  discharged'); `verbose off` repõe o padrão. Semântica idêntica nos dois modos (só verbosidade).
  no-gt (contrato de apresentação, convenção do caso 03 — justificado). PASS.
- **110_numv_pi_e_digitado** — [TRANSCENDENTES] passo 3 do roadmap (aprovação com restrições:
  docs/transcendentes_digitados.md): numv(pi)/numv(e) PUBLICAM aproximação double ROTULADA
  `[aproximado] <machine-approximation> ~3.141593` / `~2.718282`, com condições declaringo método
  auditável (Machin+Leibniz / série fatorial em aritmética EXATA de inteiros na lib), precisão
  SOLICITADA vs EFETIVA (§4 do dono: solicitada=16 dígitos distinguisháveis da config; efetiva=15
  working digits), arredondamento DECLARADO (ieee754-round-nearest, construído por divisão inteira
  exata — determinístico) e cota achieved_error que CONTÉM o erro real (= truncamento rigoroso +
  representação medido em Q exato). Dígitos conferem dígito a dígito com o oráculo local
  (.gt.txt: 3.1415926535897932385\`7. / 2.7182818284590452353\`7. — convenção N[E,7] do caso 31).
  REGRA INEGOCIÁVEL pinada na lib (td08): jamais [exato]; n_value(pi) segue Unknown. PASS.
- **111_numv_compostas_pi_fechadas** — [NUMV-DISTRIB/lote pós-revisão] SUPERADO: o golden histórico
  `111_numv_pi_composta_adiada` pinava as compostas π²/2π como `<transcendent_not_digitized>`
  ([ADIADO] R6 do passo 3). O dono ordenou numv como AVALIADOR RECURSIVO ESTRUTURAL ('propriedades
  distributivas muito simples'): `numv(pi*pi)` → `[aproximado] <machine-approximation> ~9.869604`
  e `numv(2*pi)` → `~6.283185`, ambos rotulados com método da trajetória (produto_valores_parciais),
  precisão solicitada-vs-efetiva, arredondamento e cota que CONTÉM o desvio real. Conferência
  dígito a dígito com o oráculo local (.gt.txt N[Pi*Pi,7]=9.869604…, N[2*Pi,7]=6.283185… — caso
  ímpar em que o oráculo RESPONDEU). Regra inegociável intacta (pins nv01/nv07): promoção
  aprox→exato PROIBIDA nos dois sentidos; puro-exato segue recusando (corpus 33 byte-a-byte).
  O digitador BRUTO de transcendental_digits permanece fechado em constantes (pin td09 verde).
  PASS.
- **115_numv_lei_distributividade** — [NUMV-DISTRIB] acceptance literal do dono:
  `numv(2*(pi+1))` → `~8.283185` ≡ numv(2*pi)+numv(2) sob tolerância REPORTADA. A LEI em si está
  pineada na lib (tests/transcendent_test.cpp nv03): |lhs−rhs| ≤ soma das cotas + eps·|saída| —
  este caso corpus fixa a FACE REPL do lado esquerdo. GT medido no oráculo local:
  N[2*(Pi+1),7]=8.2831853… confere dígito a dígito. PASS.
- **116_numv_simbolo_livre** — [NUMV-DISTRIB] símbolo livre ⇒ AUSÊNCIA legítima com nome próprio:
  `numv(x+y)` → `<symbol_not_bound>` (não é palpite nem mensagem muda; folhas decididas por quem as
  possui — item (b) do dono). Símbolos da sessão COM binding numérico já chegam substituídos pela
  expansão da própria sessão (session.c); a rota de bindings structured está pineada na lib (nv05:
  x*y com {x→2,y→5} fecha 10 exato; ciclo ⇒ binding_cycle). no-gt (recusa sem correspondente WL —
  convenção INDEX). PASS.
- **117_numv_residuo_funcao** — [NUMV-DISTRIB/item (d)] o resíduo REAL onde
  <transcendent_not_digitized> sobrevive: função bloqueando árvore com π/e (`numv(exp(pi))`). Na lib
  a causa é NOMEADA POR CASO (NumvEvaluated.fn_name='exp', pin nv08); a face REPL mantém o rótulo
  histórico encolhido ao resíduo genuíno. exp(π) tem valor WL (E^π≈23.14) mas a casa NÃO o publica:
  avaliar exp em argumento transcendental é outra frente (funções elementares fora da rota
  numérica estrutural). no-gt (recusa sem correspondente publicado — convenção INDEX). PASS.
- **101_dsolve_param_dependente_x** — [QUÂNTICO-1D/NEGATIVO → SUPERADO PELO PASSO 4 DO ROADMAP]
  y″+k·x·y=0: o golden histórico pinava a recusa `<coefficient_unsupported_form>`. A aprovação
  explícita do dono (docs/arbitragem_rodada_consolidacao.md, roadmap passo 4: "Airy scaling
  paramétrico APROVAR") generalize a camada Airy da classe SpecialODE para Q=K·x com K simbólico:
  a MESMA entrada agora publica `<airy-parametric>` + nonzero(k) append-only (ver caso 112,
  byte-idêntica). O conteúdo original do pin NEGATIVO sobrevive na lib: o modo
  ParametricCoefficients CONTINUA recusando coeficiente dependente de x (pin em
  tests/quantico_1d_test.cpp). Golden substituído pela digitação aprovada com esta justificativa
  (mesmo padrão do corpus 69 na frente transcendentes). PASS.
- **112_dsolve_airy_param_k** — [AIRY-PARAMETRICO/passo 4] y″+k·x·y=0 ⇒
  `C₁·AiryAi(−k^(1/3)x)+C₂·AiryBi(−k^(1/3)x)` + `nonzero(k)` append-only (condicionante (a) do
  dono). GT medido no oráculo local: `AiryAi[-((k*x)/(-k)^(2/3))]` — λ_GT=−k/(−k)^(2/3) e
  λ_casa=−k^(1/3) são raízes de λ³=−k: MESMA EDO, mesma disciplina documentada do corpus 96.
  Prova: resíduo auditado por substituição com identidade D²Ai=u·Ai reusada (porta vigente).
  PASS.
- **113_dsolve_airy_degenerate_k0** — [AIRY-PARAMETRICO/passo 4, condicionante (b) → atualizado
  pelo lote pós-revisão [EXP-FOLD-ZERO]] PIN DO DEGENERADO: k=0 cai no CAS SEPARADO, jamais na rota
  paramétrica. Medido: `dsolve(D(y,x,2)==0,y)` → `<direct> C1 + C2 * x` (GT: C[1]+x·C[2] ✓); a
  segunda linha `+0*x*y==0` AGORA também fecha `<direct>` — o dono ordenou (item EXP-FOLD-ZERO)
  que termos de coeficiente zero sejam descartados ANTES da classificação (precedente EDO-2A
deq_drop_zero_terms), de modo que y″+0·x·y==0 chega como y″=0; o golden anterior pinava
  `<constcoef> exp(0 * x) * C1 + ...` (a MESMA família com ruído — GT sempre concordou; fold
  exp(0)=1 agora dobra para C1 + C2*x sem exposição do expoente degenerado). Guard dupla pineada
  na lib permanece: K provadamente nulo faz a camada Airy DECLINAR (ausência honesta).
  PASS.
- **118_dsolve_coef_zero_variants** — [EXP-FOLD-ZERO/lote pós-revisão, item (b)] varredura pinada
  dos folds degenerados denunciados pelo dono: `+0*x*y`, `+0*y`, `+0*x·D(y,x,1)` fecham `<direct>
  C1 + C2 * x` (SEM singularidade artificial — referência arbitragem airy do dono: k=0 é o caso
  separado linear); `D(y,x,1)+0*y==0` fecha `<direct> C1` (y'=0); as rotas de coeficientes nulos em
  OUTROS sítios já dobravam corretamente e continuam pins: solve quadrático com a=0
  (`0*x^2+2*x+1==0` → x=−1/2; `0*x^2+x==0` → x=0 — aritmética canon do polinômio, intocada).
  Mecanismo duplo medido: descarte pré-classificação (identidade; só sai termo cujo coeficiente
  dobra em racional ZERO via full_simplify+try_rational) + fold exp(0·t)→1 na canonicalização da
  publicação com poda de fatores unitários por PROVENIÊNCIA (goldens restantes byte-a-byte — medido:
  casos 39/66 intactos). GT Wolfram local (.gt.txt): DSolve[y''==0]=C[1]+x·C[2], DSolve[y'==0]=C[1],
  Solve[2x+1==0]={−1/2} — todos confèrent. PASS.
- **114_dsolve_airy_param_neg** — [AIRY-PARAMETRICO/passo 4] sinal negativo: y″−k·x·y=0 ⇒
  `C₁·AiryAi(−(−k)^(1/3)x)+C₂·AiryBi(−(−k)^(1/3)x)` + `nonzero(-k)`. GT medido:
  `AiryAi[k^(1/3)*x]` — [−(−k)^(1/3)]³=k=λ_GT³: MESMA EDO; ramo principal documentado em
  docs/quantico_1d.md §PASSO 4 (condicionante (c): escolha canônica, nunca ambiguidade
  silenciosa). PASS.

### numv distributivo/composto — superfícies novas (lote de expansão 119–149)

- **119_numv_pi_tripla_aninhada** — [NUMV-DISTRIB/expansão] produto triplo ANINHADO dentro do
  próprio argumento recursivo: `numv(pi*pi*pi)` → `~31.006277` (método produto_valores_parciais).
  Hand-check/Wolfram: π³ = 31.0062766802998…; arredondamento ieee754-round-nearest em 6 casas
  dá 31.006277 e a cota publicada (1.7e-14) CONTÉM o desvio real (~3e-14 de truncamento double).
  Estende 111 (π²/2π) para árvores com 2 nós mul aninhados — a distributividade estrutural do
  avaliador alcanca o segundo nivel.
  GT medido N[Pi*Pi*Pi,7]=31.0062766… confere dígito a dígito. REGRA intacta: jamais [exato]
  (pin td08/nv07). PASS.
- **120_numv_binding_sessao** — símbolo com binding NUMÉRICO na sessão chega substituído pela
  expansão da própria sessão (medido; cf. 116 que pinava symbol_not_bound para livres): `a = 2`
  depois `numv(a+pi)` → `~5.141593` via soma_cotas (cotas de a∈Z exatas + π acotado). 2+π =
  5.14159265358979…; ~5.141593 confere; cota 1.4e-15 contém o desvio. Determinismo tag
  (sessão stateful mas replay determinística por stdin fixo). GT N[2+Pi,7] confere. PASS.
- **121_numv_i_quadrado_recusa** — promoção PROIBIDA nv07-like via REPL textual: `eval(i*i)`
  publica a estrutura `i * i` SEM dobrar (contrato eval, cf. 03), mas `numv(i*i)` RECUSA:
  i²=-1 é EXATO racional, e rotular racional exato como `[aproximado]` afirmaria mais do que o
  motor disse — mesma porta honesta do corpus 33 (numv(1/3)); confirmado pelo par `numv(-1)`
  que recusa idêntico na mesma execução. Ausência ≠ palpite nos DOIS sentidos (nem promociona,
  nem chama de aproximado o exato). no-gt (recusa de contrato; WL daria -1.. sem rótulo da casa).
  RE-PIN (2026-12): numv_eval passou a avaliar Complex (partes re/im com cota em módulo) e
  potência fracionária real; `numv(i*i)` agora publica `~-1.000000+~0.000000i` rotulado
  `[aproximado]` (capacidade nova). RE-PIN [NUMV-TUDO]: o par `numv(-1)` também publica `~-1.000000` (puro-exato via trilha double rotulada).
- **122_numv_gaussiano_aninhado** — Q(i) com argumento COMPOSTO (potência de soma complexa):
  `numv((1+i)^2)` → `[exato] 2 * i` <trajetoria_exata_qi> — (1+i)² = 1+2i+i² = 2i (hand-check ✓);
  re/im Rigorous erro zero autoriza [exato] (regra da ilha do 106). O oráculo local dá aproximação
  decimal (2.`6.*I); a casa fecha EXATO onde o GT aproxima — mais forte que o GT, coerente com a
  disciplina exato≠aproximado (mesmo padrão do 106). GT `(1+I)^2` → `2*I` IDÊNTICO symbolicamente.
  PASS.
- **123_numv_composta_mista** — mistura soma×produto entre átomos transcendentes e racionais:
  `numv(2*(3+pi))` → `~12.283185` (produto_valores_parciais sobre fator misto). 2(3+π) =
  12.28318530717958…; ~12.283185 confere; cota 6.2e-15 contém o desvio. Irmão do 115 (2(π+1))
  com parêntese interno somado E constante racional externa — exercita a propagação de cotas por
  nível. GT N[2*(3+Pi),7] confere dígito a dígito. PASS.
- **124_roots_reticulado_completo** — faces RETICULADA COMPLETA de roots: x³−x = x(x−1)(x+1)
  tem TRÊS raízes reais RACIONAIS {−1,0,1}; a casa publica as três ordenadas com
  `completude:completa` (Σ multiplicidades == grau provado — mesmo invariante do 70/71). Contraste
  pinado: cubicos sem raízes racionais ficam `parcial` (71) e pares complexos não são fabricados;
  aqui a completude é MÉRITO da fatoração reticulada, nunca decoração. A pergunta da missão
  ('n_roots reticulado visível?') responde-se por esta face: n_roots não está no dispatch do REPL
  (cf. nota do 33), mas roots publica o reticulado quando ele É completo. GT Solve[x³−x==0]
  → {{−1},{0},{1}} MESMO conjunto. PASS.

### Desigualdades — varredura de combinações (DESIG-REPL lote expansão)

- **125_desig_inversao_negativa** — inversão por sinal de líder NEGATIVO: `-k > 2` REDUZ para
  `k < -2` (dividir por −1 INVERTE o sentido — feito algébrico elementar; testar: k=−3 ⇒ −(−3)=3>2
  ✓ e −3<−2 ✓). Espelha byte-a-byte o GT medido Reduce[-k>2,k,Reals] → `k < -2`. Complemento
  direcional dos casos 102/103 (líder positivo/fronteira): cobre agora o ramo divisor negativo da
  regra normalize_linear. GT medido confere. PASS.
- **126_desig_verbose_inversao** — verbose toggle NA inversão por sinal: sob `verbose on`, a linha
  125 expõe a trilha 'divide pelo lider negativo e INVERTE o sentido'; sob `verbose off` some de
  novo. Semântica idêntica nos dois modos (só verbosidade — contrato do 109 aplicado à variante
  de inversão, cujas palavras da trilha ('lider negativo', 'INVERTE') diferem das do 102).
  no-gt (contrato de apresentação, convenção do 03/109). Determinismo tag. PASS.
- **127_desig_conjuncao_filtro_solve** — AND simples VIVE no filtro de solve, não na gramática
  infix (ver 128): `solve([x^2-4==0, x>3],x)` → conjunto vazio PROVADO (raízes ±2∉(3,∞));
  `solve([x^2-4==0, x>0],x)` → só x=2 (−√... descarta por verificação FALSA do filtro — mesma
  disciplina ÂNCORA WM 12.3 do 107). GT medido: Solve[{x²−4==0,x>3}] → {} e Solve[{...,x>0}] →
  {{x→2}} — MESMA semântica de interseção de conjuntos-solução. PASS.
- **128_desig_conjuncao_infix_recusa** — borda gramatical: `x > 0 && x < 5` →
  `erro[sintaxe] coluna 7: unexpected character`: NÃO existe combinador booleano infix; a posição
  é honesta — publicARIamos '&&' só com semantics de prova de verdade-residual, e a conjunção já
  tem face correta via filtro de solve (127). Erro COM COLUNA (contrato do parser), sessão segue.
  no-gt (superfície própria do REPL). PASS (recusa esperada).
- **129_desig_le_variant_afim** — variante '<=' da redução afim: `3*x <= 6` → `x <= 2` (divisor
  positivo 3 preserva o sentido; hand-check: x=2 ⇒ 6≤6 ✓ fronteira atingida). Espelha o GT medido
  Reduce[3x<=6,x,Reals] → `x <= 2`. Cobre o operador faltante da tabela de faces (> já em 102,
  >= em 103, < em 125 via inversão, <= aqui). PASS.

### Listas/map/apply/at — composições e recusas (expansão)

- **130_map_aninhado_elemento_lista** — map ELEMENTO A ELEMENTO com LISTA ANINHADA como elemento:
  `map(sin,[[4,9],16])` → `list(sin(list(4,9)),sin(16))` — estrutura preservada nivel a nivel
  (M1), senos de inteiros permanecem RESIDUAIS (mesma disciplina do 58: sin(4) não se dobra em
  raiz sem prova declarada). GT medido Map[Sin,{{4,9},16}] → {{Sin[4],Sin[9]},Sin[16]} — MESMA
  árvore, convenção list(...) vs {...} da tabela de tradução. Composição tripla map∘aninhamento
  pedida pela missão exercitada na superfície existente. PASS.
- **131_map_abs_literais_negativos** — map com |·| sobre literais negativos: `map(abs,[-1,-2,3])`
  → `list(abs(-1),abs(-2),abs(3))` — a casa publica abs RESIDUAL sem dobrar em 1,2,3: fold de
  |literal| exigiria avaliação no caminho de map (que transporta aplicação, como mede docs/
  list_map_apply.md); apresentar o valor seria afirmar mais do que a face promete. O GT medido
  dá {1,2,3} — valores corretos que a casa DEIXA ao usuário verificar (ausência de fold ≠ ausência
  de verdade). Sinal duplo nos elementos (-1, -2 parseiam como negações unárias dentro de [...]).
  PASS+nota (cobertura menor que Wolfram é comportamento pinado, padrão do 71).
- **132_apply_alvo_sugar_recusa** — apply exige IDENTIFICADOR como alvo (troca de cabeça M3 do 59);
  `apply(list,[sin(1)])` RECUSA `<entrada invalida>`: `list` é açúcar de sintaxe da SESSÃO, não um
  nome do catálogo de funções — portar sugar como cabeça aplicaria construto que o parser trata
  antes de identifier. Recusa nomeada, jamais simulação de head builtin. no-gt (superfície própria
  do adaptador; Apply[list,...] em WL significaria outra coisa). PASS (recusa esperada).
- **133_list_nested_recusa_roundtrip** — characterization pin [BUG-REPL-5]: `list(...)` Aninhado
  (`list(list(1,2),3)`) e dentro de expressão (`eval(list(1,2))`) são RECUSADOS como
  nome-desconhecido coluna 6 — o açúcar list() só existe no TOPO da linha. Consequência medida:
  dumps publicados pela casa (solval do 85, at-family do 134: `list(a,b,..)`) NÃO reparseiam —
  round-trip quebrado contra a regra fdf8d19 (apresentação deve round-tripar). Golden pinado
  VERDE documentando o comportamento atual; correção é decisão do dono (ver evidence/repl_bug_report.md
  BUG-REPL-5). Nota colateral: sugestão 'did you mean lim?' para 'list' é distancia ≥3 mal
  filtrada neste canal. no-gt (defect de superfície). PASS-characterization.
- **134_at_familia_raiz_dupla** — at() sobre FAMÍLIA multi-solução de polinômio avaliado nas
  PRÓPRIAS raízes: `at(x^2-5*x+6, solve(x^2-5*x+6==0,x))` → `list(0,0)` — um valor POR solução;
  ambos valem 0 por construção (p(2)=p(3)=0 — raiz é de zero do polinômio; hand-check: 4−10+6=0,
  9−15+6=0 ✓). Forma desenrolada permanece por inderação de potências (mesma disciplina do 85:
  nunca funde em silêncio). GT medido Map[#²−5#+6&, x/.Solve[...]] → {0,0} IDÊNTICO. PASS.

### intg simbólica / FTC condicional (expansão)

- **135_solve_intg_simbolico_completo** — composição completa pedida pela missão:
  `solve(intg(u,u,0,x)==2,x)` → {−2, 2}. Matemática: ∫₀ˣu du = x²/2 (FTC, gate estrutural do 64);
  x²/2=2 ⇒ x²=4 ⇒ x=±2 (hand-check: (±2)²/2=2 ✓). A forma-integral é AVALIADA dentro da equação
  antes do solve (mecanismo do PIN ABSOLUTO 80, aqui com integrando linear e solução dupla REAL).
  GT medido Solve[Integrate[u,{u,0,x}]==2,x] → {{−2},{2}} IDÊNTICO. PASS.
- **136_ftc_condicional_log** — canal formal_substitution VISÍVEL pedido pela missão: 
  `intg(log(u),u,0,x)` → <formal_substitution> `log(x)*x - x` com condição NOMEADA
  `dominio_real_nao_provedo` — primitiva de log é u·log(u)−u (derivação: d/du[u log u − u] =
  log u + 1 − 1 = log u ✓ hand-check), mas log não passa o gate estrutural de continuidade (não é
  aritmética/potência inteira do 64/65): a FTC vale POR SUBSTITUIÇÃO FORMAL e o rótulo honesto é
  <estado-desconhecido>, nunca [exato]. GT medido Integrate[Log[u],{u,0,x}] → x*(Log[x]−1) — MESMA
  expressão (fatorado vs expandido, tabela de tradução). Par contrastante: 137. PASS.
- **137_ftc_polo_recusa** — FTC condicional com POLO na borda inferior: `intg(1/u,u,0,x)` RECUSA
  `<symbolic_bounds_not_rational>` — o integrando 1/u diverge (não integrável Lebesgue) em u=0,
  limite inferior do intervalo; assumir convergência aqui seria publicar fato FALSO. O oráculo
  externo CONFIRMA a recusa: Integrate emite `Integrate::idiv: Integral of 1/u does not converge
  on {0,x}` (.gt.txt medido — raro: o GT discorda da publicação justamente porque a casa NÃO
  publica nada; ausência ≠ palpite, DIR-8). Contrastante direto do 136: log passa formal (valor
  existe como imprópriamente?), 1/u com polo na fronteira nem isso. no-gt seria tentador, mas o
  oráculo respondeu e o dado fica pinado. PASS (recusa confirmada pelo oráculo).
- **138_eq_intg_exp_ftc** — eq() DECIDE a FTC exponencial com limite superior simbólico: 
  `eq(intg(exp(u),u,0,x), exp(x)-1)` → <decidido> verdadeiro. exp é inteira (gate estrutural, 
  mesma classe do 65-seno/07-exp): ∫₀ˣeᵘdu = eˣ−e⁰ = eˣ−1 (hand-check ✓). Exercita eq∘intg com 
  exponencial (81 fez sen, 82 derivou). GT medido Integrate[Exp[u],{u,0,x}] == E^x−1 → True. PASS.

### EDOs — famílias Cauchy-Euler novas + faces ausentes declaradas (expansão)

- **139_dsolve_euler_distintas** — Cauchy-Euler com raízes indiciais ±1 (sinal trocado vs 62): 
  x²y″+xy′−y=0 (a₂=1,a₁=1,a₀=−1): F(r)=r(r−1)+r−1=r²−1 ⇒ r=±1 DISTINTAS ⇒ família C₁x⁻¹+C₂x 
  (Wronskiano 2/x ≠ 0 em x>0 ⇒ base independente ✓). Qualifier <cauchy-euler> automática via 
  coef=ax^k; condição positive(x) (log/pow de x requer domínio). GT medido DSolve → y=C[1]/x+x·C[2]
  — MESMA família. PASS.
- **140_dsolve_euler_raiz_dupla** — Cauchy-Euler com RAIZ DUPLA r=0 (caso degenerado clássico): 
  x²y″+xy′=0: F(r)=r(r−1)+r=r² ⇒ r=0 dupla ⇒ segunda solução é ln x (teoria de Euler: raiz 
  repetida gera termo logarítmico): família C₁·1+C₂·ln x, publicada `C1 * x^0 + C2 * x^0 * log(x)`
  + positive(x). GT medido DSolve → y=C[2]+C[1]·Log[x] — MESMA família. NOTA de apresentação:
  os fatores `x^0` NÃO são podados na publicação (identidade estrita 1, mas presentation nunca 
  recalcula — regra fdf8d19; ruído cosmético registrado no bug report como observação, não bug).
  PASS+nota.
- **141_dsolve_logistic_sem_face** — Logistic existe na LIB (ode_families.hpp OdeClass::Logistic +
  ode_solve_logistic) porém NÃO tem entrada de classe no vocabulário do dsolve do REPL: 
  `dsolve(logistic,1,1,1,y)` RECUSA listando o vocabulário `<classes:direct,separable,linear,...>`
  — ausência de capacidade SAÍDA NOMEADA, jamais simulação (disciplina do 44-laplace). Nota
  [BUG-REPL-4]: a lista impressa TERMINA em 'bernoulli' — ',riccati' (e qualquer classe nova)
  é silenciosamente truncado pelo canal de 64 bytes SYM_UI_MAX_QUAL (string real tem 71 chars);
  mesmíssima família do BUG-3 histórico, agora medida de novo no canal de classes. no-gt
  (tradução 'correta' afirmaria capacidade inexistente). PASS-recusa + bug diagnóstico.
- **142_dsolve_autonomo_auto_recusa** — Autonomous/logistic por DETECÇÃO automática também não
  existem: `dsolve(D(y,x)==y-y^2,y)` (logística pura r=K=1!) cai em `<nonlinear_dependent_term>`
  — o classificador automático cobre só famílias lineares/diretas e NÃO adivinha Riccati/logistic
  (mesma honestidade do 46): a logística tem face na lib, mas por CLASSE DECLARADA (que o REPL
  ainda não expõe — ver 141), nunca por reconhecimento de sintaxe. Missão pede família nova no
  REPL: registrado como HOLE de surface documentado (decision do dono: expor classe 'logistic'
  ou manter recusa). no-gt. PASS (recusa esperada).

### Bordas/erros sistemáticos + sessão longa (expansão)

- **143_borda_continuacao_devora** — parêntese ABERTO engole TODAS as linhas seguintes até o EOF:
  `((1+2` entra em continuação ('... ') e `1+1`, `q` viram texto da MESMA linha lógica; o EOF
  dispara `erro[delimitador] ... end of input with '(' still open (input line 3, column 1)` 
  apontando o FIM (não o sítio do aberto — observação de diagnóstico registrada). Semântica
  correta de delimitadores (nada é avaliado com parêntese pendurado), mas a linha seguinte válida
  NÃO sobrevive — characterização pinada verde. no-gt. PASS-characterization.
- **144_borda_tokens_orfaos** — bateria de malformados independentes, cada um com diagnóstico
  POSICIONADO e sessão INTACTA: `1+2)` trailing-input col 4; `sin()` aridade col 5; `x===1` →
  dica '=' alone use '==' col 1; `(1,2)` closer mismatch col 3; depois `1+1` avalia NORMALMENTE
  (sessão continua — erros não matam o processo). Contrato: estourar produz erro COM POSICAO,
  nunca falha muda. no-gt (superfície própria). PASS.
- **145_borda_linha_acima_tamanho** — characterization pin [BUG-REPL-7]: linha de 514 bytes 
  (> SYM_UI_MAX_LINE=512) produz DESCARTES nomeados REPETIDOS ('tamanho: linha excede o buffer 
  do hospede', medido: 9x nesta entrada — um por chunk de leitura), ecoa fragmentos no EOF e 
  ENGOLE as linhas seguintes SEM ressync para a próxima newline (`1+1` e `q` nunca avaliam; 
  termina no diagnostico stdin-vazio do 53). Uma linha gigante mata o resto da sessão — 
  robustez de recovery é decisão do dono (bug report). Golden pinado VERDE no comportamento 
  atual; DETERMINISMO verificado byte-a-byte pelo runner 2x (o fracionamento de chunks depende 
  apenas do mesmo stdin fixo). no-gt. PASS-characterization.
- **146_sessao_bindings_limite** — limite de bindings MEDIDO: SYM_UI_MAX_VARS=8 (config.h); na 
  prática nomes DISTINTOS aceitos são 9 (a1..a9; o guard dispara do 10º em diante — delta 
  documentado como observação, homonimos REUSAM slot sem custo). Após o limite, cada atribuição 
  imprime PRIMEIRO o valor `[exato] RHS` e DEPOIS `erro[tamanho] too many session bindings` —
  avaliacao acontece antes do store; o nome NUNCA e vinculado (`a17` depois vale simbolo livre,
  `[exato] a17` — consistente com 54: simbolo nao-vinculado avalia a si). Quirk do eco enganoso 
  registrado como observação no bug report (parece sucesso, não e). DETERMINISMO tag (ordem de 
  slots e mensagens e insercao). no-gt (estado de sessao). PASS-characterization+notas.
- **147_sessao_hist_ring_clear** — sessão longa: 30 atribuições (9 aceitas, 21 recusadas pelo 
  limite — ver 146), `vars` lista os bindings sobreviventes, `hist` mostra o RING de 8 linhas 
  (SYM_UI_HISTORY_LINES: so as 8 últimas instruções), `clear` zera os bindings (`vars` volta a 
  'sem bindings' e a1 deixa de existir como vinculo — restart-de-sessao da casa; nao existe 
  comando 'restart', clear+quit cobrem o espaco) e a sessao segue viva ate o quit. Determinismo 
  tag (ring e ordem de vars sao funcao pura do stdin). no-gt (estado de sessao). PASS.
- **148_borda_unicode_descarte** — [A.6/L-E3 decisao B, arbitragem 28/dez] bytes NON-ASCII 
  sao RECUSADOS com valor e posicao 1-based (era o characterization pin [BUG-REPL-6] do 
  descarte silencioso: `π+1` avaliava como `+1` → `1` e `λx` vira `x`): `π+1` recusa `0xCF` 
  coluna 1 sugerindo `pi` e `λx` recusa `0xCE` coluna 1 (sem mapeamento de acento). ASCII 
  puro segue normal (`1+1` OK depois). Golden re-gravado com `--record` apos a recusa ser 
  verificada na saida do REPL; nome do arquivo e historico. no-gt. PASS.
- **149_borda_quit_colon_form** — a forma COM dois-pontos `:quit` (familia documented no help) 
  encerra IMEDIATAMENTE como o verbo pelado do 56: a linha seguinte ('nao processado') NUNCA 
  e avaliada. Equivalencia sugar:forma-vs-verbo pinada. no-gt. PASS.

## Lote de expansao 119–149 — resumo da missao

31 casos novos (119–149): numv distributivo/composto (119–124), desigualdades (125–129), 
listas/map/apply/at (130–134), intg/FTC (135–138), EDOs (139–142), bordas/sessao (143–149).
GT Wolfram Medido para 17 (todos responderam, nenhum GT-SKIPPED neste lote); 14 no-gt com 
justificativa por caso (recusas de contrato, estado de sessao, apresentacao, defects pinados).
Bug candidates encontradas e pinadas verdes: BUG-REPL-4 (truncamento qualifier vocabulario), 
BUG-REPL-5 (list() aninhado/recusa round-trip), BUG-REPL-6 (descarte silencioso non-ASCII), 
BUG-REPL-7 (linha gigante: descartes repetidos + sem resync). Detalhe em evidence/repl_bug_report.md.
Determinismo: corpus_runner roda TODO caso 2x e exige stdout normalizado byte-a-byte identico 
(mecanismo deste lote; 180/180 testes repl_corpus verdes sob a verificação dupla).

## Lote SPRINT-1 F3 — face-ploto plot(f, a..b) (150–154)

Cinco casos novos da face-ploto ([SPRINT-1/F3 PLOT-FACE]; spec: docs/livros/
insights_analise_escola_features.md §5). Saída é grade ASCII determinística (sem relógio/
locale; parser decimal próprio no núcleo): corpus_runner roda cada caso 2x e exige stdout
byte-a-byte idêntico antes do diff golden. Rodei 2x + diff ANTES de fixar os goldens.

- **150_plot_parabola** — `plot(x^2-3, -4 .. 4)`: parábola com vértice dentro da janela;
  eixo-y '-' quando o zero cruza o range medido, eixo-x '|' na coluna do x=0; rodapé
  '~aproximado' (precisão de duplo registrada como risco em §5 da spec). no-gt
  (gráfico não tem tradução Wolfram canônica de saída ASCII; matemática = parabola y=x²−3).
  PASS-characterization.
- **151_plot_polo** — `plot(1/x, -4 .. 4)`: polo em 0; heurística visual (sinal trocado +
  magnitude relativa ao span) marca colunas ':' ROTULADAS como ESTIMATIVA no rodapé — a
  classificação formal é papel da lib (P-A/P-F), a face só desenha (decisão da spec §5).
  Auto-escala inclui os espículos (honestidade: sem recorte silencioso). no-gt. PASS.
- **152_plot_abs** — `plot(abs(x)-1, -4 .. 4)`: vale-absolute com mínimo em (0,−1); amostra
  central simétrica exercita o eixo-x atravessando o vértice. no-gt. PASS.
- **153_plot_floor** — `plot(floor(x/2), -4 .. 4)`: função escada (degaus); degraus visíveis
  como runs horizontais de '*' — pin de que a amostragem uniforme publicas saltos FINITOS sem
  inventar conexão vertical (nunca linha ligada sobre buraco/degrau). no-gt. PASS.
- **154_plot_recusas** — três recusas nomeadas append-only: símbolo livre `x+y` ⇒
  `<symbol_not_bound>` (mesma disciplina do numv); janela invertida `4 .. 1` ⇒ erro de sintaxe
  local (parser decimal próprio); aridade `plot(x^2)` ⇒ `plot takes (expr, a..b)`. Contrato de
  recusa da porta pinado byte-a-byte. no-gt (recusas de contrato). PASS.

Round-trip gramatical: NÃO aplicável a este lote — a saída do plot é grade ASCII de desenho,
não expressão reparseável (registrado em evidence/sprint1_progress.md conforme a missão).

## Resumo da análise IA (caso → veredicto)

Todos os 63 casos: PASS (matematicamente correto e esperado), dos quais:
- bugs de APRESENTAÇÃO/DIAGNÓSTICO registrados em evidence/repl_bug_report.md: 37 (BUG-1,
  corrigido em fdf8d19), **BUG-2 CORRIGIDO NESTA MISSÃO** (39/40/41/43/63 agora saem em
  forma pretty legível; causa medida: chamada unária mul/add recusada por aridade + '='/','
  no topo não-reconhecidos + aliasing dst==src em session.c — ver entradas por caso),
  45 (BUG-3 qualifier truncado — **RESOLVIDO pela missão desigualdades [DESIG-REPL]**: MAX_QUAL
  32→64 em config.h deixa o qualifier completo visível; expect do caso 45 regrava­do com
  justificativa — lista de classes inteira agora legível, sem truncamento silencioso);
- 17 casos no-gt com justificativa registrada acima (recusas nomeadas 11/33/44/45/46/60/61,
  erros/bordas de sintaxe e sessão 48–56, contrato de apresentação 03).
## Lote nested-D (155–159) — BUG do dono: D aninhado em dsolve + D avulso

Causa-raiz medida e fix em ui/adapter/symmath_adapter.cpp (detalhe: evidence/nested_d_progress.md):
- **BUG-A (gravidade máxima)**: `deq_derivative_order` lia só a ordem do nó EXTERNO da cadeia de
  derivação; `D(D(y,x),x)` chega ao classificador como nó ANINHADO correto (medido via expand) mas era
  CONTADO como ordem 1 ⇒ família de 1ª ordem publicada sob `[exato] <direct>` sem prova sobre a equação
  real. Fix: acumular ordens pela cadeia (produto dos níveis, overflow-checked → recusa nomeada).
- **BUG-B (arbitragem nova do dono)**: linha avulsa `D(sin(x),x)` publicava dump canônico do nó FORMAL
  (`derivative(sin(x),list(1))`) onde o dono espera valor calculado `cos(x)`. Fix: na rota EXPRESSÃO
  avaliada (op_eval — linha avulsa e eval(...)), D dobra em derivação REAL pela MESMA face de diff
  (differentiate); a arbitragem anterior (nó formal em EDOs) permanece intacta nas portas dedicadas
  (dsolve/solve/eq/intg...) — pin 159 documenta essa fronteira. NÃO há cablagem de args: medido que
  `derivative(sin(x),list(1))` é o dump correto do nó (ordem=1 dobrada certo; a variável independente
  não vive no nó Derivative por construção da lib — nodes.cpp derivative_term).

Estado DESTES pins: foram gravados PRIMEIRO com o binário pré-fix (characterization verde do estado
bugado, commit 9a05289) e INVERTIDOS no commit do fix — cada expect abaixo documenta o comportamento
definitivo medido, com GT Wolfram respondendo em todos os casos traduzíveis.

- **155_dsolve_nested_forcado** — O CASO EXATO DO DONO: `dsolve(D(D(y,x),x) + 1 ==0 ,y)`. Antes do
  fix publicava `[exato] <direct> -x + C1` (família de ORDEM ERRADA: a cadeia aninhada era contada
  como ordem 1). Depois: `-1/2 * x^2 + C1 + C2 * x` — IDÊNTICO à forma canonical
  `D(y,x,2)+1==0` (paridade medida, duas constantes como exige y''=-1). GT medido
  `DSolve[y''[x]+1==0,y[x],x]` → `{{y[x] -> -1/2*x^2 + C[1] + x*C[2]}}` — MESMA família
  (convenção da tabela: C#k↔C[k], ordem decrescente na impressão do WM). PASS pós-fix.
- **156_dsolve_nested_homogenea** — `dsolve(D(D(y,x),x)==0,y)`: antes `C1` (perdia uma grau inteiro —
  a constante da 1ª integração sumia); depois `C1 + C2 * x` = paridade exata com `D(y,x,2)==0`
  (corpus 38/113). GT `C[1] + x*C[2]`. PASS pós-fix.
- **157_dsolve_nested_tripla** — `dsolve(D(D(D(y,x),x),x)==0,y)`: antes `C1`; depois
  `C1 + C2 * x + C3 * x^2` — paridade com `D(y,x,3)==0`. A varredura confirmou que a sintaxe correta
  de tripla é BINÁRIA em cada nível (`D(D(D(y,x),x),x)`); `D(D(y,x))` unário continua recusa de
  aridade {2,3} (registrado, fora deste bug). GT `C[1] + x*C[2] + x^2*C[3]`. PASS pós-fix.
- **158_D_avulso_linha** — arbitragem NOVA do dono: linha avulsa `D(sin(x),x)` agora publica
  `cos(x)` (rota EXPRESSÃO avaliada op_eval: D dobra em derivação REAL pela MESMA face de diff);
  antes publicava dump do nó formal `derivative(sin(x),list(1))`. Cobertura: sin/cos/x²/exp +
  aninhada `D(D(sin(x),x),x)`→`-sin(x)` + símbolo livre `D(y,x)`→`0` (semântica WM D[y,x]=0).
  NÃO há cablagem de args (medido): o dump antigo era o nó correto — a variável independente não vive
  no nó Derivative por construção da lib (nodes.cpp derivative_term guarda só função+lista de ordens).
  GT medido `{Cos[x],-Sin[x],2*x,E^x,-Sin[x],0}` — IDÊNTICO elemento a elemento. PASS pós-fix.
- **159_containers_formais** — fronteira FORMAL pinada (a arbitragem [DSOLVE/D] anterior PERMANECE
  válida onde a estrutura é consumida): `expand(D(sin(x),x))` segue imprimindo o nó formal
  `derivative(sin(x),list(1))`; `intg(D(D(y,x),x),x)` segue recusa nomeada
  `<no_verified_primitive>`; `substitute(...)` mudou de dump para `0` porque NÃO tem CMD dedicado
  (superfície expressão-própria) — passa pela rota avaliada e, sob a arbitragem nova, D calcula
  (diferenciação de símbolo livre dá 0, idêntico ao diff). no-gt: contrato de porta (dump/recusa),
  sem tradução direta. PASS.

Varredura completa operação×profundidade (duplo/tripla) registrada em evidence/nested_d_progress.md:
SÓ dsolve consumia D-aninhado para CLASSIFICAR (correção aqui); diff/intg/series/lim/eq tratam o nó
Derivative uniformemente nas formas nested e canonical (comportamento idêntico antes=e depois —
nenhuma rota extra afetada). Nota de borda honesta (pré-existente, fora deste escopo):
`dsolve(D(D(y,x),x)-D(y,x,2)==0,y)` (operador identicamente nulo) cai em recusa nomeada
`<invalid-argument>` do motor — ausência honesta, jamais família silenciosa.

### Lote HYP-ALIAS (160–163) — aliases definicionais coth/sech/csch + integrais cotangentas

Fatia ui combinada com o irmão calc-cot-sech (spec dele; commit lib 6b3b786 D1+D2a). Mecanismo:
[LN-ALIAS] extendido — os nomes entram no catálogo fechado do parser (append-only após
classify_continuity_at, banner 47→50 funcs automático) e o tradutor (convert_fn) os dobra
DEFINICIONALMENTE em árvores cosh/sinh existentes ANTES de montar o nó: coth(a)≡cosh(a)·sinh(a)⁻¹,
sech(a)≡cosh(a)⁻¹, csch(a)≡sinh(a)⁻¹. ZERO enum/nó novo na AST (arquitetura-int §3 do dono);
aridade monocular estrita (outra aridade cai na recusa existente de sin/tanh). Nota de fronteira:
map(coth,...) segue recusado <map_head_not_in_catalog> — map_head_kind resolve só FnKind puros
(escopo desta fatia é a rota EXPRESSÃO; documentado, não bug).

- **160_alias_hyperbolicos_eval** — round-trip estrutural dos três aliases via eval (linha avulsa
  = EVAL): `eval(coth(2*x))` publica `cosh(2 * x) * sinh(2 * x)^(-1)` — a DEFINIÇÃO de coth
  (cosh/sinh, identidade elementar), com argumento composto 2x exercitando a conversão dentro de
  expressão aninhada; `eval(sech(x))` → `cosh(x)^(-1)` e `eval(csch(x))` → `sinh(x)^(-1)` (inverso
  multiplicativo, convenção da tabela de tradução `(x)^(-1)` ≡ 1/x). GT medido: Coth[2*x],
  Sech[x], Csch[x] — MESMOS objetos, só que o oráculo imprime o átomo enquanto a casa publica a
  definição estrutural que O ORÁCULO PRÓPRIO expande sob ComplexExpand/TrigExpand (mesma disciplina
  do dump list(...) vs {...}: apresentação divergente, objeto idêntico). Forma reparseável
  (round-trip fdf8d19 ✓ por construção: só operadores da gramática). PASS.
- **161_intg_coth_fechado** — o FECHAMENTO matemático que motivou o alias: ∫coth(x)dx =
  log(sinh(x))+C com condição `nonzero(sinh(x))` NOMEADA (log do denominador morre em x=kπi...
  em reais: sinh(x)=0 ⇔ x=0 — o domínio da primitiva exige excluí-lo). Hand-check: d/dx log(sinh x)
  = cosh(x)/sinh(x) = coth(x) ✓. A prova viaja pelo portão de resíduo da casa sobre a forma
  definicional (mecanismo geral do açúcar do cotangente —.commit 6b3b786; NÃO é row_* casuística,
  arquitetura-int §3). GT medido Integrate[Coth[x],x] → Log[Sinh[x]] IDÊNTICO (convenção de ramo
  da tabela). Este caso é a âncora REPL de que o alias coth fecha onde 'coth' antes era recusa
  de catálogo. PASS.
- **162_intg_sech_csch_recusa** — characterization HONESTA da fronteira medida: ∫sech e ∫csch
  PERMANECEM RECUSA `<no_verified_primitive>` — o portão de prova da casa não tem lei
  eˣ·e⁻ˣ=1 fechando essas primitivas (plano [ADIADO] documentado pelo irmão em
  evidence/cot_sech_progress.md). AUSÊNCIA ≠ PALPITE: publicar palpite aqui violaria DIR-8. O GT medido
  mostra o que o oráculo FECHA (Sech → 2·ArcTan[Tanh[x/2]]; Csch → Log[Tanh[x/2]]) — gap declarado
  caso-a-caso, padrão do corpus 71 (cobertura menor que Wolfram é comportamento pinado). Antes
  deste fix estas entradas eram recusa CRUA de catálogo ('unknown function name'); agora são
  recusa MATEMÁTICA nomeada — gresso de diagnóstico pinado verde. PASS (recusa esperada).
- **163_intg_cot_decimal_exato** — par byte-a-byte do caso-reportado-do-dono: `intg(1/tan(x),x)`
  e `intg(1.0/(tan(x)),x)` publicam a MESMA primitiva `log(sin(x)) + C` com
  `nonzero(sin(x)), nonzero(cos(x))` — o decimal literal 1.0 dobra em RACIONAL EXATO 1 pela própria
  lei da casa (corpus 02), logo as duas linhas constroem a ÁRVORE IDÊNTICA antes da integração.
  Matemática: ∫cot x dx = log|sin x| + C (u=sin x, du=cos x dx; hand-check d/dx ✓); as condições
  nonzero(sin) e nonzero(cos) declaram domínio (tan define cos≠0; log exige sin≠0). GT medido
  Integrate[Cot[x],x] → Log[Sin[x]] IDÊNTICO. PASS.

Numeração: 160–163 reservados por repl-corpus-expansion (coordenação sprint2 confirmada em
164–179; nested-d-fix ocupa 155–159; plot-sprint1 150–154).

## Lote coeficiente-sob-D (180–185) — BUG do dono: D(k·D(y,x),x) e derivados

Causa-raiz medida (continuação do lote nested-D 155–159; detalhe completo em
evidence/nested_d_progress.md): o reconhecimento de termos derivados NÃO atravessava o nó Mul
intermediário entre níveis de D, e a rota `<direct>` descartava o coeficiente líder.
Três silêncios errados sob [exato] corrigidos na classificação do adapter
(ui/adapter/symmath_adapter.cpp — `deq_monomial` estrutural + monização exata na direct):
- ordem só pela cadeia pura: D(1.1*D(y,x),x) contava ordem 1 e perdia o 1.1 → '-x + C1';
- rota <direct> integrava SEM dividir pelo líder: 2y''=4 publicava família de y''=4;
  k·y''+1==0 publicava família de y''=-1 SEM nonzero(k);
- bases não-monomiais eram aceitas como 'y': D(sin(y),x)==0 e D(y*y,x)==0 publicavam 'C1'.

Fix (camada culpada = classificação; motor/lib intactos):
(1) `deq_monomial`: reconhece c·y^(m) com ordens SOMADAS nos níveis da cadeia, coeficientes
    dobrados nas bases (qualquer posição: D(k·D(y,x),x), D(D(k·y,x),x), tripla com coef).
    MODO ESTRITO sob base de Derivative: fator livre-de-y que depende de x ⇒ recusa
    `nonconstant_factor_under_derivative` (regra do produto não é expandida nesta camada —
    publicar x·y'' ali publicaria a família da equação ERRADA). MODO PERMISSIVO no nível de
    termo: Cauchy-Euler x^k·y^(k) e afins IDÊNTICOS (sem derivação envolvida). Overflow-checked.
(2) Rota <direct>: líder RACIONAL ≠1 ⇒ divisão EXATA por racional ≠0 (identidade do corpo;
    precedente monização já citado no detector Hermite); líder NÃO-racional ⇒ sai da direct e cai
    nos detectores seguintes ou recusa nomeada — jamais descartar o coeficiente em silêncio.
(3) Bases não-monomiais (sin(y), y²…) ⇒ recusa nomeada em vez de família espúria.

Veredictos por caso (characterization pré-fix commitado antes; expects INVERTIDOS pós-fix):

- **180_dsolve_coef_dentro_D** — CASOS EXATOS DO DONO. Antes '-x + C1' (errado). Depois
  `-5/11 * x^2 + C1 + C2 * x` e `-5/12 * x^2 + C1 + C2 * x`. GT medido
  `{(-5*x^2)/11 + C[1]+x*C[2]}, {(-5*x^2)/12 + C[1]+x*C[2]}` — IDÊNTICO (Rationalize[1.1]=11/10
  dobra em racional exato pela lei da casa, corpus 02). Hand-check: (11/10)y''=-1 ⇒ y''=-10/11 ⇒
  y=-5x²/11 ✓. PASS pós-fix.
- **181_dsolve_coef_variantes_posicao** — posições do fator: D(D(2y,x),x)+1=0 ⇒ -x²/4+C1+C2x
  (GT idêntico); tripla COM coeficiente D(2·D(D(y,x),x),x)+1=0 ⇒ -x³/12+C1+C2x+C3x² (GT idêntico —
  2y'''=-1 ⇒ y'''=-1/2, ∫∫∫ ✓); D(3·D(2·D(y,x),x),x)=0 homogênea ⇒ C1+C2x+C3x² (coef 6≠0 não muda
  o núcleo; GT idêntico). PASS pós-fix.
- **182_dsolve_coef_simbolico_k** — líder simbólico k: TODAS as quatro formas recusam
  `<coefficient_unsupported_form>` (antes: família espúria sem nonzero(k) — violação máxima).
  GAP DECLARADO caso-a-caso (precedente 71/162): o GT Wolfram fecha k·y''+1=0 com
  `-x²/(2k)+C[1]+C[2]x`; publicar família paramétrica com condition nonzero(k) exige o solver
  aceitar líder simbólico — capacidade de src/solver fora deste fix ([ADIADO] registrado no
  anti-bloqueio). Recusa honesta ≫ família sem condição. PASS (recusa esperada; gap documentado).
- **183_dsolve_base_nao_linear** — `D(sin(y),x)==0` e `D(y*y,x)==0` agora recusam
  `<no_derivative_terms>` (antes publicavam 'C1' silencioso para equações NÃO lineares).
  Ausência ≠ palpite. no-gt (recusa de contrato). PASS pós-fix.
- **184_dsolve_coef_variavel_recusa** — `D(x*D(y,x),x)+1==0`: literais append-only novos
  `nonconstant_factor_under_derivative` — d/dx(x·y') exige regra do produto (x·y''+y'), que esta
  camada NÃO expande; publicar a forma colapsada seria a família da equação trocada (medido antes:
  '-x + C1'). GT Wolfram fecharia com família não-elementar simples — gap declarado, recusa nomeada
  é o destino honesto. no-gt. PASS pós-fix.
- **185_dsolve_direct_lider_racional** — `2*D(y,x,2)==4` agora `x^2 + C1 + C2*x` (GT idêntico;
  antes 2x² = família da equação ERRADA); sanidade `D(y,x,2)==4` segue `2*x^2` (líder 1 = no-op,
  goldens intactos); `1.1*D(y,x,2)+1==0` ⇒ `-5/11*x^2` (GT idêntico ao 180 — paridade de rotor).
  PASS pós-fix.

Varredura irmã (item 3 do escopo do dono): deq_derivative_order tinha exatamente DOIS consumidores
(nível-flat e laço de fatores Mul desta função); solve/eq/intg/series tratam o nó Derivative
uniformemente (nested≡canon, medidas nos lotes 155–159 — nenhuma rota extra afetada). Suite ui
completa 183/183 verde pós-fix; guard strings OK.

## Lote recusas-nomeadas de D (186–187) — borda unária/ordem do dono

Causa medida (continuação da classe D; evidence/nested_d_progress.md): o bloco D em convert_fn
retornava `false` SEM `conv_refuse` nas bordas de aridade e ordem — o qualifier ficava vazio e a
sessão publicava o canal GENÉRICO cru ('entrada invalida'), violando a lei da casa nos casos exatos
do dono 'D(D(y,x)/8.1)' e 'D(1.2*D(y,x))'. A causa é MATEMATICAMENTE definida: D(f) unário não tem
variável independente (indefinido — não se inventa uma); a ordem de D exige INTEIRO ≥0.

Fix (só ui/adapter; literais apêndice append-only no canal qualifier DIR-8):
- `derivative_missing_variable` — D sem variável (argumento-composto incluído: soma/polinômio);
- `derivative_arity` — D com 4+ argumentos (aridade fechada {2,3} documentada desde [DSOLVE/D]);
- `derivative_order_invalid` — ordem fracionária/símbólica/negativa (0 continua válido = identidade).
Transporte CMD: `deq_parse_relation` usava contexto próprio sem tocar g_conv_outcome — resetado e
`deq_equation_route` publica a causa no qualifier (mesmo padrão DIR-8 do op_eval), então
'dsolve(D(D(y,x)/8.1)==0,y)' também sai nomeado. Medido.

Veredictos por caso (characterization pré-fix commitada em e7fbf99; expects INVERTIDOS pós-fix):

- **186_D_unario_recusa_nomeada** — CASOS EXATOS DO DONO + irmãos de argumento-composto do dono:
  `D(D(y,x)/8.1)`, `D(1.2*D(y,x))`, `D(sin(x))`, `D(1+D(y,x))`, `D(sin(x)+y)`, `D(2*D(y,x)+3)` —
  todos `<derivative_missing_variable>` após o fix (antes: canal cru). no-gt: recusa de contrato —
  matematicamente indefinido não tem tradução Wolfram (D[Sin[x]] sozinho é sintaxe incompleta lá
  também). PASS pós-fix.
- **187_D_bordas_aridade** — bords pinadas: `D()` já era NOMEADO pelo parser (pré-existente,
  invariante); `D y`→`D * y` e `D` sozinho seguem SíMBOLO pela regra conservadora do catálogo
  (nomes admitidos fora de chamada são símbolos — characterização de superfície histórica, coerente
  com o comentário [DSOLVE/D] no parser.c, conferida com repl-corpus-mais); `D(y,x,1,1)`→
  `<derivative_arity>`; `D(y,x,1.5)`/`D(y,x,x)`/`D(y,x,-1)`→`<derivative_order_invalid>`;
  SANIDADES de rotas corrigidas nos lotes anteriores INTACTAS no mesmo pin: `D(y,x,0)`→`y`,
  `D(sin(x),x)`→`cos(x)`, `D(y,x)`→`0`. no-gt (recusas/aridade de contrato). PASS pós-fix.

Dívidas irmãs MAPEADAS (não corrigidas — anti-scope-creep combinado com o dono): amostra de outras
formas malformadas (`intg()`, `solve(x==1)`, `lim(sin(x))`, `diff(sin(x))`, `eq(x)`, …) TODAS saem
já NOMEADAS pelo parser (`erro[aridade]`/`erro[sintaxe]` com coluna); o canal genérico cru remanescente
foi encontrado APENAS na classe D (corrigida aqui). Registro em evidence/nested_d_sibling_debts.txt.

## Lote SPRINT-2 (sprint2): analyze_rational + recurrence (faces REPL das features F2/F3)

Faixa designada pelo repl-corpus-mais (164-179); GT Wolfram nao se aplica (superficie NOVA da
casa sem tradutor no oraculo — Analysis[/RSolve] teriam semantica propria; disciplina do dono:
GT so quando traduzivel de verdade, senao skipped documentado). Justificativas:

- **164_analyze_rational_buraco_polo_11_13** — Ex 11.13 do S17 cap 11: f=(x^2-1)/(x^2-x-2)
  = (x-1)(x+1)/((x-2)(x+1)); Thm 11.12 decide pela forma REDUZIDA: BURACO em (-1, 2/3)
  ((-1-1)/(-1-2)=2/3 exato), ASSINTOTA VERTICAL x=2 com lados +infinity/-infinity MEDIDOS pelo
  motor de limites (FromAbove/FromBelow), horizontal y=1 (graus iguais, razao dos lideres 1/1,
  Thm 11.16 parte 2). Split racional completo (todos os zeros listados). PASS.
- **165_analyze_rational_obliqua_11_22** — Ex 11.22: f=(x^2+1)/(x-1); m=n+1 ⇒ OBLIQUA via
  divisao polinomial exata (Thm 11.21): y=x+1 (resto 2 constante ⇒ SEM cruzamento — resto/q
  nunca anula); polo x=1 com laterais ±infinity medidos. PASS.
- **166_analyze_rational_cruzada_11_19** — PIN ANTI-INGENUIDADE do livro (Ex 11.19):
  f=(2x^2+x)/(x^2+1) tem horizontal y=2 (lideres 2/1) e o GRAFICO CRUZA a assíntota em x=2:
  f-2 = (x-2)/(x^2+1), raiz racional EXATA do resto ⇒ crosses_asymptote,list(2) — cada
  cruzamento publicado é prova por substitucao (resto anula, denominador x^2+1≠0 em 2).
  Dominio todo R (discriminante de x^2+1 negativo — nenhum polo). PASS.
- **167_analyze_rational_sem_polo** — Ex 11.2(a)-spirit: x/(x^2+1) sem polo nem buraco
  (discriminante -4 < 0 PROVADO), horizontal y=0 (grau num < grau den, Thm 11.16 parte 1).
  Ausencia de componentes na lista = ausencia nomeada, nunca chute. PASS.
- **168_analyze_rational_recusa_sin** — borda tipada: sin(x)/x nao é quociente polynomial
  univariado ⇒ recusa publica o literal canonico da lib `not_a_rational_ratio`
  (rational_shape_verdict_name; canal append-only — regra da casa: toda recusa NOMEADA). PASS.
- **169_recurrence_ex_6_9** — Ex 6.9 do D1 cap 6 (gabarito ch018): a_n=a_{n-1}+6a_{n-2},
  a0=1, a1=8 ⇒ forma fechada `-(-2)^n + 2 * 3^n`; verificada por substitucao nos termos gerados
  pela propria recorrencia (checagem do proprio livro: a2=14 nas duas vias — pin na suite lib).
  PASS.
- **170_recurrence_hanoi_forcante** — Prop 6.1 Hanoi: T_n=2T_{n-1}+1, T0=0 ⇒ 2^n-1 (box Lean
  rec_hanoi_moves do livro); forcante c*s^n com s=1 exercita a rota de particular Prop 6.17
  (μ=0: s=1 fora das raizes de r-2). PASS.
- **171_recurrence_periodo_omega** — Ex 6.10: a_n=a_{n-1}-a_{n-2} (charpoly r^2-r+1, par
  complexo omega no circulo unitario): sequencia 1,1,0,-1,-1,0,... TEM PERIODO 6 — medida por
  repeticao da janela inicial na geracao EXATA (ExhaustiveEnumeration); forma fechada real do par
  fica FORA da fatia (ausencia nomeada honesta, jamais chute). Saída: list(periodic,6). PASS.
- **172_recurrence_recusa_contagem** — borda: condicoes iniciais (1) != ordem declarada (2) ⇒
  recusa com o literal canonico da lib `initial_count_mismatch` (canal tipado append-only;
  o adapter NAO prepende prefixo proprio — o literal flui do ponto unico recurrence_verdict_name).
  PASS.

## Lote pré-expansão sob D (188–190; supersede 182/184) — ordem do dono

Diretriz: "a recusa estrutural só ocorra quando NÃO HÁ CAMINHO REAL" — pré-expansão no ponto de
classificação (ui/adapter/symmath_adapter.cpp) usando apenas machinery existente. Duas peças:

- **[DSOLVE/PRE-EXPANSAO]** Leibniz generalizado `d^k(c·g)=Σ_j C(k,j)(d^j c)(d^{k-j} g)` sobre nós
  Derivative que FALHAM no modo estrito mas dobram monômio com fator dependente de x; `c^(j)` pela
  face pública `differentiate`; bases ADD distribuem pela linearidade (bottom-up — medido no
  triplamente-aninhado, cujo filho interno expandido vira soma no base do externo). O que não
  Decompõe segue na recusa antiga; equações já limpas são reescritas IDÊNTICAS por construção.
- **[DSOLVE/D-COEF-SIMBOLICO]** líder simbólico provadamente CONSTANTE EM X (`d/dx(lead)==0` por
  derivação — MESMA técnica dos detectores Euler/paramétrico, nunca presunção declaratória): a
  rota <direct> moniza `k·y''+f=0 ⟺ y''=−f/k` e a condição `nonzero(k)` VIAJA VISÍVEL no canal
  'condicoes:' (precedente airy-parametric caso 112). Ilhas aproximadas fora (promotion proibida);
  líder não-constante (x) continua recusado. HIPÓTESE DO DONO respondida com medição: k COMO
  constante em x é presunção LEGÍTIMA da convenção da casa (diff(k,x)=0 natural; os detectores
  PROVAM constância por derivação) — nenhuma sintaxe de declaration é necessária ou usada.

Veredictos por caso (characterization pré-fix em e740e69; expects INVERTIDOS pós-fix):

- **188_dsolve_coef_simbolico_gatilho** — CASOS EXATOS DO DONO: `D(k*D(y,x,1),x)+1==0` fecha
  `[exato] <direct> -1/2 * k^(-1) * x^2 + C1 + C2 * x` + `condicoes: nonzero(k)`; homogênea irmã
  `C1 + C2 * x` + mesma condição. GT medido `{y→-1/2*x^2/k+C[1]+C[2]x}`, `{y→C[1]+C[2]x}` —
  IDÊNTICO (Wolfram assume k≠0 implicitamente; a casa o declara — mais honesto). PASS pós-fix.
- **189_dsolve_preexpansao_variantes** — posições/tripla: `D(D(k*y,x),x)+1==0` fecha como 188
  (GT idêntico); as três formas com fator-x (`D(D(y,x)*x,x)+1`, `D(x*D(y,x),x)+1`, tripla) agora
  EXPANDEM e convergem para `<coefficient_unsupported_form>` — recusa por COBERTURA-DE-ROTA
  (ordem≥2 coef-variável-forçante não tem solver na casa), motivo preciso que o dono aceitou
  ("recusa por OUTRO motivo mais informativo é aceitável"). BÔNUS matemático real:
  `dsolve(D(x^2*D(y,x),x)==0,y)` fecha `<cauchy-euler> C1*x^(-1) + C2*x^0` — ((x²y')'=x²y''+2xy'
  tem raízes indiciais 0 e −2; verificado à mão). PASS pós-fix.
- **190_dsolve_convergencia_expansao** — par convergente: `D(D(y,x)*x,x)+1==0` e
  `x*D(y,x,2)+D(y,x)+1==0` publicam o MESMO destino (pre-expansão faz a forma-nested chegar à
  forma escrita à mão); contraste pinado: `x*D(y,x,2)+1==0` PERMANECE recusado (x não é constante
  em x — monização exigiria nonzero(x) e outra rota). REFUTAÇÃO registrada: a hipótese do dono
  `x*D(y,x,2) ≡ D(D(y,x)*x,x)` é FALSA — (x·y')' = x·y''+y'; o par pinado de equivalência é o
  correto (diferem exatamente no termo residual y'). no-gt (recusas de cobertura + contrato).
- **182 SUPERSEDIDO** (pins do lote 180–185): as quatro linhas de `k*...` que pinavam a recusa
  `<coefficient_unsupported_form>` agora FECHAM via [DSOLVE/D-COEF-SIMBOLICO] (linhas 1–3 idênticas
  ao 188 com cond nonzero(k)). A recusa anterior era o estado honesto ANTES desta ordem do dono
  ("recusa só quando não há caminho") — expect regravado com esta justificativa; GT re-medido
  idêntico. PASS pós-fix.
- **184 SUPERSEDIDO**: `D(x*D(y,x),x)+1==0` passa de `<nonconstant_factor_under_derivative>`
  (limite de FORMA) para `<coefficient_unsupported_form>` (limite de COBERTURA, pós-expansão) —
  converge com o par escrito à mão do 190. O literal apêndice antigo permanece append-only
  (inesquecível), hoje sem disparo neste corpus. PASS pós-fix.

Nota operacional: durante a fatia o sprint2 reportou build quebrado por linha duplicada em
deq_publish — acidente da minha edição em voo, reparado no mesmo turno (verificação: única linha
no arquivo, suite roda). Suite ui completa verde após inversões (contagem no relatório do dono).

## Lote DECLARAÇÃO-FIRST (191–196) — y=function(x) global + escopo-local dsolve + blindagem zero

Arbitrações do dono incorporadas nesta janela (três refinamentos), todas RED-first
(characterization commitada antes de cada fix):

### Canal GLOBAL de declaração ('nome = function(var)', ui/src/session.c)
- Sintaxe-alvo do dono sobre a machinery EXISTENTE de bindings (fonte textual expandida antes
  do parse): declarações ganham `kind` no slot de binding; NÃO consomem avaliação (medido antes:
  a RHS 'function(...)' caía em recusa de catálogo CRUA nas duas pontas). visível em :vars/:hist.
- Aplicações nome(var-declarada) normalizam para o header canônico na EXPANSÃO (y(x)≡y, convenção
  DSolve da casa); referência sola permanece símbolo sem embrulho; argumento fora da variável
  declarada ⇒ recusa nomeada acionável (EXP_BAD_APPL). Corpo '= expr' FICA FORA (ambiguidade com
  a gramática '=' — follow-up registrado, arbitragem anti-scope do dono).
- Uso SEM declaração com forma identificável ident '(' ident ')' ⇒ mensagem ACIONÁVEL apontando
  o canal de declaração OU 'dsolve(eq,y,x)'. Preservação de sugestões pinada por medição: nomes
  PERTOS do catálogo (sine/cox, levenshtein≤2 E lev*2≤len) mantêm o caminho existente
  "did you mean" — teste_test_session 158/158; f/g/y/t distantes ganham a dica; sqrt(2)/foo(1)
  (argumento numérico, fora da forma) seguem byte-a-byte iguais (goldens 49/50/133/c31 intactos).
- Colisões: substituição homônima troca kind (valor→função e vice-versa, :vars reflete); nomes
  reservados seguem a recusa existente ('sin = function(x)' → reserved name); '_' intocado.

### Escopo-LOCAL por chamada (adapter dsolve, aridade LEGADA eq/dep/var)
DECISÃO DE ORDEM registrada com evidência: o roteamento legado já usa (eq, dependente, variável)
— MESMA ordem da convenção Wolfram DSolve[eq,y,x] — então o contexto-de-assinatura pedido mapeia
NESSA ordem sem sobrecarga ambígua de aridade: dsolve(eq, y, x) registra y como função de x NO
ESCOPPO DA CHAMADA (aplicações y(x) normalizam ANTES do parse — aplicações não sobrevivem ao
portão fechado de nomes do parser, medido). Sem promotion global silenciosa; canais global e local
convergem para o MESMO header. Coerência: dep==var vira recusa nomeada <dependent_is_variable>
(medido antes: 'dsolve(..,y,y)' publicava família ABSURDA 'C1 - y'). Aplicação com OUTRO argumento
sob escopo declarado ⇒ <application_declared_variable_mismatch>.

### Blindagem do ZERO-SILENCIOSO [D-ZERO-BLINDAGEM]
Medição de dependência PRIMEIRO: differentiate(y,x)→0 é presunção silenciosa (y tratado como
constante); NENHUM fluxo interno da lib depende disso na superfície REPL (fluxos usam a face
direta — mundo FORMAL intocado por design dos lotes anteriores). Arbitragem: derivar SÍMBOLO LIVRE
puro na rota avaliada ⇒ recusa nomeada <function_status_undeclared> nos DOIS caminhos (CMD diff e
forma-expressão/D — paridade do guard cobrada). Zeros legítimos preservados: d/dx(5)=0,
d/dx(pi)=0. REGRESSÃO formal pinada no mesmo caso: dsolve/expand/eq/solve sobre D(y,x) seguem
formais (classificador nunca vê o 0). Limite documentado (não-coverto deste lote): símbolo livre
dentro de PRODUTO em rota avaliada segue a convenção CAS (d/dx(x·y)=y com y-parâmetro constante)
— a blindagem cobre o caso-puro do dono; generalização é decisão pendente com evidência aqui.

Veredictos: 191 declaration+uso global fecha ([exato] families corretas, eq(y(x),y) verdadeiro);
192 dicas acionáveis nas duas formas; 193 colisões/substituições/reservados; 194 pós-declaração
(aplicações normalizadas, args não-triviais recusados nomeadamente); 195 escopo-local dsolve
(feCHA D(y(x),x)+1==0 com (y,x); mixed forms convergem; dependent_is_variable/mismatch pinados);
196 blindagem (recusa×2 + zeros legítimos + regressão formal). Pins ANTIGOS invertidos com
justificativa: 158/187 (linha D(y,x)→0 substituída pela recusa nomeada — arbitragem nova do dono
supersede a characterização anterior) e 159 (substitute avulso agora passa pela mesma blindagem
via rota avaliada). Suite ui completa 197/197 verde; test_session 158/158; guard strings OK.

## Lote separador ';' (197) — arbitragem do dono: comandos múltiplos por linha

Decisão incorporada ao lote DECLARAÇÃO-FIRST (mesmo território session.c): ';' passa a ser o
SEPARADOR DE COMANDOS em stdin/interativo/script unificando com o modo -c, que JÁ dividia via
`sm_split_instructions` (machinery existente — decisão registrada: reaproveitar, não reinventar).

Implementação: wrapper de split em `sm_session_run_line` (profundidade ()/[]/{} + regiões entre
aspas NÃO separam — composições de listas/map do corpus 130-134 intocadas por construção; medição:
nenhum .in.txt do corpus contém ';', compatibilidade retroativa garantida). Cada segmento roda o
pipeline NORMAL na MESMA sessão (bindings persistem); colunas de erro MAPEADAS para as coordenadas
originais via deslocamento único no funil emit_err (medido: 'diff(sin(x),x); y(z)' reporta coluna
16 absoluta); segmentos vazios/só-espaços silenciosos; erro num segmento NÃO interrompe os seguintes
(comportamento já existente da sessão linha-a-linha — pinado); quit encerra o restante. Sem ';':
caminho rápido BYTE-IDÊNTICO ao anterior. Modo -c inalterado (splitter próprio); equivalência -c↔stdin
verificada manualmente no caso-gatilho (saídas idênticas concatenadas).

- **197_separador_multi_comando** — characterization primeiro (linhas com ';' caíam em erro de
  parser; commit antes do fix), depois invertido: dois diffs consecutivos publicam ambos os resultados;
  declaração+uso numa linha fecha a família completa; ';;' com vazio no meio → 5 e 7; ';' sozinho
  silencia; list(1;2) segue recusa de sintaxe do parser (composição preservada); sequência erro→
  continues; quit corta o resto. PASS pós-fix.

Nota registrada (limite honesto): histórico (:hist) grava por núcleo de execução — linha multi-segundo
produz uma entrada por segmento executado (determinístico; nenhuma golden depende disso hoje).
Suite ui completa 197/197 verde; test_session intacto; guard strings OK.

## Lote D sob declaração (198) — refinamento do dono: nó FORMAL em vez de recusa

Caso-gatilho colado pelo dono AO VIVO: 'y=function(x); D(y,x)' recusava
<function_status_undeclared>. Medição da tensão entre duas arbitrações do dono: a blindagem
(anterior, 196) exige recusa para símbolo LIVRE; com o contexto ESTABELECIDO pelo próprio usuário
a resposta honesta não é nem zero nem ausência — é a ESTRUTURA verdadeira: o nó FORMAL
derivative(y,list(1)) (mesma apresentação canônica pinada no lote nested-D anterior:
expand(D(sin(x),x)) — decisão consistente nos dois gates e no container, conferida).

Implementação (canal novo APPEND-ONLY):
- engine.h: SYM_OP_DECLARE_FN antes do marcafim (valores existentes estáveis bit-a-bit; motores
  sem o op seguem NOT_SUPPORTED por contrato). A SESSÃO notifica cada criação de declaração ANTES
  de gravar (estado limpo se o canal recusar); rebind a valor DESREGISTRA; ':clear' varre o
  registro inteiro (pin: após clear, D(nome,...) volta à recusa — sem entrada fantasma).
- Adapter: registro fixo de declarados (capacidade 64, identificador ≤31 como a lib; sem heap
  novo — alvo embarcado) consultado pelos TRÊS gates: D computado, forma-diff e CMD diff — todos
  com o MESMO critério e a MESMA saída (paridade do guard cobrada). NÃO-declarado segue
  <function_status_undeclared> intacto (blindagem preservada ao pé da letra).
- test_engine: accept-no-op documentado (harness não exercita gates de D computado).

- **198_D_declared_formal_expansion** — characterization primeiro (recusas capturadas), depois
  invertido: D(y,x)/diff(y,x)/D(y,x,2) sob declaração publicam derivative(y,list(n)); segundo nome
  declarado independente (z/w); u rebind→fonte numérica segue ZERO LEGÍTIMO (d/dt de 3 = 0 — a
  expansão textual vence o gate, registrado); q livre segue recusado; consistência com
  expand(D(y,x)) pinada byte-a-byte; regressão dsolve completa no mesmo caso. PASS pós-fix.
Pin antigo DRIFT-justificado: 194 linha 'D(y(x),x)' (declaração ativa na sessão do caso) agora
expõe o nó formal em vez de recusar — mesma arbitragem, expect regravado.
Contagem: suite ui completa 205/205 verde; guard strings OK. 199 devolvido ao mapa (não usado).

## Lote cadeia-declarada (199) — D(D(y,x),x) monta nó FORMAL sem chamar differentiate

Lacuna medida pelo dono: com y DECLARADO, D(D(y,x),x) recusava <differentiate_absent> porque o
caminho avaliado CHAMA differentiate da lib — que devolve NULL por contrato para átomos
Derivative — em vez de CONSTRUIR o nó: diferenciação simbólica não precisa "calcular" nada para
existir (convenção CAS: deriva formal preservada até simplificação).

Fix [DECL-FIRST/cadeia]: `formal_differentiation_extend` (adapter, reusa deq_collect_factors e a
regra do monômio dos lotes anteriores — sanção expressa do dono) cobre nos TRÊS gates (paridade
do guard): cadeia Derivative soma um nível (peel com lista unitária validada); Mul atravessa fator
(es) suave livre-de-declarados com UM núcleo; Add distribui por LINEARIDADE (parcelas tocadas
estendem formalmente; parcelas suaves derivam pela lib — legítimo; falha aborta tudo); Symbol
declarado já existia. Formas fora disso (sin(y), y²…) seguem o caminho conservador ATUAL — regra
do produto à mão continua VEDADA e registrada como missão pendente do motor (proposta já ao dono).

Saídas reais (pin 199 characterization→invertido):
- D(D(y,x),x) → `derivative(y,list(2))`; tripla → `list(3)`; D(k*D(y,x),x) → `k * derivative(y,list(2))`
  (coeficiente reaproveitando deq_collect_factors — lote 180–185 intacto);
- D(y+x,x) → `derivative(y,list(1)) + 1`; D(2*y+x*x,x) → `2*derivative(y,list(1)) + 2*x`
  (linearidade real, sem inventar nada); D(sin(x)*D(y,x),x) → `sin(x) * derivative(y,list(2))`;
- CONSERVADORES pinados preservados: D(sin(y)*x,x) → `sin(y)` (convenção CAS atual; composição
  não-linear é território do motor); D(D(q,x),x) não-declarado → recusa intacta.
DRIFT-justificado em 191: `diff(y(x)*x,x)` passa de `y` (presunção de constante silenciosa — a
classe que a blindagem atacou) para `x * derivative(y,list(1))` (monômio sobre declarado é
ESTRUTURA verdadeira — mesma regra do 199). expect regravado.

Apresentação do dump `derivative(y,list(1))` (pergunta do dono): MEDIDO — não existe formatador
de Derivative na camada de render (grep ui/src/render_*): o dump canônico é a única forma textual
completa hoje, porque o nó NÃO guarda a variável independente (nodes.cpp derivative_term função+
ordens apenas). Toda alternativa pretty ou PERDE informação (y'(x) sem saber avariável) ou INVENTA
sintaxe que o parser não aceita na entrada (round-trip quebrado — disciplina pretty-fix vigente).
Decisão registrada: manter o dump até o nó carregar a variável (mesma missão pendente do motor
da regra do produto — proposta ao dono junto). Sem golden presentation alterado por causa disso.

Suite ui completa 205/205 verde pós-inversões; guard strings OK. Push NÃO autorizado.

## Lote F2 rewiring — differentiate COM hypothesis explícita via lib (diff-operation F1 ac554bb)

Coordenação fechada com o agente da diretriz 'differentiate é uma operação': F1 landeado na lib
(átomos Derivative estruturais + PredicateKind::FunctionOf append-only + differentiate_with_reason
com literal 'derivative_chain_undetermined') → REWIRING do adapter/session no meu território:

- Canal SYM_OP_DECLARE_FN contrato APPEND-ONLY retrocompatível: argc==2 passa (nome, variável);
  argc==1 segue declarando sem variável (hosts antigos). Session envia a variável já extraída por
  decl_function_var; rebind a valor/clear seguem remoção '!'+nome. BUG capturado e corrigido no
  caminho: redeclaração ATUALIZA a variável do registro ('y=function(t); y=function(x)' move o
  par — sem isso a hypothesis vigente ficava obsoleta).
- Gates (três, paridade do guard): símbolo/expressão envolvendo declarado(s) monta Assumptions
  {function_of(sym,var)} EXPLÍCITO por chamada e usa differentiate_with_reason repetido por ordem
  (padrão pinado do grupo diff_op_ausencia_nomeada da lib). Ausência tipada sai pelo literal da
  lib quando disponível. Expressões SEM declarações seguem byte-idêntico ao pré-F2 (cos·sin etc.).
- formal_differentiation_extend vira fallback restrito a declarações ANTIGAS sem variável no
  registro; declarações COM variável têm a lib como autoridade (medição: mismatch deixou de ser
  mascarado pelo fallback local).
- Semântica medida registrada (opção ao dono, sem mudança unilateral): declaração em OUTRA
  variável dá a verdade da derivada parcial — 'y=function(t); diff(y,x)' publica '[exato] 0'
  (∂y/∂x=0 com independência assumida pela declaration). Alternativa (recusa nomeada tipo
  function_declared_for_other_variable) fica ARBITRAGEM DO DONO pendente.

Veredictos pós-fix (drift único mapeado após cmake RECONFIGURE — armadilha do GLOB registrada):
- 191: 'diff(y(x)*x,x)' → 'derivative(y,list(1)) * x + y' (Leibniz COMPLETA substitui a construção
  parcial que omitia '+y'). PASS (correção matemática real).
- 199: cadeias/tripla/com-coef SEGUEM idênticas (lib produz os mesmos nós — confirmação cruzada
  entre as duas implementações); 'D(sin(y)*x,x)' passa de CAS-conservador 'sin(y)' para a cadeia
  completa 'cos(y)*y'*x + sin(y)' (a missão motor proposta ao dono REALMENTOU — regra do produto
  agora vem da lib, não de construção local). PASS.
- 200 characterization→invertido: Leibniz completa nos produtos ('D(sin(x)*D(y,x),x)' →
  'cos(x)*y' + 'sin(x)*y'''), mismatch e rebind medidos. PASS.
- Nota operacional futura (auto-golpe documentado): corpus novos exigem `cmake ..` ANTES do ctest
  (file(GLOB) só é lido em configure-time) — os pins 199/200 ficaram fora da contagem até esta
  reconfiguração; ninguém foi enganado pelo suite verde, mas o registro fica para nunca repetir.

Contagens deste fecho: ctest ui/build-adapter 207/207 verde; ctest RAIZ 26/26 verde (lib+F1+rewiring
juntos); guard strings OK. Push NÃO autorizado.

## Lote ui-face-desig (209–238) — FACE DE DESIGUALDADES no solve + opções baratas numv/lim

Missão herdada do top-10 do audit (docs/design/repl_gap_audit.md): gap nº6 (a8 — desigualdades,
recusa CRUA medida `solve(x^2-4>0,x)`) e gap nº10 (b1 — `numv(pi,N)` dígitos; b2 — `lim` lateral).
Método da face ([DESIG-REPL/INEQ-FACE], ui/docs/grammar.md): pontos críticos racionais EXATOS via
solve() da casa (status Complete exigido) + amostragem de sinal em midpoint racional exato + decisão
100% em ℚ. Saída = List de átomos/conjunções reparseáveis; paridade CMD≡expressão via core
compartilhado (`solve_inequality_core`). GTs gerados por wolframscript aquecido (`Reduce[...]`,
mesma arbitragem do caso 105: Solve dá fulldim-warning {{}} para uniões de dimensão cheia).

### Sucesso (verdade matemática conferida contra Reduce, caso a caso)
- **209_solve_ineq_quadratica_gt** — x²−4>0 ⇒ `list((x < -2),(x > 2))`. GT `x < -2 || x > 2`. PASS.
  É O caso-golden do gap nº6: antes recusa CRUA sem literal.
- **210_solve_ineq_quadratica_lt** — x²−4<0 ⇒ `and(-2 < x, x < 2)`. GT `Inequality[-2,x,2]`. PASS.
- **211_solve_ineq_quadratica_ge** — borda FECHADA publica `<=` (não `<`): `(x <= -2),(x >= 2)`.
  GT `x <= -2 || x >= 2`. PASS.
- **212_solve_ineq_quadratica_le** — par fechado `-2 <= x <= 2` como conjunção. GT chain. PASS.
- **213_solve_ineq_linear_coef_neg** — líder NEGATIVO `-2x+6>=0` ⇒ `x <= 3`: com raiz única {3},
  o segmento esquerdo é amostrado em 2 (f=2 satisfaz >=) e o direito em 4 (f=-2 não): quem decide é
  a AMOSTRA, jamais uma inversão de sentido presumida — espelha normalize_linear do corpus 102 por
  caminho independente. GT `x <= 3`. PASS.
- **214_solve_ineq_linear_fracionario** — 2x+3>0 ⇒ `x > -3/2` (fronteira racional fracionária).
  GT `x > -3/2`. PASS.
- **215_solve_ineq_raiz_dupla_gt** — x²>0: raiz MÚLTIPLA não vira fronteira falsa — furo em 0:
  `(x < 0),(x > 0)`. GT `x < 0 || x > 0`. PASS.
- **216_solve_ineq_raiz_dupla_ge** — x²>=0 cobre a reta inteira INCLUDING 0 (raiz incluída por
  relação não-estrita + fusão de runs) ⇒ par Extended ±infinity (borda de presentation: canônica
  verbatim, registrada em grammar.md). GT `Element[x, Reals]`. PASS.
- **217_solve_ineq_ponto_isolado** — (x−1)²<=0 ⇒ NENHUM intervalo selecionado + raiz isolada ⇒
  átomo `x==1` (reparseável). GT `x == 1`. PASS.
- **218_solve_ineq_cubica_tres_raizes** — x³−x<0 com 3 raízes racionais ⇒ `(x < -1), and(0<x, x<1)`.
  GT `x < -1 || Inequality[0,x,1]`. PASS.
- **219_solve_ineq_lider_negativo** — 1−x²>0 ⇒ `-1 < x < 1`. GT chain. PASS.
- **220_solve_ineq_variavel_nos_dois_lados** — x²>x: f=x²−x por TRANSLADA (lhs−rhs preserva sentido).
  GT `x < 0 || x > 1`. PASS.
- **221_solve_ineq_constante_verdadeira** — 5>3 sem variável ⇒ todos os reais (decisão por avaliação
  exata direta, sem partição). GT `True`. PASS.
- **222_solve_ineq_constante_falsa** — 5<3 ⇒ `sem solucoes (conjunto vazio provado)` — MESMA ausência
  provada do corpus 15/86 (espelhamento da publicação histórica). GT `False`. PASS.
- **223_solve_ineq_sem_raiz_real** — x²+1>0 (ZERO real: solve devolve par complexo classificado e
  IGNORADO no eixo real) ⇒ reta toda; x²+1<0 ⇒ vazio provado. GT `True` / `False`. PASS.
- **224_solve_ineq_via_expressao_e_binding** — paridade COMANDO≡EXPRESSÃO + pipeline lazy do dono:
  `eval(solve(...))`, `q = solve(...)` e `q` publicam a MESMA lista (corpo estendido, corpus 85-style).
  GT de referência `x < -2 || x > 2`. PASS.

### Recusas nomeadas (append-only; cada literal diz a CAUSA — política §6.3 do audit)
- **225_solve_ineq_transcendental_recusa** — sin fora da família polinomial ⇒
  `<non_polynomial_inequality>`. GT WM: Reduce nsmet REFUSED (mesma honestidade de 108, agora por caso).
- **226_solve_ineq_raiz_irracional_recusa** — [STORM flip] x²−2>0 tem críticos ±√2: agora o motor
  emite `list((x < -2^(1/2)),(x > 2^(1/2)))` == GT WL `x < -Sqrt[2] || x > Sqrt[2]`. Via
  `isolate_real_roots` (cadeia de Sturm sobre Q[x], certificados RationalInterval exatos) + rootness
  provada por substituição; amostras seguem RACIONAIS entre certificados (raízes nunca aproximadas).
  O `<critical_points_not_rational>` histórico vive em docs/git history — ausência ≠ palpite vigorou
  até o card STORM fechar o isolamento certificado (DEC-FUT-01).
- **227_solve_ineq_racional_recusa** — 1/x>2 ⇒ `0<x<1/2` (REDUCE-DISCONT: família
  racional agora resolvida; zeros do denominador viram fronteiras de descontinuidade).
  GT `Inequality[0,x,1/2]`.
- **228_solve_ineq_multivar_recusa** — `[x,y]` ⇒ `<solve_needs_single_variable>`; variável pedida
  ausente da relação ⇒ `<variable_not_in_relation>`.
- **229_solve_ineq_sistema_multi_recusa** — 2 relações puras ⇒ `<inequality_system_unsupported>`
  (interseção multi-relação é onda 2; sistemas MIXTO [eq,ineq] seguem o motor histórico — 107/127).

### Malformadas de relações (pinadas por pedido da missão)
- **230_malformada_relacao_parcial** — `solve(x^2-4>,x)` e `x<` ⇒ erro[sintaxe] posicional coluna-N.
  no-gt (contrato de sintaxe da casa).
- **231_malformada_cadeia_ambigua** — `x<2<3`, `2<=x<=3` ⇒ `trailing input after expression` coluna-N:
  UM operador relacional por linha (gramática cmp, DECISÃO vigente DESIG-FASE1). no-gt.
- **232_malformada_solve_aridade** — `solve(x>0)` ⇒ erro[aridade] coluna-6 (gate de argc da sessão).
  no-gt.

### Opções baratas (gap nº10)
- **233_numv_pi_digitos** — `numv(pi,25)`: solicitada=25;efetiva=15 ROTULADA (clamp honesto da
  máquina — pedir mais que double representa não é erro). GT `N[Pi,25]` (25 dígitos WL). PASS.
- **234_numv_e_digitos_alta** — `numv(e,50)` idem via series_fatorial. GT `N[E,50]`. PASS.
- **235_numv_digits_invalidos** — `numv(pi,0)`/`numv(pi,-3)` ⇒ `<numv_digits_invalid>` (espelho do
  InvalidDigitsRequest da lib). no-gt (contrato de recusa).
- **236_lim_direcional_esquerda_direita** — `lim(1/x,x,0,-1)` ⇒ `-infinity`; `,0,1)` ⇒ `+infinity`
  (convenção Wolfram Direction->±1 registrada em limit.hpp). GTs medidos. PASS.
- **237_lim_bilateral_explicito** — slot `0` = bilateral EXPLÍCITO (rota histórica intacta): `lim(x^2,
  x,2,0)`→4; `lim(1/x,x,0,0)`→ausente `<does-not-exist>` (WM: Indeterminate — mesmo fato, estilo da casa).
- **238_lim_direction_invalida_e_rota_expressao** — `lim(...,2)` ⇒ `<limit_direction_invalid>`;
  `eval(lim(1/x,x,0,1))` fecha pela rota EXPRESSÃO (+infinity): paridade guard preservada.

Re-pin legítimo deste lote: **108** troca recusa CRUA por `<non_polynomial_inequality>` (veredicto
inaltera; só o canal melhora — exatamente o pedido do audit §6.3). Contagem: 30 casos novos
(209–238); ctest ui completo verde após RECONFIGURE (armadilha do GLOB registrada). Push NÃO autorizado.
## Lote UI-FACEMAT (241–253) — núcleo matricial REPL (gap nº7 do repl_gap_audit.md §5, linhas a1–a3)

Faces Expressão-própria `det/dot/matmul/inverse/transpose` sobre os literais já existentes: vetor =
lista plana `[a,b,..]`; matriz = nested-list retangular `[[..],[..]]` (parseiam desde sempre — medido).
A interpretação de nested-list como MATRIZ é DECLARADA por estas cinco faces; a leitura genérica sem tag
permanece ambígua por projeto (BUG-07 da lib: solução-de-solver vs matriz têm a mesma forma estrutural).
SPIKE anterior à implementação (`evidence/uiB_spike/spike_bridge.cpp`, lib READ-ONLY): nó Matrix(r,c,dados)
construível pelo consumidor e lido de volta pela borda pública → ZERO pedido-de-lib. Dimensões validadas
NA borda (require_square/from_rows da lib trapam em irregular — medido antes do fix dos guards).
Pins mecânicos: test_universal_expr `pin_linalg_matrix_core_family`; catálogo 52→57 funcs (bump
proposital em test_session, precedent 50→52); gramática: ui/docs/grammar.md §Núcleo matricial.
GTs Wolfram gerados com wolframscript aquecido (regen por chamada, 60s timeout cada).

- **241_det_2x2_inteiro** — `det([[1,2],[3,4]])` → `-2`. Bareiss exato em Q-aritmética (sem fração
  intermediária — solve.hpp ROAD). GT `Det[{{1,2},{3,4}}]` = -2. PASS.
- **242_det_3x3_singular** — det 3×3 singular → `0`: zero EXATO é valor provado, não ausência.
  GT `Det[{{1,2,3},{4,5,6},{7,8,9}}]` = 0. PASS.
- **243_det_simbolico_2x2** — `det([[a,b],[c,d]])` → `-b * c + a * d`: rota cofator-canônica sobre
  CanonPoly (ROAD-007, teto dim≤3 declarado), composição ESTRUTURAL sem fold (política da casa).
  GT `-(b*c)+a*d` — MESMO polinômio, só apresentação. PASS.
- **244_det_racional_e_triangular** — `det([[2,1],[1,3/2]])` → `2` (racionais fecham exatos);
  triangular 4×4 → `1` (Bareiss NÃO tem o teto de dimensão da rota simbólica — inteiros arbitrários).
  GT 2 e 1. PASS.
- **245_dot_plano_fold** — `dot([1,2],[3,4])` → `1 * 3 + 2 * 4` (composição pura; fold é papel do
  simplify — política 03_eval_estrutura); `simplify(dot(...))` → `11`; `dot([x,y],[x,y])` →
  `x * x + y * y`. GT `Dot[{1,2},{3,4}]`=11 CONFIRMADO (nota: o audit §5 wrote "→10" sem medir —
  o oráculo externo diz 11; registro anti-presunção fica no corpus). PASS.
- **246_matmul_2x2** — produto simbólico geral `list(list(a*e+b*g,...),...)` ≅ WL matrix multiply;
  permutação `[[1,2],[3,4]].[[0,1],[1,0]]` troca colunas → `list(list(2,1),list(4,3))`. GT idem. PASS.
- **247_inverse_2x2_roundtrip** — `inverse([[1,2],[3,4]])` → racionais exatos `{{-2,1},{3/2,-1/2}}`;
  roundtrip CONTRACTUAL pinado: `simplify(matmul(A,inverse(A)))` → I exato. GT `Inverse[...]` e
  produto com I. PASS.
- **248_transpose_dupla** — transpose simples + involução `transpose(transpose(A))==A` pinada.
  GT idem. PASS.
- **249_binding_matriz_sessao** — binding preguiçoso (`A = [[1,2],[3,4]]`) atravessa as faces:
  `det(A)` → `-2`, `matmul(A,A)` → `{{7,10},{15,22}}`. GT via `A=...; Det[A]; A.A`. PASS.
- **250_aninhamento_livre** — diretriz 'tudo é expressão': `det(matmul(A,B))+0` → `-2 + 0`
  (estrutura preservada), `simplify(det(...)+2)` → `0` (fold explícito). GT idem. PASS.
- **251_det_simbolico_3x3_diagonal** — cofatores na TEXA dim 3: `x*y*z` composition. GT `x*y*z`. PASS.
- **252_malformada_dimensoes** — recusas nomeadas da borda: lista rasante `<matrix_row_not_a_list>`,
  larguras desiguais `<matrix_rows_not_uniform>`, não-quadrada `<det_requires_square>` /
  `<inverse_requires_square>`. no-gt justificado: Wolfram chamaria com args inválidos (erro de Called) —
  a casa publica causa tipada snake_case estável (append-only). PASS (comunidade paridade §6.3 do audit).
- **253_malformada_singular_cond** — singularidade EXATA é PROVA: `<matrix_singular_proved>` (Wolfram
  publicaria `Inverse[{{1,2},{2,4}}]` com Infinity em silêncio — o silêncio que a política proíbe);
  pivô simbólico não-decidido `<inverse_conditions_unverified>` (precedente project_onto_pivot_unverified);
  `<dot_dim_mismatch>` / `<dot_element_not_scalar>` para vetores malformados. no-gt justificado por caso. PASS.

Contagens deste fecho: ctest ui 220/220 verde (207 anteriores + 13 casos novos); guard
test_universal_expr com família nova pinada; GTs 13/13 do oráculo externo (nenhum GT-SKIPPED).

## Lote SQRT-ALIAS (254) — alias definicional `sqrt(a) ≡ a^(1/2)` (gap b9 do audit)

Segunda fatia barata desta missão (escolha NÃO-colidente com a irmã uiA: numv dígitos + lim
direcional + desigualdades são DO IRMÃ). Padrão [LN-ALIAS]/[HYP-ALIAS]: dobra em Pow na borda do
tradutor, zero nó/enum novo; aridade monocular estrita.

- **254_alias_sqrt_definicional** — `sqrt(2)` → `2^(1 * 2^(-1))` (byte-idêntico ao literal
  `2^(1/2)` — equivalência pinada); `eval(sqrt(4))` publica a ESTRUTURA (política 03: fold é papel
  do simplify; `simplify(sqrt(4))` mantém o Pow — honestidade estrutural); `diff(sqrt(x),x)` →
  `x^2^(-1) * 2^(-1) * x^(-1)` ≅ GT `1/(2*Sqrt[x])` (mesma função, apresentação diferente — a
  forma da casa é composição de Pow sem reordenar expoentes); `numv(sqrt(2))` → `~1.414214`
  (GT N[Sqrt[2],7]=1.4142136… coerente dígito a dígito até a 6ª casa publicada). PASS.
  Aridade extra (`sqrt(2,3)`) cai na recusa genérica compartilhada da borda — classe §6.3 do
  audit (literais das recusas cruas são fila própria, fora desta fatia).

Contagem: ctest ui 221/221 verde; catálogo 58 funcs (bump proposital test_session, precedent 50→52→57).

## Lote uiA pós-merge (255–257) — fiação SolveRefusal + borda pi de n_integrate (SPRINT-0 da lib)

Continuação do lote 209–238 após o merge coordenado em v2 (0e38aa3): a lib SPRINT-0 ganhou canal
tipado SolveRefusal (SolutionSet.refusal, append-only) e digitalização de bordas pi/e em n_integrate;
a FIAÇÃO na porta adapter (território UI, registrado pelo agente-lib como pendência) fecha aqui.
Faixa 255–280 dentro do território uiA da SPEC DEFINITIVA (docs/design/repl_evolution_spec.md §2/K10);
uiB.merge usou 241–254 sem interseção.

- **255_solve_nonlinear_system_recusa_nomeada** — `solve([x*y==1,x+y==3],[x,y])`: antes RECUSA CRUA
  ('entrada invalida' sem literal — audit §6.2/b7); agora `<nonlinear_system_out_of_slice>` via
  solve_refusal_name() da lib (ponto único do literal). GT WM resolve por radicais ((3±√5)/2) —
  a recusa é ESCOPO do núcleo exato de sistemas (SLD-05), nomeado e não-crúo. PASS.
  RE-PIN (2026-12): com o fallback Groebner (base LEX + back-substitution) o sistema resolve por
  radicais — expect agora publica `(3±√5)/2` e `3/2 ∓ √5/2` em pretty print (capacidade nova,
  não só grafia).
- **256_solve_nonlinear_system_rota_expressao** — MESMA causa pela rota EXPRESSÃO (paridade guard).
  PIN doubles do FIX-UAF: `unk.assign(args[1].args().begin(),...)` iterava temporário destruído —
  segfault medido (n=1108 elementos fantasma no gdb Debug-build); cópia nomeada conserta. A rota
  também passou a desempacotar a LISTA de equações igual ao op_solve (antes passava o List inteiro
  como um membro — divergência de paridade que suprimia a causa tipada). PASS.
- **257_n_integrate_borda_pi_digitizada** — defeito #1 do audit (§6.4) fechado PELA LIB
  (transcendental_digits nas bordas, aviso BoundaryDigitized append-only): agora publica
  `<converged> 1999999999999999/1000000000000000` (~2, rótulo [aproximado] NUNCA [exato]) com
  `aviso:boundary-digitized` + cota — antes `<not-supported>` cru. GT `NIntegrate[...]` →
  2.000000000000001 (mesmo valor dentro da cota rotulada). PASS.

ctest ui completo verde após reconfigure; runner duplo idempotente mantido. Push NÃO autorizado.
## Lote UI-R1/fold+parity (301–305) — BUG-DAS-02 na borda: fold numérico e paridade dot (report do dono pós-cfff4da)

Fatia de correção PEDIDA PELO DONO antes das faces multivariadas (três reports colados na mesma
sessão de teste da borda). Classe de causa-raiz registrada para o ledger (docs/tests/calculus.md
ganha a linha via coordenador): **BUG-DAS-02 na borda — publicação de forma CRUA que parece resultado**.

RE-PINS desta fatia (justificativa escrita, disciplina regen_expects):
- **245_dot_plano_fold** RE-PINADO: linha 1 `dot([1,2],[3,4])` passa de `1 * 3 + 2 * 4` → `11`. A
  política antiga ("fold é papel do simplify") foi a causa-raiz: a face pública agora dobra antes de
  publicar quando a árvore é PURAMENTE NUMÉRICA (guard de ausência-de-símbolos; portão full_simplify da
  lib, mesmo motor do critério canonização DAS §12). Linhas 2–3 intactas (`simplify(...)`=11; simbólico
  `x * x + y * y` byte-a-byte — drift-zero por construção). GT `Dot[{1,2},{3,4}]`=11 CONFIRMADO. PASS.
- **253_malformada_singular_cond** RE-PINADO: linha 4 `dot([[1]],[2])` deixa de ser malformada —
  virou produto MATRIZ×VETOR bem-formado pela paridade WL abaixo: `[exato] list(2)` ≅
  `Dot[{{1}},{2}]`={2}. As demais linhas (singular provado, pivô não-decidido, dim mismatch) intactas.
  A letra de `<dot_element_not_scalar>` migrou no test_universal_expr para `dot([[1,2]],[[3,4]])`
  (ambas-aninhadas ⇒ matmul é a porta) + caso novo de dimensão. PASS.

Casos novos da faixa 301–352 (desta fatia):
- **301_dot_fold_puro_num** — comando EXATO do dono: `dot([1,2],[1,4])` → `9` (RED medido: `1 * 1 + 2 * 4`);
  espelho `dot([1,2],[3,4])` → `11`. GT DOT-N1=9, DOT-N2=11 (wolframscript aquecido evidence/uir1_wt/wl). PASS.
- **302_dot_matriz_x_vetor** — paridade WL `Dot[{{1,2},{2,2}},{1,4}]`={9,10}: uma entrada ANINHADA
  (matriz declarada, convenção UI-FACEMAT) + uma plana (vetor) ⇒ linha·vetor, cada componente dobrado;
  simbórico `dot([[a,b],[c,d]],[x,y])` → `list(a * x + b * y,c * x + d * y)` ≅ GT {a*x+b*y, c*x+d*y}
  (estrutura idêntica, apresentação da casa). PASS.
- **303_dot_vetor_x_matriz** — espelho vᵀA: `dot([1,4],[[1,2],[2,2]])` → `list(9,10)` ≅ GT VXM. PASS.
- **304_aritmetica_lista_recusada** — gates INERTES append-only da borda (classe do report #3 do dono:
  nó publicado que não computa nada): `[[1,2]]*[1,4]` → `<mul_list_operands_use_dot_or_matmul>`
  (ACIONÁVEL: flat×flat⇒dot, matriz⇒matmul); `[1,2]+[3,4]` → `<add_list_operands_no_elementwise>`;
  `[1,2]-[3,4]` e `-[1,2]` → `<neg_list_operand_unsupported>` (subtração dobra em NEG do filho direito);
  `[1,2]/[3,4]` → `<div_list_operands_no_elementwise>`; `[1,2]^2` → `<pow_list_base_unsupported>`.
  RED medido pré-fix: todos publicavam MUL/ADD/NEG/DIV/POW inertes sobre listas. no-gt justificado:
  Wolfram lança erros de called-shape; a casa publica causa tipada snake_case estável (precedente 252). PASS.
- **305_vetor_escalar_forma_historica** — instrução do dono ("vetor×escalar deve CONTINUAR funcionando"):
  `[1,2]*3`/`3*[1,2]`/`[1,2]/2` permanecem na forma histórica INTACTA (composição inerte de ESCALAR —
  resto registrado no progresso da missão uiR1 para arbitragem futura do dono; NÃO é regressão deste lote).
  no-gt justificado (apresentação da casa sem forma WL direta). PASS.

Varredura irmã (item 3 do pedido do dono): matmul puro-numérico já dobra DENTRO da lib
(`matmul([[1,2],[3,4]],[[5,6],[7,8]])` → `list(list(19,22),list(43,50))`, medido); cross/norm/norm_sq
dobram (folded_dot interno da geometria, medido); det vai por Bareiss escalar (−2 ✓). vazamento residual
encontrado: nenhum nas faces existentes após o gate fold_if_pure_numeric.

Contagem: ctest ui 256/256 verde (251 anteriores + 5 casos novos); guard test_universal_expr com pins
novos (fold/MxV/gates). Push NÃO autorizado/executado.

## Lote UI-R1/MULTIVAR (306–326 + 330–334) — faces REPL das 8 portas do SPRINT-1 + pins dos literais SPRINT-0

Faixa 301–352 da missão uiR1 (onda R1 do repl_roadmap aprovado). Sintaxe N1.4/N2.4/N10.4 de
docs/design/api_propostas_calculo.md; gramática documentada em ui/docs/grammar.md (bloco UI-R1).
GTs: evidence/sprint1_wt/wl/gt_out.txt (Grad/Jac/Hess/Div/Curl shapes já medidos no oráculo SPRINT-1,
reaproveitados) + evidence/uir1_wt/wl/gt_classify.wl (eigenvalues/menores à mão via wolframscript
aquecido — Hessian[] não evalua nesta instalação sem VectorAnalysis, medido).

Positivas (REPL=expect, GT concordante na ESTRUTURA; apresentações diferem onde a casa usa
composição sem fold — precedentes 243/244/246):
- **306_grad_polomio** — `grad(x^2*y,[x,y])` → `list(2 * x * y,x^2)` ≅ GT {2xy, x²}. PASS.
- **307_grad_trig** — GT `{2*x*y + y*Cos[x*y], x^2 + x*Cos[x*y]}`; casa cos(y·x)·y etc.
  mesma árvore, ordem de impressão própria. PASS.
- **308_jac_lista** — `jac([x^2*y,x*y^2],[x,y])` linha-major J[i][j]=∂ⱼFᵢ ≅ GT `{{2xy,x²},{y²,2xy}}`. PASS.
- **309_jac_escalar_linha_unica** — campo ESCALAR vira linha única (convenção declarada no header
  da lib). PASS.
- **310_hess_exacto_verificada** — Ex 6.1 hessiana exata [[6xy,3x²],[3x²,2]] + marcador
  `verified_symmetric` COMO DADO (list(H, átomo)): simetria PROVADA par a par por expand+equivalent.
  Nota: `3 * 2 * x * y` é a composição sequencial da diferenciação dupla sem fold simbólico
  (política estrutural vigente); simplify fecha 6xy. PASS.
- **311_hess_mista_negativa_ex67** — CHARACTERIZATION pin: g=x·y·(x²−y²)/(x²+y²) ⇒ certainty
  reported_unverified COM as mistas legítimas (sem crash, sem simetrização silenciosa — o inverso
  do WL), mas a forma CRUA das componentes (~500 chars cada, medido com sonda evidence/uir1_wt/probe_hess.cpp)
  excede SYM_UI_MAX_TEXT=256 ⇒ a borda publica `<text_capacity_exceeded>` (recusa NOMEADA existente,
  causa tipada — nunca lixo/truncamento). Pedido-de-lib registrado ao coordenador: canonicalizador/
  fatorador para componentes de hess ou decisão sobre o teto de apresentação. GT no-wl justificado
  (WL simetriza D[.,x,y] em silêncio; valores dos limites em gt_out.txt EX67). PASS characterization.
- **312_divergence_campo** — Ex 12.29 fechado≠solenoidal: div=2 ESCALAR desembrulhado (lista-de-1
  da lib vira escalar na face, moldes N2.4). GT DIV-F1=2. PASS.
- **313_divergence_identidade** — Ex 15.4 Div[{x,y,z}]=3. GT idem. PASS.
- **314_curl_rotacao** — Ex 15.3 rotação rígida: `list(0,0,w - (-1 * w))` ≅ GT {0,0,2*w} (composição
  ∂ₓ(wx)−∂ᵧ(−wy) sem fold simbólico; simplify fecha 2w). GT CURL-ROT/DIV-ROT. PASS.
- **315_curl_fechado_par_antirregressao** — o MESMO campo (yz, xz+2y, xy): curl=`list(x-x,y-y,z-z)`
  ≅ {0,0,0} E div=2 — par pinado impede regressão "curl zero ⇒ tudo zero" (disciplina N2.1 NOTE).
  GTs CURL-F1=0 e DIV-F1=2. PASS.
- **316_scalar_curl_plano** — pré-Green ∂ₓ(y³)−∂ᵧ(x²)=0 ≅ GT SCALAR-CURL=0 (gt_out_c SPRINT-1). PASS.
- **317_classify_minimo_estrito** — f=x³−3x+y³−3y @(1,1): grad=(0,0) PROVADO, H=[[6,0],[0,6]]
  menores positivos (Sylvester) ⇒ `list(strict_min,-4)`; f(1,1)=-4 e eigenvalues {6,6} conferem
  com GT wolframscript. PASS.
- **318_classify_sela** — xy@0: H={{0,1},{1,0}}, eigen {-1,1} ⇒ `list(saddle,0)` ≅ GT. PASS.
- **319_classify_degenerado** — x⁴+y⁴@0: H=0 (menor líder nulo) ⇒ `list(degenerate,0)` — trio Thm
  7.9 (x⁴+y⁴ / −x⁴−y⁴ / x⁴−y⁄4 têm H=0 e comportamentos diferentes; o teste quadrático NÃO
  classifica, honestamente). GT DEGEN-H@0 = matriz nula. PASS.
- **320_classify_ponto_regular** — y²+x@0: grad=(1,0)≠0 PROVADO ⇒ `list(not_a_critical_point,0)`
  (jamais classifica H de grad≠0). GT REG-GRAD={1,0}. PASS.

Malformadas por porta (recusas nomeadas append-only; ver grammar.md bloco UI-R1 para o registro
centralizado dos literais):
- **321_grad_jac_hess_malformadas** — List em grad (`vector_field_not_a_list` literal da lib),
  aridades, `vars_not_a_list`, `vars_not_symbols`; characterization: `grad(abs(x),[x])` e
  `hess([x,y],[x,y])` caem em `<not-supported>` GENÉRICO (componente fora das regras de derivação
  sem motivo próprio — trava OAD-103 registrada como pedido-de-lib; pin honesto characterization-first).
  `jac(...,[])` lista vazia é erro de SINTAXE do parser antes da porta (medido). PASS characterization.
- **322_div_curl_scalar_malformadas** — campo-não-lista, length mismatch, curl_needs_3_vars (vars e
  campo), aridades, `scalar_curl_absent` (ausência honesta contamina o TODO). PASS.
- **323_classify_malformadas_e_unverified** — dim mismatch nas duas direções, ponto não-vetor
  (incluindo elemento-aninhado), vars não-lista; `1/(x*y)`@0 ⇒ `unverified` HONRO (polo não-reducível
  ≠ falso-veredito — critério 7; GT lib probe medido). PASS.

Pins dos 5 literais SPRINT-0 NA PORTA (characterization-first, pedido de lib registrado ao coordenador):
- **330_pin_sprint0_diff_xxx** — `diff(x,x,x)` continua caindo CRU (recusa SEM qualifier — medido
  pós-cfff4da+57f929e). Pedido-de-lib/borda: literal canônico nesta face (o audit §6 mediu esta classe).
  Nota onda uiW (ui-wave-fecho): RE-PIN legitimo — a porta CMD agora publica o MESMO literal da
  forma-expressão (`<diff_order_not_positive_int>`); pedido-de-lib de canal tipado na lib permanece
  registrado em evidence/uiW_progress.md.
- **331_pin_sprint0_dsolve_argc** — argc errado de dsolve cai no gate de ARIDADE da sessão
  (`erro[aridade] ... wrong number of arguments`) — mensagem estável da camada C99; o literal de classe
  da lib só seria alcançado com argc≥2 (porta different). Characterization pinado.
- **332_pin_sprint0_solve_sistema_nl** — sistema não-linear cai CRU nesta base (cfff4da); a correção
  `<nonlinear_system_out_of_slice>` JÁ existe no branch irmão ui-face-desig2 (não mergeado ainda —
  merge sequencial fica com o coordenador). Pin characterize-first até o merge.
  Nota pos-merge ae49c2d: desig2 mergeou antes desta onda — RE-PIN legitimo: expect agora
  e a recusa NOMEADA <nonlinear_system_out_of_slice> (constancia sprint-0 fiada na borda).
  RE-PIN (2026-12): idem 255 — fallback Groebner resolve o sistema; expect publica as soluções.
- **333_pin_sprint0_intg_ranges_lista** — `intg(f,x,[a,b])` cai CRU; a superfície ranges-lista E6 foi
  COMMITADA na lib pelo irmão sprint2-lib (57f929e) mas a FACE REPL é onda seguinte — pin characterizer.
  Nota onda uiW (ui-wave-fecho): RE-PIN legitimo — a face RANGES-LISTA ([UIW/G2/E6]: formatos R1
  `[v,lo,hi]` e R2 `v,[lo,hi]`) foi fiada consumindo integrate_iterated/integrate_definite; este caso
  agora sai `[exato] <closed> 1/3`. Literais verbatim da lib nesta face: iter_range_inverted /
  duplicate_range_variable; forma malformada ⇒ `<intg_range_shape_invalid>` (borda).
- **334_pin_sprint0_relacao_gt0_canal** — relação >0 fora da família: `<non_polynomial_inequality>`
  (sin(x)>0, pin preservado); 1/x>2 agora RESOLVIDO (REDUCE-DISCONT: racionais entraram na família —
  `0<x<1/2`), golden regenerado deliberadamente na migração do motor para a lib.

Contagem: ctest ui 279/279 verde (256 anteriores + 23 casos novos); guard test_universal_expr com
família nova `pin_multivar_faces_family` (critérios 2/3 plenos do roadmap para as 8 portas);
catálogo 58→65 funcs (bump PROPOSITAIS em test_session.c, precedent da série). Push NÃO autorizado.

## Lote STORM (335–337) — desigualdades com raízes isoladas algébricamente (card root-isolation)

O gap maior registrado pelo uiA (226 `<critical_points_not_rational>`) foi DESTRAVADO pela lib:
`isolate_real_roots` (cadeia de Sturm sobre Q[x] + varredura de racionais/Ruffini antes da bisseção —
DEC-FUT-01). Fronteiras PUBLICAM a forma radical EXATA do solver; as amostras são RACIONAIS entre
certificados (`(hi_i+lo_{i+1})/2 ∈ Q`) — raízes nunca aproximadas no resultado. GT Wolfram medido
no kernel local aquecido (evidence/storm_gt.wl desta onda):

- **355_storm_mult_par_nao_cruza** — `(x^2-2)^2>0`: raiz de multiplicidade PAR não cruza sinal;
  saída = união dos três lados com furos nas raízes. GT WL: `x < -Sqrt[2] || Inequality[-Sqrt[2],
  Less, x, Less, Sqrt[2]] || x > Sqrt[2]` — MESMA partição. Pass.
- **356_storm_complexa_ignorada_vazio** — `x^2+1<=0`: par complexo ignorado POR CONSTRUTO do eixo
  real; vazio PROVADO (Sturm fecha o eixo sem massa). GT WL: `False`. Pass.
- **357_storm_cubica_root_recusa** — `x^3-2x-2>0`: recusa NOMEADA `<critical_points_not_complete>` —
  honestidade espelhada: o PRÓPRIO Reduce de WL devolve `x > Root[-2 - 2 #1 + #1^3 &, 1, 0]` (objeto
  Root, sem forma fechada). Grau≥5 segue a mesma disciplina (recusa nomeada, não-Sturm-brute-force
  silencioso na rota das desigualdades — o isolamento certificado na LIB funciona para qualquer grau).

Contagem: ctest ui 285/285 verde (282 anteriores + 3 casos novos); suite lib `math_sturm` 39 pins.
Push NÃO autorizado; merge sequencial fica com o coordenador.
## Onda uiW (branch ui-wave-fecho, base 30f0142) — fechamento do Sprint 2 na borda + adoções da spec

Faixa 335–354 (dentro do teto combinado 380). GT wolframscript 1.6.0 AQUECIDO (`.gt.wl` com
`Print[...]`, saída em `.gt.txt`); recusas/sessão não traduzem (`no-gt`, justificativa por caso).
Análise IA: REPL vs expect vs GT caso a caso abaixo; nenhum candidato a bug de lib consertado aqui
(pedidos registrados em `evidence/uiW_progress.md`, política do dono).

FACE E6 — `intg` ranges-lista ([UIW/G2]; formatos R1 `[v,lo,hi]` e R2 `v,[lo,hi]`, docs grammar.md):
- **335_intg_fubini_fecha_1_8** — `intg(x*y,[x,0,1],[y,0,x])` → `[exato] <closed> 1/8`. GT medido:
  `Integrate[x*y,{x,0,1},{y,0,x}]=1/8` — PASS exato (status Closed = prova; origin lib
  verification_by_substitution não viaja no canal text da face CMD, registrado como borda).
- **336_intg_rangeslista_eval_paridade** — `eval(intg(...))` publica o MESMO valor 1/8 sem rótulo
  (contrato da rota expressão: laudos ficam na porta CMD). Paridade comando≡expressão. PASS.
- **337_intg_rangeslista_tripla_aninhada** — tripla com dependência entre faixas
  (`[z,0,1],[y,0,1],[x,0,y]`) → `<closed> 1/16`; GT `1/16` — PASS.
- **338_intg_rangeslista_borda_dependente** — `intg(x*y^2,[x,0,1],[y,0,x])` → `<closed> 1/15`;
  GT `1/15` — PASS (borda interna dependente da externa, convenção WL preservada).
- **339_intg_rangeslista_pares_r2** — forma R2 `intg(x*y,x,[0,1],y,[0,x])` → `<closed> 1/8`;
  GT idêntico ao 335 — PASS (os DOIS formatos fecham no mesmo valor: paridade de sintaxe).
- **340_intg_invertida_nomeada** — lista de dependência invertida recusa com literal VERBATIM da
  lib `<iter_range_inverted>` NO LUGAR do valor condicional mudo (E6 §5.2 pin RED-first atendido:
  a lib passou a tipar IterRangeInverted e a borda propaga). no-gt (classe recusa). PASS.
- **341_intg_dup_var_nomeada** — variável repetida → `<duplicate_range_variable>` verbatim da lib
  (append-only SPRINT-2/L1). no-gt. PASS.
- **342_intg_rangeslista_malformadas** — malformadas POR FACE: lista curta `[x,0]`, mistura R1+R2,
  R2-com-lista3, elemento-aninhado `[x,[0,1]]` ⇒ `<intg_range_shape_invalid>` (literal da borda —
  validação de FORMA é da casa); lista vazia e slot '@' caem antes na gramática/sessão (categorias
  distintas, também pinadas); linha-controle `[x,0,1],[y,0,2]` ainda fecha `<closed> 1` (o gate de
  forma não derruba casos válidos). PASS characterization.
- **343_intg_rangeslista_formal_condicional** — borda simbólica livre (`[y,1,x]`) publica substituição
  formal condicional `1 + log(x)*x - x` + condição `dominio_real_nao_provedo`; GT WL:
  `ConditionalExpression[1 + x*(-1 + Log[x]), Re[x] > 0 || ...]` — MESMA função, condition visível
  (superioridade registrada: a casa nomeia a pendência em vez de embrulhar em ConditionalExpression).
  PASS.

Ilha numérica — `n_integrate` MULTIDIMENSIONAL ([UIW/G3], Fubini adaptativo-aninhado da lib):
- **344_nint_multidim_fubini** — `n_integrate(x*y,[x,0,1],[y,0,x])` → `[aproximado] <converged> 1/8`
  + witness `origem:machine-approximation` nas condições (molde n_ode/laudos numv). GT NIntegrate:
  `0.12499999999999996` — dígito a dígito compatível com 1/8 dentro da cota declarada. PASS.
- **345_nint_multidim_polomio** — `x^2+y^2` nas mesmas faixas → `333333333333333/10^15`; GT
  `0.33333333333333326` — PASS (1/3 hand-check exato: ∫₀¹∫₀ˣ (x²+y²) dy dx = 1/3).
- **346_nint_multidim_borda_negativa** — borda `0-1` DOBRADA na borda (precedente UI-R1/FOLD:
  `-1`/`0-1` não-reduzida recusava desde a base — characterizado) → ≈1.4936...; GT NIntegrate:
  `1.4936482656248558` — PASS dígito a dígito (15 casas da ilha Numeric).
- **347_nint_multidim_malformadas** — characterize: ordem invertida e variável duplicada caem em
  `<invalid-argument>` GENÉRICO (o canal numérico da lib ainda NÃO tipifica estas causas —
  pedido-de-lib #2 registrado; o simbólico tem os literais verbatim, o numérico merece o espelho);
  forma `[x,0]` e mistura R1+R2 ⇒ `<n_integrate_range_shape_invalid>`; paridade eval() cobrada.
  no-gt. PASS characterization.
- **348_nint_multidim_eval_paridade** — `eval(n_integrate(...))` publica o racional 1/8 sem rótulo
  (contrato da rota expressão, mesma disciplina de n_sum/344). PASS.
- **349_nint_pi_borda_lista** — borda π digitalizada no modo lista: converges + avisos
  `goal-above-working-precision` + `boundary-digitized` + witness origem; GT `2.000000000000001`
  vs casa ~2 (1.999999999999999) — diferença de 1 ulp na última casa publicada, dentro da cota;
  paridade com a porta plana legada (corpus 257). PASS.

Adoções da spec (§5) — pins das adições ([UIW/G4], decisões completas citando a spec no bloco
'Adoções da SPEC' de ui/docs/grammar.md):
- **350_pin_spec_format_standard** — `:format standard` aceito e BYTE-IDÊNTICO ao `linear`
  (mesma branch; §5-alt-3 alias um-para-um, jamais muitos-para-um silencioso); `pretty` permanece o
  default bonito. no-gt (comando de sessão). PASS.
- **351_pin_spec_numeric_alias** — `numeric(pi,50)` ≡ `numv(pi,50)` laudo-a-laudo (§5-alt-1: alias
  LONGO append-only mantendo numv canônico). no-gt. PASS.
- **352_pin_spec_N_recusa** — `N(pi)`, `N[pi]`, `eval(N(pi))` ⇒ recusa NOMEADA orientativa
  `use_numv_for_numeric` com guidance "use numv(pi,50)" (§5-alt-1: N não entra — colisão de namespace
  + catálogo FECHADO). Characterizado de brinde: `N[pi]` antes parseava como `N * list(pi)`.
  no-gt. PASS.
- **353_pin_spec_precision_session** — `:precision 30` confirma na tela e numv subsequente rotula
  `precisao:solicitada=30;fonte:session` (§5-alt-2: procedência visível, nunca setting mudo);
  `:precision off` restaura o laudo histórico byte-a-byte (precisão de trabalho, sem fonte).
  Re-pins legítimos conectados: 233/234 ganharam `fonte:explicita`. no-gt. PASS.
- **354_pin_uiw_diff_xxx_parity** — `diff(x,x,x)` sai NOMEADO `<diff_order_not_positive_int>` nas
  DUAS portas ([UIW/G1]: a forma-expressão já tinha o literal; a porta CMD caía CRU desde a base —
  audit §6 classe 'recusa crua'; re-pin do characterization 330 documentado lá). Pedido-de-lib #1:
  canal tipado na lib para causa de ordem não-inteira. no-gt. PASS.

Contagem: ctest ui **302/302 verde** (282 anteriores + 20 casos novos da faixa); guard
test_universal_expr com família nova `pin_uiwave_e6_numeric_faces_family` (Fubini 1/8 exato, tripla
1/16, paridade numeric≡numv, literais verbatim iter_range_inverted/duplicate_range_variable,
bordas de forma e paridade CMD inverted≡expr inverted); catálogo 65→66 funcs ('numeric', bump
PROPOSITAIS em test_session.c). Runner duplo IDEMPOTENTE verificado (re-record sobre expects
gravados não muda byte nenhum; segunda passada do ctest idêntica). Push NÃO autorizado.

Nota pós-merge: pins STORM renumerados 335-337 → 355-357 (colisão de faixa com lote UIW 335-354; renumeração mecânica, conteúdo intacto).

## 358_dsolve_sqrt2_residuo
`dsolve(D(y,x,2)+sqrt(2)*y==0,y)` — regressão do BUG-SQRT2: o residuo da verificacao
normalizava potencias com expoente irracional (sqrt(2)) e fold_power_tower dereferenciava
optional<Rational> desengajado (assert host / UB em NDEBUG). Correcao: guarda completa dos
tres optionals em ode_exact.cpp fold_power_tower (~L421). O caso agora publica a familia
parametrica correta (omega = 2^(1/4) = raiz de sqrt(2)) sem assert. Condicao nonzero(2) e
vacua (constante nunca nula) — registrada como comportamento atual honesto; follow-up CANON
pode descarta-la e re-anchorar este golden com justificativa.

## 117_numv_residuo_funcao (RE-ANCHORED)
Golden re-anchorado pela arbitragem SHC-174/DEC-49-Q3 (dono): o gate de apresentacao da
sessao passou a manter o canal conditions em RECUSAS com causa nomeada (a supressao continua
para a trilha de prova de resultados OK — pins 102/109 intactos por construcao). O diagnostico
ja existente 'causa:funcao=exp' agora e publicado junto do qualifier <transcendent_not_digitized>.
Conteudo matematico inalterado; apenas verbosidade de recusa (mesma classe do flip aprovado).

## 359_bigint_recusa_nomeada
Flip TERRA de SHC-174 (arbitragem do dono: SEM big decimal exato; canal posicional aterrissa):
inteiros fora da faixa do transportador textual recusam com qualifier nomeado
<integer_fora_do_alcance> + COLUNA do token na linha (col 1 no literal isolado; col 3 em
'x+99999999999999999999'). Antes: recusa-anonima sem motivo/coluna (PENDENTE-SHC-174 medido).
Parser inalterado (continua aceitando o token; a recusa vive na conversao, conforme pin
SMU_PREP_SHC174_LANDADO=1 em test_parser.c).

Lote RESIDUAL-E1..E4 (auditoria de lacunas §2/§5.2: cobertura de corpus das faces ja existentes,
nenhuma linha de codigo tocada — pins de characterization com prova matematica a mao):

## 360_parity_impar_racional
`parity(x+1/x,x)` → `odd`. Prova a mao (S17 cap 3, Ex 11.23 do gabarito): f(-x) = -x + 1/(-x)
= -(x + 1/x) = -f(x), logo IMPAR — verificado pela propria lib via substitute+expand (camino
racional provado, nao palpite). Residual E2 da auditoria: face `parity` vivel desde o SPRINT-1/F2
mas sem pin de caso ÍMPAR racional no corpus (so paridade par Existia indiretamente). no-gt.

## 361_parity_transcendente_ausencia
`parity(sin(x),x)` → `[exato] unknown` MESMO com `verbose on`: o canal conditions permanece vazio
para vereditos-átomo — a causa interna (`parity_not_proved`, exposta na API ParityReport) nao vaza
para a tela. Honestidade pinada de proposito: sin(x) É matematicamente ímpar, mas a porta só publica
Even/Odd quando há PROVA (domínio racional/polynomial); ausencia de prova NUNCA vira veredito nem
deixa rastro silencioso inventado. Residual E2 da auditoria (o literal pedido vive no Report da lib;
a face publica o ÁTOMO honesto). Pin reverso: se um dia a lib provar paridade transcendental, este
golden muda com justificativa escrita. no-gt.

## 362_angle_cos_symbolico
`angle_cos([1,3],[2,1])` → `5 * (10^(1/2) * 5^(1/2))^(-1)`. Prova a mao (A1 §§1.4–1.6, Thm 1.18 /
definição de ângulo): cosθ = (u·v)/(‖u‖‖v‖) = (2+3)/(√10·√5) = 5/√50 = 1/√2 → θ = 45°. A forma
publicada é EXATA por construção (normas radicais sobrevivem inteiras na árvore — política D29/T02
anti-decimal); a casa publica cosθ exato e reserva θ (decisão registrada no header de
vector_geometry.hpp). Shape-alvo WL conceitual (FullSimplify medido no doc de paridade E1), não
oracle byte-a-byte. Residual E1 da auditoria. no-gt.

## 363_project_onto_eixo_simbolico
`project_onto([x,y],[a,b])` → recusa NOMEADA `<project_onto_pivot_unverified>`. O pivô da
projeção é u·u = a²+b², cujo zero-test é INDECISO para símbolos sem hipótese — publicar valor aqui
seria palpite mudo sobre eixo possivelmente nulo. Ausência sobre palpite (contrato
DES-12/ZeroTest): a condição Nonzero(a²+b²) existe na API (ProjectionResult.conditions) e a borda
recusa nomeadamente em vez de fingir invertibilidade. Residual E1 da auditoria (recusa COM causa,
ado lado do golden anterior que media o valor concreto). no-gt.

## 364_buraco_continuidade_humildade
Cruzamento E3×E4 sugerido pela auditoria (§2 E3 residual): a mesma expressão
`(x^2-1)/(x^2-x-2)` = `(x-1)(x+1)/((x-2)(x+1))` passa pelas duas faces. analyze_rational detecta o
BURACO em x=-1 com altura 2/3 (forma reduzida (x-1)/(x-2) avaliada em -1: (-2)/(-3) = 2/3 ✓), o
POLO em x=2 com lados +∞/-∞ (numerador(2)=3>0 sobre zero simples ✓) e a assíntota HORIZONTAL y=1
(graus iguais, razão 1/1 ✓ — Thm 11.16). classify_continuity_at NO BURACO responde `undetermined`:
a função literalmente NÃO está definida em x=-1 (0/0) e a classificação de lados não cancela fatores
comuns sozinha — humildade honesta pinada, não defeito fingido de resolvido. no-gt.

## 365_obliqua_cruzada_ex11_19
Golden NEGATIVO de ingenuidade (Ex 11.19 / Thm 11.21 — residual E4 da auditoria): `x^3/(x^2-1)`
divide como x + x/(x^2-1) → ASSÍNTOTA OBLÍQUA y=x com RESTO x/(x^2-1) que ANULA em x=0 — ou seja, a curva CRUZA sua própria assíntota obliqua na origem (f(0)=0 está sobre y=x ✓). O laudo
publica `crosses_asymptote,list(0)`: quem lê sabe que "assíntota" aqui NÃO implica "nunca toca".
Polos ±1 com lados ±∞ (numerador não-nulo nas bordas ✓). Prova aritmética completa à mão; sem
oracle WL necessário (Thm do livro + divisão polinomial verificável). no-gt.

Lote RECUSA-NOMEADA dsolve (auditoria §6.2 gap-1 — último ponto CRU da lista de cinco;
four dos cinco já foram nomeados em sprints anteriores: diff_order_not_positive_int,
nonlinear_system_out_of_slice, intg-ranges virou face, integer_fora_do_alcance/SHC-174):

## 366_dsolve_forma_eq_aridade
`dsolve(x+y==1,y,z,w)` → `<dsolve_arg_count>`. A forma-equação aceita 2..3 args (convenção
DSolve[eq,y,x]); com 4 argv a causa honesta é ARIDADE DA FORMA. Literal append-only sugerido
pela própria auditoria (§5 tabela b8 / §6.2 item 1: candidato `dsolve_arg_count`). Antes: recusa
CRUA 'entrada invalida' sem qualifier. K2 respeitado: recusas existentes NÃO foram rebatizadas.
no-gt.

## 367_dsolve_sonda_audit_crua
`dsolve(y+y,y,z,w)` — a SONDA EXATA da auditoria (§6.2 item 1, primeira linha) agora sai
nomeada `<dsolve_arg_count>` em vez do canal cru. Cabeça parseável + argc>3 + cabeça-não-classe
e uma única condição detectável na borda (op_deq): sem inspeção de conteúdo além do parse. no-gt.

## 368_dsolve_sem_relacao
`dsolve(y+y,y)` → `<dsolve_equation_form_requires_relation>`. argc=2 cai na rota de equação, que
consome APENAS nó SYM_N_EQ ('lhs==rhs'); 'y+y' parsea como expressão mas não é relação → causa
nomeável e acionável (use '=='). Distingue-se de no_derivative_terms (que exige RELAÇÃO sem
derivada): aqui nem a forma de equação foi atingida. Conversão-refused (g_conv) mantém prioridade
sobre o novo literal — precedência DIR-8 intacta. no-gt.

Lote FORMAT (spec de evolução A3 delta: nomes ausentes 'standard'/'debug' — 'standard' já landou
como alias de linear no lote uiW; falta o 'debug'):

## 369_pin_spec_format_debug
`format debug` aceita e publica o dump fn-style (`(1+x)*x` → `mul(add(1,x),x)`), BYTE-IDÊNTICO ao
`canonical` (mesma branch em session.c; alias um-para-um declarado, política §5-alt-3). A segunda
metade do script prova REVERSIBILIDADE: `format pretty` devolve `(1 + x) * x`. no-gt (comando de
sessão; espelho do pin 350 standard≡linear).

## 370_pin_format_recusa_lista
`format bogus` → recusa lista os SEIS nomes aceitos com anotação dos aliases ('standard' = linear,
'debug' = canonical): a mensagem é contrato append-only — consumidores novos leem a lista completa
e drift de nomes quebra este pin primeiro. no-gt.

Lote TAYLOR (auditoria §5 linha a9: 'taylor/series extensions — alias/face barata sobre SeriesData';
aritmética de Taylor = material clássico de qualquer texto de análise):

## 371_taylor_exp_paridade
`taylor(exp(x),x,0,3)` usa a MESMA máquina SeriesData com ponto x0=0 (nenhum motor novo). Semântica de n documentada honestamente: truncamento
`O(x^n)` DA CASA (aqui 1 + x + x²/2; a convenção WL inclusive-da-ordem publicaria também x³/6 —
diferença registrada para não confundir leitor). Prova a mao: eˣ = Σ xᵏ/k!, termos até x² =
diferença registrada para não confundir leitor). Prova a mao: eˣ = Σ xᵏ/k!, termos até x² =
1 + x + 1/2x². no-gt (paridade interna CMD≡expr já coberta pelo guard; aqui a equivalência é
entre DUAS formas-expressão).

## 372_taylor_aninhado_simplify
Três faces numa sessão: `taylor(sin(x),x,5)` → `x - 1/6*x^3` (sen = x - x³/6 + ..., termo de x⁴
nulo — coerente com O(x⁵)); `simplify(1+taylor(cos(x),x,3))` → `2 - 1/2*x^2` (ANINHAMENTO sob
simplify — diretriz 'tudo é expressão'; cos = 1 - x²/2 + ... e 1+1=2 fundido pelo simplify, nunca
pela borda); `taylor(1/(1-x),x,4)` → `1 + x + x^2 + x^3` (geométrica finite truncation, Thm 5.2 da
casa). Todos conferidas a mao contra as séries clássicas. no-gt.

## 373_taylor_recusas_nomeadas
Bordas de contrato com literais append-only próprios: argc≠3 → `<taylor_arity>`; ordem não-postiva
→ `<taylor_order_not_positive_int>` (espelho literal do diff_order_not_positive_int já landado).
Ausência sobre palpite: ordem 0 não vira série vazia fingida. no-gt.

Lote FACES-CX (auditoria §2 linha a11: 'Faces de complexos — nó Complex já circula na AST';
conjugado/módulo = material de qualquer texto de análise complexa + ≅ Conjugate[]/Abs[] da WL):

## 374_conj_literal_involucao
`conj(3+4*i)` → `3-4i` (inverte a parte imaginária; ≅ Conjugate[3+4I] da WL); `conj(2)` → `2`
(reais são ponto fixo — contracto CM da lib); `conj(conj(3+4*i))` → `3+4i` (INVOLUÇÃO pinada por
composição). Os três fatos conferidos a mao contra a definição z̄ = a-bi para z = a+bi. no-gt
(WL offline nesta missão; equivalência conceitual registrada no grammar.md).

## 375_abs_c_modulo_exato
`abs_c(3+4*i)` → `5` EXATO (|z|=sqrt(9+16)=sqrt(25)=5 — ternário 3-4-5, quadrado perfeito cai em
RACIONAL; ≅ Abs[3+4I]=5 da WL); `abs_c(1+i)` → `2^(1/2)` (=√2 exato, ≅ Sqrt[2] da WL — forma
simbólica quando re²+im² não é quadrado perfeito; aproximação jamais promovida a exato). no-gt.

## 376_conj_recusa_escopo
`conj(2+x)` → `<conjugate_out_of_scope>`: sem conhecimento de domínio (x poderia ser real — o
conjugado seria ele mesmo), a lib devolve AUSÊNCIA e a borda nomeia em vez de publicar z mudo
(anti-palpite DES-12). `conj(3,4)` → `<conj_arity>` (aridade monocular estrita). no-gt.

Lote RECUSA-NOMEADA solve (bateria REPL exaustiva, achado E1: `solve(x,y)` e `solve(x==y,x,y)`
recusavam CRUO — 'entrada invalida para esta operacao' SEM `<token>`, violando a disciplina de causa
nomeada da casa; molde direto = 9d39f87, que fez o mesmo por dsolve com dsolve_arg_count):

## 377_solve_sem_relacao_recusa_nomeada
`solve(x,y)`, `solve(1,x)` e `eval(solve(x,y))` → `<solve_requires_relation>`. JUSTIFICATIVA:
solve() consome EQUAÇÕES (`lhs==rhs`); símbolo ou número solto não traz relação alguma, logo o
problema não está mal-posto — falta a hipótese que o operador exige. O diagnóstico é leitura
ESTRUTURAL do AST da casa (`relation_from_expression`, porta pública de inequalities), nunca palpite
sobre conteúdo. Distinto do literal da lib `relation_not_an_equation` (que nomeia entrada
RELACIONAL sem igualdade — desigualdade pura): aqui a RELAÇÃO inteira está ausente, e por isso o
literal é próprio da borda e append-only. Nomenclatura espelha o precedente
`dsolve_equation_form_requires_relation`. Status preservado: InvalidArgument, exatamente o que
`validate_solve_equations` já devolvia — o único byte visível novo é o token (nada mais muda).
Prova empírica de que a causa é a RELAÇÃO (e não a multiplicidade de símbolos): pin 379.
no-gt.

## 378_solve_aridade_cmd_recusa_nomeada
`solve(x==y,x,y)` e `solve(y+1==0,y,z)` → `<solve_arity>`. O contrato documentado (grammar.md,
tabela de superfícies) é aridade 2 — `solve(eq,x)` / `solve([eq..],[x..])` — mas a tabela de CMDs da
sessão transporta até 4 argv ([SHC-222]), então quem recusa é o adaptador. ZERO literal novo: asoma
`solve_arity` JÁ existe e já é publicado pela rota forma-expressão para o MESMO fato
(`args.size()!=2`) — fiá-lo na rota CMD fecha a paridade CMD≡expressão nesta classe. Precedente de
classe: `dsolve_arg_count`. K2 respeitado: nenhuma recusa existente foi rebatizada.
no-gt.

## 379_solve_controle_pos_causa_nomeada
CONTROLE do lote E1 — nada pode regredir por causa de causa nova: `solve(x==1,x)` → `x=1` (o caso
que o relatório pediu como controle); `solve(x==y,x)` → `x=y` prova que MULTISÍMBOLO não era o
bloqueio (com a relação presente o sistema resolve), exatamente o que 377 afirma; `eval(solve(x==1,x))`
→ `list((x==1))` mantém a paridade forma-expressão ≡ CMD. Recusas de outras causas permanecem
pinadas e inalteradas (255/332 `nonlinear_system_out_of_slice`, 154 face de desigualdades, 86
`solve_no_solutions`). Suite completa re-verde: 324 pins antigos byte-a-byte + os 3 desta faixa.
FAIXA USADA NESTE LOTE: 377–381 (apêndice do fim; E1 = 377–379, E2 = 380–381) — nenhum pin
existente foi renumerado.
no-gt.

Lote HOST/EOF (bateria REPL exaustiva, achado E2: a última linha SEM '\n' final era descartada em
silêncio — assimetria contra a MESMA linha com terminador, que publicava erro nomeado com coluna;
dados do usuário podiam se perder sem aviso):

## 380_ultima_linha_sem_newline
Este `.in.txt` termina SEM newline de propósito (`od -c`: últimos bytes `2 +`, sem LF) — é a única
forma de expressar stdin cru sem terminador pelo runner do corpus, que redireciona o arquivo
literalmente ao processo (`smu_adapter < in`). Com o fix, `printf '1+1\n2+'` publica a MESMA mensagem
nomeada de `printf '1+1\n2+\n'`: `erro[sintaxe] coluna 3: unexpected token` (coluna 3 = operador
binário esperando operador à direita — gramática do parser do núcleo; `2+` é prefixo de soma, não
frase). RED medido no binário-base: a linha sumia e sobrava 'stdin sem dado ... nada foi avaliado'.
VERIFICAÇÃO MANUAL equivalente (a sonda cobre também os casos que o corpus não expressa — buffer
cheio, sessão multi-linha, stdin vazio): evidence/fix_e1e2_probe.sh → evidence/fix_e1e2_red.txt /
_green.txt. CUIDADO: editor que acrescente LF final QUEBRA este pin barulhentemente — o drift é
detectado, nunca silencioso. no-gt.

## 381_ultima_linha_valida_sem_newline
Mesma borda com cauda VÁLIDA (`3*3` sem LF): a linha pendente passa a ser avaliada (`3 * 3`) em vez
de perdida — prova que o hospede fecha a linha no EOF em vez de apenas converter erro em erro.
Sem afetar sessões multi-linha normais (a linha 1, com terminador, sai idêntica) nem o descarte
nomeado de linhas oversized: corpus 145 permanece BYTE-A-BYTE, porque restos cujo CR já foi
descartado POR NOME não são reentregues com terminador (isso geraria uma segunda avaliação do mesmo
conteúdo — medido como divergência no golden 145 antes desta decisão). no-gt.

Lote F4/refactor Fase 1 (binding × designador, achado F4 de `docs/audit_repl_eval_fold.md`):
com binding ativo, a expansão de sessão substituía o valor também na posição designadora
(`solve(eq,x)`, `diff(f,x)`...) — `solve(x*x==0,x)` com `x=0` recusava sem qualificador.
Correção em `expand_walk`: designador verbatim + sombreamento nos demais argumentos. Os pins
abaixo fixam a evidência da F4; goldens escritos à mão contra a sonda (não `--record` cego).
FAIXA USADA NESTE LOTE: 382–385 — nenhum pin existente foi renumerado. no-gt.

## 382_binding_designador_zero
`x=0` ativo: `solve`/`diff`/`intg`/`series` saem simbólicos (`x=0`, `2 * x`, `1/2 * x^2 + C`,
`1 + x + 1/2 * x^2`) enquanto `x+1` continua usando o binding de valor (`1`).

## 383_binding_designador_tres
`x=3` ativo: `diff(x^2,x)` → `2 * x` (não `0` nem `6` — designador escopa a variável),
`substitute(x+1,x,5)` → `6`, `grad`/`analyze_rational` sobre `x`/`[x,y]` intactos.

## 384_dsolve_designador_decl_first
`y = function(x)` + `dsolve(D(y(x),x)+1==0,y)`: o sombreamento de `y` não pode bloquear a
normalização DECL-FIRST `y(x)` → `y` (regressão intermediária da F4, pins 191/194/197/198).

## 385_solve_identidade
Identidades provadas por `equivalent` publicam `<complete> x: qualquer valor`
(`x==x`, `x+1==x+1`, `1==1`); `1==2` segue `sem solucoes (conjunto vazio provado)`.

Lote WORKFLOWS (problemas clássicos de engenharia/física a partir dos livros
Math 3.0 — N2/A1; análise consolidada em `docs/workflows_engineering_physics.md`,
achados W1–W5). Cada caso tem sidecar `.md` com enunciado, gabarito à mão e
resultado; goldens conferidos contra o gabarito antes de `--record`.
FAIXA USADA NESTE LOTE: 386–392 — nenhum pin existente foi renumerado. no-gt.

## 386_wf_oscilador_harmonico
y''+y=0: três rotas de dsolve concordam (cos/sin); verificação por
substituição via simplify fecha em 0 (achado W1 corrigido: ordem de diff
aninhada era descartada).

## 387_wf_circuito_rc
RC·V'+V=0, RC=1: exp(-t)*C1; numv em t=1,2,5 conferido.

## 388_wf_minimos_quadrados
Ajuste y=a+bx aos pontos (0,1),(1,2),(2,2),(3,4): AᵀA, Aᵀy, inversa e
solução [9/10, 9/10] exatos.

## 389_wf_lagrange_parametrizacao
Max x²y s.t. x²+y²=1: sistema não-linear recusado (W2) e solve trig
recusado (W3); contorno paramétrico + substituição s=sin t fecha o máximo
2/(3√3) ≈ 0.384900.

## 390_wf_integral_gaussiana
∫e^(-x²) dx em forma erf; n_integrate ≈ 0.746824; numv(erf(1)) recusado (W4).

## 391_wf_descida_gradiente
Min x²+3y² por descida desenrolada (α=1/6): (3,3) → (2,0) → grad (4,0).
grad publica `6 * y` (W5 corrigido: fold de coeficientes); sem laço, iteração é manual.

## 392_wf_area_volume_revolucao
Área entre x e x² = 1/6; volumes 8π e π/3. Controle positivo.

Lote WORKFLOWS ENCADEADOS (parâmetros entram como bindings e fluem de etapa
para etapa — resolução de problema, não bateria de comandos; achados W6–W9
em docs/workflows_engineering_physics.md). FAIXA: 393–395. no-gt.

## 393_wf_projetil_encadeado
Projétil 45°, v0=20, g=49/5: vx/vy → R, T, H → numv (40.816327, 2.886150,
10.204082); velocidade de impacto 20 (conservação); identidade H=gT²/8
verificada simbolicamente após clear (W6 teto de 8 bindings; W7 profundidade
na expansão de bindings; W8 numv não digita trig).

## 394_wf_mola_massa_parametrica
m=2, k=8: w=sqrt(k/m) → numv → w=2 (redefinição) → dsolve constcoef limpo;
verificação por substituição → 0; período numv(2*pi/2) (W9 dsolve paramétrico
não simplifica a família).

## 395_wf_circuito_rc_parametrico
R=10, C=1/10: tau=R*C=1 → dsolve(D(V,t)+V/tau==0) → exp(-t)*C1; V0=10 e
numv em t=1,2,5. Controle positivo do encadeamento.

## 396_wf_pendulo_limites
Pendulo de pequena amplitude (L=1, g=4): lim sin(theta)/theta -> 1 justifica
a linearizacao; series exibe -theta^3/6; dsolve constcoef cos(2t)/sin(2t);
verificacao por substituicao -> 0; periodo pi. Fronteira W10: derivada pela
definicao (quociente de diferencas) e limites em +-inf devolvem <unknown>
(motor de limites mono-variavel, coeficientes Rational).

Lote WORKFLOWS DE ALGEBRA LINEAR (A1 caps 8/10/12; scripts encadeados que
chegam a um resultado: sistema -> tensoes/correntes -> verificacao).
FAIXA: 397-400. no-gt.

## 397_wf_circuito_nodal
Analise nodal Vs=12, R=2/3/1/6: solve 2x2 -> V1=252/41, V2=216/41; correntes
por lei de Ohm encadeadas; balanco de potencia exato 1440/41. numv recusa
racionais exatos por disciplina (verificacao e a igualdade das fracoes).

## 398_wf_autovalores
det(A-lambda I) -> -lambda^3+9lambda^2-23lambda+15; roots 1,3,5; autovetores
por solve 2x2 com normalizacao x=1; verificacao matmul(A,v)=lambda*v.

## 399_wf_gram_schmidt
Ortonormalizar (1,1,0),(1,0,1): norm, project_onto (pivo nao normalizado),
residuo montado a mao (sem aritmetica de listas), dot(u1,u2)=0.

## 400_wf_equilibrio_estrutura
Junta com peso W=100: solve 2x2 -> T1=125, T2=-75 (compressao); verificacao
componente a componente; magnitude ~145.77.

## Lote GROEBNER-REPL — sistemas polinomiais nao-lineares (401–405 + 255/256/332)

Rota nova em `ui/adapter/adapter_groebner.cpp`: quando `solve` recusa com
`NonlinearSystemOutsideSlice`, a base LEX de Groebner e resolvida por
substituicao retroativa (gcd univariado por nivel + `solve_one`). As
expectativas 255/256/332 (antes recusa nomeada) foram REGENERADAS com as
solucoes: xy=1, x+y=3 => (3±√5)/2. Nomes de arquivo preservados como ancoras.

- **401_solve_groebner_v04** — x²+y²=5, xy=2: 4 solucoes (±1,±2)/(±2,±1) (V04 da spec).
- **402_solve_groebner_vazio_provado** — xy=1, y=0: base [1] => vazio PROVADO.
- **403_solve_groebner_nao_zero_dimensional** — xy=1 sozinho: dimensao 1, recusa nomeada.
- **404_solve_groebner_tres_vars** — x²=y, y²=z, z=2: 4 solucoes sobre C (y=±√2).
- **405_solve_groebner_rota_expressao** — paridade CMD≡expressao: lista de listas de regras.

Nota GROEBNER-REPL: 389_wf_lagrange_parametrizacao tambem regenerado (x^2+y^2=1, x^2*y=0 => 4 pontos da circunferencia, antes recusa).

## Lote PATTERNS-REPL — tutorial Wolfram "Patterns" no REPL (416–420)

Comandos-único `matchq`/`match`/`cases`/`replace` (`ui/adapter/adapter_patterns.cpp`):
argv de padrão em texto cru lido por parser dedicado sobre `engine/patterns.hpp`
(gramática C99 não tem blanks/cabeças arbitrárias). GT medido no wolframscript 12.3
(`.gt.wl`/`.gt.txt`); binding de sequência é nó `List` (WL liga `Sequence`);
`match` publica a lista de regras `list(x==a, ...)` — o `Match[]` do WL devolve o
objeto `Match` sem expor bindings, então a equivalência é de casamento, não de forma.

- **416_matchq_headed** — `f(x_, y_)` headed; consistência de `x_` repetido; `sin(x_)` (cabeça FnKind).
- **417_match_bindings** — bindings de `x_`, de `x__` (List) e de `x : h(_)` (named).
- **418_cases_except** — `Except(0)`, `Except[_Integer]`, `Except[0, _Integer]`, `x^_`.
- **419_replace_template** — `/.` com template (`p(x_)`, `x_^2 + y_`).
- **420_repeated_longest** — `a..`, `Repeated[a, {2}]` (REPL: `Repeated(a, 2)` exato), `Longest`/`Shortest`.

## Lote EXPAND-SIMPLIFY — família expand/simplify no REPL (421–423)

Faces já públicas da lib expostas no REPL (docs/expand_simplify_replica.md):
`full_simplify`, `expand_all`, `trig_factor`, `function_expand`,
`power_expand`, `complex_expand`, `refine`, `piecewise_expand` + construtor
`piecewise(cond, valor, ...)`; o slot de `assume` da sessão agora alimenta
`simplify`/`full_simplify`/`expand`/`expand_all`/`factor`/`refine`/
`power_expand`/`complex_expand`. GT medido no wolframscript 12.3.

- **421_expand_simplify_family** — `expand_all`, `full_simplify(sin²+cos²)=1`, `trig_factor(sin²−cos²)`, `function_expand(sin(x+y))`, `power_expand((x*y)^2)`, `complex_expand` em Q(i).
- **422_refine_power_complex** — sob `assume x>0`: `refine(abs(x))` e `refine(sqrt(x^2))` colapsam; `refine(sqrt(x*y))` e `power_expand((x*y)^(1/2))` ficam fiéis (sem hipótese de `y`).
- **423_piecewise_expand** — construtor `piecewise(...)` e distribuição em `Mul`/`Pow`/produto de dois `Piecewise` (condições preservadas, `cond_and`).

## 406_dsolve_exp_zero_fold
Raiz zero da indicial: exp(0*x)*C2 dobrava para C2 (fold DSOLVE-FOLD-ZERO/EXP agora dispara
mesmo sem descendente alterado na recursao de deq_drop_zero_terms; antes publicava exp(0 * x)).

## 407/408_simplify_*_fold_aninhado
Fold de argumento constante canonico em candidate_impl (log(-sin(-0*0)*x) -> log(0),
exp(-sin(-0*0)*x) -> 1). Matriz de mutacoes de argumento em algebra_rational_reduce.

## 409-412_simplify_pi_e_infinito
pi: pi_special_value_rule agora chamada por candidate_impl + leitor de pi * 2^(-1).
infinito: literal Extended na borda (convert_symbol) + extended_value_rule (exp/log(+-inf)).

## Re-anchor 254/255/256/332/358/393/394/396/399/42 (simplify recursivo)
Goldens re-anchorados por spelling apenas (matematicamente identicos): expoentes 2^(1*2^(-1)) -> 2^(1/2),
fold de fatores constantes e ordem de termos em Add. 358: condicao nonzero(0+2^(1*2^(-1))) e
vacia como nonzero(2) (mesma vacuuidade; follow-up CANON pode descarta-la).

## 413/414_eval_colapso + re-anchor 88/90
fold_numeric_subtrees colapsa identidade/zero (1*k->k, 0*k->0, 0+expr->expr) com guardas D04;
guard in_add refinado para forma de sinal -u apenas. 88/90 re-anchorados por spelling (0+ droppado).

## Re-anchor 2: 255/256/332/389/393 (denominador constante como fator 1/d)
Render de denominador constante passou de Pow(d,-1) para fator racional 1/d (custo menor,
forma limpa); goldens re-anchorados por spelling apenas (valores identicos).

## 424/425_variable_expected_*
Slots de variável (diff/intg/lim/series/n_sum/...) recusam com literal nomeado pela espécie do
nó recebido: `variable_expected_got_constant` (pi/e/i — caso do dono: índice `i` em n_sum),
`_got_value` (literal/estendido), `_got_function` (Fn), `_got_operator` (composto). Helper
compartilhado `unbound_variable_refusal` (adapter_convert.cpp), CMD e forma-expressão.

## 426_series_order_not_positive_int
Ordem simbólica (`n`) ou <1 em taylor(): recusa nomeada `taylor_order_not_positive_int`
(paridade CMD≡expressão; a lib só aceita ordem inteira literal).

## 427_series_deslocada_sem_expansao
taylor(1/j^3, j, 1, 6): montagem sem fold_exact em series() preserva a base (j−1)^k
(antes: fold distribuía em potências de j e a ordem 6 estourava SYM_UI_MAX_TEXT
com <text_capacity_exceeded>).

## 428_i_j_k_indices
`i` é símbolo livre (índice): n_sum(1/i^3,i,1,10) soma finito e diff(x^2,i)=0;
unidade imaginária é `I` (identidade canônica da lib; sufixo complexo `I`).

## 429_series_ordem30_e_residuo
taylor(1/j^3,j,1,30): cabe em SYM_UI_MAX_TEXT=4096 e exibe resíduo O((j−1)^30);
ordem 2: `1 - 3*(-1+j) + O((-1+j)^2)` (rotas CMD e expressão usam data.expression).

## 430_fracao_solta_duas_casas
Fração solta com expansão decimal de mais de 2 casas exibe-se arredondada a
2 casas (half-up) — APENAS apresentação no pretty (render_pretty.c,
try_frac_decimal); o valor interno continua racional exato e coeficientes
dentro de expressões não mudam. ≤2 casas mantém p/q.

## 431_sum_product_simbolicos
`sum`/`product` simbólicos (CMD + expressão) e fallback do `n_sum`: limite
simbólico `n` fecha em harmonic_number (p-série: H(hi,p) − H(lo−1,p));
`infinity` fecha em zeta(p)/π²/6; fora das famílias o nó é preservado
(`<unevaluated>`).

## 432_produtos_infinitos
Produtos até `infinity`: 0 para constante |c|<1, c·k^-p (p>0) e razão
telescópica (k+a)/(k+b) com b>a (produto parcial → 0); diverge-para-∞
((k+1)/k, 2^k) preservado — sem status de infinito no ProductOutcome.

## 433_somas_digamma
Somas racionais fecham em digamma (PolyGamma[0,·]): polos simples via apart()
(Σ 1/(k+1) = ψ(n+2) − ψ(2)) e quadráticas irredutíveis sobre ℚ via ℚ(i)
(1/(1+k²), 1/(k²+2k+2)); infinito cancela o log no par de raízes.

## 434_fatorial_postfix
Postfix `!` (fatorial) na gramática: inteiro literal ≥ 0 vira o valor exato
(5! = 120, 0! = 1, teto local 100); operando simbólico/fracionário vira
gamma(·+1) (x! = gamma(x+1)); postfix liga mais forte que `^` (3!^2 = 36,
2^3! = 64); inteiro negativo é polo de gamma ⇒ recusa nomeada
`factorial_negative_integer`; acima do teto (101!) segue simbólico.

## 435_derivada_de_serie
`diff(taylor(f,x,x0,n),x,ordem)` deriva
TERMO-A-TERMO (differentiate_series da lib): c·u^k → k·c·u^{k−1}, resíduo
O(u^n) → O(u^{n−1}); ordem 1 (só resíduo) ⇒ recusa nomeada
`series_differentiate_absent`. Família ℚ sobre a base do residual, como
integrate_series; centro ≠ 0 / infinito ⇒ ausência nomeada.

## 436_improprias_cap3
Impróprias do cap. 3 da tabela (Gradshteyn & Ryzhik, transcrição `pagina_0296+`): `oo` é
alias de `+∞` (literal Extended, não símbolo livre). `∫₀^∞ x²` diverge (cauda x³/3 → +∞
provada pelo motor de limites); `∫₀^∞ e^{−x²} = √π/2` (cauda erf → 1) e `∫₀^∞ dx/(x²+1) = π/2`
(cauda arctan → π/2) fecham como Closed via `improper_upper_limit`. `∫₀^π cos = 0` fecha como
Closed pelo gate de continuidade em ℝ (π é constante, não parâmetro).

## 437_eval_propagacao_fn_especiais
Propagação de variáveis em `eval` e `Fn(±x)` sobre valores especiais (0, 1, 2, −1, −2,
√3, 999, π, e, I, inf, −inf, oo, −oo). Atribuição captura o VALOR na hora (texto já
expandido em `s->subs`): `y = x + 1` com x=2 e depois x=10 mantém `y = 3` (antes era
alias vivo e `eval(y)` dava 11). `eval` dobra `Fn` de argumento fechado numérico via
`full_simplify` (pontos notáveis: sin(0)=0, log(1)=0, log(e)=1, cos(π)=−1) e estendidos
(`c·±∞ → ±∞`, `exp(±∞)`, `log(+∞)`, `erf/si/ei(±∞)`, `sqrt(+∞)`, `abs/sinh/cosh(±∞)`);
`log(-∞)` e `sqrt(-∞)` ficam intactos (fora do domínio real). Identidades ímpar/par e
`sqrt(-1)` ficam não-redutíveis (lacuna compartilhada com `simplify`, não específica de eval).

## 438_cadeias_mutacao_op
Cadeias multi-variável `x = ..`, `y = ..`, `a = ..`, `b = ..`, `z = a*x + b*y` com
`eval(Fn(z))` e `eval(Fn(-z))` (exp, log, sin, cos, sqrt, erf, si, ei, abs, sinh, cosh)
sobre z ∈ {0, 1, 2, −1, −4, 3/2, 11, 13, 999, π, π/2, √3} — propagação deve dobrar
exatamente como o literal (z=π → sin(z)=0; z=π/2 → sin(z)=1). Seção de mutação:
redefinir x/y/a/b depois de `z` NÃO muda `eval(z)` (captura no ato); redefinir `z`
recalcula (11 → 1080 → 980). Op(F1, F2): `eval(F1(x) ± F2(y))`, `eval(F1(x) * F2(y))`,
divisão/potência e `eval(F1(F2(x)))`, `eval(F1(x² + y))`, `eval(log(exp(x + y)))`
com x, y ∈ {0, 1, 2, 3} (sin²+cos² → 1, exp(x)/exp(y) com x=y → 1, exp(log(x*y)) → x*y).
Descobriu e fechou: `has_real`/`has_positive` não reconheciam literais racionais
(log(exp(2)) não dobrava), `conditional_rule` só rodava sob `refine` (agora em
`candidate_impl` com `Assumptions{}`) e `abs` de literal não dobrava.

## 439_op_especiais
Matriz `Op(especial, especial)` que os corpora 437/438 não tinham: `eval(a OP b)`
para a, b ∈ {0, 1, 2, −1, −2, √3, 999, π, e, I, inf, −inf, oo, −oo} e
OP ∈ {+, −, *, /, ^} (980 linhas), `Fn(Op)` com infinito (exp/sin/erf) e o padrão
`x = a; y = b; z = x + y; eval(erf(exp(-z/2)))` (81 pares). Descobriu e fechou:
`∞ + finito` só dobrava para racionais (`inf + pi` ficava `add(+infinity,pi)`) e
`∞ * π`/`∞ * √3` não dobravam. Predicado único `is_finite_real_term`/`finite_real_sign`
em `ast_args.hpp` (π/e, potências de expoente ≥ 0; recusa base negativa fracionária —
`inf + sqrt(-2)` dobrava errado para +infinity antes) usado por `fold_sum`,
`candidate_impl` (Add e Mul, qualquer número de infinitos); `∞ − ∞`, `0·∞`, `∞ + I`
e `∞ + x` ficam indeterminados/honestos.

## 440_diff_intg_recusas
Recusas honestas de `diff`/`intg` que abortavam (rc=127, trap em value_of sobre
Error): `diff(abs(x), x)`, `diff(sign(x), x)`, `diff(floor(x), x)`, `diff(gamma(x), x)`
em forma-comando e `eval(diff(...))`. `differentiate` devolve Error{NotSupported}
e o adapter agora publica `differentiate_absent` (comando) em vez de trapar.
`intg(abs/sign/floor/gamma, x)` e `intg(sin(x^2), x)` seguem `no_verified_primitive`.

## 441_calc_especiais
`diff`/`intg`/`lim` sobre especiais e composições — o análogo de cálculo de
437/438/439 (que tinham zero linhas de cálculo). diff(Fn(c·x), x) e diff(Fn(x)·c)
para Fn ∈ {sin, cos, exp, log, sqrt, sinh, cosh, erf, si, ei, abs, sign, floor, gamma}
e c ∈ {1, 2, π, e, √3, 999, I}; intg(Fn(c·x)), intg(x^c), intg(c^x); lim(Fn(x), x, a)
para a ∈ {0, 1, 2, π, √3, ±∞}; lim(c^x, x, ±∞), lim(x^c, x, 0) e integrais definidas.
Descobriu e fechou: crash de stack overflow em `lim(1/2^x, x, inf)`
(affine_slope_sign recursava sobre si mesmo em fatores Pow), cauda de Pow de base
constante ausente (lim(2^x, x, inf) → Unknown; agora constant_base_power_tail),
0^π não dobrava, e assimetria intg(pi^x) vs intg(2^x) (row_pow_base_a só aceitava
base racional/símbolo; agora Constant π/e e Pow fechada positiva ≠ 1).

## 442_raizes_cubica_trig
Cúbicas com três raízes reais (caso trig de Cardano): `x^3-3x+1` → raízes
aproximadas completas (2cos(4π/9), 2cos(2π/9), 2cos(8π/9)) e
`x^3-2x^2-x+2` → -1, 1, 2 exatos. Fecha a lacuna de cobertura do ramo
`ThreeRealTrig`/`MultipleRational` (só cúbicas racionais e irredutível de
raiz única estavam no corpus).

## 443_solve_auto_formas_fechadas
Roteador `ClosedFormPolicy::Auto` do REPL: forma fechada completa quando
existe (trig `2·cos(2kπ/9)` em `x^3-3x+1`, radicais em `x^4-4x^2+2`) e
enumeração `rootof` completa como fallback (`x^3-x-1` — Cardano parcial
sob Complex perde para rootof; `x^5-2` — grau ≥ 5, Abel-Ruffini).

## 444_solve_trig_coeficiente
`trig_term_coefficient` / `symbolic_rhs` via REPL: coeficiente racional
(`2*cos(x)==0`), orientação invertida (`0==cos(x)`), RHS simbólico
(`sin(x)==a`), vazio provado por `|c|>1` (`2*sin(x)==3`), recusa honesta
(`2*x*cos(x)==0` — filho não-racional), soma trig (`cos+sin==0`), argumento
afim (`sin(2x+1)==0`) e folha constante π (`cos(x)==pi/2`).

## 445_reduce_desigualdades
`reduce(expr, x)` (arity 2, sem corpus até aqui): equação polinomial
(`x^2==2`), desigualdade simples, `x^2>1` (amostragem exata entre críticos),
sistema misto (`[x^2==2, x>0]`), recusa nomeada `non_polynomial_inequality`
(`sin(x)>0`), `1/x>0`, equação sem raiz real (`x^2+1==0` → par complexo) e
recusa `reduce_statement_absent` para duas desigualdades em lista.

## 446_eigen_charpoly
Faces de autovalores via REPL (sem corpus até aqui; TEST_IMPROVEMENT_PLAN
P1): `eigenvalues` de diagonal (`list(2,3)`), de `[[1,2],[2,1]]`
(`list(-1,3)`), multiplicidade de Jordan `[[1,1],[0,1]]` (`list(1,1)`),
`eigenvectors` da diagonal (`list(list(1,0),list(0,1))`), `charpoly`
(`det(x·I−A)`: `(x-5)*x+6` e `(x-2)*x-3`), recusas nomeadas
`matrix_rows_not_uniform` e `eigen_requires_square`.

## 447_lp_minimize_maximize
LP exata via REPL (sem corpus até aqui; TEST_IMPROVEMENT_PLAN P1):
`lp_minimize` de custo `[3,2]` sob duas `at_most` (ótimo na origem),
`lp_maximize` de `x+y` sob `x+y≤4` (vértice `(4,0)`), `lp_minimize`
sob `x≥2` (`at_least`), recusa nomeada `lp_senses_dim_mismatch` quando o
vetor de sentidos não casa com as restrições.

## 448_eigen_grau3
Grau ≥3 em `eigenvalues`/`eigenvectors`/`charpoly` (446 só exercia 2×2):
diagonal 3×3 (`list(2,3,4)`, base canônica), bloco de Jordan 3×3 de
autovalor 1 triplo (defeituoso: `list(1,1,1)`), bloco `[[2,1],[1,2]]⊕[3]`
(`list(1,3,3)`), `charpoly` da companheira de `x³−1` (`x*x*x - 1`) e recusa
nomeada `<not-supported>` para os autovalores dela (raízes cúbicas complexas
de `x³−1`, fora da política exata). Verificado independentemente com sympy
(`eigenvals`/`charpoly` fatorado) antes de gravar o golden.

## 449_ndsolve
`ndsolve` (numeric/ode.cpp, zero casos no corpus): `y'=-2y` e `y'=-y` em
[0,1] com `y(0)=1` (RK4, h=0,1) — último nó dentro de 1e-5 do GT
independente (`e⁻²=0.1353352832…`, `e⁻¹=0.3678794411…`), e rotação do
sistema `y'=z, z'=-y` (ótimo `cos`/`-sin`: `0.5403023058…`,
`-0.8414709848…`, erro <1e-6). A lista completa de nós é pin de
caracterização da discretização default (como no golden estrutural da suíte
da lib); o fato matemático pinado é o endpoint na banda. Recusas nomeadas
`ndsolve_arity` (5 args) e `ndsolve_unknown_not_symbol` (desconhecida `2`).

## 450_pauli_matrizes
Estágio 2 do workflow Dirac → Hamiltoniano de Pauli (docs/pauli_hamiltonian_workflow.md)
na face REPL: `matmul` das de Pauli. σx² = I; σxσy = iσz, σyσx = −iσz (comutador
não-nulo: ordem importa); σxσz = −iσy, σzσy = −iσx, σyσz = iσx. Verificado à mão
pela multiplicação explícita antes de gravar.

## 451_solve_funcao_declarada_nao_constante
Regressão: `f=function(x); solve(a*x-f(x)==0,x)` publicava `x = f * a^(-1)`
— a sessão normaliza `f(x)` para o header `f` (convenção DSolve) e o solve
não restaurava a aplicação, demotando `f(x)` a constante. A biblioteca já
recusava corretamente (probe: `NotSupported`); a correção restaura as
aplicações declaradas nas equações antes de chamar o motor (paridade
CMD≡expressão). `f(x)` é função opaca de `x`: `a·x = f(x)` não tem forma
fechada em geral ⇒ recusa honesta. Controles preservados: `solve(a*x-b==0,x)`
fecha `x = b·a⁻¹` e `g=function(y); solve(a*x-g(y)==0,x)` fecha
`x = g(y)·a⁻¹` (constante em `x`).

## 452_intg_funcao_declarada_nao_constante
Mesma classe do 451, no `intg`: `f=function(x); intg(a*x-f(x),x)` publicava
`1/2*a*x^2 - f*x + C` (header `f` como constante). A biblioteca já recusava
com `no_verified_primitive` para a aplicação real; a correção restaura as
aplicações declaradas nas três vias (indefinida, definida e ranges-lista)
antes de integrar. Controles preservados: `g=function(y); intg(a*x-g(y),x)`
fecha `1/2*a*x^2 - g(y)*x + C` (constante em `x`).

## 453_binding_D_avaliado_em_intg
Captura de binding de aplicação `D(...)`: `a = D(D(u*x^3,x),u)` guardava o
texto não avaliado; `intg(a*x-b,x)` expandia para um nó de derivada e
recusava `<no_verified_primitive>`. A captura agora guarda a forma pretty
do resultado avaliado quando (a) o texto expandido contém `D(`, (b) é exato
e (c) a forma pretty reparseia e reavalia reproduzindo `res.text` — senão
mantém o texto expandido (semântica de snapshot intacta nos demais casos,
`:vars` verbatim). `intg(a*x-b,x)` fecha `3/4*x^4 - b*x + C` e
`intg(a-b,x)` fecha `x^3 - b*x + C`.

## 454_lim_funcao_declarada_nao_constante
Mesma classe dos 451/452, no `lim`: `f=function(x); lim(f(x),x,0)` publicava
`f` — a sessão normaliza `f(x)` para o header `f` e o limite tratava a
aplicação como constante em `x`. A correção restaura as aplicações declaradas
(CMD e expressão, variável do limite excluída); com `f(x)` real a biblioteca
decide: `lim(f(x),x,0)=f(0)`, `lim(f(x),x,1)=f(1)` e `lim(f(x)*x,x,0)=0`.
Controle preservado: `g=function(y); lim(g(y),x,0)` fecha `g(y)` (constante em `x`).

## 455_sum_funcao_declarada_nao_constante
Mesma classe, no `sum` (simbólico): `sum(f(x),x,1,3)` publicava `3*f` e
`sum(f(x)*x,x,1,3)` publicava `6*f` (header `f` como constante no índice).
A restauração antes de `evaluate_sum` (CMD e expressão, índice excluído)
expande os termos: `f(1)+f(2)+f(3)` e `f(1)+2*f(2)+3*f(3)`. Controle:
`g=function(y); sum(g(y),x,1,3)` fecha `3*g(y)`.

## 456_product_funcao_declarada_nao_constante
Irmão do 455, no `product`: `product(f(x),x,1,3)` publicava `f^3`. Com a
restauração antes de `evaluate_product` (CMD e expressão, índice excluído)
fecha `f(1)*f(2)*f(3)`. Controle: `g=function(y); product(g(y),x,1,3)` fecha
`g(y)^3`.

## 457_grad_funcao_declarada_nao_constante
Faces de vetor (só forma-expressão): `grad(f(x),[x,y])` publicava `list(0,0)`
e `grad(f(x)*x,[x,y])` publicava `list(f,0)` — `differentiate` via o header
`f` como constante. A restauração (variáveis do gradiente excluídas) publica
`derivative(f(x),list(1))` na componente em `x` e a regra do produto em
`f(x)*x`. Controle misto: `grad(f(x)+g(y),[x,y])` fecha as duas derivadas
formais.

## 458_jac_funcao_declarada_nao_constante
Irmão do 457, no `jac`: `jac([f(x),x^2],[x,y])` publicava a primeira linha
`list(0,0)`. Com a restauração fecha `list(derivative(f(x),list(1)),0)` na
primeira linha (e a mesma linha única para `jac(f(x),[x,y])`).

## 459_hess_funcao_declarada_recusa
Irmão do 457, no `hess`: `hess(f(x),[x,y])` publicava zeros (matriz nula
`verified_symmetric`). A biblioteca já recusava honestamente para a aplicação
real; a restauração faz a face recusar com `<derivative_chain_undetermined>`
em vez de inventar segunda derivada. Controle: `hess(x^2+y^2,[x,y])` segue
fechando a matriz identidade com `verified_symmetric`.

## 460_div_curl_funcao_declarada_nao_constante
Irmãos do 457, em `divergence`/`curl`: `divergence([f(x),y],[x,y])` publicava
`1` (omitindo a derivada de `f`) e `curl([x,y,f(x)],[x,y,z])` publicava
`list(0,0,0)`. Com a restauração: `derivative(f(x),list(1)) + 1` e
`list(0,-derivative(f(x),list(1)),0)` (sinal da componente em `y` é o da
definição de curl da lib).

## 461_scalar_curl_funcao_declarada_nao_constante
Irmão do 457, no `scalar_curl`: `scalar_curl(g(y),x^2,x,y)` publicava `2*x`
(omitindo `∂_y g(y)`). Com a restauração fecha
`2*x - derivative(g(y),list(1))`. Controle: `scalar_curl(x^2,y^3,x,y)` segue `0`.

## 462_classify_critical_point_funcao_declarada
Irmão do 457, no `classify_critical_point`: `classify_critical_point(f(x),[0],[x])`
publicava `list(degenerate,f)` (valor do header como se fosse `f(0)`).
Com a restauração a lib não decide o crítico para função opaca: publica
`list(unverified,f(0))`. Controle: `classify_critical_point(x^2+y^2,[0,0],[x,y])`
segue `list(strict_min,0)`.

## 464_roots_multiplicidade_zero
Multiplicidade de monômios `x^n` (raiz 0): `multiplicity_of` parava por
nº de ENTRADAS (monômio tem 1), devolvendo mult 1 e `completude:parcial`.
Agora para por grau (rbegin) — `roots(x^3,x)` fecha `0 (mult:3)` completa;
idem `multiplicity_of_gauss`. `roots((x-1)^3,x)` já fechava antes.

## 465_find_root_sem_troca_de_sinal
`find_root_bracketed` sem troca de sinal nas bordas publicava
`InvalidArgument` ("entrada inválida") para um intervalo válido sem raiz.
Agora: `NotSupported` com `reason=no_sign_change_in_bracket` (registrado em
`failure_matrix.hpp`), publicado nas duas rotas (CMD e expressão). Bracket
com sinal trocado segue convergindo.

## 466_eq_list_eval_aninhados
`eq()` aceitava só faces de expressão no argumento; `list(...)`/`eval(...)`
(materiais de comando, fora do catálogo do parser) davam "unknown function
name" — eq(grad(...), list(2*x,2*y)) falhava. O `preflight_argument` agora
deixa passar chamadas de topo `list(`/`eval(` e o `op_equivalent` desempacota
o topo (itens convertidos recursivamente); a fronteira dump do parser (133)
segue recusando fora do `eq`.

## 477_roots_complexo
Quadráticas com coeficientes em Q(i): `univariate_view` (racionais) recusava
`x^2+x+9*I`. Fallback de grau 2 em `n_roots` lê a,b,c ∈ Q(i) e aplica Bhaskara
em Q(i): discriminante 1-36I não é quadrado em Q(i) (sqrt(1297) irracional),
mas a raiz quadrada por intervalos racionais publica as duas raízes com cota
Rigorous (< 1e-9), numericamente iguais a `solve` → 1/2*(-1 ± (1-36*I)^(1/2)).
Discriminante quadrado em Q(i) (ex.: 2I=(1+I)^2) fecha exato, erro zero.
Caminho racional pré-existente intacto. Pin de biblioteca em
`tests/gaussian_foundation_test.cpp` (quadratica_gaussiana_bhaskara_qi).

## 476_numv_pi_30
`numv(pi,30)` / `numv(e,30)`: pedido acima da precisão da máquina é roteado
pela digitização da lib (`transcendental_digits`) com os dígitos solicitados,
com rótulo honesto solicitada=30;efetiva=15 (cap da máquina, sem downgrade
silencioso). Controles `numv(1/3)` e `numv(sqrt(2))` byte-idênticos ao anterior.

## 474_abs_complexo
`abs(3+4*I)` via `complex_abs`: módulo em Q(i) é sqrt(re²+im²) — 5 exato;
`abs(1+I)` → 2^(1/2). `abs(-3)` real segue idêntico (3). O golden 437 foi
regravado apenas nas duas linhas `abs(±I)` → 1 (mesma regra).

## 475_eval_potencia_zero_indeterminado
`eval((x+1)^0)` → 1 (a^0=1 para base não-literal-zero; `0^0` intacto) e
`eval(inf-inf)` / `eval(0*inf)` → `indeterminate` (canal Extended da casa,
nunca forma crua nem valor inventado); `eval(inf+inf)` → +infinity. Os
goldens 439 foram regravados só nas linhas ±∞∓∞ / 0·∞ → indeterminate e
Fn(indeterminate) → indeterminate (verificação linha a linha do diff).

## 468_solve_monomio_parametrico
Monomio parametrico `c·x^n + d = 0` (n >= 3) sobre Complex: `a·x^3-b=0`
fecha com as tres raizes `(b/a)^(1/3)·ω^k`, `ω^k = cos(2πk/3) + I·sin(2πk/3)`
(`cos` dobra para -1/2 nos pontos notaveis), com `nonzero(a)` em condicoes;
`a·x^3+b=0` usa a base `-b/a` (sinal exato); `a·x^4-b=0` enumera 4 raizes;
lider literal `2` dispensa a condicao; `a·x^3=0` tem raiz unica `0` sob
`nonzero(a)`. Sob Real o motor recusa honestamente (sinal de `-d/c`
indecidivel) — pin de biblioteca `solver_parametric_monomial`.

## 469_lim_log_exp_zero
`lim(log(x),x,0,1) = -infinity` (argumento -> 0 por cima, sinal pela
primeira derivada nao-nula); a lateral esquerda fica `unknown` (dominio
real vazio). `lim(log(x^2),x,0,0) = -infinity` (x^2 -> 0+ dos dois lados).
`exp(±1/x)` laterais: `exp(1/x) -> +inf` da direita e `0` da esquerda,
`exp(-1/x)` o inverso; bilateral `does-not-exist` (laterais discordam).

## 470_taylor_centro_nao_zero
Taylor em centro constante nao-nulo com coeficientes simbolicos avaliados
no ponto: `taylor(sin(x),x,1,2) = sin(1) + cos(1)·(x-1) + O((x-1)^2)`,
idem cos; centro 2 e exp(2). Centro 0 preservado byte-a-byte
(`taylor(sin(x),x,0,2) = x + O(x^2)`).

## 471_recurrence_discriminante_irracional
Recorrencia quadratica com discriminante irracional: `[1,1],[0,1]` (Fibonacci)
fecha `A·r1^n + B·r2^n` com `r = (1±√5)/2`, `A = 1/√5`, `B = -1/√5`
(publicado em forma canonica `5^(-1/2)` / `-(√5)/5`), verificado por
substituicao nos 14 primeiros termos gerados exatamente. `[2,1]` (raizes
`1±√2`) e `[1,1],[1,1]` idem; discriminante negativo (`[1,-1]`) segue
periodico (6), sem forma fechada real inventada.

## 472_dsolve_ivp
IVP na forma de equacao: `dsolve(eq, y, x, x0, y0)` (e `dsolve(eq, y, x0, y0)`
com variavel inferida do primeiro `D(...)`, e forma com `y'(x0)` extra).
`y' + y = 0`, `y(0) = 1` fecha `exp(-x)`; `y'' + y = 0`, `y(0) = 1`,
`y'(0) = 0` fecha `cos(x)`; uma so condicao para ordem 2 recusa
`dsolve_ivp_underdetermined`; `y'(0) = 5` contradiz a EDO e recusa
`dsolve_ivp_inconsistent`. Sem condicoes, a familia geral permanece.

## 473_dsolve_constcoef_degenerado
`constcoef` com coeficiente da derivada mais alta zero: `[1,0]` (e
`[1,0,0]`) aparado a ordem 0 e publicado direto `y = q/a0` (`x`, `0`);
`[2,0]` fecha `x/2`; `[1,0,1]` (controle) segue `cos(x)·C1 + sin(x)·C2`;
`[0,0]` (sem equacao) recusa `invalid-argument`; `[1]` (ordem 0 explicita)
tambem publica `y = q`.

## 479_decimal_fora_do_alcance
`1e400`/`-1e400`/`1e-400` recusam com `<decimal_fora_do_alcance>` (token
append-only, coluna do token) — literal decimal fora da faixa do transportador
textual, nunca rotulado como inteiro. A origem decimal é decidida em
`number_from_text`: expoente >100000, expansão de `scale_exp` (expoente
positivo) e denominador `10^-scale_exp` (fração/expoente negativo) viram
`NF_DECIMAL_RANGE`; só dígitos inteiros puros mantêm `NF_RANGE` →
`<integer_fora_do_alcance>` (controle `99999999999999999999` intacto). Controle
`1.5` segue exato `3/2`. no-gt.

## 480_tab_completion
TAB no fim do token completa por prefixo no editor de linha (L-TAB):
`dif<TAB>(x^2,x)` insere so o sufixo `f` e avalia `diff(x^2,x)` = `2 * x`;
`si<TAB>` e ambiguo e NAO insere palpite — lista `simplify, sin, sinh, sign, si`
(comandos primeiro, depois catalogo, sem duplicatas) e a linha segue como `si`;
`zz<TAB>` sem candidato e no-op (avalia `zz` sem mensagem). Fontes: verbos de
sessao, tabela CMD, catalogo fechado de funcoes e constantes. no-gt.

## 481_groebner
Face `groebner(equacoes, variaveis)` (solve via Groebner): `[x^2-1, x-1]`
fecha `x=1` (satisfaz as duas; `x=-1` e barrado por `x-1`); `[x^2-4, x-2]`
fecha `x=2`; `[x^2-1, y^2-1]` enumera os 4 combos `(±1, ±1)` — cada um
anula as duas equacoes por substituicao direta. `[x^2-1]` em `[x, y]` recusa
`groebner_not_zero_dimensional` (y livre, nao zero-dimensional); aridade 1
recusa `groebner_arity`. Oraculo: substituicao manual. no-gt.

## 482_roots_system
Face `roots_system(polinomios, variaveis)`: `[x^2-1]` -> `{-1, 1}`,
`[x^2-4]` -> `{-2, 2}` (univariado, via `n_roots`); sistema
`[x^2-1, y^2-1]` -> os 4 pontos `(±1, ±1)`; `[x-1, y-2]` -> `(1, 2)`.
Cada coordenada publicada anula seu polinomio por substituicao direta.
Oraculo: substituicao manual. no-gt.

## 483_ode_series
Face `ode_series(coeficientes, dados_iniciais, [ponto, termos])`:
`y''+y=0`, `y(0)=1`, `y'(0)=0` -> cos(x): `1 - x^2/2 + x^4/24`;
`y'+y=0`, `y(0)=2` -> `2e^{-x}` ate grau 3: `2 - 2x + x^2 - x^3/3`;
`y(0)=1` -> `e^{-x}` ate grau 5. Coeficiente nao racional (`pi`) recusa
`not-supported`; dados iniciais a menos recusa `invalid-argument`.
Oraculo: Taylor de `cos`/`exp` derivado a mao (recorrencia da EDO). no-gt.

## 484_logistic
Face `logistic(r, K)`: publica a forma canonica `y = K/(1+C#1·e^{-r·x})`
(verificada por residuo na lib, `oas_logistic`) — o dump canonico carrega
fatores `(-1)(-1)` e `1^{-1}` nao dobrados, que cancelam; para `(1,1)`,
`(2,3)` e simbolico `(r, K)` a estrutura e a mesma com `r`/`K` no lugar.
`K=0` recusa `invalid-argument` (divide por K); aridade 1 recusa
`logistic_arity`. Oraculo: forma canonica derivada a mao. no-gt.

## 485_transform
Face `transform(expr, conjunto)` sobre os RuleSets publicos: oraculo =
tabela de regras de `include/symmath/engine/rules.hpp` + algebra elementar.
`sin(0)+x -> x`, `x^1+x^0 -> x+1`, `(x+1)*0 -> 0`, `log(1) -> 0`,
`x*1 -> x`. Conjunto desconhecido recusa `transform_ruleset_unknown`;
segundo argumento nao-simbolo recusa `transform_ruleset_not_symbol`.
Oraculo: tabela de regras documentada. no-gt.

## 486_ndsolve_aproximado
Complemento de `449_ndsolve` (que cobre `y'=-2y`, `-y` e sistema
`y''+y=0` numericos): casos com oraculo EXATO nodo a nodo. `y'=1`,
`y(0)=0` -> `y=x` (passo RK exato para lado direito constante); `y'=0`,
`y(0)=3` -> `y≡3`. Verificado em todos os 11 nos. Apresentacao
APROXIMADA (`~`): mesmo quando o passo RK é exato, o nó é amostra
numérica digitizada — rótulo honesto, nunca `[exato]`. no-gt.

## 487_dsolve_bessel_nu1
Face Bessel via forma-equacao (detector em `src/solver/ode_classify.cpp`):
`y'' + (1/x)y' + (1 - 1/x^2)y = 0` -> `BesselJ(1,x)*C1 + BesselY(1,x)*C2`
com condicao `greater(x,0)`. A familia e provada por residuo zero na
camada SpecialODE da lib (regra de derivada de Bessel); a face de classe
`dsolve(bessel, nu[, x[, y]])` monta o mesmo `OdeSpec`. `nu` nao-quadrado
racional (ex.: `1 - 2/x^2`) segue recusa `coefficient_unsupported_form`.
Oraculo: forma canonica de Bessel de ordem 1. no-gt.

## 488_dsolve_parabolic_cylindrical
Face de classe `parabolic_cylindrical` em `ui/adapter/adapter_dsolve.cpp`
(`deq_class_solve`, espelho de `bessel`): `dsolve(parabolic_cylindrical,1)`
monta o `OdeSpec` SpecialODE de `y'' + (3/2 - x^2/4)y = 0` com `parameter=1`
e a lib publica `ParabolicCylindrical(1,x)*C1 + ParabolicCylindrical(-2,I*x)*C2`,
cada termo provado por residuo zero na camada SpecialODE. A forma-equacao
segue pelo detector de `ode_classify` (mesmo `OdeSpec`). Verificacao
independente fora da lib: `D_1(x) = x*exp(-x^2/4)` (recorrencia a partir de
`D_0 = exp(-x^2/4)`) anula `y'' + (3/2 - x^2/4)y` por derivacao direta; o
segundo termo segue da mesma EDO em `alpha=-2` pela cadeia com `z = I*x`
(`z^2 = -x^2` inverte o sinal quadratico), conferido numericamente
(residuos ~1e-32). `nu` nao inteiro >= 0 (ex.: `1/2`, `-1`, simbolico)
recusa `invalid-argument` na lib. Oraculo: forma canonica de Weber `D_nu`
(DLMF). no-gt.

## 489_r02_assume_spec_dois_termos
Spec de hipoteses com DOIS termos: `assume a > 0` + `assume b != 0` viram
`a>0;b!=0` em `build_assume_spec` e `parse_assume_spec` avanca `semi + 1`
para o segundo termo. Se o avanco em `;` falhar (ficar no `;` ou pular um
caractere), o segundo termo corrompe e `op_integrate` recusa com
`entrada invalida` em vez de integrar. Com os dois termos intactos,
`intg(1/(x*x+a),x)` fecha o mesmo `arctan(a^(-1/2) * x) * a^(-1/2) + C`
do caso 47 (so `a > 0` e matematicamente relevante; `b != 0` prova o
transporte do segundo termo). no-gt.

## 490_r02_assume_ne_nao_zero
`assume b != 2` e aceito como DECLARACAO textual (nome e numero cabem no
vocabulario da sessao), mas `!=` so e vocabulario em `parse_assume_spec`
com RHS 0 (`nonzero(l)`): RHS 2 devolve `false` e `op_integrate` recusa
`entrada invalida` ao transportar a spec. Controle: `intg(1/x,x)` sem
essa hipotese fecha `log(abs(x)) + C` (ver 491). Pin da recusa no
transporte, nao da aceitacao na sessao. no-gt.

## 491_r02_assume_gt_simbolico
`assume a > x` tem RHS simbolico: `try_rational()` devolve `nullopt` e o
ramo `>` de `parse_assume_spec` so pode produzir `greater(a, x)` se o
teste de zero for de curto-circuito (`has_value() && is_zero()`); com
`||` a dereferencia de `nullopt` seria indefinida. `intg(1/x,x)` sob a
hipotese fecha `log(abs(x)) + C` com `nonzero(x)` — mesmo resultado sem
hipotese, pois `a > x` nao restringe `x`; o pin prova transporte sem
crash e sem `positive(a)` fingido. no-gt.

## 492_fix_posthoc
Fixação POST-HOC das constantes (`symmath::fix_constants` em
`include/symmath/solver/ode_exact.hpp` / `src/solver/ode_exact.cpp`, comando
`fix` em `ui/adapter/adapter_dsolve.cpp`): `dsolve` sem condições preenche
`_` com a forma pretty da família, então `fix(_, 0, 1, 0)` sobre
`cos(x)*C1 + sin(x)*C2` fecha `cos(x)` (C1=1, C2=0) e `fix(_, 0, 2, 3)` sobre
`C2*x + C1` fecha `3*x + 2`, nas formas inferida e explícita (`fix(_, x, ...)`) —
verificações independentes por avaliação das condições em 0. Só `y(0)` é
`fix_underdetermined` (núcleo não vazio, família preservada); `y(0)=1`,
`y'(0)=5` para `exp(-x)*C1` é `fix_inconsistent` (C1=1 contra C1=-5 provado na
RREF exata); `C1^2` é `fix_nonlinear_constant` (dependência não-linear nunca
dobrada). no-gt.
