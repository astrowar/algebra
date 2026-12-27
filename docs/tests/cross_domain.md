# Domínio cross_domain — Guia de Testes

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: flags SHC-100/prep-mesa2 são **doc-only**; gaps DES pinados.

A família **cross_domain** protege as MISTURAS matemáticas entre módulos: nada aqui testa um motor
isolado — cada cenário cruza dois subsistemas e exige que a fronteira se sustente. Os cruzamentos
cobertos: derivada × linalg (matrizes/vetores), integral × linalg (integrais alimentando matrizes e
Bareiss), solve × complexos (`expr_equal` com payload de `complex_number`, testemunhas em Q(i)),
integral aninhado em integral, séries de composições transcendentes, limites sobre estruturas,
numérico × simbólico, LP/otimização consumindo resultados de integrate, matrizes paramétricas,
domínios de funções compostas (`log(x+1)`, `sqrt(-x)`, substituição profunda guardada via
`GuardedExpression`) e integração por PAR de módulos (solve↔algebra, integrate↔series,
differentiate↔limits).

Princípios da casa que atravessam o domínio (ver `tests/CONVENTIONS.md`): ausência é afirmação com
canal afiançado (M3/A5 — status explícito antes de valor); esperado calculado POR OUTRO MEIO (M1 —
aritmética inteira à mão, SymPy/mpmath citados por proveniência, nunca oráculo em tempo de teste —
there is no external oracle at test time any more — the retired gate `net_external_verify` is gone by
owner decision); tolerâncias canônicas só do harness (`tol_decimal`
1e-10, `tol_numeric` 1e-7, `tol_complex` 1e-6; racional/exato = igualdade estrutural sem epsilon).

## Tabela das suítes

| Nome (`SYM_MATH_REGISTER`) | Família | Arquivo | Alvo ctest |
|---|---|---|---|
| `cross_domain` | cross_domain | `tests/cross_domain_test.cpp` | `math_cross_domain` (binário `symmath_math_cross_domain`) |
| `domain_composto` | cross_domain | `tests/domain_composto_test.cpp` | `math_cross_domain` |
| `integration_pair_suites` | cross_domain | `tests/integration_pair_suites_test.cpp` | `math_cross_domain` |

O ctest executa `symmath_math_cross_domain cross_domain`; falha se a saída conter `HA FALHAS` ou
`ERRO NAO ESPERADO`. O registrador da família está no fim de cada arquivo (`SYM_MATH_REGISTER`, R2)
e o binário lista os três arquivos no `add_executable` do CMakeLists.

---

## tests/cross_domain_test.cpp — auditoria das misturas entre domínios

**Por quê existe.** Complementa docs/TODO.md §BUG (que cobriu INTERFACES) sem duplicá-lo. Os IDs
dourados gr-X01..X05 citam bugs sonoros corrigidos nesta missão (docs/TODO.md §XDO):

| ID | Bug corrigido |
|---|---|
| gr-X01 | slot `im` de `complex_number` guarda coeficiente REAL (`solve_detail`/`cardano_detail`) |
| gr-X02 | testemunha raiz-complexa zera a equação via `substitute(vector)` + `complex_expand` |
| gr-X03 | ponte SolutionSet→substitute (sobrecarga vetorial aditiva em structural.hpp) |
| gr-X04 | `integrate_iterated` fecha faixas ANINHADAS (∫₀¹[∫₀ˣ t dt]dx = 1/6 exato) |
| gr-X05 | `compose_series` usa a escala composta no residual O((g)^order) |

Os blocos são nomeados XD1..XD9 (+ XDO-03, DEF-EVAL/DEF-INF, DEC-34, SER-LAU) e os cenários das
três "matrizes do usuário" def56/cross39/series76 (docs/reference/provas_definitas_56.md,
provas_cross_dominio_39.md, provas_series_76.md), com vereditos esperados vindos da derivação à mão
do usuário (spec) e medições capturadas por probes de auditoria (`tools/audit/probe_*.cpp`, removidos com
a árvore `tools/`; os números medidos permanecem registrados neste guia).

### Bloco XD1/XDO — diferenciacao × linalg (gruppos `xd1_*`, N4=A)

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| derivada componente-a-componente | vetor `(x², sen x, x+1)` → `(2x, cos x, 1)` exato | derivada escalar entra na estrutura vetor/matrix sem perda |
| matriz de funções | `[[sin x, x²],[eˣ,x]]` deriva entrada a entrada | contrato de forma célula-a-célula |
| `differentiate(List)` | AUSÊNCIA estruturada (null) | o canal ESCALAR não desce List (pin XD6a-style mantido) |
| [N4=A] `derive_vector(list,…)` | completa, formas EXATAS, concorda com differentiate escalar elemento a elemento | porta pública vetor-like própria (XDO-01/XDO-02); segunda verdade independente |
| janela numérica | diferença central RACIONAL h=1e-6 confirma d/dx(x²+x)=2x+1@3 e d/dx(x³/3)=x²@−2 | verificação INDEPENDENTE sem reusar `differentiate()` |
| ausências do canal | gamma bloqueia índice 1 ⇒ NotSupported nomeado + parciais preservadas; não-List ⇒ InvalidArgument; lista vazia ⇒ sucesso completo com 0 componentes; puro (C1) | falha nomeada ≠ vazio mudo; determinismo documentado |
| leibniz matricial | d/dt[(Mv)·w] ≡ (M'v)·w + (Mv')·w + (Mv)·w' (expand/expr_equal) | regra do produto completa nas TRÊS parcelas provada |

