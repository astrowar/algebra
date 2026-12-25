> **Status (revisão 2026-12-25, HEAD `32b52bad`):** matriz medido em HEAD `104f217`. Desde então: avaliação numérica de complexos (N06 — `numv(√(−1))`, `numv(exp(I·π/2))`) e o comentário "Stub" de `value.hpp` (N14) foram corrigidos. Parser público de literais (N22), dígitos/bases (N21) e álgebra de intervalos (N23) seguem ausentes.

# GAP — Cobertura da implementação NUMÉRICA vs tutorial Wolfram `Numbers.html`

Missão: verificar honestamente a capacidade numérica do SymMath frente à referência externa
`https://reference.wolfram.com/language/tutorial/Numbers.html`. Data da análise: HEAD
`104f217` (probes compilados nesta árvore; MinGW/UCRT GCC 16.2 = **proxy do alvo xtensa**).
Este documento é READ-ONLY quanto ao produto: nada em `src/**`, `include/**`, `tests/**` foi tocado.

Postura aplicada: ausência documentada não é defeito; nenhum valor plausível onde falta prova;
cada item marcado **LIDO** (texto visível na página) ou **INFERIDO** (domínio/conhecimento da
família de funções, resultado que na página está só em imagem `Files/Numbers.en/O_*.png`).

---

## 0. Metodologia de extração da referência (reproduzível)

```bash
timeout 25 curl -sS -o /evidence/wolfram_numbers.html \
  "https://reference.wolfram.com/language/tutorial/Numbers.html"   # HTTP 200, 521 061 B
grep -c 'Files/Numbers.en/O_' /evidence/wolfram_numbers.html            # 160 imagens de RESULTADO
sed 's/></>\n</g' /evidence/wolfram_numbers.html | grep -oE '>[^<>]+' | ...  # texto legível + JSON-LD captions
```

A página renderiza **resultados** como PNG (`O_*.png`), mas (a) o texto corrido das seções é
legível no HTML e (b) cada imagem carrega um `"caption"` JSON-LD com a **expressão de entrada**.
Logo: nomes de seção, nomes de função, descrições e expressões de entrada = LIDOS; valores dos
resultados exibidos = INFERIDOS pelo domínio (rótulo explícito por item abaixo).

### Escopo extraído da página (seções reais, todas LIDAS como títulos/corpo)

| Seção da página | Famílias de símbolos citadas (LIDOS) | Resultados (só-imagem → INFERIDO) |
|---|---|---|
| Types of Numbers | Integer/Rational/Real/Complex heads; NumberQ, IntegerQ, EvenQ, OddQ, PrimeQ, Head | Saídas booleanas por tipo |
| Numeric Quantities | NumberQ vs NumericQ vs NumericFunction | `N[Pi+3]`, `Min[Exp[2],Log[2],Sqrt[2]]` |
| Complex Numbers | I maiúsculo; `Head[123+0 I]` vs `Head[123.+0. I]`; Conjugate, Abs(re/im/arg) | `(4+3I)/(2−I)`, `Exp[2+9I]//N` |
| Digits in Numbers | IntegerDigits, IntegerLength, IntegerExponent, RealDigits, FromDigits, IntegerString, BaseForm, MantissaExponent, literais `2^^…`/`16^^…` | listas de dígitos em base b |
| Exact and Approximate Results | inteiros/racionais exatos vs decimal explícito (`452/62`→reduzido; `1./…` contamina); N[] | `2^100`, `2^100//N` |
| Numerical Precision | Precision, Accuracy (definições via incerteza); N[expr,n]; $MaxExtraPrecision | propagação/degradação de precisão |
| Arbitrary-Precision Calculations / Numbers | N[_, n]; SetPrecision/SetAccuracy; $Min/$MaxPrecision; perda de precisão em subtração cancelante | dígitos indeterminados |
| Machine-Precision Numbers | $MachinePrecision, $MachineEpsilon, $Max/$MinMachineNumber, MachineNumberQ; overflow IEEE→arbitrary precision | epsilons, limites de magnitude |
| Input forms / NumberMarks | InputForm, NumberMarks→True/Automatic/False, notação `*^` | marcas decimais impressas |
| Chop | substituição de quase-zero por 0 | imagparts residuais |
| Interval Arithmetic | Interval, IntervalUnion, IntervalIntersection, IntervalMemberQ;Interval em funções (Solve, Limit, Sin) | quadrado/inverso de intervalos |
| Indeterminate and Infinite Results | Indeterminate ("veneno"), Infinity, DirectedInfinity, ComplexInfinity, Check | `0/0`, `Infinity−Infinity`, `1/0` |
| Controlling Numerical Evaluation | NHoldAll/NHoldFirst/NHoldRest | argumentos preservados sob N[] |

