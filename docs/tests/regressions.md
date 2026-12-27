# Domínio regressions — Guia de Testes

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: “decisões pendentes” referidas aqui já foram formalizadas em D-01…D-20 (`Decisoes.md` §8) — casos viram pin de ausência.

Este guia documenta a família **`regressions`**: as três frentes da "rede de testes" da missão
`symmath_net_regression` — regressão permanente dos achados auditados (o arquivo bruto
evidenciário `docs/audit/failures.jsonl` foi removido junto com `docs/audit/**`; cada achado que ele
carregava permanece documentado NESTE guia, que passa a ser o registro), propriedades matemáticas como
LEIS verificadas em múltiplas famílias (guards permanentes contra regressões pontuais) e a rede de
funções abstratas (o que a API hoje expõe vira teste com valor; o que ainda não existe vira caso
esperado-AUSÊNCIA ligado ao ID da decisão). O princípio unificador, declarado
nos cabeçalhos: **nenhum esperado foi ajustado para passar** — onde o HEAD é honestamente Ausente (S5),
o teste pinna a AUSÊNCIA (comportamento legítimo), nunca um valor aspiracional. A metodologia segue
`tests/CONVENTIONS.md` (M3: recusa/ausência é AFIRMAÇÃO; A5: status/procedência antes de valor).

Todos estes arquivos compilam no binário **`symmath_net_regression`** e rodam sob o alvo ctest
**`net_regressions`** (`ctest -R net_regressions`), filtrando pela família `"regressions"`.

## Registered suites

> **Rewrite status (post-`7febeaa`).** None of the three files below exist, and their binary
> `symmath_net_regression` with its entry point `tests/runner_net_regression.cpp` was removed; restoring
> that binary is queued work. The EXTERNAL gate `net_external_verify` is a separate matter: it was retired
> by owner decision (no Python, no JSON Lines) and will NOT come back — cases are judged in process only.
> The regression knowledge in this document remains valid input for that front. NOTE: the raw evidence
> file `docs/audit/failures.jsonl` was removed together with `docs/audit/**` by owner decision — this guide
> is now the only place those findings are written down.

| Nome `SYM_MATH_REGISTER` | Família | Arquivo | Alvo ctest |
|---|---|---|---|
| `abstract_functions_net` | regressions | `tests/abstract_functions_net_test.cpp` | `net_regressions` |
| `regression_failures` | regressions | `tests/failures_regression_test.cpp` | `net_regressions` |
| `properties_net` | regressions | `tests/properties_test.cpp` | `net_regressions` |

---

## tests/abstract_functions_net_test.cpp

**Propósito:** frente 5 da rede — FUNÇÕES ABSTRATAS sobre a fatia já landeada (DEC-A=A1 QV2-7..10,
ABSTRACT-S2F P1–P4 em `src/core/assumptions.cpp` + seat de cadeia em `differentiate`). Regra da missão:
NÃO inventar superfície. Cada grupo nomeia o ID da decisão exercitada; quando uma decisão pendente
landear, o mesmo arquivo muda de "ausência" para "valor" sem reescrever o esqueleto do teste.

### Grupo `abstrata_regra_da_cadeia_coeficiente_interno_aparece_dec_a_a1`
Por quê: a regra da cadeia precisa aparecer na ESTRUTURA hoje (fator da cadeia presente + operador
derivada presente). Quando um canal de notação f′ amadurecer, o esperado nominal entra sem mudar o
esqueleto.

| Entrada | Esperado | Por quê |
|---|---|---|
| `d/dx f(2x)` | fator `2` E operador derivada presentes nos args | d/dx f(2x) = 2·D[f](2x): coeficiente interno da cadeia |
| `d/dx f(x²)` | carrega o fator `2x` | cadeia aninhada |
| `d/dx f(eˣ)` | carrega `exp(x)` como fator | cadeia compostível |

### Grupo `abstrata_sem_colapso_indevido_f_x_f_y_f_xy_f_g`
Por quê: soundness de identidade abstrata — funções abstratas NÃO podem fundir por álgebra apressada.