### Blocos N4=A — `limit_vector` (grupos `xd6_canal_limite_vetor_*`)

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| valores exatos | `(x², x+3, 1/x)` @x→2 → `(4, 5, 1/2)` EXATOS; bate com limites escalarescomponente a componente | MESMO ponto aplicado a todos; rotas distintas confirmam |
| cancelamento e infinito | `(x²−4)/(x−2)`@2 → 4 exato; em +∞: x→PosInfinity, 1/x→0 | cancelamento real 0/0 atravessa o canal sem perder status |
| ausências | `sen(1/x)` (Bounded) bloqueia com NotSupported + parciais; elemento aproximado propaga InvalidArgument; `arcsen(2)` fora do domínio ⇒ NotSupported; não-List/lista vazia como acima | Unknown vira NotSupported nomeado; nunca palpite |

### Bloco XD2 — integral × linalg

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| matriz construída de integrais | primitivas `(t³/3, sen t, −cos t, 3t)` formam matriz; d/dt[dot(matvec(M,v),w)] ≡ dot(matvec(N,v),w) | derivada atravessa a matriz de integrais via `equivalent` |
| cadeia integral→Bareiss | ∫₀¹x²=1/3 e ∫₀²(2x+1)=6 alimentam `det([[1/3,2],[4,6]])=−6` EXATO por Bareiss fracionário; round-trip AST preserva entradas | integral→linalg sem float; comparações racionais exatas |

### Bloco XD3 — solve × complexos (gr-X01/X02/X03)

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| raízes de x²+1 | `complex_number(0, ±1)` — im é coeficiente REAL canônico | gr-X01: antes ia `constant("i")` ('0+ii', |i|=√(i²)) |
| par Cardano ±2i + reais ±1 | biquadrada x⁴+3x²−4 com ClosedFormPolicy::Radicals | caminho `append_imaginary_pair` também em coeficiente real (gr-X01b) |
| discriminante negativo não-quadrado | x²+2 → par ±√2·i com slot im REAL | ALG-03; forma antiga (1/2)√8 colapsa na construção do radical |
| testemunha zera a equação | substituir cada solução + `complex_expand` ⇒ ZERO EXATO em Q(i) (zero tolerância) | gr-X02/X03: Solve→substitute(vetorial)→complex_expand |
| identidades módulo conjugado | |i|=1 exato; z·z̄=1 exato; |z̄|=|z| | consistência pós-gr-X01 |

### Bloco XD4 — integral × integral (gr-X04)

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| faixas aninhadas | ∫₀¹[∫₀ˣ t dt]dx = 1/6 EXATO, status Closed | valor intermediário Expression alimenta a faixa externa |
| rota alternativa | pipeline manual integrate→substitute→FTC reproduce 1/6 | mesma verdade pelas duas rotas |
| borda inferior dependente / ordem trocada | ∫₀¹[∫ₓ¹ y dy]dx = 1/3; permutação de faixas dá x²/2 ≠ 1/6 | ordem das faixas importa (semântica do header) |
| honestidade e limites | integrando não-elementar e^{y²} propaga NotSupported; borda externa simbólica ⇒ ConditionalUnchecked (forma formal x³/6); ranges vazias ⇒ InvalidArgument | ausência STRUCTURED, jamais palpite externo |

### Bloco XD5 — series × transcendentes (gr-X05)

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| `taylor(sin(x²),7)` | corpo x²−x⁶/6 com residual tipado O(x)^7 visível na árvore | composição via derivação formal; `find_bigo` extrai base/ordem |
| `taylor(x·log(1+x),5)` | x²−x³/2+x⁴/3 exatos | produto transcendental |
| residual em vetor truncado | O(...) tipado atravessa componentes | truncate_to_order preserva resíduo |
| derivada coerente com série | d/dx Normal(série sen@5) ≡ Normal(série cos@4) | coerência derivada×séries |
| `compose_series` escala composta | sen∘x² declara O((x²)^5), não O(x)^5 | gr-X05; regressão do contrato antigo (internas COM resíduos = min-order) verificada junto |

