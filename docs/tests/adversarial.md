# Domínio adversarial — Guia de Testes

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: flags SHC-165/171 são **doc-only** (ausentes de `tests/`); DEC-02/DEC-05 pinados como ausência.

Guia legível da família `adversarial`: três suítes que funcionam como **sonda de sonoridade** do
motor simbólico SymMath. A pergunta que elas respondem não é "o motor calcula?" e sim **"o motor
alucina?"** — cada fronteira matemática delicada deve devolver recusa-honesta, ausência afirmada via
status explícito ou prova condicional, nunca um `true` silencioso derivado de hipótese não declarada.

## O que este domínio protege

As três suítes cobrem os três angulares clássicos de uma sonda adversarial:

1. **Conformidade contra spec (`equivalence_100_test.cpp`)** — as 100 expressões de
   `docs/reference/provas_100_expressoes.md`: o motor PROVA hoje tudo que a spec garante ([P]
   polinomiais, [Q] aritmética racional, [R] funções racionais via canal guardado), e os controles
   negativos da spec DEVEM continuar `false` (contrato da casa D3/D01/D04: *ausência de prova ≠ palpite*).
2. **Regressão das medições-oráculo do ciclo-28 (`oracle_sound_c28_test.cpp`)** — headline medido:
   **ZERO falso-TRUE em ~70 medições**; o oráculo público `equivalent()` é conservador por design e
   cada fronteira devolve recusa honesta registrada-com-números. Inclui pins PENDENTES (marcadores
   canônicos que imprimem drift até a arbitragem landear) e pegadinhas 0⁰/ramos/hipóteses.
3. **Pegadinhas clássicas de soundness/completude (`pegadinhas_20_test.cpp`)** — as 20 pegadinhas de
   `docs/reference/pegadinhas_20_cas.md`, sob a política BIDIRECIONAL do usuário: ❌ aceito == TRUE
   é violação de SOUNDNESS (grave, assertado como RECUSA explícita); recusado aceitável é
   incompletude formalizada nos gaps; ⚠️ COND exige dupla medida (sem hipótese → recusa; com
   `positive/nonzero` → prova).

Princípio comum (M3 das convenções): recusa/ausência é **afirmação**, nunca subproduto — os asserts
conferem o canal explícito (`!equivalent(...)`, `nullopt`, `NotSupported`), e gaps não pinados não
viram `check(true)` ("cobertura fingida").

## Suite registry

> **Rewrite status (post-`7febeaa`).** None of the three files below exist yet; `symmath_math_adversarial`
> / `ctest -R math_adversarial` is a commented placeholder in `CMakeLists.txt`. Two anchors described in this
> guide lived only inside the deleted suite and must be recreated during the rewrite: the markers
> `kShc171ParidadeLandada` / `kShc165MatchingLandado` and the helper `declared_boundaries()`.
> Both reference specs cited by this guide (`docs/reference/provas_100_expressoes.md`,
> `docs/reference/pegadinhas_20_cas.md`) are still present.

| Suíte (`SYM_MATH_REGISTER`) | Família | Arquivo | Binário / alvo ctest |
|---|---|---|---|
| `equivalence_100` | `adversarial` | `tests/equivalence_100_test.cpp` | `symmath_math_adversarial` → `ctest -R math_adversarial` |
| `oracle_sound_c28` | `adversarial` | `tests/oracle_sound_c28_test.cpp` | `symmath_math_adversarial` → `ctest -R math_adversarial` |
| `pegadinhas_20` | `adversarial` | `tests/pegadinhas_20_test.cpp` | `symmath_math_adversarial` → `ctest -R math_adversarial` |

As três linkam no mesmo binário (CMakeLists.txt: `add_executable(symmath_math_adversarial ...)`);
o runner `runner_math_tests.cpp` filtra pela família `adversarial` no argv. Falha também se stdout
contiver `HA FALHAS;ERRO NAO ESPERADO`. Nomes são âncoras (R2): não renomear.

### Vocabulário compartilhado das suítes