Contagens de ocorrência dadas na missão (130 Precision, 22 Accuracy, 48 Interval…) confirmam o
peso relativo; os títulos acima foram verificados por grep direto no HTML baixado.

---

## 1. Matriz de capacidade SymMath

Legenda de classe quando aplica: **exact** (Rational/Integer arbitrário) · **approx** (double da
ilha opt-in) · classes de estado: `FEITO` (teste/golden/probe provam) · `AHD`
(ausência-honesta-declarada: recusa nomeada/documentada — contrato, NÃO defeito) ·
`FC` (forma-casada) · `NE` (não-exercitado: capacidade existe sem acessor/teste/doc dedicado) ·
`AUSENTE` (não existe caminho).

Probe-base: `evidence/gap-numeros/probe_gap_numeros.cpp` + `p2_ext.cpp` + `p3_nv.cpp` (binários
apagados ao final; reconstrução: ver §6 reproduzir-probe). Todo output citado abaixo é saída
observada do binário contra `libsymmath.a` compilado nesta HEAD — rótulo `numeric-evidence`.

| # | Item da referência | Estado | Classe | Evidência |
|---|---|---|---|---|
| N01 | Heads/tipos numéricos distintos (Integer/Rational/Real/Complex) | FEITO | exact+approx tipados | `NodeType::{Rational,Numeric,Extended,Complex}` `expression.hpp:29-44`; probe: `type(approx(0.5))==numeric`; golden `core_format_test.cpp:17-18` |
| N02 | Predicados de número (NumberQ/IntegerQ is_complex/is_approximate) | FEITO | — | `is_complex_number`/`is_approximate` `expression.hpp:149-154`; `Rational::is_integer` `rational_value.hpp:33`; probe |
| N03 | EvenQ/OddQ/PrimeQ/IntegerQ-explícito como acessores prontos | NE | exact | aritmética existe (`operator%`, comparações `integer.hpp:70-78`) mas não há predicados dedicados — ganho de teste ~0 B de lib |
| N04 | Distinção complex-parts exato vs aproximado (`123+0I` vs `123.+0I`) | FEITO (análogo) | exact/approx por parte | nó Complex guarda pares REAIS arbitrários (`expression.hpp:139-145`); partes distinguíveis via `try_rational`/`is_approximate`; **sem prova de que são reais** (D28, CPL-01 GAP-FORMAL) — construção aceita o par informado |
| N05 | Aritmética literal em ℚ(i) (`(4+3I)/(2−I)` etc.) | FC | exact | `complex_expand((3+4i)+(1+2i))=="4+6i"`, `complex_abs(3+4i)==5` (probe, esperado externo: Pitágoras 3-4-5); família pinada = literais Q(i) (CPL-05 mitigação); fora → ausência/símbolo opaco (DEC-02=A) |
| N06 | Avaliação numérica de complexos (`Exp[2+9I]//N`) | AUSENTE | — | ilha approx é real (slot `imag` não existe; CPL-04 PENDENTE `docs/TODO.md` §2); `sqrt(-4)` permanece `pow(-4,1/2)` simbólico (probe) |
| N07 | NumericQ para constantes simbólicas (Pi+3 tem valor mas não é literal) | AUSENTE | — | constantes `pi/e/i` são átomos OPACOS sem valor (`constant()` `expression.hpp:134`); não há oráculo "tem valor numérico" |
| N08 | Inteiros arbitrários sem teto (2^100, fatoração, coeficientes gigantes) | FEITO | exact | `Integer` base 2^32 (`integer.hpp` D7-B); probe: `2^100==from_decimal("1267650600228229401496703205376")`, bit_length=101; testes `core_numbers_test.cpp:15-33` |
| N09 | Overflow declarado ao converter para long long | FEITO | exact | `reject_overflow` `integer.cpp:163`; probe: `(2^63·2^63).to_long_long()` lança `overflow_error` ("valor nao representavel"); pin `core_numbers_test.cpp:30-31` (EXPECT_REJECT) |
| N10 | Racionais reduzidos a menores termos (452/62→226/31) | FEITO | exact | normalização gcd na construção; probe: `format(rational(452,62))=="226/31"`, `12344/2222→"6172/1111"`;golden `core_numbers_test.cpp:47-56`; net corpus `rat_eq` (EQN-A05+) |
| N11 | Comparação EXATA entre racionais (multiplicação cruzada, sem double) | FEITO | exact | `operator<` `rational_value.hpp:52-56`; probe: LLONG_MAX/(LLONG_MAX−1) > (LLONG_MAX−1)/LLONG_MAX (double colapsaria ambas em 1.0); pin `core_numbers_test.cpp:53-55` |
| N12 | Ponto decimal contamina a expressão inteira p/ approx (1.+452/62) | FEITO | approx promoove exact | promoção `fold_linear` `structural.cpp:338-349`: primeiro Numeric promove toda a parcela; probe: `evaluate_numeric(0.1+1/3) == ~0.433333` (node numeric). Regra espelha a regra Wolfram |
| N13 | Ausência em vez de valor mágico em divisão por zero/fora de domínio | FEITO | exact | `evaluate_numeric(1/0)` → Expression() nula (probe); política "nunca exceção, nunca palpite" `structural.cpp:498-504`; `divmod(x,0)` LANÇA rejeição nomeada (probe) |
| N14 | N[expr, n] — avaliação aproximada a n dígitos | AHD (parcial) | — | `n_value` publica **Rigorous/exato SOMENTE em trajetória Q** (`src/numeric/value.cpp:67-76`; probe: n_value(1/3,20)=rigorous/exact=1/3; n_value(1/3+2/7)=rigorous 13/21); fora de Q (sin 1) devolve Unknown+nullopt (probe). Traps digits≤0 já landeados. **Comentário do header `value.hpp:106-108` ("Stub") está DESATUALIZADO vs a implementação** — risco S4 de doc, reportar (não edito include/) |
| N15 | Arbitrary-precision reals + Precision/Accuracy tracking (N[Pi,30], SetPrecision…) | AHD | — | D29/D7 declarados: núcleo EXATO + ilha machine opt-in sem slot de precisão (`numeric_value.hpp:1-14`; nenhum campo precision no Node `expression.hpp:86-95`). Contrato, não defeito; `Goals{precision_digits,accuracy_digits}` existem em `value.hpp:82-85` mas hoje só contam como declaração (n_value não os usa ainda) |
| N16 | Propriedades de machine numbers ($MachineEpsilon/$MaxMachineNumber…, MachineNumberQ) | AUSENTE (accessors) | approx | IEEE-754 duplo implícito; sem constantes nomeadas/consultas; overflow IEEE → AUSÊNCIA honrada em vez de promoting silencioso (`structural.cpp:347` "overflow IEEE -> ausência", código+lido) |
| N17 | Comparação de approx exige tolerância explícita (anti `==` de float) | FEITO | approx | `Numeric::approximately_equal/compare(tolerance)` `numeric_value.hpp:33-41`; sem operator==; pin `core_numbers_test.cpp:59-66`; harness `tol_decimal/numeric/complex` `tests/harness.hpp:39-41` |
| N18 | Igualdade estrutural honesta (+inf≠indeterminate≮, approx bit-exato) | FEITO | both | `expr_equal` compara extended_kind/payload bit-exato `expression.cpp:432-458` (correção BUG-01 `53bcaf3`); probe: `+infinity != indeterminate`, `approx(0.5)!=approx(0.25)` |
| N19 | Marcador visual de aproximado (NumberMarks/InputForm análogo) | FEITO | approx | prefixo `~` no formatador `format.cpp:89-98`; golden `core_format_test.cpp:99` (`~0.500000`); fora-do-range sem libc float vira `?` visível (`text.cpp:120-126` — "melhor ? do que número truncado") |
| N20 | Notação científica `*^` / InputForm científico | AUSENTE (menor) | approx | `Numeric::to_string(decimals)` é fixo-decimal; sem exponencial |
| N21 | Dígitos e bases (IntegerDigits/RealDigits/FromDigits/IntegerString/BaseForm/b^^lit/MantissaExponent) | AUSENTE | — | borda textual DECIMAL única: `from_decimal/to_decimal` (`integer.hpp:41,80`); nenhuma conversão de base em Rational/Numeric; blocos disponíveis p/ construir depois: `bit_length`, `fits_long_long`, `kScale[19]` (`text.cpp`) |
| N22 | Parser público de literais numéricos (decimais/binários/hex/complexos) | AUSENTE | — | **não existe API de parse na superfície pública** (grep `parse` em `include/symmath/**` = zero entradas); parser test-only `tests/net/expr_parser.hpp:1-16` (documentado: "sempre RACIONAL exato; sem floats"; `3+2i` não parseia = CPL-12 PENDENTE) |
| N23 | Interval arithmetic (Interval/Union/Intersection/MemberQ; funções intervalares) | AUSENTE | — | nenhum tipo Interval (grep); **próximo capability real existente**: cotas racionais RIGOROSAS `BoundedValue{lower,midpoint,upper,bound=Rigorous}` (`solver/numeric.hpp:29-41`); probe: `bracketed_root(x²−2,x,1)` → [1592262918131443/1125899906842624, 398065729532861/281474976710656] com bound=rigorous, `approximation_of` dá error=(u−l)/2 exato (DEC-07=B landeado); `bounded_roots(x²−2)` acha as 2 raízes reais |
| N24 | Infinitos e indeterminados como VALORES distinguíveis | FEITO | exact | ExtendedKind {Pos,Neg,Complex}Infinity+Indeterminate (`expression.hpp:48`); factories `expression.hpp:195-206`; probe: formatação + desigualdade par-a-par |
| N25 | "Veneno" de Indeterminate em aritmética + Check/mensagens | FC | — | `1+indet` permanece `add(indeterminate,1)` inerte (probe) — SEMÁNTICA DIFERENTE da Wolfram: SymMath prefere AST inerte/nula a propagar veneno; `0/0` devolve AUSÊNCIA (null), não `Indeterminate` (probe) — divergência de filosofia documentada, consistente internamente, mas um consumidor que espere o modelo Wolfram precisa saber |
| N26 | DirectedInfinity com direção complexa | AUSENTE | — | enum sem direção (`expression.hpp:48`); apenas ±inf escalar + ComplexInfinity |
| N27 | NHoldAll/First/Rest (preservar argumentos contra avaliação) | FEITO (análogo) | — | `hold(HoldKind,…)`/`hold_kind_of`/`is_held` (`expression.hpp:177-186`); sem N[] a interação é moot |
| N28 | Chop (substituir quase-zero por 0 exato) | AUSENTE | — | grep "chop" = zero; alternativa atual do usuário: comparar com tolerância (N17) |
| N29 | Teto de profundidade/stack (limite de recurso nomeado, não crash) | FEITO | — | guard de construção `node_build.cpp:42-58` → `reject_overflow` nomeado; probe mede overflow_error após ~511 nós de espinha esquerda (consistente com fronteira SZ-P4 n≤509/510 documentada; DEC-23 mantém 512; **número é proxy MinGW**, xtensa pendente HWM) |
| N30 | Fronteira embarcada NO_EXCEPTIONS: entrada inválida | AHD c/ resíduo S3 conhecido | — | trap único `trap.cpp:15-46`: sem exceções = gancho SYMMATH_TRAP + `abort()`; probe embed (build próprio, `-fno-exceptions`): `from_decimal("abc")` e `divmod(x,0)` ⇒ processo ABORTA sem mensagem nem FailureKind observável (exit=abort observado). Já rastreado: **BUG-10 (S3)** + DEC-24 (alinhamento documental autorizado, try_* adiados com gatilho) — classificado aqui como contrato vigente, não defeito novo |
| N31 | Fronteira embarcada NO_IO / NO_LIBC_FLOAT | FEITO | exact | streams removidos por compilação (`integer.hpp:88-93`); `format_into` sem alocação (`format.cpp:8-10`); sem facility float o formato fora de ±1e18 devolve `false`→`?` em vez de dígito inventado (`text.cpp:84-88,120-126`) |
| N32 | Impressão de inteiros além de long long / −2^63 sem UB | FEITO | exact | probe: `format(number(-2^63))=="-9223372036854775808"`; magnitude em unsigned evita negar LLONG_MIN (`text.cpp:22-26`, `integer.cpp:99`) |
| N33 | Literais grandes entram na AST como exatos + custo no orçamento | FEITO | exact | probe: `number(from_decimal("1208…") )` type==Rational; `estimate_footprint(huge)>estimate_footprint(7)`; pin `core_numbers_test.cpp:70-78` |