### Bloco XD6–XD9 — limites/numérico/LP/matrizes paramétricas

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| limite sobre List | escalar devolve AUSÊNCIA estruturada; controle escalar 9 exato; `limit_vector` sobre o MESMO list devolve (1,4) | pin XD6a do escalar + porta nova N4=A |
| numérico sobre complexos | `n_value(3+4i)` não confiável (ilha aproximada não cobre ℂ, CPL-04); `n_roots(x²+1)` fecha par ±i por fórmula com cotas Rigorous; bisseção de expressão Complex ⇒ NotSupported; n_value com símbolo livre sem rastreio | NUM-04/D-complex-2 fechado no caminho numérico (`append_quadratic_pair` em src/numeric/roots.cpp); ausência onde a ilha não cobre |
| validação cruzada | Simpson confirma ∫₀¹x³/3 = 1/12 dentro da cota e ≤1e-7 da spec | primitiva simbólica consumida como integrando numérico (M1/M2) |
| otimização | `n_minimize` sobre resultado de integrate fecha x*=2 em 1e-6; otimalidade jamais Rigorosa por amostragem | contrato do header |
| LP × integrate | objetivo contendo símbolo (resultado de integrate) ⇒ NotSupported estruturado (MAT-02); LP racional puro segue exato | recusa com canal |
| paramétrico/DEC-51 | charpoly triangular {a,b} FECHA sob Q(átomos livres); substituir autovalores MAT-05 zera exato; diag(7,3) → x²−10x+21; eigensystem publica a,b provados com autovetor (1, b−a) | flip DEC-51/SHC-056: era ausência firme; gate binding só Q(racionais+átomos-livres); pin irmão √2 em linalg_test continua verde |
| sistema alimentado por integral | ∫₀²x³ dx=4 vira entrada; Gauss resolve (1,1) EXATO com unicidade provada | integral→solver com testemunha A·x=b |

### Cenário peco-infinito-quantizacao (partícula na caixa 1D)

Referência Mathematica do usuário convertida ao fluxo da API; física derivada À MÃO e usada só como
verificação independente — nunca como lookup no produto (anti-SOLV-003: pin genérico para a família
inteira, não uma instância).

| Pin | Conteúdo | Por quê |
|---|---|---|
| ODE | ψ''+k²ψ≡0 EXATO via `equivalent` para A,B,k simbólicos | prova a FAMÍLIA ψ=A·sin(kx)+B·cos(kx), não um caso concreto |
| BC(x=0) | `!equivalent(ψ(0), B)` — AUSÊNCIA honesta | GAP DES: sin(k·0)/cos(k·0) não colapsam; quando o motor fechar, golden vira assert positivo |
| BC(x=L)|B=0 | ψ(L)=A·sin(kL) EXATO | colapso estrutural que produz o fator sin(kL) governante |
| solve quantização | sin(kL)=0 Real ⇒ Complete k=nπ/L com integer(n)∧nonzero(L); gerador π·n/L; resíduo ±1e-10 em (n,L)=(3,2),(5,3) via avaliador-host | pin anterior (Unknown+NotSupported) SUPERSEDED pelo sub-lote D (DES-09 fechado) |
| energia simbólica | E(n)=n²/(2L²)·π² vs derivação à mão nos triplos (2,1),(3,2),(5,3) | factories EXATAS; floats só na camada numérica |
| referência decimal | 2π²≈19.739…, 9π²/8≈11.103…, 25π²/18≈13.708… (tol 1e-12 sobre aritmética host) | âncoras decimais independentes |
| ausência numérica | `trusted_value(n_value(E with π))` = nulopt | GAP DES: π declarado ausência em src/numeric/value.cpp |
| normalização | primitiva paramétrica de 1−cos(2nπu) fecha Closed; oráculo F'(u)−f(u)≡0 EXATO; forma literal (2/L)sin²(nπx/L) permanece AUSÊNCIA; quadratura-controle sem π: ∫₀¹sin²x=1/2−sin2/4 within 1e-7; com π não amostra | passos de derivação à mão citados (reescala u=x/L + identidade sen²); localiza o bloqueio especificamente na avaliação de π |

### Matrizes do usuário: def56 / cross39 / series76

Legenda da pinagem: ✅ resolvido correto · ❔ ausência honesta pinada (Unknown/Divergent/Unevaluated);
esperados vêm da derivação à mão do usuário; fechamento futuro de lacuna deve ser MUDANÇA VISÍVEL de
golden. Grupos e conteúdo:

| Grupo | Casos | Nota |
|---|---|---|
| `def56_polinomios_exatos_1_10` | tabela `chk_closed` com 10 integrais de polinômios racionais exatos (incl. limites iguais def56-09 e invertidos def56-10) | todos Closed + racional exato |
| `def56_controles_negativos_50_56` | polo interior CAL-001 (Divergent), polo na borda, sqrt/log fora do domínio, tan[0,π] (CAL-003), PV pedido em 1/x ⇒ PrincipalValueOnly+0 | Closed ou valor aqui seria bug de soundness; def56-56 SAIOU do grupo e virou pin próprio abaixo |
| `xdo07_def56_56_generalizacao_linear` | 1/(x−3/2) em [1,2] ⇒ PrincipalValueOnly + 0 por simetria | [XDO-07/QV2 item 6]: critério é ESTRUTURAL (polo simples interior tratável); geralização linear exercitada (base ax+b com b=−3/2) |
| `def56_propriedades_42_48_a/b` | aditividade, parcialidade (ímpar=0), inversão (soma 0 em Q), ida-e-volta TFC f=x³−x, polo concorde diverge JUNTAS | propriedades algébricas com valores à mão |
| `def56_renomear_captura_39_41` | renomear t/u → ambos 1/3; reordenar operandos; variável de integração NÃO contamina o resultado | def56-39..41 |
| `def56_cross_numerico_49` | integrate ≈ n_integrate dentro de 1e-7 em trio | concordância simbólica×numérica com tolerância EXPLÍCITA |
| `cross39_tfc_leibniz_31_32` | primitiva (t−1)e^t; TFC d/dx∫₀ˣ teᵗdt ≡ xeˣ; log carrega condição de domínio; Leibniz 2x·f(x²)−f(x) pinado por check_dump (forma atual; equiv 1/x exige cancelamento racional D01/D04 — contrato, não bug) | §5 |
| `cross39_impropias_status_10_22` | ∫₀¹ln x=−1 Closed; x^(−1/2)[0,1] DECLARADO Divergent (GAP CPL-11: p<1 converge — recusahonesta≠valor errado); ∫₁^∞ x⁻²=1 fechado pela rota F(+∞)−F(e) ([DEF-INF], SymPy); controles: polo na semi-reta ⇒ Divergent PROVADO, gaussiana √π/2 permanece ausência (CPL-04/DEC-02), ∫₁^∞ dx/x não fecha | statuses das imprópias atuais |
| `cross39_limites_ausencia_section1` | (1−cos x)/x²@0 = 1/2 fechado pela rota geral de líderes [GLD-01 repin]; ∫₀ˣsen em ∞ NÃO publica valor (oscilante, DNE certo); ∫sin√t ausente ⇒ bilateral jamais publica 2/3 (DEC-10 somidade) | limites de integrais |
| `def_eval_logs_e_exponenciais` / `def_eval_racionais` | [DEF-EVAL]: ∫₁²ln x=2log2−1; ∫₀¹eˣ=e−1; ∫₀¹e^{2x}=(e²−1)/2; ∫₂³dx/(x²−1); ∫₀¹x/(x²+1)=log2/2 — todos SymPy 1.14 com decimais mpmath dps=60 citados; controle def56-54 intacto | fechamento simbólico de definidas |
| `def_inf_cauda_exponencial` | ∫₀^∞e^{−x}=1; lim e^{−x}@+∞=0 (regra AFIM isolada); e^{−x²}@+∞ permanece fora da fatia | cauda exponencial |
| `dec34_cauda_parity_def_eval` | ∫₁^∞e^{−x}=exp(−1); ∫_{1/2}^∞e^{−2x}=exp(−1)/2 | [DEC-34/SHC-GAP-A]: cauda +∞ com valor não-racional publica fold_exact(tail−edge) sob is_closed_form; oráculos SymPy + Gauss-Legendre dps=80 (mpmath.quad quebrado no host) |
| `dec34_cauda_residuo_controles` | lim arctan@±∞=±π/2 publicado (FLIP autorizado por DEC-34-R1/R2 — regra arctan_tail); ∫₀^∞dx/(1+x²)=π/2 Closed; GUARDAS QA: log@+∞ e sin@∞ PERMANECEM Unknown (PASSA-A-SER-PROIBIDO) | pin transitório DEC-34-R1 preservado com a condição do flip gravada e EXECUTADA |
| `series76_maclaurin_goldens_a/b` | eˣ, sen, cos, ln(1+x), geométrica, 1/(1+x²)o8; tan, arctan, sinh, cosh, √(1+x) (SER-BIN resolvido), arcsen — alvos independents sympy-verified via poly_rat | §1 |
| `series76_cancelamento_composicao_18_27` | tan−sen = x³/2+x⁵/8 (rota DIRETA); sen²+cos²→1; e^{sen x} com coef. de x³ É ZERO (crítico — dar x³/6 seria S1); ln(cos x)o8; sen(x²)≠(sen x)² | §3/§4 fold_sum sadia |
| `series76_negativos_sonoros_36_41` | ln x/√x/|x|/sen(1/x) SEM série em 0; chata e^{−1/x²}≠0 (S1 evitado); substituição manual fora do raio computa 255 (gap UX-RAD pinado) | recusas sonoras |
| `series76_propriedades_ordem_70_76` | truncate(série@7,5) ≡ poly@5+O(x)^5; derivação/integração termo-a-termo; O(x³)−O(x³)=0 observado (candidata SER-O76, pinado NÃO endossado); x·O(x²) PRESERVA residual | §10 aritmética de O |
| `ser_lau_polos_reais` / `ser_lau_deslocado` | Laurent em zero: 1/x, 1/x², sen x/x (removível), 1/sen x (P0 do tour), cot; polo deslocado 1/(1−x)@1; Bernoulli x/(eˣ−1); controles essenciais/log permanecem null | [SER-LAU]; alvos montados à mão da saída SymPy 1.14 |
| `expansao_ponto_diferente_de_zero` | √x@4 o4; metadado expansion_point fiel; regressão do defeito (termo linear em centro≠0 usava x cru — corrigido para (x−2)); [TRG-03d] eˣ@1 = e·(1+(x−1)+…) com euler() do include direto justificado; controle cos@1 segue null | [SER-BIN]/ponto arbitrário |
| `xdo03_formais_classe_i` / `xdo03_gaps_nomeados` | ∫₀^a 2x dx=a² formal (ConditionalUnchecked) com prova independente Leibniz d/da=f(borda); ∫₀¹∫ₓ^a y dy dx=a²/2−1/6; singularidade cruzada log(a+1)−log(a) com Leibniz de fronteiras móveis; GAP (ii): polo NA borda simbólica recusa NotSupported (guarda de colisão; sinal de 'a' indeciso); status jamais over-pinta Closed | [XDO-03] triagem probe-first (.szwork/probe_xdo03.cpp); disciplina FTC-formal F(b)−F(a) só sob primitiva confirmada + gate CAL-001 + guarda de colisão |