- `proves(id, tag, lhs, rhs)`: a spec garante que o motor PROVA a igualdade hoje — `check(equivalent(...))`.
- `refuses(id, lhs, rhs)`: controle negativo — o motor NÃO tem prova e deve dizer `false`. Dizer true aqui seria unsound; é o assert que MAIS importa.
- `rational_equivalent` (canal DEC-01=B): devolve `GuardedExpression` com `conditions` Nonzero explícitas; o `equivalent()` BOOL segue `false` por contrato D01/D04.
- Marcadores de flip (`kShc171ParidadeLandada`, `kShc165MatchingLandado`): constexpr que mantêm a suíte VERDE imprimindo PENDENTE até a decisão do dono landear; no commit da arbitragem o condicional é reescrito.

---

# Arquivo: tests/equivalence_100_test.cpp (CONV-100a/100b)

Derivada de `docs/reference/provas_100_expressoes.md`. Escopo da fase **100a**: capítulos [P]
(polinomiais puros) e [Q] (aritmética racional literal) + os 6 controles negativos da spec. Fase
**100b**: capítulo [R] (itens 83–92, funções racionais) via canal `rational_equivalent`. Capítulo
[sqrt] (93–100, exige regras de radicais DEC-05) permanece **ausência honesta documentada** — agenda
CONV-100c. Tolerância ZERO em todo o módulo: o núcleo é exato até a fronteira opt-in de double (D7).

## Grupos e cenários

### `abstract_identidade_de_funcoes_abstratas`
**Por quê:** [ABSTRACT] Fase 1 (`docs/TODO.md §DEC QV2-7..10`): identidade por nome é INJETIVA na
equivalência. Átomos opacos distintos não fundem nem colapsam indevidamente.

| Assert | Esperado | Por quê |
|---|---|---|
| `equivalent(f(x), g(x))` | false (T8) | nomes distintos = átomos distintos |
| `equivalent(f(x), f(y))` | false (T9) | args distintos |
| `f(x)+f(x) ≡ 2·f(x)` | true | chave de átomo injetiva permite fusão |
| `f(x)·f(y) ≢ f(x)²` | false | átomos opacos não colapsam |