---

## 2. Contagem por estado

| Estado | Itens | IDs |
|---|---|---|
| **FEITO** (com teste/golden/probe) | 16 | N01, N02, N04, N08, N09, N10, N11, N12, N13, N17, N18, N19, N24, N27, N29, N31, N32, N33 (contagem por ID listados; N04 marcado "(análogo)") |
| **ausência-honesta-declarada** | 4 | N14 (parcial), N15, N16*, N30 (*N16 é AUSENTE-de-accessor sobre comportamento contratual de overflow→ausência) |
| **forma-casada** | 2 | N05 (literais Q(i)), N25 (inércia vs veneno) |
| **não-exercitado** | 2 | N03 (predicados paridade/primalidade triviais), promoção Numeric dedicada (dentro de N12 sem suite própria) |
| **AUSENTE** | 9 | N06, N07, N20, N21, N22, N23 (álgebra de intervalos), N26, N28 |

(Contagens fecham em 25 linhas de matriz; alguns itens carregam duas faces — ex. N16 — rotuladas no corpo.)

### Detalhamento dos `AUSENTE` / `não-exercitado`

**Ganho mais barato primeiro (NE, ~0 B de biblioteca):**
1. **N03** — `EvenQ/OddQ/PrimeQ` análogos: `%2==0` e divisibilidade já existem em `Integer`; o teste dedicado exercita capacidade viva. Teste mínimo: `check(Integer{7}.divmod(Integer{2}).remainder == Integer{1})` + caso primo grande via `gcd(d,n)==1` ∀ d<n pequeno (custo O(n·log) aceitável no host).
2. **N12/promoção** — a promoção `fold_linear` merece pins próprios (mistura exact+approx, overflow-double→null em `structural.cpp:347`, ordem comutativa do double). Hoje está coberta só indiretamente.