| Par | Esperado | Por quê |
|---|---|---|
| `f(x)·f(y)` vs `f(x·y)` | NÃO equivalente | produto de funções não colapsa |
| `f(x)` vs `g(x)` | NÃO equivalente | identidades distintas nunca fundem |
| `f(x)` vs `f(x)` | equivalente | reflexividade (controle positivo) |
| `f(x)+f(y)` vs `f(x+y)` | NÃO equivalente | soma também não colapsa |

### Grupo `abstrata_avaliacao_numerica_em_ausencia_dec_07_f10`
Por quê: M3 — ausência numérica tipada, nunca zero mágico:

| Consulta | Esperado | Por quê |
|---|---|---|
| `n_value(f(x), 30).trustworthy()` | false | bound Unknown — sem aproximação confiável |
| `trusted_value(approximation)` | `std::nullopt` | nullopt TIPADO no lugar do zero silencioso |
| `approximation.exact()` | false | estimativa nunca se promove (F10) |

### Grupo `abstrata_limite_sobre_funcao_abstrata`
Por quê: `lim f(x)/x @0` é Unknown — o motor não chuta L'Hôpital sobre átomos:

| Entrada | Esperado | Por quê |
|---|---|---|
| `limit(f(x)/x, x→0)` | `LimitStatus::Unknown` ou não-resolvido | ausência honesta (sem valor inventado) |

### Grupo `abstrata_predicado_contraditorio_recusado_even_sin_abstract_s2f`
Por quê: predicados contraditórios com o catálogo são RECUSADOS na entrada com motivo nomeado — a
paridade das funções nativas é CONHECIDA ([ABSTRACT-S2F P1/P4]):

| Entrada | Esperado | Por quê |
|---|---|---|
| `Assumptions{even(sin(x))}` | EXPECT_REJECT | sin é ímpar no catálogo — even(sin) contradiz fato conhecido |
| `Assumptions{odd(cos(x))}` | EXPECT_REJECT | cos é par no catálogo |

O grupo invoca ainda os gates S2B da integral simétrica (abaixo, divididos para caber no portão de
comprimento ≤30 linhas):

| Entrada | Esperado | Por quê |
|---|---|---|
| `∫[-1,1] f dx` com `odd(f)` declarado | `Closed`, valor `0` | gate S2B estrutural: a hipótese fecha a integral de ímpar em intervalo simétrico |
| mesma integral SEM odd(f) | não-Closed ou valor nulo | sem hipótese, AUSÊNCIA — nada de chute por simetria |
| `∫[-1,1] f(2x) dx` com odd(f) | não-Closed, OU ausente, OU 0 | composição f(2x) não é 'variável-própria/a·x': guarda conservadora |

### Grupo `abstrata_placeholders_de_decisoes_pendentes_nao_inventar_superficie`
Por quê: casos esperado-AUSÊNCIA ligados a decisões pendentes — aqui só se registra a ausência atual:

| Entrada | Esperado | Por quê |
|---|---|---|
| `Assumptions{nonzero, positive(abs(x)), real}` | size == 3 | superfície atual: differentiable NÃO existe como PredicateKind (DEC-C fase 3) |
| `differentiate(f(x), x)` | nó introspectável: `is_derivative_operator` e `total_order()==1` | D[] público permite inspecionar ordem via API |

---

## tests/failures_regression_test.cpp

**Purpose:** front 1 of the network — the permanent regression of the audited findings. The raw evidence
file (`docs/audit/failures.jsonl`) is gone; the findings themselves are the table below.
Cada grupo nomeia o ID do achado original e cobre (a) a instância ORIGINAL da falha e (b) os VIZINHOS
que a auditoria não cobriu (ordem de termos trocada, termo ausente, sinal invertido, parâmetro
simbólico). Os casos "fixed-verified" no jsonl foram replays @d980b5c/7f74405; aqui viram guardas: se o
motor regredir, este arquivo FALHA. Política do cabeçalho: nenhum esperado foi ajustado para passar.

### Grupo `solv_001_regressao_vizinhos_b_ausente_ordem_sinal_parametro`
Por quê: SOLV-001 (S1, corrigido em d980b5c) — `solve(x²+z−4=0)` devolvia raízes de `x²+x−4=0` porque o
slot B AUSENTE era preenchido com coeficiente 1. Seis instâncias cobrem a original e vizinhos:

| Instância | Esperado | Por quê |
|---|---|---|
| original `x²+z−4=0` | `Complete` não-vazio | a falha original não pode retornar |
| ordem trocada `z+x²−4=0` | `Complete` não-vazio | vizinho de ordem |
| sinal invertido `4−z−x²=0` | `Complete` não-vazio | vizinho de sinal |
| só c paramétrico `x²+c=0` | `Complete` não-vazio | parâmetro constante único |
| linear `b·x+c=0` | `Complete` não-vazio | linear paramétrica completa |
| linear `b·x=0` | `Complete` não-vazio | c ausente (o slot que causava a falha) |

Soundness in-process closes only for exact roots; parametric residuals (sqrt) do not close here and stay
REGISTERED in the case summary rather than being faked as checked (M5: in-process judging only, since the
external oracle gate was retired by owner decision).

### Grupo `solv_001_vizinhos_raizes_exatas_fecham_por_substituicao`
Por quê: quando o parâmetro SAI da equação, as raízes fecham por substituição EXATA (M1 — residual
reduzido a zero estrutural, não aproximado):

| Entrada | Esperado | Por quê |
|---|---|---|
| `x²−4=0` | exatamente 2 soluções {-2, +2}; cada raiz substitui o polinômio a zero exato | o polinômio que a falha original confundia com `x²+z−4`; multiconjunto colapsado por D2 |

### Grupo `solv_002_regressao_lider_simbolico_publica_nonzero_a`
Por quê: SOLV-002 (S2, corrigido) — Bhaskara simbólica sem assumptions publicava `Complete` silencioso.
Contrato atual: líder simbólico publica a condição `Nonzero(a)` — o status reflete o espaço genérico
(A5: status antes de valor):

| Entrada | Esperado | Por quê |
|---|---|---|
| `a·x²+b·x+c=0` | raízes presentes + `Nonzero(a)` publicada | condição do líder explícita |
| `a·x²=0` | raízes presentes + `Nonzero(a)`, sem o `-1/a` espúrio | variante extraneous original — o espúrio sumiu; dupla {0,0} em forma não-colapsada (semântica D2) |

### Grupo `solv_d1_regressao_identidade_sem_solucao`
Por quê: SOLV-D1 (S2) — a identidade `x²+2x+1=(x+1)²` devolvia `proven_empty()==true`: "vazio provado"
era mentira — o conjunto-solução são TODOS os x, não nenhum. Correção: ausência honesta (lista vazia
SEM fact provado), nunca FACT de insolvência:

| Entrada | Esperado | Por quê |
|---|---|---|
| `x²+2x+1=(x+1)²` | `!proven_empty()`, lista vazia | silêncio honesto ≠ prova de insolvência |
| vizinho ordem trocada `(x+1)²−x²−2x−1=0` | mesma ausência honesta | vizinho de ordem incluído |

### Grupo `equ_001_regressao_colapso_pitagorico_de_sinal_trocado_propagacao_simplify`
Por quê: EQU-001 (S1, corrigido em 7f74405) — `sin²−cos²` colapsava para +1 (ramo pitagórico sem
checagem de sinal). Além da recusa na instância original, os VIZINHOS legítimos precisam CONTINUAR
provados — a correção não pode ter quebrado o caminho bom:

| Entrada | Esperado | Por quê |
|---|---|---|
| `equivalent(sin²−cos², 1)` | FALSE | é −cos 2x, nunca 1 |
| `equivalent(sin²−cos², −cos(2x))` | TRUE | forma correta continua provada |
| `equivalent(cos²−sin², cos(2x))` | TRUE | vizinho ordem trocada |
| `equivalent(sin²+cos², 1)` | TRUE | pirâmide completa (controle) |
| `simplify(sin²−cos²)` | ≡ −cos(2x); `full_simplify` nunca cai em racional errado | propagação pela cadeia de simplificação |

