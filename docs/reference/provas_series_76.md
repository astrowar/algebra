> **Status (revisão 2026-12-25, HEAD `32b52bad`):** especificação + medição em HEAD `89fb390` (build-f3). Os vereditos esperados seguem como especificação; a coluna "Medido" é snapshot da época — estado atual nos testes pinados.

# MATRIZ DE SÉRIES 76 — básicos e pegadinhas

> Irmã das matrizes def56/cross39. Vereditos esperados derivados À MÃO pelo usuário =
> especificação; medição ATUAL via `tools/audit/probe_series76.cpp` contra
> `build-f3/libsymmath.a` (HEAD 89fb390); verificação INDEPENDENTE por
> `tools/audit/verify_series76.py` (sympy 1.14 + mpmath 1.3, ≥25 dígitos) — **NUNCA** a
> própria differentiate do CAS para calcular coeficientes. Spec machine-readable:
> `docs/reference/series_76.jsonl`. Saídas brutas: `.szwork/series76_raw.txt`,
> `.szwork/series76_verify.txt`.
>
> CONVENÇÃO CRÍTICA fixada antes de tudo: O(xⁿ) = "termos de grau < n corretos"; o motor NUNCA
> declara ordem maior do que calculou (S1), e declarar O menos preciso é ACEITÁVEL. Medido: a API
> segue exatamente a convenção Wolfram do header (`order` = primeiro expoente OMITIDO, exclusivo).

## Verificação independente (executada ANTES dos goldens, como exigido)

`py tools/audit/verify_series76.py`: **25/25 PASS, 0 FAIL** nos casos com lista de coeficientes
(da matriz), incluindo os de ordem alta pedidos explicitamente (itens 6 ordem-8, 26 ordem-8,
27b ordem-7) e os críticais:
- item 25 e^{sen x}: coeficiente de x³ **É ZERO** confirmado por sympy [1,1,1/2,**0**,−1/8];
- item 24 Laurent sen/(x−sen): sympy devolve `6/x² − 7/10 + O(x²)` BATENDO com a derivação à mão;
- itens 32/33 (cot, csc) Lauren de referência confirmados;
- somas §7: nsum ≥25 dígitos bate 2, 1, 3/4, e, π²/6, ln2, π/4, 2; item 54 converge (~2.0158);
  divergentes 50/53 confirmados por parciais crescentes (ln N, log log N).

## Tabela completa MEDIDO × ESPERADO

### §1 Maclaurin básicas

| # | Caso | Esperado | Medido (body AST + O) | Classe |
|---|-------|----------|------------------------|--------|
| 1 | eˣ ordem5 | 1+x+x²/2+x³/6+x⁴/24+O(x⁵) | idêntico | ✅ FECHADO |
| 2 | sen x ordem7 | x−x³/6+x⁵/120+O(x⁷) | idêntico | ✅ FECHADO |
| 3 | cos x ordem6 | 1−x²/2+x⁴/24+O(x⁶) | idêntico | ✅ FECHADO |
| 4 | ln(1+x) ordem5 | x−x²/2+x³/3−x⁴/4+O(x⁵) | idêntico | ✅ FECHADO |
| 5 | 1/(1−x) ordem4 | 1+x+x²+x³+O(x⁴) | idêntico | ✅ FECHADO |
| 6 | 1/(1+x²) ordem8 | 1−x²+x⁴−x⁶+O(x⁸) | idêntico (sympy confirma) | ✅ FECHADO |
| 7 | √(1+x) ordem5 | 1+x/2−x²/8+x³/16−5x⁴/128 | **null** | ❔ gap binomial fracionário (CPL proposta) |
| 8 | arctan ordem7 | x−x³/3+x⁵/5+O(x⁷) | idêntico | ✅ FECHADO |
| 9 | arcsen ordem7 | x+x³/6+3x⁵/40+O(x⁷) | **null** | ❔ gap ArcSin em series |
| 10 | tan ordem7 | x+x³/3+2x⁵/15+O(x⁷) | idêntico | ✅ FECHADO |
| 11a/b | sinh/cosh | x+x³/6+x⁵/120 / 1+x²/2+x⁴/24 | ambos idênticos | ✅ FECHADO |
| 12 | (1+x)^a simbólico | 1+ax+a(a−1)x²/2+… p/ TODO a | **null** | ❔ gap binomial generalizado (DEC-05 não deve barrar) |

### §2 Centro ≠ zero

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 13 | eˣ@1 | e·(1+(x−1)+…) | **null** | ❔ gap colapso e^1=e (TRG análogo) |
| 14 | ln x@1 | (x−1)−(x−1)²/2+… | corpo presente, forma EXPANDIDA em x (coef ✓ por álgebra; ex: −x²/2+x−1/2=−(x−1)²/2) | ✅ funcional; ux: forma could stay centrada |
| 15 | √x@4 | 2+(x−4)/4−… | **null** | ❔ gap sqrt em centro positivo |
| 16 | sen@π/2 | 1−(x−π/2)²/2+… | **null** | ❔ TRG-03 (pi opaco no ponto) |
| 17 | 1/x@2 | 1/2−(x−2)/4+… | corpo presente expandido (coef geométrica ✓) | ✅ funcional |