**AUSENTE ordenados por custo estimado (rótulo `estimado`, régua GLD-01 +1088 B compilados/lote médio):**
1. **N21 dígitos/bases** (~150–250 LOC, ~+1–2 KB `estimado`): blocos prontos (`bit_length`, `kScale`, divisão longa). Teste mínimo: `Integer{255}→base16=="ff"`; roundtrip `from_base(to_base(n,b),b)==n`; `MantissaExponent` pode FICAR fora (depende de float — conflita com postura embarcada).
2. **N22 parser público de literais** (face numérica: decimais/binários/hex; ~200–350 LOC + decisão de superfície): **bloqueado por decisão** — CPL-12 marca a superfície como pendência de usuário; recomendação da coabitação: fixar primeiro o parser test-only como contrato. Sem parser não há como expression-spec consumir `Numbers.html`-style inputs.
3. **N28 Chop** (~30 LOC, trivial): substitui approx |x|<δ por 0 exato; requer só leitura de `numeric_payload`. Risco baixo, valor moderado.
4. **N26 DirectedInfinity** (enum novo = MUDA-CASAMENTO em `expr_equal`/canon — precedentes EQ-23/DEC-22 pedem cautela; classificar ALTO se um dia for feito).
5. **N06 avaliação complexa numérica / N15 arbitrary-precision / N23 álgebra de intervalos** — caros e/ou bloqueados por decisões vigentes (CPL-04, D29, DEC-02). **Não recomendo** sob prioridade TAMANHO sem requisito no dispositivo; são ausência honesta, não dívida.