### Grupo `equ_hyp_001_regressao_ramo_hiperbolico_cosh_primeiro`
Por quê: EQU-HYP-001 (S1, corrigido) — ramo hiperbólico cosh-primeiro caía em `doubled` onde deveria
ser −1. Construção controlada na ordem que disparava (flatten_add não reordena) + consistência transitiva:

| Entrada | Esperado | Por quê |
|---|---|---|
| `equivalent(−cosh²t+sinh²t, cosh(2t))` | FALSE | confusão corrigida não pode retornar |
| `equivalent(−cosh²t+sinh²t, −1)` | TRUE | o MESMO lado é provado pela rota legítima (consistência interna) |
| `equivalent(cosh²t−sinh²t, 1)` | TRUE | controle circular preservado |

### Grupo `equ_002_n1_regressao_expoente_zero_sem_nonzero_base`
Por quê: EQU-002 (S1 → decisão N1) — `pow(x,0)≡1` SEM assumptions seria unsound (0⁰). A dupla cobre os
dois lados do contrato (eco do DEC-09=A em core_integrity):

| Entrada | Esperado | Por quê |
|---|---|---|
| `equivalent(x^0, 1)` / base composta `(x+y)^0` | ambos FALSE | 0⁰ fora do domínio — ausência honesta |
| `equivalent(x^0, 1, {nonzero(x)})` | TRUE | N1 dupla: sob Nonzero(x) vale e o motor prova |
| `equivalent(0^0, 1)` | FALSE | controles F6e/F6f: literais 0⁰ seguem recusados |

### Grupo `cal_001_regressao_polo_interior_na_definida`
Por quê: CAL-001 (S1, corrigido em d980b5c) — `integrate_definite` atravessava polo interior declarando
`Closed`. Agora o status descreve o CAMINHO, e rotas diferentes concordam:

| Variante | Esperado | Por quê |
|---|---|---|
| `x^-2`, `x^-4`, `x^-3`, `(2x+3)/(x−1)²` em [−1,1] | `Divergent` ou `PrincipalValueOnly`, nunca Closed; sem VALOR publicado | polos interiores impedem fechamento |
| `1/x` em [−1,1] | `PrincipalValueOnly` | distingue o caminho PV (nem Divergent nem Closed) |
| `x^-2` em [1,2] | `Closed`, valor `1/2` | vizinho POSITIVO: polo fora do intervalor fecha com valor exato — a correção não transformou integrais convergentes em falsos divergentes |

### Grupo `cal_003_regressao_condicao_nonzero_cos_em_tan`
Por quê: CAL-003 (S2-candidato, corrigido) — `integrate(tan)` sob domain=Real devolvia conditions VAZIAS
enquanto os irmãos Pow⁻¹ recebiam nonzero. Regressão: a condição voltou:

| Entrada | Esperado | Por quê |
|---|---|---|
| `∫tan(x)dx` (domain Real, sem constante) | `Closed` + condição `Nonzero(cos(x))` | coerência com os irmãos 1/x^k |
| `∫1/x dx` (controle) | conditions não-vazias | irmão segue publicando condição |

### Grupo `cal_002_convencao_dec_10_sqrt_bilateral_muda_quando_dec_04_a_landear`
Por quê: convenção DEC-10 temporária pinada em golden — `limit(sqrt(x), x→0)` bilateral publica
`Exists 0` ignorando domínio lateral. NÃO é defesa a defender: é a convenção DECLARADA até DEC-04/A. O
teste fixa a convenção ATUAL para que a troca futura seja deliberada (não acidental):

| Entrada | Esperado | Por quê |
|---|---|---|
| `limit(sqrt(x), x→0)` bilateral | `Exists`, valor `0` | flip previsto está documentado |
| `limit(1/(x−1), x→1)` | `DoesNotExist` | o que já é honesto hoje: polos de razão mantêm DoesNotExist (paridade H10 11/11) |

### Grupo `cal_s5_lim_doc_001_ausencias_honestas_s5`
Por quê: ausências honestas pinadas como comportamento, não como gaps silenciosos. Se um dia virarem
valores, o teste avisa para ATUALIZAR o esperado (deliberação):