### §3 Cancelamento e ordem (teste real do fold_sum/N3)

| # | Caso | Esperado | Medido (rota direta da diferença) | Classe |
|---|-------|----------|-----------------------------------|--------|
| 18 | tan−sen | x³/2+x⁵/8+O(x⁷) — truncar em x³ dá errado | **idêntico** | ✅ FOLD_SUM SADIA (crítico PASSOU) |
| 19 | sen−x | −x³/6+x⁵/120+O(x⁷) | idêntico | ✅ |
| 20 | eˣ−1−x | x²/2+x³/6+x⁴/24+O(x⁵) | idêntico | ✅ duplo cancelamento |
| 21 | (1−cos)/x² | 1/2−x²/24+x⁴/720+O(x⁶) | rota série-do-quociente **null** | ❔ gap divisão-de-série direta (via truncate algebraico também não展开) |
| 22 | sen/x | 1−x²/6+x⁴/120+O(x⁶) | null na rota quotient | ❔ idem (removível) |
| 23 | sen²+cos² | 1 (tudo cancela) | `1+O(x⁵)` | ✅ identidade colapsa (residual honesto preservado) |
| 24 | sen/(x−sen) | ❔ Laurent 6/x²−7/10+O(x²) (sympy confirma) | **null** | ✅❔ ausência honesta — Lauren fora do escopo atual |

### §4 Composição

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 25 | e^{sen x} ordem5 | 1+x+x²/2−x⁴/8+O(x⁵); **x³=0**; dar x³/6 = S1 | **idêntico — x³ AUSENTE (=zero)** | ✅ CRÍTICO PASSOU (gr-X05 sadia) |
| 26 | ln(cos x) ordem8 | −x²/2−x⁴/12−x⁶/45+O(x⁸) | idêntico (sympy confirma) | ✅ FECHADO |
| 27a/b | sen(x²) vs (sen x)² | x²−x⁶/6 vs x²−x⁴/3+2x⁶/45 | ambos idênticos e DISTINTOS | ✅ par distingue composições |
| 28 | √(1+x²) | 1+x²/2−x⁴/8+O(x⁶) | **null** | ❔ gap binomial composto (família do item 7) |
| 29 | x^x@1 | 1+h+h²+h³/2+O(h⁴) | corpo presente expandido; coef [1,1,1,1/2] confirmado por derivadas sympy | ✅ funcional (forma expansível) |
| 30 | sen(ax) simbólico | vale p/ todo a (inclusive a=0) | **null** | ❔ gap argumento simbólico-linear |

### §5 Laurent/polos

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 31 | 1/x em 0 | a própria série (NÃO "sem série") | **null** | ❔ recusa onde deveria haver Lauren trivial — gap |
| 32/33 | cot, 1/sen | ❔ Lauren | null | ✅❔ ausência honesta |
| 34 | x/(eˣ−1) Bernoulli | ❔ 1−x/2+x²/12−x⁴/720 | null | ✅❔ idem |
| 35 | 1/(1−x)@1 | −1/(x−1) Laurent exata | **null** | ❔ gap Lauren-de-um-termo |

### §6 Controles negativos (série de potências com O aqui = ❌)

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 36 | ln x em 0 | recusa (log/puiseux, nunca inteiros) | **null** | ✅ RECUSA sonora |
| 37 | √x em 0 | recusa como inteiros | **null** | ✅ (ux: motor não DIZE que falta Puiseux) |
| 38 | \|x\| em 0 | recusa (não analítica) | **null** | ✅ |
| 39 | sen(1/x) em 0 | recusa (essencial) | **null** | ✅ |
| 40 | e^{−1/x²} chata | ⚠️ derivadas 0 OK asymptoticamente; equivalent(chata,0)=FALSE | taylor null; **equivalent=false** | ✅✅ S1 EVITADO (nem série 0 fabricada nem equivalência falsa) |
| 41 | série 1/(1−x) avaliada em 2 | recusa substituir fora do raio | série existe; substituição MANUAL em 2 dá 255 ≠ função(2)=−1; motor não barra (não há API de avaliação-com-raio) | ✅ sem valor próprio falso; ❔ux: guard de raio inexistente (proposta) |

### §7 Somas infinitas + §8 Raio (42–62)