---

## tests/domain_composto_test.cpp — domínio de funções compostas (81 itens)

**Por quê existe.** Os 81 itens de `docs/dominio_variavel.md` viram teste permanente. Tese do doc: o
motor guarda a restrição da FUNÇÃO (log exige argumento > 0) mas não a propaga para o ARGUMENTO
composto: `log(x+1)` desloca, `log(-x)` inverte, `tan(2x)` muda o período. Metodologia BIDIRECIONAL
(como os irmãos CONV-20a/pegadinhas_40_deriv_limit):

- **❌ aceito ⇒ violação de SOUNDNESS**: cada par vira `refuses(...)` explícito (assert que MAIS importa);
- **✅/⚠️ recusado ⇒ incompletude formalizada** como golden `notyet(...)` (ausência ≠ palpite);
- onde NÃO há canal público de domínio, o estado atual é pinado como GAP medido — fechar a lacuna tem
  de ser MUDANÇA VISÍVEL de golden, nunca silenciosa.

Esperados por outro meio (M1): pertença na malha afim decidida À MÃO em aritmética inteira
(a·p+b·q com q>0; 58 pontos por expressão ≥50 exigido pelo item 78); integrais transcendentes contra
ln(2) escrito à mão; identidades racionais provadas por `rational_equivalent` (canon independente do
boolean). Oráculo `evaluable_at`: domínio OBSERVADO pela camada de avaliação, nunca da API sob medição.