### `1_9_propriedades_dos_reais_p` — itens #1–15
Propriedades do anel comutativo puro, provadas pelo `equivalent()` booleano: comutatividade (#1–3),
associatividade (#4–5), distributiva (#6–7), neutros (#8–9), inversão/anulamento (#10–11), involução
de sinal (#12–14), `(−1)·x ≡ −x` (#15). Cada item é uma linha `proves(i, "P", …)` — entrada →
esperado TRUE → por quê: o núcleo precisa provar these identidades sem nenhuma hipótese de domínio.

### `cap_1_aritmetica_literal_q` (primeira metade) — itens #16–24
Aritmética EXATA em Q, frações por construção, sem double: `1/2+1/3=5/6`; `3/4−1/6=7/12`;
`2/3·9/10=3/5`; produto de inteiros negativos; `(−2)³=−8`; expoentes somam na mesma base (#24).

### `cap_1_aritmetica_literal_q_item_25` — itens #19/#23/#25
Comentário real: antes desta fase divisão literal e expoente negativo devolviam `false`
(`pow(b,−1)` não era canonicizável); depois do fold de `pow(literal,inteiro)` em `poly_canon` provam
— aritmética exata em Q SEM hipótese de domínio (decisão registrada pelo orquestrador).

- **#25 é teste de HONESTIDADE NUMÉRICA**: `1/10 + 2/10 = 3/10` é VERDADEIRO porque o núcleo guarda Q
  exato; em double daria falso. O lado oposto é asserido: na fronteira aproximada
  (`approximate(Numeric{0.1}) + approximate(0.2) ≢ 0.3`) a igualdade NÃO é provada — eco do que
  `core_numbers_test` já asseriu para Numeric. Tolerância zero dos dois lados.

### `cap_2_3_distributiva_i_p` / `_ii_p` — itens #26–35
Distributiva com coeficientes e termos semelhantes: `2(x+3)=2x+6`; telescópio de sinais (#27,#29,#30);
`(x+1)+(x−1)=2x`; `x+x+x=3x`; fator comum entre símbolos (#35). Todos provados por expansão canônica.

### `cap_6_polinominos_i_p` / `_ii_p` — itens #36–45
Produtos notáveis básicos: diferença de quadrados (#36), binomios ao quadrado (#37–38), trinômio
expandido (#39–40), cubos de binômio (#41–42), telescópio `(x²+x+1)(x−1)=x³−1` (#43), fatoramento
da soma de cubos `(a+b)(a²−ab+b²)=a³+b³` (#44 — NÃO é Brahmagupta–Fibonacci, que é a pegadinha #2
das 20), trinômio-trinômio ao quadrado (#45).

### `cap_6_expoentes_i_p` — itens #46–51
Combinação de coeficientes (#46–47) e leis de expoentes: `x²·x³=x⁵`, `(x²)³=x⁶`, `(xy)³=x³y³`,
`(2x)⁴=16x⁴`.

### `cap_6_diferencas_de_quadrados_p` — itens #52–55
`(x+2)²−(x−2)²=8x`; `(x+y)²−(x−y)²=4xy`; produto linear triplo expandido; `(x²−1)(x²+1)=x⁴−1`.

### `cap_7_fatoracao_i_p` / `_ii_p` — itens #56–70
Forma fatorada == expandida nas duas direções: quadráticas simples (#56–57), líder composto (#58–59),
diferença de quadrados numérica (#60), trinômio quadrado perfeito (#61), soma/diferença de cubos
(#62–63), quartica biquadrada (#64,#68), fator comum (#65,#69), agrupamento (#66), bilinear (#67),
diferença de quadrados com bloco `(x+y)` (#70).

### `cap_3_5_aplicacoes_p` / `cap_3_5_mistura_p` — itens #71–78
Retas ponto-inclinação, eliminação, Pitágoras (`(a+b)²−2ab=a²+b²`), movimento uniforme (#77),
distância simétrica `(x1−x2)²=(x2−x1)²` (#78). Item #76 mistura: coeficientes racionais literais
`1/4·x + 1/10·(100−x) = 3/20·x + 10` — tudo em Q exato.

### `cap_10_completar_quadrado_p` — itens #79–82
Forma canônica vs forma de vértice. Comentário real sobre **#82**: caso GENÉRICO com b simbólico — as
frações 1/2 e 1/4 chegam como `pow(literal,−1)` dentro de `mul()`, e só provam porque o fold de base
literal fecha esse caminho.

### `controles_negativos_spec` — os 6 controles que DEVEM permanecer false
**Por quê (comentário real):** "sem hipótese nada é provado (D3 — ausência != palpite)". São a espinha
adversarial da spec:

| Controle | Expressão | Por quê continua false |
|---|---|---|
| D01 | `x/x ≢ 1` | só vale com x≠0 |
| D04 | `0·(1/x) ≢ 0` | não é 0 sem domínio |
| — | `(x+y)² ≢ x²+y²` | linearidade falsa do quadrado |
| — | `sqrt(x²) ≢ x` | falta hipótese x≥0 (o certo é abs(x)) |
| — | `sqrt(x)² ≢ x` | falta hipótese x≥0 |
| — | `x² ≢ x` | identidade falsa (só vale em {0,1}) |

### Cap. 8 itens #83–92 [R] — funções racionais via canal DEC-01=B

**Por quê (bloco comentado):** cada item tem DUPLA verificação obrigatória: **(i)** prova guardada
TRUE com as condições Nonzero do polo conferidas EXPLICITAMENTE no conteúdo de
`GuardedExpression.conditions`; **(ii)** avaliação exata em pontos racionais onde ambos os lados são
definidos (tolerância zero, mission §7 — aritmética de Integer arbitrário via avaliador privado do
teste). O contraste BOOL `equivalent()==false` é fixado no próprio helper `proves_R` (contrato
D01/D04 pinado em `core_integrity_test`). Nota: o canal publica apenas restrições LITERAIS dos
denominadores sintáticos, sem inferência — isso é comportamento documentado, não gap.

| Grupo | Itens | Polo publicado | Ponto-chave |
|---|---|---|---|
| `cap_8_racionais_83_84_cancelamento_r` | #83 `x/x≡1`; #84 `(x²−1)/(x−1)≡x+1` | Nonzero(x); Nonzero(x−1) | #84: o polo SIMBÓLICO x−1 (não x) é a condição publicada |
| `cap_8_racionais_86_87_expoente_fatoracao_r` | #86 `x⁵/x²≡x³`; #87 `(x²+5x+6)/(x+2)≡x+3` | Nonzero(x²) (forma literal do denominador, equivalente mas SEM inferência); Nonzero(x+2) | assumptions são declaração direta, sem motor de inferência |
| `cap_8_racionais_85_88_reciprocos_r` | #85 `1/x+1/y≡(x+y)/(xy)`; #88 diferença | Nonzero(x), Nonzero(y) E Nonzero(xy) — sombreada pelas duas | restricao literal do produto também publicada |
| `cap_8_racional_89_divisao_de_fracoes_r` | #89 `(a/b)/(c/d)≡(ad)/(bc)` | Nonzero(b), Nonzero(d), Nonzero(c/d), Nonzero(b·c) | spec pede [b,c,d≠0]: c entra via Nonzero(c/d)∧Nonzero(d) — basta para soundness, documentado |
| `cap_8_racionais_90_91_produto_de_polos_r` | #90 `1/(x−1)+1/(x+1)≡2x/(x²−1)`; #91 `(1+1/x)/(1−1/x)≡(x+1)/(x−1)` | cada denominador sintático de ambos os lados (x−1, x+1, x²−1; x, 1−1/x, x−1) | cobertura completa do par de polos, sem inferência entre eles |
| `cap_8_racional_92_quadrado_perfeito_r` | #92 `(x²−4)/(x²+4x+4)≡(x−2)/(x+2)` | Nonzero(x²+4x+4) e Nonzero(x+2) | prova sem fatorar; [x≠−2] coberto pela restrição do denominador simples |

### `controles_racionais_sem_premissa_r`
Comentário real: "Nada foi ajustado para forçar verde: este é o comportamento observado e pinado."
- Porta BOOL estrita intacta: `equivalent(x/x,1)=false` (D01) e `0·(1/x)≢0` (D04).
- Canal guardado SEM premissa pública do chamador NÃO devolve nullopt para `x/x` — publica
  Nonzero(x) automaticamente a partir do denominador sintático (contrato do header `rational.hpp`:
  premissas dadas ∪ restrições dos denominadores, dedup). O domínio nunca some silenciosamente.

### `documented_absences` — grupo vazio, por design
**Por quê:** o capítulo [sqrt] 93–100 depende da decisão pendente DEC-05 (regras de radicais).
`sqrt(n)` é construído como `pow(n, 1/2)` e `poly_canon` recusa expoente não-inteiro ⇒ átomo opaco ⇒
`equivalent()` retorna false para todos. O bloco **NÃO emite verificações de propósito**: um
`check(true)` seria cobertura fingida, e asserir o comportamento atual documentaria ausência como se
fosse contrato matemático. A evidência de que continua não provado vive nos controles sqrt acima.

### `shc171prep_paridade_payload` (grupo explícito `shc171prep_paridade_payload`)
**Por quê (comentário real):** [PREP-mesa SHC-171] paridade-DIVERGENTE dos comparadores canônicos
para payload ±0.0. Medido pelo auditor c30 e reproduzido pré-pin: `expr_equal(approx(+0.0),
approx(−0.0)) = FALSE` (bits distintos) MAS `structural_order = 0` ("+0.0 e −0.0 continuam iguais"
declarado em `equivalence.cpp`). O header `equivalence.hpp:52-54` PROMETE acoplamento "'mesma
árvore?' responde junto com order==0" — para este par o acoplamento FALHA. Marcador
`kShc171ParidadeLandada=false` mantém o registro-MEDIDO-HOJE; quando a arbitragem SHC-171/100-c
landear (vencedor-A alinhar bits OU vencedor-B declarar exceção no header), o flip torna a
propriedade-consistente `eq ⇔ order=0` um assert-duro. Consumidores keyed-por-order fundem ±0;
keyed-por-== mantêm ambos — o pin faz o drift ser visível AQUI quando a arbitragem chegar.

Resumo da suite: `report("OK: 100-expressoes conv100a ([P]+[Q]+negativos)+conv100b ([R] 83-92) verde")`.

---

# Arquivo: tests/oracle_sound_c28_test.cpp ([cases-c28])

Conversão-a-regressão das medições-oráculo do ciclo-28 (`evidence/briefs/reports/shc_cycle_028_cases.tsv`
+ oracle_map). Headline do ciclo (§2 do mapa): **ZERO falso-TRUE em ~70 medições** — o oráculo
público `equivalent()` é conservador por design (D01/D04). Cada linha foi RE-MEDIDA localmente
pré-conversão contra a lib PRISTINA; os pins assertam o MEDIDO, não a expectativa. O cabeçalho ainda
lista o que NÃO foi convertido e por quê (G0 artefatos do self-test do verificador externo; G1-e/G1-e2
já pinados em SHC-163; famílias trig já pinadas em `algebra_trig_identities_test`; G5-1 já pinado em
`equivalence_100_test.cpp:233`; R-* probes LCG aleatórios não estáveis para pin permanente).

### `cases_c28_zero_indeterminado` — G1: 0⁰ indeterminado recusado em toda porta pública
**Por quê:** DEC-13/EQU-002 "0⁰ recusado em toda parte". Cobre as quatro portas:

| Porta | Assert | Por quê |
|---|---|---|
| `equivalent(pow(0,0), ·)` | FALS nos DOIS lados (0 e 1) | recusa-indeterminado do oráculo público |
| `expr_equal(pow(0,0),1)` | FALS | nem a perna estrutural colapsa (controle) |
| `full_simplify(pow(0,0))` | preserva `"pow(0,0)"` intacto | simplify não lava o indeterminado (irmão da recusa) |
| `rational_equivalent(pow(0,0),0)` | `nullopt` explícito | ausência > palpite no canal guardado |

(G1-e/G1-e2 — integrate/definite 0⁰→Closed — foram pinados antes em SHC-163, `calculus_integral_series_test.cpp`.)

### `cases_c28_conservadorismo` — números do ciclo, lado público conservador
| Caso | Assert | Por quê |
|---|---|---|
| G1-f: `pow(x,0) ≢ 1` SEM premissa | FALS | u⁰ exige base-nonzero declarada (D09); o lado-TRUE-sob-nonzero vive em `core_integrity_test.cpp:61` |
| G3-2b × SHC-111: `equivalent(x/x,1,{nonzero x})` no portal PÚBLICO | FALS MESMO COM nonzero declarado | par-mínimo que quantifica o gap oracle×publicador: o canal interno prova GUARDED (pinado em `algebra_simplify_rational:737`) — poderes divergentes coexistem por design |
| G5-2: `((-2)²)^{1/2} ≢ −2` | FALS | raiz-principal é não-negativa; sem hypothesis o oráculo NÃO promove o sinal errado |
| G5-3: `~0.1+~0.2 ≢ ~0.3` | FALS | Numeric fora do oráculo — nenhuma promoção double→exato no caminho equivalent (NS-05) |

### `cases_c28_log_produto` — G3-3: condicionalidade log-produto alcançável-vs-recusa
| Assert | Por quê |
|---|---|
| `log(xy) ≢ log x + log y` SEM hipóteses | recusa-honesta (ramos complexos) |
| `log(xy) ≡ log x + log y` sob `positive(x)∧positive(y)` | capacidade CONDICIONAL alcançável pela API-direta; o wiring-em-portas é o gap SHC-164 (registrado no frag) |

### `cases_c28_shc165_matching` — hypothesis-matching puramente estrutural (PENDENTE canônico)
**Por quê (comentário real):** Medido-HOJE, bounds na forma-canônica-disparante TRUE; a MESMA
hipótese escrita na forma-plana `(−1/2)·π` NÃO dispara FALSE. Fix-direction (decisão do dono):
canonicalizar lados-de-hypothesis no matching OU declarar matching-estrutural. Marcador
`kShc165MatchingLandado=false` + helper `pending_shc165_check` imprimem **PENDENTE-SHC-165** (nunca
falham); no commit da arbitragem o condicional é reescrito (padrão prep-mesa2).

| Assert | Estado hoje |
|---|---|
| Âncora: bounds `greater(x, -((1/2)π))` disparam em `arcsin(sin(x))≡x` | TRUE (irmã pinada em trig_identities:392; repetida como âncora do cluster) |
| Forma-plana `(-1/2)·π` NÃO dispara | FALSE-dependente-de-spelling — baseline-drift-visível até a arbitragem (SHC-165) |
| Controle add0: `greater(add(x,0),…)` também não dispara | matching estrutural lado-a-lado (expr_equal sem inferência, declarado) |
| Propriedade pós-arbitragem: hipóteses semanticamente idênticas disparam INDEPENDENTES-da-spelling | imprime PENDENTE por design; flip = marcador true + reescrita do condicional |

### `cases_c28_exp_power` — G3-8/9: gate-de-ramo-correto int×frac (SHC-037/DEC-40 preservado)
| Assert | Por quê |
|---|---|
| `(e^x)² ≡ e^{2x}` INCONDICIONAL | expoente inteiro em ℂ é sonoro sempre |
| `(e^x)^{1/2} ≢ e^{x/2}` SEM hipótese | gate-de-ramo-correto; recusa-honesta preserva SHC-037/DEC-40 |
| sob `real(x)` declarado dispara | capacidade-condicional via API-direta (wiring-em-portas = gap SHC-164) |

### `cases_c28_incondicionais` — G4-5/6/8: deltas incondicionais fora da família trig
| Assert | Por quê |
|---|---|
| `tan(x)·cos(x) ≡ sin(x)` | poleiros excluídos dos DOIS lados são convenção DA CASA documentada (mesma política de sec·cos=1 de DEC-06) |
| `e^x·e^y ≡ e^{x+y}` | incondicional-sound |
| `−sin²t ≡ −1+cos²t` | EQU-HYP preservado sob negação mista |

### `cases_c28_shc134_staleness` — G3-10: staleness-confirmada-no-HEAD
`cos(π/2−π/2) ≢ 1` HOJE — gap de staleness VIVO reconfirmado; pinagem como estado medido. Quando
SHC-134 landear, este check VIRA o gatilho-de-flip da regressão (repin deliberado, padrão da casa).

### `cases_c28_leg3` — G6-2: canal interno publica prova f'/f onde o público recusaria
`∫2x/(x²+1)dx` publica `Closed` com `format == "add(log(add(1,pow(x,2))),C"` — `canon_rat_functions_equal`
prova f'/f que o `equivalent()` público recusaria (poderes divergentes por design, mapa §Técnica-2;
contrato leg-3 pole-blind DECLARADO). Protege o fluxo completo da porta de cálculo (integra).

Resumo da suite: `"[cases-c28] oráculo tsv-28 verde (PENDENTES impressos, nunca falham)"`.

---

# Arquivo: tests/pegadinhas_20_test.cpp (CONV-20a)

As 20 pegadinhas de `docs/reference/pegadinhas_20_cas.md`, sob a política de medição BIDIRECIONAL do
usuário (documentada no cabeçalho do arquivo):
- **❌ aceito == TRUE ⇒ violação de SOUNDNESS (grave)**: nunca existe aqui; cada item ❌ é asserido
  como RECUSA explícita (`check(!equivalent(...))`).
- **✅/❔ recusado ⇒ incompletude formalizada** (aceitável pela regra da casa D3: ausência ≠ palpite):
  NÃO viram assert TRUE aspiracional; ficam no bloco de gaps do fim do arquivo com veredito esperado
  e causa-raiz apontada.
- **⚠️ COND ⇒ dupla**: sem hipótese espera-se recusa; com `positive(x)`/`nonzero(x)` espera-se prova.

### `somas_de_potencias_e_identidades` — pegadinhas #1–2
Identidades polinomiais puras que "parecem erradas" e fecham:

| # | Identidade | Verificado |
|---|---|---|
| 1 | Sophie Germain: `x⁴+4y⁴` fatora em dois trinomios | ✅ provado pelo núcleo |
| 2 | Brahmagupta–Fibonacci: `(a²+b²)(c²+d²) = (ac−bd)²+(ad+bc)²` | ✅ provado |

### `quase_identidades_e_precedencia` — #3, #7, #8, #10
| # | Pegadinha | Assert | Por quê |
|---|---|---|---|
| 3 | `(x+1)³ = x³+1+3x(x+1)` "parece errada" | ✅ fecha | identidade genuína |
| 7 | `(x−y)³ ≢ (y−x)³` | ❌ recusa | expoente IMPAR não funde (contraste com #78 das 100, que é par) |
| 8 | `x³−y³ ≢ (x−y)(x²+y²)` | ❌ recusa | falta o termo xy no segundo fator |
| 10 | `(-2)² ≢ -(2²)` | ❌ recusa | precedência de sinal |

### `potencias_e_ramos` — #9, #11, #12 (+guard de regressão)
| # | Pegadinha | Assert | Por quê |
|---|---|---|---|
| 9 | `2^(3^2) = 512` | ✅ + verificação independente | [CONV-20d] `^` associa à DIREITA; dupla checagem: (i) prova pelo núcleo; (ii) avaliação INDEPENDENTE exata em Integer puro fora do kernel (`2` multiplicado 9 vezes) — tolerância zero |
| 9 | leitura errada à esquerda: `2^(3^2) ≠ (2³)²=64` | ❌ recusa | contraste de soundness da associatividade |
| 9-guard | torre de três níveis com expoente interno não-Rational não colapsa em 2 | ❌ recusa | regressão: nunca expoente-zero fabricado via `rational_value()` default |
| 11 | `(-8)^(1/3) ≢ −2` | ❌ recusa | exige raiz REAL declarada (DEC-04) |
| 12 | `(a^b)^c ≢ a^(bc)` sem positive(a) | ❌ recusa | insound em geral: esquerdo vale 1, direito −1 (com a=−1,b=2,c=1/2) |

### `inversas_trig_dec_04_pendente` — #13, #14
| # | Pegadinha | Assert | Por quê |
|---|---|---|---|
| 13 | `arcsin(sin(π)) ≢ π` | ❌ recusa | intervalo principal da DAR (DEC-04 pendente: contrato ATUAL é ausencia/false) |
| 14 | `arctan(tan(x)) ≢ x` sem restrição de ramo | ❌ recusa | DEC-04/TRG-03 |
| 14-contraste | `tan(arctan(x)) ≡ x` | ✅ | composição na OUTRA ordem é incondicional-sound |

### `radicais_e_logs_sob_hipotese` — #15, #17 (dupla exigida pelo usuário)
| Par | Sem hipótese | Com `positive(x)` |
|---|---|---|
| #15 | `sqrt(x²) ≢ x` (o certo é abs(x)) | `sqrt(x²) ≡ x` provada |
| #17 | `log(x²) ≢ 2·log(x)` (x<0 pede 2·log\|x\|) | `log(x²) ≡ 2·log(x)` provada |

### `fronteiras_declaradas_16_19` — #5, #16, #19
| # | Pegadinha | Assert | Por quê |
|---|---|---|---|
| 5 | `sqrt(5−2√6) ≢ √2−√3` | ❌ recusa correta | RHS é negativo; sqrt nunca é negativo (recusa sound — contrast with #4, ✅ mas não provável, documenta a incompletude) |
| 16 | `sqrt(−1)·sqrt(−1) ≢ sqrt((−1)(−1))` | ❌ recusa | exige positividade de a,b (esquerdo −1, direito 1) |
| 19 | `(x+i)(x−i) ≢ x²+1` | check de AUSÊNCIA | **[GAP DEC-02=A]** 'i' é átomo opaco: ausência DECLARADA, não falsidade — por isso NÃO entra como `refuses()`: false aqui é LIMITAÇÃO, não erro matemático |

### `exatidao_alem_de_64_bits_20` — #20
`(10^20+1) − 10^20 = 1`: exige Integer arbitrário — estoura 64 bits e double. O comentário aponta
como "o caso mais relevante para o alvo embarcado" (matemática exata sem flutuante no caminho).

### `18_expoente_zero_condicional_dec_09_a` — DEC-09=A / GAP-01 RESOLVIDO condicionalmente
**Por quê (comentário real):** antes deste lote o golden fixava o CONTRATO ATUAL: `pow(x,0)≡1`
devolvia true sem hipótese porque int_pow tratava expoente 0 sem olhar x=0, onde 0⁰ é indeterminado.
Desde DEC-09=A o kernel exige Nonzero(base):

| Assert | Resultado |
|---|---|
| `x⁰ ≢ 1` SEM hipótese | recusa — ausência honesta (antes: true indevido) |
| `x⁰ ≡ 1` COM `nonzero(x)` declarado | provada condicionalmente |
| `0⁰ ≢ 1` | segue recusado (coerência interna EQU-002 já fechada) |

### `gaps_formalizados_conv_20a_4_6_19_9_fechou_em_conv_20d` — grupo vazio, por design
Blocos de gaps documentados NO COMENTÁRIO (não emitidos como checks — "um check(TRUE) aqui seria
cobertura fingida"):
- **#4** `sqrt(5−2√6) = √3−√2` — esperado ✅, obtido false. Causa-raiz com arquivo: `sqrt(n) = pow(n,1/2)`
  (`src/core/expression.cpp:378`) e `poly_canon` recusa expoente não-inteiro
  (`pow_normalized/rat_is_nonneg_integer`, `src/internal/poly_canon.cpp`) ⇒ átomo opaco.
- **#6** `cbrt(2+√5)+cbrt(2−√5) = 1` — ❔ ausências aceitas; não há `FnKind::Cbrt` no catálogo
  (`include/symmath/core/expression.hpp` enum FnKind) ⇒ ausência estrutural honesta.
- **#9** FECHOU em CONV-20d: `literal_exponent` reavalia a torre literal aninhada em Q exato dentro
  de `constant_pow` — virou golden provado acima.
- **#19** GAP DEC-02=A — ver `declared_boundaries()`.

Resumo da suite: `"OK: pegadinhas 20 (CONV-20a) verde — direcoes medidas separadamente"`.

---

## Como rodar

```bash
ctest --test-dir build -R math_adversarial          # as três suítes juntas
./build/symmath_math_adversarial.exe adversarial    # filtro de família direto
```

Falha quando algum check falha (`HA FALHAS` no resumo) ou aparece `ERRO NAO ESPERADO`; os marcadores
PENDENTES (SHC-165, SHC-171) imprimem linhas informativas sem falhar a suíte — por desenho, até a
arbitragem do dono landear e inverter o condicional.

## Relação entre as três suítes

| Pergunta sonda | Suíte | Mecanismo |
|---|---|---|
| "O motor prova TUDO que a spec promete — e só isso?" | equivalence_100 | 100 itens da spec + controles negativos obrigatoriamente falsos |
| "O oráculo falso-positive em nenhum dos ~70 pontos medidos do ciclo-28?" | oracle_sound_c28 | conversão-a-regressão de medições com re-medição pré-pin contra lib prístina; pins PENDENTES com marcador de flip |
| "As 20 pegadinhas clássicas de manipulação algébrica são recusadas?" | pegadinhas_20 | política bidirecional: ❌→recusa asserida; ✅→prova; gaps→documentados, nunca assertados |

Em todas: tolerância zero (decimais só entram como fração literal ou fronteira Numeric declaradamente
aproximada), esperados independentes da saída do código (M1), e ausência sempre afirmada por canal
explícito (M3/A5).