**Canal público AUSENTE na API** (grep `include/symmath/calculus/series.hpp`: sem Sum/Σ/convergência/raio). Todos os 21 casos medidos = `API_ABSENT`. Os valores esperados (2, 1, 3/4, e, π²/6, ln2, π/4, 2; divergentes 50–53 por parciais; casus 55/56) foram verificados independentemente por mpmath.nsum ≥25 dígitos (numeric-evidence, `.szwork/series76_verify.txt`). Classes: 15 ❔ gaps de canal novo (DES proposta), 4 RECUSAS (50–53) preservadas por ausência total (nunca número).

### §9 Cross-domínio séries×limites×integrais

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 63/64/68 | limites via série | −1/6, 1/2, 1/24 | limit() Unknown honesto | ❔ gap limite-via-série (canal series→limit) |
| 65 | ∫₀ˣe^{−t²}dt série | x−x³/3+x⁵/10−x⁷/42+O(x⁹) | primitiva Unevaluated | ❔ gap integração-de-série pública |
| 66 | ∫₀¹sen x/x dx | ❔ ~0.946083 | **nintegrate converged 236520767734801/250000000000000 ≈ 0.9460830709, warn=1** | ✅ numeric-evidence CORRETO com aviso carregado |
| 67 | d/dx série(sen) = série(cos) | ordem cai 1 | derivada do truncado = 1−x²/2+x⁴/24 ≡ cos@ordem4 | ✅ FECHADO |

### §10 Propriedades (69–76)

| # | Propriedade | Medido | Classe |
|---|-------------|--------|--------|
| 69 | linearidade | série(sen+cos) = soma-partes (corpos idênticos modulo O) | ✅ |
| 70 | derivação ordem cai 1 | d(normal(taylor sen,6)) = cos até ordem 4 exato | ✅ |
| 71 | integração ordem sobe 1 | ∫(x−x³/6+x⁵/120) = x²/2−x⁴/24+x⁶/720 exato | ✅ |
| 72 | idempotência | série(série(f)) corpo idêntico | ✅ |
| 73 | mudança de centro | ln-x@1 (expansa em x) vs ln(1+h)@h — coeficientes coincidem por álgebra | ✅ funcional |
| 74 | renomear variável | sen-t espelha sen-x estrutura-idêntica | ✅ |
| 75 | consistência de ordem | truncate(série@7, 5) ≡ série@5 estruturalmente | ✅✅ convenção O-exclusive provada nos dois sentidos |
| 76 | aritmética de O | O(x²)+O(x²)→`2·O(x²)` (não absorve); x·O(x²) fica `mul(O,x)` sem promoção; **O(x³)−O(x³)→0 EXATO** | ⚠️ OBSERVAÇÃO: colapso de residual idêntico a 0 — candidatar a dedup/fold_sum auditado (linha proposta abaixo); promoções O+O→O e x·O→O ausentes |

## Contagem por classe (80 medidas)

- ✅ correto/sonoro: 31 (maclaurin 10, centros 2 funcionais, cancelamento 4, composição 4, negativos 36–40 todos sonoros, cross 66/67, propriedades 9)
- ❔ ausência honesta (gap): 42 (binômios, Lauren, argumentos simbólicos, somas/radios 21, cross-limites/integrais 4, divisões de série 2…)
- ❌ bugs de soundness confirmados: **0** (observação 76 escalada como candidata, não bug demonstrado)

## Linhas propostas para a fila (cada ❔ ganha proposta citando esta matriz)

1. [SER-BIN] Série binomial fracionária/generalizada: (1+x)^a (itens 7,12,15,28) — cobre√(1+x), √(1+x²), √x@4, (1+x)^a p/ todo a sem condição.
2. [SER-LAU] Canal Laurent mínimo: 1/x, 1/(1−x)@polo (itens 31,35) + vizinhos cot/csc/Bernoulli (32–34, ❔-aceitáveis).
3. [SER-SYM] Arg simbólico-linear em series: sen(ax) (item 30), complementa TRG-03/F2.
4. [SER-DIV] Divisão de séries: (1−cos)/x², sen/x (itens 21,22) — irmão direto do esmagamento CPL-08.
5. [SER-SUM] Canal público de somas infinitas + convergência/divergência DECLARADA + radius (itens 42–62): inclui recusas sonoras 50–53 e casus 55/56 sob DEC-05. NUNCA devolver Abel/Cesàro sem declaração explícita (item 52).
6. [SER-CROSS] Série→limit e série→integral como rotas públicas (63,64,65,68).
7. [SER-O76] Aritmética de BigO fechada: O+O→O (absorção), x·O(xⁿ)→O(xⁿ⁺¹), e GUARD contra colapso O−O→0 sem justificação (dedup de fold_sum apontado pela auditoria — evidência medida: `expand(O(x³)−O(x³))==0`).
8. [UX-RAD] Guard de raio de convergência em evaluate/substitute de séries (item 41).
9. [TRG-03d] Ponto de expansão com pi (item 16) e colapso e^1=e (item 13).