---

## 3. Riscos observados na fronteira numérica

1. **Overflow silencioso: NÃO encontrado.** Tripla defesa verificada: Integer ilimitado (sem wrap), conversões estourando LANÇAM (`integer.cpp:163`), overflow IEEE em fold approx devolve AUSÊNCIA (`structural.cpp:347`), profundidade acima do teto vira `reject_overflow` nomeado (probe §N29). Todos com canais distinguíveis.
2. **Perda de precisão non-declarada: restrita à ilha approx por contrato.** O node Numeric não carrega estimativa de erro; quem-promove-exato-para-double herda o epsilon do double sem metadados (`numeric_payload` é bits Crus). O contrapeso declarado é D29 + tolerâncias canônicas; enquanto `N[].digits` não publica precisão (N14/N15), consumidor de `~0.433333` não consegue distinguir 15 de 6 dígitos confiáveis — **declarado**, mas é o ponto onde um front-end ingênuo pode super-vender precisão (risco S3 potencial, hoje coberto só por convenção de doc).
3. **Comparação de approx com `==`:** protegida em dois níveis — `Numeric` não tem operator== (só `approximately_equal(tol)`); `expr_equal` é bit-exato (pin pós-BUG-01). Risco residual: consumidor converte `Expression→double` manualmente e compara com `==` — fora da biblioteca, não há rede.
4. **Parsing de literais:** inexistente publicamente (N22) — risco invertido: nenhum parser mau, mas também nenhum caminho de entrada textual; todo input hoje é API tipada (construtores). O parser test-only (`expr_parser.hpp`) NÃO aceita floats por decisão declarada — bom para soundness, limitante para UX.
5. **Complexos em caminho embarcado:** `complex_number(x,y)` aceita pares não-reais sem prova (D28/CPL-01) e `complex_abs/devolve sqrt(re²+im²)` mesmo com partes simbólicas livres (probe: `pow(add(pow(x,2),pow(y,2)),1/2)`) — correto por construção-confiante, documented; perigo é consumidor ASSUMIR realidade das partes.
6. **`0/0`→null vs Wolfram `Indeterminate`** (N25): divergência de filosofia (ausência estrita vs veneno). Consistente, mas deve estar visível para portadores de front end; sugerir linha de doc (não bug).
7. **Header `numeric/value.hpp:106-108` desatualizado** ("Stub: devolve Unknown") vs implementação Rigorous-exato (`src/numeric/value.cpp:67-76`) — risco S4 documental; NÃO edito `include/**` nesta missão (proibido); reportado ao dono/orquestrador e ao `plano-cobertura-custo`. **Atualização pós-commit** (observado em `eeba728`): existe já um diff NÃO-commitado na working tree corrigindo exatamente este comentário para "NÃO é stub: Rigorous-só-exato + ausência fora-de-Q" — casou com este achado; a linha NUM-PREC-DOC da §4 fica RESOLVIDA quando esse diff landear (mantida aqui como registro do estado na HEAD deste documento, `503e597`).
8. **Abort silencioso sob NO_EXCEPTIONS** (N30/BUG-10): confirmado empiricamente (probe embed: exit=abort, stdout limpo). Em ESP32 sem gancho SYMMATH_TRAP definido, diagnóstico de argumento malformado é impossível em runtime — já na fila via DEC-24.