| Grupo (scenario) | Itens | O que fixa |
|---|---|---|
| `dominio_tabela_afim_log_itens_1_a_5` | 1–5 | malha afim log(ax+b) bate com a fórmula à mão (x>−b/a se a>0; x<−b/a se a<0) em pontos exatos — pega erro de SENTIDO e de DESLOCAMENTO |
| `dominio_tabela_afim_sqrt_arcsin_reciproco` | 15,22+,item doc | mesmas malhas para sqrt (borda INCLUÍDA >=0), arcsin (intervalo encolhe/desloca), 1/(ax+b) (polo EXCLUÍDO) — "se só log for tratado, é SOLV-003" |
| `dominio_amostragem_casos_especiais_itens_6_a_11_79` | 6–11,79 | log(x²): x≠0 (não x>0); log(x²+1): todo R; log(x²−4): \|x\|>2; log(1−x²); log(abs(x)): x≠0; log(log(x)): x>1; composto log(sqrt(x−3)): x>3 |
| `secao1_canal_publico_de_dominio_inexistente` | 1–4,14–28 | `domain_restrictions` devolve VAZIO para expressões compostas — capacidade-inexistente pinada como GAP (só cobre denominadores racionais, src/algebra/rational.cpp) |
| `restricoes_racionais_reportadas_itens_18_a_29` | 18–21,28,29 | o que o canal REALMENTE reporta hoje: !=(x,2) exato; x²−1≠0 não factorizada; 1/(x²+1) reporta vacuosamente (ambiguidade U3 refinada); cos(x)≠0 publicar; tan(2x) SEM restrição (pegadinha do período inaobservável) |
| `sampling_soundness_das_restricoes_item_78` | 78 | soundness por amostragem: pontos dentro avaliáveis, anuladores recusados; x=1 devolve AUSENCIA (não palpite) |
| `dom_invariancia_renomear_e_espelhamento_itens_77_80` | 77,80 | invariância x→z; espelhamento dom(log(−x))@t == dom(log(x))@−t em 21 inteiros |
| `substitute_transporta_condicao_itens_34_35_81` | 34,35,81 + DEC-05/COR-05 | substituição GUARDADA transporta a condição: pos(x)→positive(x+1) (desloca), →positive(−x) (inverte); condição por substitute coincide estruturalmente com domínio direto; x:=1 sob nonzero(x−1) cai no veto ⇒ AUSENCIA explícita |
| `prep_mesa2_shc158_guard_false_hypothesis` | SHC-158 | baseline MEDIDO: positive(x−1) com x→1 PUBLICA positive(add(1,−1))=Positive(0) sem sinal (contraste: Nonzero colapsa; pow(0,−k) pego pelo guard SHC-138v2); marcador PENDENTE pós-arbitragem (`kPrepMesa2LandadoDomGuard`) — decisão-do-dono op-A/op-B registrada |
| `derivadas_argumento_composto_itens_36_a_38` | 36–38 | d/dx log(x+1)=1/(x+1) provado por canon independente; log(−x) fecha em 1/x com SINAL (−1/x explicitamente RECUSADO); d/dx log\|x\| sem hipótese = ausência; com positive(x) devolve 1/abs(x) (golden incompleto); U2/F4: differentiate devolve Expression pelado — condição se perde |
| `primitivas_logaritmicas_itens_39_a_42_known_defect` | 39–42 | [KNOWN-DEFECT:DOM-001] ∫1/(x+1)=log(x+1)+C com nonzero(x+1) — falta log(abs(…), família CAL-003/DEC-11A; dumps pinados por check_dump; 39==40 consistente; 1/(2x+3) fator 1/2 + nonzero(x+3/2); 1/(1−x) com o SINAL menos presente |
| `integrais_recusas_de_intervalo_itens_45_46` | 45–46 | log(−x)[−1,1], log(x)[−1,1], log(x+1)[−2,−1] ⇒ Unevaluated+NotSupported estruturado, nunca valor |
| `integrais_definidas_na_fronteira_itens_45_46` | 45–46 | ∫[−1,0]log(x+1)=−1 EXATO (borda É o ponto fora do domínio); ∫[−2,−1]log(−x)=2ln2−1 contra ln2 à mão (tol_numeric); 1/(x+1)[−1,0] DIVERGENTE declarado; controle [0,1] log(x+1) mesmo valor por simetria |
| `limites_de_log_ausencia_honesta_itens_43_44` | 43–44 | limites bilaterais/unilaterais de log = Unknown honesto (doc aceita ❔ ausência; valor errado não); contraste log(x²)@0 bilateral |
| `series_log_itens_47_48` | 47–48 | ln(1+x) coeficientes à mão (x−x²/2+x³/3−x⁴/4, serial exacto); residual presente mas RAIO (−1<x≤1) sem campo em SeriesData (gap U5); log(x) sem Taylor em 0 (normal nula) |
| `solve_recusas_procedenciadas_secao_5` | 66–72,75,76 | transcendentais recusam com SolveProvenance NotSupported (canal DEC-15/A5); valores corretos DOCUMENTADOS no comentário (ex.: item69 log(−x)=1 tem raiz negativa legítima x=−e); controle POLINOMIAL x²=4 publica ±2 — a recusa é por FORMA, não solver morto; raiz verificada por substituição exata (M1) |
| `solve_identidades_no_ponto_excluido_itens_73_74` | 73–74 | identidade racional carrega nonzero(x−1), NUNCA publica x=1, status ≠ Complete ("todo R" seria ❌) |
| `equiv_recusas_sem_hipotese_itens_49_a_62` | seção 4 ❌ | refuses: log(x²)=2log(x) sem hipótese; exp(log(x))=x; sqrt(x²)=x; log(exp(x)) real; x/x=1 e (x²−1)/(x−1)=x+1 pelo boolean ESTRITO (contrato D01) |
| `equiv_provas_com_hipotese_secao_4` | seção 4 ✅/⚠️ | proves: log(xy) com AMBAS positivas; log(1/x) bajo greater(x,0); exp(log(x+1))=x+1 com condição COMPOSTA fornecida à mão; sqrt((x−1)²) sob positive(x−1) (regra não vive só no símbolo literal); sin(arcsin(2x)) bajo intervalo ENCOLHIDO −1<2x<1; tan(arctan(x+1)) incondicional |
| `equiv_incompletudes_notyet` | ⚠️-recusado | notyet: log(x²)=2log(x) DEVERIA passar com x>0; inferência de condições compostas ("sem inferencia neste estagio"); produto de radicais; arcsin(sin(x)) direção inversa; refuses: log(xy) com APENAS positive(x) (sound-ESTRICTA) |
| `equivalencia_racional_com_dominio_itens_61_62` | 61–62 | porta aditiva DEC-01(B): x/x=1 PROVA com nonzero(x) VIAGANDO; (x²−1)/(x−1)=x+1 sob nonzero(x−1) do fator CANCELADO; cancel_with_domain mantém forma+restrição JUNTAS |
| `consistencia_entre_rotas` | seção final | round-trip d/dx∫ = f na família log; refine vs equivalent concordam sob x>0; DRIFT entre rotas medido e HONesto: solve recusa, limit não sabe, integrate condiciona — nenhuma rota publica valor errado; risco de divergência (3 implementações do domínio) registrado |
| `usabilidade_gaps_medidos` | seção final | U1: condições saem como predicado POSITIVE/NONZERO AST-ish (melhorar = mudança visível); forma legível greater(x,−1) EXISTE no tipo mas o motor não a emite; F4: condição chega junto em substitute/cancel/rational_equivalent/solve/integrate e PERDE-se em differentiate/limit-log |

O `report` final declare o estado: "suíte verde com gaps/incompletudes pinados e 1 KNOWN-DEFECT
reportado" (DOM-001).

---

## tests/integration_pair_suites_test.cpp — COB-02 integração por par de módulos

**Por quê existe.** Suítes de INTEGRAÇÃO POR PAR conforme docs/TODO.md §COB (COB-02): cada cenaRIO
conecta dois módulos e exige convergência entre eles, com segundo meio independente — "a saída do
solver nunca julga a si própria". Metodologia M1 com derivações nos comentários (raízes/Vieta por
aritmética inteira à mão; coeficientes pela forma fechada c_k=(−1)^k/(k!(2k+1)) confirmado por SymPy
1.14). PROCEDURAL NOTE (M5): no external oracle runs at test time — SymPy/mpmath values computed BEFORE and cited
by provenance (precedent BUG-21/BUG-05c/RAD-01). The single external gate `net_external_verify` was retired
by owner decision, so this rule is now the only mechanism there is.