| Entrada | Esperado | Por quê |
|---|---|---|
| `limit(1/x², target nulo)` | `Unknown`, não-resolvido | LIM-DOC-001: doc vs impl — risco de usage-confusion registrado |
| `limit(1/x², positive_infinity())` | `Exists`, valor `0` | o alvo Extended funciona — as duas rotas divergem de propósito |
| `limit(\|x\|/x, x→0)` | nunca `Exists` | CAL-S5: oscila entre ±1; Could-ser-DoesNotExist, mas Bounded/Unknown são ausências honestas |
| `differentiate(\|2x\|, x)` | registro de ausência | CAL-S5 H-diff-abs: diff_abs sem regra de composição — sem valor inventado |

---

## tests/properties_test.cpp

**Propósito:** frente 3 da rede — PROPRIEDDES MATEMÁTICAS como guards permanentes. Não testa casos
isolados, mas LEIS: ida-e-volta, simetria/transitividade, idempotência, linearidade, aditividade/
inversão de integrais definidas, derivação termo a termo de séries, comutação com renomear variável e
concordância `integrate_definite ≈ n_integrate`. Cada lei é verificada em múltiplas famílias (polinômios,
trig, exponencial) para que uma correção pontual não escape por ter testado só um caso.

### Grupo `propriedade_derivada_integral_ida_e_volta`
Por quê: Lei 1 — d/dx ∫f = f e ∫ d/dx f = f (+C sob política nomeada). Verificada nas famílias
polinômio `x³+2x`, trig `sin(x)` e exponencial mista `x²eˣ+sen x`. Para cada família: a primitiva
derivada confere com f, e (quando ambas resolvem) o valor definido [0,1] ≡ F(1)−F(0) da primitiva —
mesma resposta por rotas diferentes. Casos adicionais:

| Entrada | Esperado | Por quê |
|---|---|---|
| `∫₀¹(x²eˣ+sen x) dx` | `Closed`, ≡ `e−1−cos(1)` | ALVO INDEPENDENTE [DEF-EVAL]: SymPy integrate(dps60 mpmath no evidence); formas simbólicas fechadas têm alvo explícito dedıcado |
| `∫ d/dx(x²) dx` (política default) | `has_free_constant == true` | ConstantPolicy::NamedConstant publica a constante livre explicitamente |

(O helper `[DEF-EVAL repin]` exige NORMALIZAÇÃO pública das bordas para comparar rotas — cos(0)/exp(0)
não dobram fora do motor — por isso resultados racionais dobráveis comparam F(1)−F(0) e formas simbólicas
vão ao alvo dedicado.)

### Grupo `propriedade_expand_factor_fecham_um_no_outro`
Por quê: Lei 2 — fechamento Alg/CAN: `expand(factor(p)) ≡ p` e `factor(expand(p)) ≡ factor(p)` sobre
três polinômios: `(x+1)²(x−2)`, `x⁴−1`, `x²+2x+1`. Um fechador que regredisse para o outro ficaria
visível imediatamente.

### Grupo `propriedade_simetria_e_transitividade_de_equivalent`
Por quê: Lei 3 — `equivalent` é SIMÉTRICO e TRANSITIVO sobre pares amostrados:

| Par | Checado |
|---|---|
| pitagórica `sin²+cos²` vs `1` | forward==backward; par provado |
| binômio `(x+1)²` vs `x²+2x+1` | idem |
| diferença de cubos `x³−y³` vs `(x−y)(x²+xy+y²)` | idem |
| ângulo duplo negativo `−cos(2x)` vs `sin²−cos²` | idem |
| cadeia `A≡B, B≡C ⇒ A≡C` (trig/constantas) | transitividade verificada |
| adversarial: `sin²−cos²` vs `1` | par falso continua falso — sem contaminação por composição |

### Grupo `propriedade_simplify_full_simplify_idempotentes`
Por quê: Lei 4 — simplify é IDEMPOTENTE: aplicar duas vezes não muda o resultado. Expressões:
`sin²+cos²`, `sin²−cos²` (família EQU-001), `(x+1)³`, `x/x` (D01), `(x²−1)/(x−1)` — cada uma checada
para `simplify` e `full_simplify` (equivalência OU dump byte-idêntico entre as duas aplicações).