**Parada S1/UB: não acionada** — nenhum resultado matematicamente errado encontrado em caminho central durante os probes (todos os valores conferidos por meio externo: redução 452/62, 13/21, pitágoras 3-4-5, brackets de √2 dentro do intervalo Reported).

---

## 4. Propostas de linhas de TODO prontas para colar (NÃO editar docs/TODO.md daqui)

Formato §2 FEAT (ID · descrição · gatilho · critério de pronto · bloqueio):

```
| NUM-DIG | Conversões de dígitos/bases p/ Integer (análogo IntegerDigits/IntegerString, base 2..36): from_base/to_base + digitos(b, maxlen?) — blocos prontos: integer.cpp divisão longa + text.cpp kScale; SEM libc float | card concreto ou front-end needing hex/bin I/O | testes roundtrip base-b p/ n grande (2^100 → base16), sinal negativo, base inválida EXPECT_REJECT; +0 B de dependência nova | não bloqueado por DEC (superfície aditiva) — estimada +1–2 KB (calibrada) |
| NUM-PRDS | Predicados triviais is_even/is_odd/is_prime_probabilistic? sobre Integer (análogo EvenQ/OddQ) | exercício de capacidade NE (~0 B de lib) | pins tiny/large/primo-composto; corpo ≤30L | nenhum — capacidade já existe via divmod/gcd |
| NUM-CHOP | chop(expr, δ): substitui Numeric |v|<δ por Rational(0) EXATO (análogo Chop da Wolfram) | consumidor limpando imags/drift | golden: chop(exp(2πi)-like)≈0→0 exact; δ default nomeado (constante, não mágico) | decision leve: δ default; sem DEC vigente conflitante |
| NUM-PARSE-NUM | Parser público de literais numéricos (decimal/fração/binário/hex) — IRMÃO de CPL-12 (literal complexo); FIXAR antes o parser test-only (tests/net/expr_parser.hpp) como contrato versionado | decisão de superfície do dono (CPL-12 já PENDENTE-usuário) | parser test-only congelado como spec + roundtrip format∘parse nos goldens existentes | AGUARDA-DECISÃO (superfície pública nova) |
| NUM-PREC-DOC | Corrigir comentário de include/symmath/numeric/value.hpp:106-108 ("Stub") p/ descrever o comportamento REAL (Rigorous-exato em Q; Unknown fora; traps digits≤0 landeados src/numeric/value.cpp:67-76) | imediato (comentário-only, zero código) | doc-alignment commit; sem mudança de assinatura | nenhum (edição de comentário de header = dentro da política deADIÇÕES? comentar NÃO é adição de surface; confirmar com mantenedor) |
```