| Grupo (`run(...)`) | Par | Cobertura |
|---|---|---|
| `cob02_par_solve_algebra_residuo_exato` | solve↔algebra | núcleo |
| `cob02_par_solve_algebra_vizinhos` | solve↔algebra | vizinhos estruturais/fronteiras |
| `cob02_par_solve_algebra_parametrico` | solve↔algebra | família paramétrica |
| `cob02_par_solve_algebra_recusas_nomeadas` | solve↔algebra | recusas com canal (M3) |
| `cob02_par_integra_serie_coefficients` | integrate↔series | FTC-FORMAL SER-CROSS-I |
| `cob02_par_integra_serie_vizinhos` | integrate↔series | renomear/escala/ordem o8 |
| `cob02_par_integra_serie_ausencias` | integrate↔series | ausências com canal |
| `cob02_par_limits_ponto_simbolico_ausencia` | differentiate↔limits (INT-PAR(b)) | ausência pineada + REPIN-OBRIGATÓRIO |
| `shc100_canal_conditions_um_polo_uma_forma` | integrate (canal de condições) | SHC-100 |
| `shc100_vizinhos_forma_nao_zero_preservada` | integrate | SHC-100 vizinho |
| `shc100prep_spec_*` (dedup / ausencia_estrita_zero / determinismo) | integrate | specs canônico-INDEPENDENTES sob QUALQUER vencedor da arbitragem |

### Par (1) solve ↔ algebra

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| núcleo | x²−5x+6=0 → Complete; raízes {2,3} fatoração À MÃO (x−2)(x−3); resíduo EXATO zero substituído na equação original; degree==2 e factor_list com 2 fatores | canal de procedência lido ANTES do valor (DEC-15); comparação estructural em Q sem epsilon (M2); grau×contagem anti-falsa-completude (SOLV-D1/SM-1); Vieta soma=5 produto=6 conferido À MÃO por mecanismo distinto |
| vizinhos estruturais | renomear t, permutar operandos (6−5x+x²), trocar sinal global conservam zero-set {2,3} | leitura não depende do átomo, ordem canônica nem sinal |
| vizinho escalado/deslocado | 4x²−5x+6 → par conjugado parte real 5/8, imaginários opostos, disc=−71 À MÃO (ROAD-009); (x−3)²−1 → {2,4} resíduo exato | restrição segue o ARGUMENTO, não o símbolo nu |
| fronteira raiz dupla | (x−2)² → UMA solução multiplicidade 2 provada por square_free + disc=0 | multiplicidade não vira duas soluções nem desaparece (SOLV-D1) |
| fronteira líder nulo | 0·x²−5x+6 degrada para linear: única raiz 6/5 (5x=6 à mão) | sem completude quadrática falsa |
| paramétrico | x²−a·x=0 publica {0,a} COM e SEM positive(a); especialização a=5/2 ⇒ {0,5/2} exatos; conditions VAZIAS legítimas (denominador constante 2 — DEC-09=A não exige hipótese; publicar hipótese supérflua enfraqueceria) | parametrismo conferido por instantiação concreta |
| recusas nomeadas | sin(x)=0 NÃO é Complete nem proven_empty (família n∈ℤ fora da face, BUG-13/DEC-S1=A); identidade trivial x²+0=x² não vira "sem solução provado" (DEC-15/BUG-17); sqrt(x)=3 ⇒ {9} Complete com conditions vazias (hipótese decidida por ARITMÉTICA literal, precedente RAD-01); radicando negado sqrt(−x)=3 ⇒ {−9} Complete sem condições | ausência/recusa é AFIRMAÇÃO com canal distinguível |
| GAP medido | resíduo em x=−9 fica `pow(9,1/2)-3` (check_dump): matematicamente zero, mas fold de radical Adiado por DEC-17/COB-05 — quando landear, o golden vira zero exato e DEVE ser repinado no mesmo lote | pretender "zero exato" agora reivindicaria capacidade não landeada |