### Grupo `propriedade_linearidade_do_derivador`
Por quê: Lei 5 — derivação é LINEAR: d(af+bg) = a·df + b·dg com a=3, b=2, sobre três pares:
polinômio×trig (`x²`, `sin x`), exp×polinômio (`eˣ`, `x³`), dois polinômios (`x²+1`, `x²−x`).
`equivalent(d(3f+2g), 3f′+2g′)` em cada.

### Grupo `propriedade_leis_das_integrais_definidas`
Por quê: Lei 6 — integrais DEFINIDAS são aditivas no integrando, homogêneas em escalar e aditivas no
intervalo ([a,b]+[b,c]=[a,c]), além da concordância FTC com quadratura de alta precisão. Base:
`∫₀³ x² = 9`. Sub-leis:

| Lei | Entrada | Esperado | Por quê |
|---|---|---|---|
| Homogeneidade | `∫₀³ 3x²` | `Closed` e `≡ 3·base.value` | escala sai da integral |
| Aditividade de intervalo | `∫₀¹x² + ∫₁³x²` vs `∫₀³x²` | todos resolvidos; soma ≡ intervalo completo | intervalos particionam |
| Aditividade do integrando | `∫₀¹(x²+sen)` | nunca publica valor parcial trapaceiro; `Closed` ≡ `4/3−cos(1)` | [DEF-EVAL repin]: os DOIS lados agora fecham (primitiva x³/3−cos x confirmada pelo oráculo); alvo independente SymPy |
| Concordância FTC | `\|closed − n_integrate\| ≤ erro declarado` | quadratura confiável dentro do próprio bound | rota simbólica vs quadratura de alta precisão devem concordar |

### Grupo `propriedade_derivacao_termo_a_termo_de_series`
Por quê: Lei 7 — d/dx taylor(f,n) ≡ taylor(df, n−1). Para sin, a série inferior é de cos (a derivada
MUDA a família — o termo constante aparece):

| Caso | Série esperada |
|---|---|
| `exp` ordem 6→5 | `normal_series(taylor(exp(x),x,5))` |
| `sin` ordem 8→7 | `normal_series(taylor(cos(x),x,7))` — derivada troca a família |
| `1/(1−x)` ordem 5→4 | `1+2x+3x²+4x³` = série de `(1−x)^-2` construída à mão |

### Grupo `propriedade_renomear_variavel_comuta_com_operadores`
Por quê: Lei 8 — alfa-equivalência: renomear variável COMUTA com derivação e integração:
`substitute(d f, x→y) ≡ d f̃ /dy` e `substitute(∫f dx, x→y) ≡ ∫f̃ dy`, para polinômio `x²+2x+1` e trig
`sin(x)cos(x)`. Además: saída de `solve(x²−4=0)` alimenta pipeline downstream — exatamente 2 raízes
prontas para substituição (saída conecta entrada, Lei 9 em miniatura).

### Grupo `usabilidade_status_caminho_conexao_entre_apis`
Por quê: Lei 9 — USABILIDADE: o status descreve o caminho; erro nomeia causa; saída conecta entrada.

| Entrada | Esperado | Por quê |
|---|---|---|
| `limit_status_name(Exists/DoesNotExist)` | `"exists"` / `"does-not-exist"` | nomes estáveis usados pela auditoria |
| laterais de `1/x @0` | esquerda: `Exists` com valor `NegInfinity`; direita: `Exists` com `PosInfinity` (todos EXTENDED) | status descreve o caminho (Exists com valor estendido ≠ finito) e concorda com a integral [-1,1] só-PV |
| `cancel_report(x/x)` | `FrontierReport` com failure nomeado quando recusa | falha estruturada tem motivo (DEC-01/D14) |

---

## Como rodar

```sh
ctest --test-dir build -R net_regressions --output-on-failure
```

Um caso falhar ⇒ `FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO"` marca o alvo. Casos que
historicamente pediam oráculo externo não vivem aqui nem em scripts avulsos: o gate `net_external_verify`
foi aposentado por decisão do dono, e tudo é julgado DENTRO do processo (M5) — recusa/AUSÊNCIA continua
sendo comportamento legítimo da casa e nunca falha dura.