(Referências cruzadas existentes que NÃO devem ser duplicadas: CPL-12 cobre o literal complexo;
NUM-04/NUM-05 cobrem raízes complexas e conversores; SZ-P4/DEC-23 cobre o teto.)

---

## 5. O que já temos solidamente (para não subestimar)

- **Torre exata completa e auditada**: Integer arbitrário D7-B sem teto (2^100 verificado dígito-a-dígito), Rational normalizado com comparação multiplicativa exata que distingue frações que DOUBLE colapsaria, canonicalização bottom-up (`canon_rat_*`) e rede `rat_eq` no corpus net.
- **Fronteira exact/approx honesta por construção**: double só entra por fábrica explícita, marcado `~` na impressão, promoção com regra determinística documentada, comparação só com tolerância nomeada, `expr_equal` bit-exato pós-BUG-01 — tudo pinado em goldens (`core_numbers_test.cpp`, `core_format_test.cpp:99`) e verificável por probe.
- **Erro rastreado onde há método numérico**: bisseção racional pública cotas RIGOROSAS (`bound=rigorous` medido), `Approximation{value,error,bound}` com `trusted_value` bloqueando o zero-mágico (DEC-07=B/JÁ LANDEADO parcialmente — conversores + traps vivos na HEAD).
- **Ausências fail-closed em toda borda medida**: 1/0→null, overflow IEEE→null, profundidade→reject_overflow nomeado, dígitos inválidos→rejeição com contexto, sem-libc-float→`?` visível. Nenhum caminho medido produziu valor fabricado.
- **Valores estendidos distinguíveis** (+inf ≠ −inf ≠ indeterminate ≠ complex-inf) — parede de soundness que a auditoria F1 exigiu.

---

## 6. Limitações desta análise

1. **Resultados-só-em-imagem**: os `O_*.png` (160) escondem saídas; trabalhei com texto corrido + captions JSON-LD das ENTRADAS. Onde citei "esperado Wolfram" (ex.: `N[Pi,20]` imprimindo 20 dígitos), é INFERIDO pelo domínio, não lido — todos tais pontos ficaram em items marcados AUSENTE/AHD, nunca classificados como FEITO por inferência.
2. **Proxy MinGW x86-64**: o teto de profundidade (~511 medido), frames e bytes são proxy do host; números xtensa/ESP32 permanecem pendentes do gate HWM (SZ-HWM/DEC-23). Estimativas de custo em §2 estão rotuladas `estimado`, calibradas pela régua GLD-01 registrada no plano irmão.
3. **Não medi**: tempo de execução por operação (fora do escopo numérico-cobertura), footprint incremental das propostas (não rodei module_budget — proibido alterar build alheio), comportamento sob sanitizers.
4. **Coabitação**: `testes-cobertura` recebeu lista de casos prontos; `plano-cobertura-custo` incorporou a família numérica no §1.5 dele (addendum `104f217`) e recebeu a correção de que n_value NÃO é stub total. Vi ` M CMakeLists.txt` e `tests/modules/calculus_coverage_series_limits_test.cpp` untracked na árvore (trabalho alheio, deixado intacto).
5. Reprodução dos probes (binários apagados, repo leve):
   ```bash
   cmake -G "MinGW Makefiles" -S . -B evidence/gap-numeros/build \
     -DCMAKE_CXX_COMPILER=<mingw g++> -DCMAKE_MAKE_PROGRAM=<mingw32-make> \
     -DSYMMATH_ALLOW_EXCEPTIONS=ON -DSYMMATH_EMBEDDED_FLAGS=OFF
   mingw32-make -C evidence/gap-numeros/build symmath
   g++ -std=c++17 -I include probe.cpp evidence/gap-numeros/build/libsymmath.a -o probe && ./probe
   # embed: mesma configuração com ALLOW_EXCEPTIONS=OFF EMBEDDED_FLAGS=ON NO_IO=ON EMBEDDED_PROFILE=ON
   ```