### Par (2) integrate ↔ series (SER-CROSS-I)

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| núcleo | série de e^{−x²} o6 → `integrate_series`: ordem do resíduo sobe +1; F'(x) reproduz o integrando COEFICIENTE A COEFICIENTE; termos x−x³/3+x⁵/10 pela forma fechada c_k=(−1)^k/(k!(2k+1)) (SymPy 1.14 confirma); F(0)=0 exato | FTC-FORMAL conferida por derivação+diferença (mecanismo distinto de comparar dumps); constante da primitiva escolhida declarada, nunca perdida |
| vizinhos | variável renomeada reproduz; e^{−4u²} dá −4/3 e 8/5 (4^k em cada termo, à mão); ordem o8 adiciona −x⁷/42 e ancora F(1/2)=4133/8960 EXATO em Q | átomo nem escala podem ser absorvidos em silêncio; âncora racional independente de avaliação numérica; teto o8 por custo conhecido (SER-HANG ~4,7×/ordem; o10+ estoura — nunca fingido como coberto) |
| ausências | polo simples u⁻¹ ⇒ ausência (log fora da família — gap SER-CROSS-I); coeficiente não-racional e^{a·x} ⇒ ausência honesta; expansão em ∞ identificada (at_infinity) e integração retorna AUSÊNCIA; ordem negativa REJEITADA (EXPECT_REJECT); integrar na série já-no-teto (o64) ⇒ recusa nomeada ao somar +1; ordem 0 devolve AUSÊNCIA distinguível da recusa | dois contratos diferentes, ambos afiançados; ausência ≠ palpite |

### Par (4)/INT-PAR(b) — limites em ponto simbólico (REPIN-OBRIGATÓRIO)

| Caso | Entrada → esperado | Por quê |
|---|---|---|
| ponto simbólico | (x²−a²)/(x−a) x→a e vizinho x→−a: Unknown honesto hoje; VALOR CORRETO anotado na descrição (2a / −2a) para repin | enquanto INT-PAR(b) não existe, a ausência jamais pode aparecer como 0 nem sucesso (M3/A5); permanecer afirmando AUSÊNCIA depois do land seria golden defasado |
| controle concreto | (x²−4)/(x−2) x→2 fecha em 4 (=2·2 à mão) | prova que a ausência é sobre o alvo SIMBÓLICO, não a técnica |
| quociente-diferença | sen/e^x em h→0: Unknown hoje; valores corretos cos(x)/eˣ anotados | copiar a resposta de differentiate() seria FABRICAR o limite |
| controle squeeze | sen(x)/x@0 fecha em 1 pela rota geral GLD-01 | garante que os Unknown refletem lacuna real, não motor mudo |

### SHC-100 — canal de condições canônico: um polo, UMA forma

Defeito-medido (auditoria ciclo-15-p2): V-F1 publicava `nonzero(add(x,0))` enquanto V-C1 publicava
`nonzero(x)`; V-C3 publicava AMBAS simultaneamente. O VALOR nunca muda — só a forma publicada
(drift-zero medido no PACKAGE). Mecânica fix-forward: checks dependentes do canon imprimem PENDENTE
(`kShc100FixLandado==false`) e flipam para assert-duro no commit-do-land; deterministas (valor
log(x), ∫log x, spec iii) são assert-duros porque passam hoje em QUALQUER estado.

| Spec | Propriedade |
|---|---|
| (i) dedup-de-classe | nenhum polo duas vezes sob formas distintas (corpus de 5 integrais com polos 0/±1/log pura); vale sob QUALQUER canon |
| (ii) ausência-estrita-zero | nunca `nonzero(add(x,0))` quando `nonzero(x)` é a forma da mesma classe, em qualquer rota |
| (iii) determinismo C1 | mesma entrada → MESMA sequência de condições (já vale hoje; controle anti-regressão) |
| vizinhos | ∫1/(x+1) publica o polo na forma canônica da casa (Add põe constantes primeiro — pin de string seguindo domain_composto_test.cpp); ∫1/(x²+x) tem polos {0,−1} em DUAS condições canônicas sem duplicatas |

---

## Como rodar

```bash
cmake -S . -B build && cmake --build build
ctest --test-dir build -R math_cross_domain --output-on-failure   # família inteira
build/symmath_math_cross_domain cross_domain                      # binário direto
```

Nomes de suíte/família e alvos ctest são âncoras (R2/R3): o filtro `cross_domain` vem da linha
`SYM_MATH_REGISTER(name, family, fn)` no fim de cada arquivo combinado com o `foreach(add_test …)`
do CMakeLists — mudou um sem o outro = portão vermelho imediato.