# Propostas de API — recorte álgebra-abstrata + fundamentos/discretos (A3/A4 · F1–F4 · D1)

**Status: ESPECIFICAÇÃO EXECUTÁVEL — nada implementado.** Documento de design do lote
"A3-groups, A4-rings, F1-proofs, F2-logic, F3-set-theory, F4-formal-mathematics,
D1-discrete-mathematics", sobre branch `v2` (v0.5.0, HEAD 57088b0).
Matéria-prima: `docs/livros/insights_algebra_features.md` (§2–§5) e
`docs/livros/insights_fundamentos_features.md` (§2–§5) — aqui cada item é transformado em
spec com **definição real, equivalência Mathematica MEDIDA via wolframscript, API na convenção
da casa, sintaze REPL digitável, plano de testes e viabilidade**.

Coordenação: o irmão escreve `api_propostas_calculo.md` (território N-series/S17/S20/G*) — este
doc NÃO propõe nada fora do recorte; pontos de contato (funções geradoras D1 cap 7,
master theorem D1 cap 16) ficam como cross-reference pendente de reconciliação.
Consumidor declarado: auditor REPL posterior consome este doc + o irmão.

---

## Índice navegável

- [§0 Fatos medidos da missão (anti-bloqueio)](#0-fatos-medidos-da-missão)
- [§1 Convenções vigentes respeitadas](#1-convenções)
- [Feature A1 — `solve_linear_recurrence`: PARIDADE medida (JÁ EXISTE, sprint-2 F3)](#feature-a1)
- [Feature A2 — Núcleo combinatório exato: `binomial_coefficient`/`factorial`/`multinomial`](#feature-a2)
- [Feature A3 — Toolkit modular certificado: `mod_pow`/`primeQ`/`euler_phi`/`modular_inverse`/`chinese_remainder` (+golden RSA)](#feature-a3)
- [Feature A4 — `ProofOrigin`: especificação COMPLETA append-only (vocabulário natural do recorte)](#feature-a4)
- [Feature A5 — Fragmento proposicional: `validate_formula` (tautologia por enumeração com orçamento)](#feature-a5)
- [Feature A6 — Certificado de irredutibilidade: `irreducibility_report` (ModPrimesJoint + Eisenstein)](#feature-a6)
- [§7 FRONTEIRA (avaliação argumentada, NÃO spec): Smith normal form, ℤ/nℤ, tabelas de Cayley, Sₙ](#7-fronteira--avaliação-argumentada)
- [§8 Tabela-mestra WL ↔ SymMath ↔ REPL](#8-tabela-mestra)
- [§9 ROM: âncoras medidas + estimativas (todas MEDIR-DEPOIS)](#9-rom)
- [§10 Plano de corpus REPL consolidado (.in/.expect/.gt.wl)](#10-corpus-consolidado)
- [§11 Top-5 valor/viabilidade + recomendação final de fronteira](#11-top-5--recomendacao-final)

---

<a id="0-fatos-medidos-da-missão"></a>
## §0 Fatos medidos da missão (anti-bloqueio, registrado)

Tudo abaixo foi MEDIDO nesta sessão; artefatos brutos em `evidence/design_abs_read/`
(probes compilados/links reais, saídas wolframscript em UTF-8, `absence_results.txt`).
Nenhum capítulo intratável; nenhuma edição fora de `docs/design/` + `evidence/design_abs_read/`.

| # | Fato medido | Evidência |
|---|---|---|
| M1 | `build/libsymmath.a` presente e linkável; probe `probe_presente.cpp` compila+linka+roda: enum `ProofOrigin` completo (7 valores) com literais `unverified … user_assumed`; `gcd(Integer,Integer)` OK (`gcd(1234,5678)` bit_length=2); canal `solve_linear_recurrence` responde `initial_count_mismatch` para spec vazia | `evidence/design_abs_read/probe_presente.exe` |
| M2 | **`solve_linear_recurrence` JÁ EXISTIU na sprint-2 F3** — header `include/symmath/solver/recurrence.hpp` + `src/solver/recurrence.cpp` + `tests/solver_recurrence_test.cpp` + 4 entradas de corpus REPL (169–172) | grep + leitura dos arquivos |
| M3 | Comando REPL `recurrence(...)` FUNCIONA no adaptador medido: `recurrence([1,6],[1,8])` → `-(-2)^n + 2 * 3^n` (Ex 6.9); `recurrence([6,-9],[0,1])` → `1/3 * n * 3^n` (raiz dupla, forma do livro `(2−n)3ⁿ` reescrita); `recurrence([2],[0],[1,1])` → `2^n + -1` (Hanoi); recusas nomeadas `<initial_count_mismatch>` e `<linear_system_undetermined>` visíveis | saída de `ui/build-adapter/smu_adapter.exe` |
| M4 | `core/proof_origin.hpp` já existe (enum u8 append-only + `proof_origin_name` num ponto único) — a spec COMPLETA está em §Feature-A4 deste doc, não como código novo | leitura do header + M1 |
| M5 | **Ausências confirmadas por erro de compilação NOMEADO (15/15):** `binomial_coefficient`, `factorial`, `multinomial_coefficient`, `primeQ`, `mod_pow`, `euler_phi`, `modular_inverse`, `chinese_remainder`, `tautology_q`, `validate_formula`, `cayley_table`, `group_order`, `permutation_signature`, `smith_normal_form`, `eisenstein_check` — todos `'sym' was not declared in this scope` | `evidence/design_abs_read/absence_results.txt` |
| M6 | Gramática do parser do núcleo medida: tokens `+ - * / ^ ( ) [ ] , == < > <= >=`, listas aninhadas; **NENHUM conectivo lógico** (`&& \|\| !`) no léxico — proposta A5 exige nós append-after `SYM_N_GE` (precedente DESIG-FASE1) | `ui/src/parser.c:24–34`, `ui/include/sym/parser.h` |
| M7 | Catálogo FECHADO do adaptador: banner medido "52 funcs, 3 consts"; refusals via `conv_refuse("<literal>")` renderizados como `recusado: … <literal_snake_case>` | `smu_adapter.exe :help` |
| M8 | `factor(x^5-x-1)` no REPL HOJE devolve a entrada espelhada sem certificado algum — o gap exato que a Feature-A6 preenche (o sibling `factor_report` tem scan de raízes racionais mas publica sem origem tipada) | saída medida do adaptador |
| M9 | **Correção de referência registrada:** o golden RSA "Ex 9.31" está em **F1 cap 9 §9.7** (arquivo `ch010`, texto verificado: p=61, q=53, n=3233, d=2753, c=2790), NÃO no D1 — nenhum arquivo `D1_ch*.txt` menciona RSA. O briefing citava "D1"; a citação correta é F1 §9.7 Ex 9.31 | `evidence/found_read/text/F1_ch010.txt:384–386` |
| M10 | `SmithNormalForm` (formas `{{2,4},{4,2}}` e `IntegerMatrix[...]`) ficou **NON-AVALIADA** nesta instalação Wolfram — registrando honestamente: a paridade WL para §7 também é parcial | `wl_perm_out.txt` |
| M11 | WolframScript funcional (caminho `C:/Program Files/Wolfram Research/WolframScript/wolframscript`); saídas gravadas em arquivo (console cp1252 não imprime Unicode — padrão do lote) | `wl_*_out.txt` |

---

<a id="1-convenções"></a>
## §1 Convenções vigentes respeitadas

1. **Result nomeado** com veredito/estado tipado (molde: `RecurrenceVerdict`,
   `RecurrenceSolutionResult`) — nunca valor-silencioso.
2. **Refusals append-only** com literal canônico ASCII snake_case num ponto único
   (`*_name()`/matriz normativa; precedente `integration_refusal_name`,
   `recurrence_verdict_name`) — `docs/politica_strings.md`.
3. **Zero strings internas**; nomes diagnósticos só na borda
   (`tools/check_internal_strings.sh` catraca).
4. **Aproximação rotulada** (`NumericOrigin`); probabilidade nunca disfarçada de prova.
5. **`ProofOrigin`** (spec completa em Feature-A4) anexado a todo Result novo.
6. Pins de Examples+Solutions reais dos EPUBs como acceptance criteria; goldens byte-a-byte;
   corpus REPL `.in.txt/.expect.txt/.gt.wl` (nomenclatura `NN_nome` de `ui/tests/repl_corpus/`).

---

<a id="feature-a1"></a>
## Feature A1 — `solve_linear_recurrence`: PARIDADE medida (JÁ EXISTE — não reduplicar)

### 1. DEFINIÇÃO matemática (fonte real)
D1 cap 6, Thm 6.8 (§6.1–6.2) + §6.3 raízes múltiplas + §6.4 complexas + Prop 6.17 (particular
para forcing Q(n)sⁿ). Regra: aₙ = c₁aₙ₋₁+…+c_k aₙ₋ₖ + f(n); fatorar charpoly; raízes rⱼ de
multiplicidade mⱼ ⇒ homogênea Σ qⱼ(n)rⱼⁿ; condições iniciais fixam constantes pela solução
COMPLETA (Pitfall Ex 6.18).

### 2. EQUIVALÊNCIA MATHEMATICA — medida (wl_rec_out.txt)

| WL medido | Valor | SymMath atual (medido) | Status |
|---|---|---|---|
| `RSolve[{a[n]==a[n-1]+6a[n-2], a[0]==1, a[1]==8}, a[n], n]` | `−(−2)ⁿ + 2·3ⁿ` | `recurrence([1,6],[1,8])` → `-(-2)^n + 2 * 3^n` `[exato]` | **PARIDADE byte-semântica** |
| `RecurrenceTable[..., {n,0,4}]` | `{1,8,14,62,146}` | `generated_terms` + `terms_checked` visível no Result | paridade de checagem |
| `RSolve` Hanoi `t[n]==2t[n-1]+1, t[0]==0` | `2ⁿ − 1` | `recurrence([2],[0],[1,1])` → `2^n + -1` | paridade |
| `RSolve` raiz dupla (Ex 6.12) | `(2−n)3ⁿ` | `recurrence([6,-9],[0,1])` → `1/3*n*3^n` (forma expandida equivalente) | paridade |
| `RSolve` par ω (Ex 6.10, período 6) | expressão COMPLEXA publicada | **sem forma fechada** (decisão de fatia); `period=6` detectado por repetição de pares | **LIMITAÇÃO DECLARADA** |

### 3. ESTADO atual documentado (API existente — paridade, não proposta nova)
`include/symmath/solver/recurrence.hpp` (SPRINT-2 F3): `RecurrenceSpec{coefficients, forcing,
initial_values}`, `ForcingTerm{coefficient, base}` (Q(n)=CONSTANTE apenas), `RecurrenceVerdict`
append-only com 6 valores (`Solved`, `InitialCountMismatch`, `OrderUnsupported`,
`CharacteristicRootsIncomplete`, `LinearSystemUndetermined`, `NonRationalInitialValue`),
`RecurrenceSolutionResult{verdict, failure, origin, closed_form, generated_terms, rule_verified,
terms_checked, period}`. Origem publicada: `verification_by_substitution` quando Solved
(test medido), `unverified` nas recusas.

**Limitações medidas/declaradas (gaps registrados, NÃO implementados aqui):**
- L1: Q(n) polinômio NÃO-constante (ex.: aₙ=2aₙ₋₁+n) fora da fatia — recusa nomeada implícita
  via forma do `ForcingTerm`; segunda onda registrada.
- L2: raízes complexas conjugadas sem forma fechada (só `period` quando existe) — ausência
  nomeada honesta (`CharacteristicRootsIncomplete`), jamais chute. Gap versus RSolve medido.
- L3: coeficientes simbólicos/paramétricos fora — `Rational` apenas.

### 4. SINTAZE REPL (já implementada — registrar e preservar)
```
recurrence([c1,..,ck],[a0,..,a_{k-1}])              ; homogênea
recurrence([c1,..,ck],[a0,..],[c,s])                ; forcante c·sⁿ (Prop 6.17)
```
Recusas nomeadas reais: `<initial_count_mismatch>`, `<linear_system_undetermined>`,
`<characteristic_roots_incomplete>` (quando aplicável). Alternativa rejeitada na sprint-2 e
prescrita manter: sintaxe de equação `recurrence(a(n)==a(n-1)+…, a(0)=1)` — exigiria parse de
família de índices; a forma-posicional `[c..]` é direta e o gabarito do livro mapeia 1:1.

### 5. PLANO DE TESTES (existentes — verificar, não duplicar)
Unit: `tests/solver_recurrence_test.cpp` cobre Ex 6.9 (com prova diff-dobra-zero), Ex 6.12 raiz
dupla, Ex 6.13 triangulares, Hanoi, Ex 6.20 forcing, Ex 6.10 período. Corpus: 169–172 medidos.
**Pins adicionais recomendados (RED-FIRST se surgirem falhas):** `recurrence([1,-1],[1,1])`
(raiz complexa → `<characteristic_roots_incomplete>` ou period — hoje corpus 171 cobre o caminho
ω; conferir se o expect fixation é o período) e `recurrence([2],[0],[3,1])` (forcing não-na-família
⇒ recusa nomeada — hoje só há cobertura de contagem).

### 6. VIABILIDADE
Custo: **zero** (existe). Dependências: charpoly/raízes/`linear_solve`/`canon_rat_*` existentes.
Riscos: manter goldens durante futuras ondas (L1/L2 mexeriam em `RecurrenceVerdict` append-only).
ROM: `recurrence.cpp.obj` = **38 KiB** host pré-strip (âncora medida, build tree). Demanda:
consumidores reais já no corpus (pins Fibonacci/Hanoi coordenados com o irmão S20).

---

<a id="feature-a2"></a>
## Feature A2 — Núcleo combinatório exato: `binomial_coefficient` / `factorial` / `multinomial_coefficient`

### 1. DEFINIÇÃO matemática (fonte real)
F1 §7.6 **Def 7.31**: (n k) definido por recursão de Pascal `(n+1 k+1)=(n k)+(n k+1)` com bordas
`(n 0)=1`, `(0 k+1)=0`; **Lemma 7.32**: k>n ⇒ 0, (n n)=1. D1 **Thm 2.23** (multinomial);
Ex 2.21 MISSISSIPPI = 11!/(1!4!4!2!) = 34650, duplo-contado por produto (11·210·15).
D1 Thm 3.7 (Vandermonde) como lei de teste cruzado.

### 2. EQUIVALÊNCIA MATHEMATICA — medida (wl_comb_out.txt)

| WL medido | Valor | Nota |
|---|---|---|
| `Binomial[11,4]` | 330 | base |
| `11*Binomial[10,4]*Binomial[6,4]*Binomial[2,2]` | 34650 | via-produto |
| `Factorial[11]/(Factorial[1]Factorial[4]Factorial[4]Factorial[2])` | 34650 | via-fatorial (mesma resposta — concordância multi-canal) |
| `Multinomial[1,4,4,2]` | 34650 | terceiro canal |
| `Length[Permutations[StringSplit["MISSISSIPPI",""]]]` | 34650 | quarto canal (bruto) |
| `Binomial[3,5]` / `Binomial[0,0]` | 0 / 1 | bordas Lemma 7.32 — são VALOR, não erro |
| `Sum[Binomial[7,k],{k,0,7}]` | 128 = 2⁷ | somas de linha |
| `Binomial[8,3] == Sum[Binomial[5,j]Binomial[3,3-j],{j,0,3}]` | True | Vandermonde |
| times nomeados: `Binomial[12,5]Binomial[7,4]Binomial[3,3]` | 27720 | Ex 2.22 (pin) |

**Veredicto:** WL traduz TOTALMENTE (`Binomial`/`Factorial`/`Multinomial` são internos exatos em
inteiros — mesma filosofia da casa). Sem necessidade de 'no-wl'.

### 3. API SymMath proposta (novo `core/combinatorics.hpp`)

```cpp
// Todo retorno decide em aritmética Integer EXATA (base medida: integer.hpp divmod/gcd).
struct BinomialResult {
  Integer value;                 // definido por Pascal; k>n => ZERO PROVADO (Lemma 7.32), não recusa
  FailureKind failure;           // InvalidArgument p/ n<0 ou k<0 (ausência ≠ palpite)
  ProofOrigin origin;            // ExactComputation (laço multiplicativo exato)
};
SYMMATH_API BinomialResult binomial_coefficient(long long n, long long k);

struct FactorialResult {
  Integer value;                 // arbitrário — overflow impossível por construção de Integer
  FailureKind failure;           // InvalidArgument p/ n<0
  ProofOrigin origin;            // ExactComputation
};
SYMMATH_API FactorialResult factorial(long long n);

struct MultinomialResult {
  Integer value;                 // n!/k1!…km!; soma(kᵢ)≠n => recusa nomeada (não é multinomial)
  FailureKind failure;           // + reason "multinomial_sum_mismatch" (literal canônico)
  ProofOrigin origin;
};
SYMMATH_API MultinomialResult multinomial_coefficient(const std::vector<long long>& parts);
```

Notas de design da casa: Result nomeado (falha tipada em vez de exceção); memoização opcional com
orçamento NAMED (eco `EquivalenceQuery::max_nodes`) — primeira versão SEM memo (simplicidade ROM);
argumento simbólico `(x choose 2)` fica registrado como segunda onda (exige nó AST novo).

### 4. SINTAZE REPL proposta
```
binom(n,k)                       ; ex.: binom(11,4) -> [exato] 330
fact(n)                          ; ex.: fact(11)    -> [exato] 39916800
multinomial([k1,k2,..])          ; ex.: multinomial([1,4,4,2]) -> [exato] 34650
```
- Saída com selo `[exato]` padrão do adaptador; valores gigantes são `to_decimal` da borda (política
  de strings: Integer já tem essa borda).
- **Decisão de sintaxe sensível — nome:** `binom` (curto, casa minúscula) vs `choose` (nota WL/matemática).
  Trade-off: `choose` é mais legível matematicamente, mas `binom` evita colisão mental com
  "selection functions" e mantém o catálogo uniformemente curto. **Proposta: `binom`; alternativa
  registrada: alias `choose` NÃO proposto (catálogo é fechado e caro de manter — um nome, um literal).**
- Recusas nomeadas: `invalid_argument` (n<0/k<0), `multinomial_sum_mismatch`. Linhas isoladas já
  avalia; nenhum símbolo novo no catálogo de constantes.
- Nada de notação `nCr`/`(n k)` na gramática: exigiria parênteses-aninhados ambíguos com MUL —
  recusa guidance ("use binom(n,k)") via `nome-desconhecido` natural do parser.

### 5. PLANO DE TESTES
**Unit** (`tests/core_combinatorics_test.cpp`, harness da casa):
- Positivos: (11 4)=330; 11!=39916800; multinomial(1,4,4,2)=34650; bordas (3 5)=0, (0 0)=1, (7 7)=1;
  identidade de Pascal ((5 2)=(4 1)+(4 2)) provada por igualdade dos Integers; somas de linha 2ⁿ até n=20.
- **Pins de concordância multi-canal** (padrão I-5): MISSISSIPPI pelas DUAS vias do livro
  (fatorial e produto) devem bater exatamente; Vandermonde concreto (8 3)=Σ(5 j)(3 3−j).
- Negativos (pins importantes): multinomial([1,4,4]) ⇒ `multinomial_sum_mismatch`; binom(-1,2) e
  binom(3,-1) ⇒ `invalid_argument` (nunca 0 silencioso — k>n=0 é matemática, n<0 é ERRO de domínio);
  fact(0)=1.
- Overflow: binom(200,100) tem 60 dígitos — valida limbs arbitrários (Integer já medido).

**Corpus REPL** (numeração continua após 313 — números finais na implementação):
```
NN_binom_basico.in.txt:     binom(11,4)
NN_binom_basico.expect.txt: binom(11,4)[exato] 330
NN_binom_bordas.in.txt:     binom(3,5) / binom(0,0)      expect: 0 e 1 (VALOR, não recusa — pin negativo forte)
NN_fact_mississippi.in.txt: multinomial([1,4,4,2])       expect: 34650
NN_fact_recusa.in.txt:      multinomial([1,4,4]) / fact(-2)  expect: recusado: … <multinomial_sum_mismatch> / <invalid_argument>
.gt.wl:                     {Binomial[11,4]; Factorial[11]/(1!4!4!2!)} — GT externo medido já em wl_comb_out.txt
```

### 6. VIABILIDADE
Custo: **S** (laços sobre `Integer` existente; zero máquinas novas além da multiplicação — a própria
`integer.cpp.obj` de 174 KiB já paga a aritmética). Dependências: nenhuma nova. Riscos: quase
nenhum — superfície de recusa mínima; ROM delta estimado **~4–8 KiB obj host** [MEDIR-DEPOIS].
Demanda honesta: **não há consumidor no pipeline de cálculo hoje** — o valor é pedagógico
(gabaritos D1/F1 como acceptance criteria prontos) e estrutural (A3 usa `binom` em Sylow/orbits;
provabilidade discreta futura consome). Registrar como tal.

---

<a id="feature-a3"></a>
## Feature A3 — Toolkit modular certificado (F1 cap 9) + golden RSA ponta-a-ponta

### 1. DEFINIÇÃO matemática (fontes reais, todas verificadas no texto extraído)
- **Prop 9.21** (F1 §9.4): inverso modular de a mod n existe ⇔ gcd(a,n)=1, único mod n (via Bézout/Thm 8.22).
- **Alg 9.26 square-and-multiply**: potências modulares pelos dígitos binários do expoente.
- **Prop 9.30**: φ multiplicativo; **Thm 9.27 (CRT)**: módulos coprimos ⇒ solução única mod ∏mn;
  Pitfall §9.6: não-coprimos ⇒ solvabilidade DECIDIDA por divisibilidade, unicidade só mod lcm.
- **Ex 9.31 + Prop 9.32 (F1 §9.7 — ver correção M9):** RSA toy: p=61, q=53, n=3233, φ=3120, e=17
  ⇒ d=2753 (17·2753=46801=15·3120+1), m=65 ⇒ c=65¹⁷ mod 3233=2790 ⇒ 2790²⁷⁵³ mod 3233=65.

### 2. EQUIVALÊNCIA MATHEMATICA — medida (wl_mod_out.txt)

| WL medido | Valor | Tradução SymMath | Observação medida |
|---|---|---|---|
| `PowerMod[7,100,10]` | 1 | `mod_pow` | Ex 9.17 (último dígito de 7¹⁰⁰) |
| `PowerMod[3,100,7]` | 4 | `mod_pow` | Ex 9.18 — quadrados intermediários conferem |
| `EulerPhi[15]`, `[100]`, `[4]` | 8, 40, 2 | `euler_phi` | φ(4)=2≠φ(2)²=1 (pin negativo) |
| `PrimeQ[61]`, `[53]` | True | `primeQ` | pré-condição RSA |
| `PrimeQ[3233]` | False | `primeQ` | NEGATIVO: n=p·q — `FactorInteger[3233]={{53,1},{61,1}}` |
| `PrimeQ[561]` | False | `primeQ` | **561 = primeiro número de Carmichael** — falsos-positivos de Fermat/MR ingênuo morrem aqui; nosso witness tipado é a resposta certa |
| `PrimeQ[2^61-1]` | True | `primeQ` | Mersenne — prova determinística existe |
| `ModularInverse[17,3120]` | 2753 | `modular_inverse` | Bézout estendido |
| `ChineseRemainder[{2,3},{3,5}]` | 8 | `chinese_remainder` | caso coprimo |
| `Solve[Mod[x,4]==1 && Mod[x,6]==2, x, Integers]` | `{}` | `chinese_remainder` | INSOLÚVEL decidido (paridade) — pin negativo do Pitfall §9.6 |
| `ChineseRemainder[{1,2},{4,6}]` | **retorna o próprio termo NÃO RESOLVIDO, sem erro** | recusa nomeada | WL silencia; a casa RECUSA COM NOME — divergência deliberada registrada |

Todos traduzem; **'no-wl' desnecessário** neste recorte (FunctionDomain/CRT-genérico pertencem a
outro lote). Detalhe medido: `ModularInverse[17,3120]` exige coprimidade — WL também recusa
silenciosamente; nós publicamos causa.

### 3. API SymMath proposta (novo `core/number_theory.hpp`)

```cpp
struct PowModResult {
  Integer value;               // base^exp mod modulus, EXATO via square-and-multiply (Alg 9.26)
  FailureKind failure;         // InvalidArgument p/ modulus<=0 ou exp<0 (expoente negativo exige
                               // inverso modular — recusa nomeada "negative_exponent_needs_inverse")
  ProofOrigin origin;          // ExactComputation
};
SYMMATH_API PowModResult mod_pow(const Integer& base, const Integer& exp, const Integer& modulus);

/// Primalidade SEMPRE certificada ou recusada — nunca heurística silenciosa.
struct PrimalityReport {
  bool is_prime;               // true somente com witness determinístico
  enum class Witness : unsigned char {   // APPEND-ONLY
    None,                      // não-primo PROVA por divisor encontrado
    FactorFound,               // divisor próprio publicado (certifier = esse divisor)
    TrialDivisionBound,        // trial division completa até sqrt(n) — PROVA exaustiva
    LucasCertificate           // segunda onda: certificado Lucas-Lehmer/Pratt (não nesta fatia)
  };
  Integer certifier;           // divisor próprio OU limitante testado — legível pelo usuário
  FailureKind failure;         // budget esgotado em n grande => recusa nomeada, não palpite
  ProofOrigin origin;          // ExhaustiveEnumeration (trial division) — ver regra A4-R5
};
SYMMATH_API PrimalityReport primeQ(const Integer& n);

struct ModularInverseResult {
  Integer inverse;             // em [0, n); existe ⇔ gcd(a,n)=1 DECIDIDO em aritmética exata
  Integer gcd_value;           // evidência visível (Prop 9.21)
  FailureKind failure;         // "not_coprime" nomeado quando gcd≠1
  ProofOrigin origin;          // ExactComputation (Euclides/Bézout)
};
SYMMATH_API ModularInverseResult modular_inverse(const Integer& a, const Integer& n);

struct EulerPhiResult {
  Integer value;               // via fatoração completa n=∏pᵢ^eᵢ (Prop 9.30)
  FailureKind failure;         // "factorization_incomplete" se trial division exceder orçamento
  ProofOrigin origin;          // ExactComputation
};
SYMMATH_API EulerPhiResult euler_phi(const Integer& n);

/// CRT: coprimos ⇒ classe única mod ∏ (Thm 9.27); NÃO coprimos ⇒ solvabilidade DECIDIDA:
/// insolúvel ⇒ ausência nomeada; solúvel ⇒ unicidade SOMENTE mod lcm (registrado no Result).
struct CrtResult {
  Integer solution;            // em [0, lcm ou produto, conforme o caso)
  Integer uniqueness_modulus;  // = ∏ (coprimo) ou lcm (geral) — o usuário vê qual vale
  std::size_t congruences_satisfied;  // evidência: quantas congruências fecharam (substituição!)
  FailureKind failure;         // "crt_insoluble" nomeado (pin: x≡1(4), x≡2(6))
  ProofOrigin origin;          // ExactComputation (decisão) + nota de substituição nos termos
};
SYMMATH_API CrtResult chinese_remainder(const std::vector<Integer>& residues,
                                        const std::vector<Integer>& moduli);
```

**Golden RSA ponta-a-ponta (aceitação integradora):** uma sequência de testes encadeia os 6 elos do
Ex 9.31, cada um re-checado independentemente (padrão I-5 do lote fundamentos):
`primeQ(61)=prime` ∧ `primeQ(53)=prime` → `euler_phi(3233)=3120` → `modular_inverse(17,3120)=2753`
∧ 17·2753−1=46800=15·3120 → `mod_pow(65,17,3233)=2790` → `mod_pow(2790,2753,3233)=65`.
Qualquer elo quebrado derruba o golden com o Elo NOMEADO no motivo.

### 4. SINTAZE REPL proposta
```
powmod(b,e,m)                   ; powmod(7,100,10)   -> [exato] 1
isprime(n)                      ; isprime(3233)      -> recusado: ... <composite_factor_found: 53>
                                 ; isprime(61)       -> primo (witness: trial_division_bound)
phi(n)                          ; phi(3120)... wait: phi(15) -> [exato] 8
invmod(a,m)                     ; invmod(17,3120)    -> [exato] 2753
crt([r1,..],[m1,..])            ; crt([2,3],[3,5])   -> [exato] 8
```
- **Decisões de sintaxe sensíveis:**
  - Nome: `isprime` vs WL-spelling `primeq`. Trade-off: `isprime` lê como predicado booleano (a
    saída É um laudo); `primeq` espelha WL. **Proposta: `isprime`; `primeq` fica registrado como
    alternativa rejeitada** (evitar dois nomes pro mesmo canal).
  - `invmod` vs `minv` vs WL `ModularInverse`. **Proposta: `invmod`** (curto, sem colisão com o
    `inverse()` matricial da lib — importante: `inverse` JÁ é dono do inverso de matriz no linalg).
  - Congruências `a ≡ b (mod m)`: **NÃO proposta** — exigiria token novo e análise ambígua; o par
    `(powmod(a,k,m), powmod(b,k,m))` expressa tudo sem gramática nova. Registrado como decisão
    (alternativa: comando dedicado `cong(a,b,m)` comparando dois residues — barata, segunda onda).
- Recusas nomeadas (append-only): `composite_factor_found`, `not_coprime`, `crt_insoluble`,
  `factorization_incomplete`, `negative_exponent_needs_inverse`, `budget_exceeded`.
- Saídas de laudo levam o certifier visível (ex.: `<isprime 3233: composite, factor 53>`) —
  string construída APENAS na borda de diagnóstico.

### 5. PLANO DE TESTES
**Unit** (`tests/core_number_theory_test.cpp`):
- Positivos: todos os valores da tabela WL acima como goldens (7¹⁰⁰ mod 10=1; 3¹⁰⁰ mod 7=4 com os
  seis quadrados intermediários publicados; φ(15)=8=φ(3)φ(5); φ(100)=40; cadeia RSA completa elo-a-elo).
- **Pins negativos obrigatórios (pitfalls medidos do livro):**
  - `x≡1 (mod 4) ∧ x≡2 (mod 6)` ⇒ `crt_insoluble` (paridade — Pitfall §9.6);
  - cancelar 2 em 2·3≡2·0 (mod 6) é INVÁLIDO — teste de que `modular_inverse(2,6)` recusa
    `<not_coprime>` (gcd=2 visível);
  - reduzir expoente mod m em vez de mod φ(n) é ERRADO: pin duplo `mod_pow(2,10,7)=2` mas
    `mod_pow(2,3,7)=1` — mostra que a API NÃO faz redução silenciosa;
  - φ(4)=2 ≠ φ(2)²=1 — teste direto contra multiplicatividade ingênua;
  - `isprime(561)` ⇒ NÃO-primo (Carmichael) — mata primacidade por Fermat ingênuo;
  - `isprime(3233)` ⇒ não-primo com fator 53 publicado.
- Certificados: todo output `is_prime=true` carrega `Witness != None` (teste de invariant);
  budget de trial division esgotado em n grande ⇒ recusa nomeada (nunca "provável").

**Corpus REPL:**
```
NN_rsa_golden.in.txt:  isprime(61) / isprime(53) / phi(3233) / invmod(17,3120) / powmod(65,17,3233) / powmod(2790,2753,3233)
NN_rsa_golden.expect.txt: 6 canais, cada elo byte-exato (2753, 2790, volta a 65)
NN_mod_pitfalls.in.txt:   crt([1,2],[4,6]) / invmod(2,6) / isprime(561) / isprime(3233)
                          expect: recusas nomeadas <crt_insoluble> <not_coprime> + laudos compostos
.gt.wl: {PowerMod[7,100,10]; PrimeQ[561]; ModularInverse[17,3120]; ChineseRemainder[{2,3},{3,5}]}
       — GT já medido em wl_mod_out.txt (incluindo o comportamento non-evaluated do WL em não-coprimo)
```

### 6. VIABILIDADE
Custo: **S-M** (tudo em `Integer` exato; square-and-multiply ~20 linhas; Euclides estendido já é o
primo de `divmod`; trial division com limite é o núcleo barato; CRT é costura de inversos+Bézout).
Dependências: `integer.hpp` (medido presente). Riscos: trial division em n grande pode demorar —
mitigação = orçamento NAMED desde o dia 1 (precedente `factor_report`/SHC-195, medido); sem risco de
golden (saída inteira em decimais). ROM estimado **~15–30 KiB obj host** [MEDIR-DEPOIS; âncora:
recurrence 38 KiB faz mais trabalho]. Demanda honesta: consumo didático (RSA é o exemplo-rei do cap
9); nenhum consumidor no pipeline de cálculo hoje.

---

<a id="feature-a4"></a>
## Feature A4 — `ProofOrigin`: especificação COMPLETA append-only

**Estado medido (M1/M4):** o enum JÁ existe em `include/symmath/core/proof_origin.hpp` com 7
valores e literais verificados em runtime (`unverified`, `exact_computation`,
`verification_by_substitution`, `rewriting_proved`, `exhaustive_enumeration`,
`structural_induction`, `user_assumed`). O que falta e este doc entrega é a **especificação
completa do vocabulário natural deste recorte**: semântica norma­tiva, regras de atribuição por
canal, protocolo de extensão e anti-regras. F1/F4 são a fonte teórica (boxes "In Lean" +
pipeline math3-lean cap 11: toda declaração amarrada a um label + checagem por mudança;
F4 Def 9.1: o checador valida PROVAS, nunca enunciados).

### 1. DEFINIÇÃO (normativa)
`ProofOrigin` responde: **QUAL prova (ou ausência dela) validou o conteúdo publicado?** É metadado
tipado — não é máquina nova de provas. Um Result sem origem declarada publica `Unverified`, jamais
um valor mais forte do que foi medido ("sem prova nada publicado" vira TIPO).

### 2. SEMÂNTICA POR VALOR (vocabulário fechado, com fonte nos livros)

| Valor | Semântica normativa | Fonte nos livros | Exemplos de canais que usam |
|---|---|---|---|
| `Unverified` | publicado sob condição pendente (= `ConditionalUnchecked` hoje); default estrutural | F2 cap 4 (⊨ vs ⊢: publicar BAIXO-de-hipóteses ≠ prover) | intg FTC-paramétrica antes de certified gate |
| `ExactComputation` | aritmética exata decidida (Integer/Rational/Bareiss/canon_rat); sem componente de busca finita nem substituição | F1 caps 8–9 (algoritmo da divisão, Bézout — procedimentos decisivos) | `mod_pow`, `modular_inverse`, `euler_phi`, `chinese_remainder` (decisão), Bareiss |
| `VerificationBySubstitution` | forma substituída na equação/regra e o resíduo dobrou zero (gate de resíduo) | F4 cap 9 (rank-nullity provado DUAS vezes — verificar substituindo em ambas) | `solve_linear_recurrence` Solved, EDO residual, intg oracle |
| `RewritingProved` | cadeia de reescritas sonoras (motor de rules; `equivalent()`) | F4 cap 7 (simp — automação sonora) | simplify/expansion provados, `equivalent` true |
| `ExhaustiveEnumeration` | busca finita completa dentro de orçamento declarado | F2 cap 1 (tabela-verdade 2ⁿ como teste exaustivo) | trial division de `primeQ`, `validate_formula`, detecção de período |
| `StructuralInduction` | base+paso verificados até limite declarado | F1 cap 7 (indução; box Lean `rec_hanoi_moves`) | reservado (futuro: indução simbólica; recorrência usa VerificationBySubstitution hoje) |
| `UserAssumed` | hipótese DECLARADA pelo chamador (Conditions); nunca prova | F4 Def 9.1 (statement-first: humanos leem enunciados; checador não valida hipóteses externas) | resultados condicionais propagando `Assumptions` |

### 3. REGRAS DE ATRIBUIÇÃO (norma da casa, codificável em ctest)
- **R1 (default):** campo appended nasce `Unverified`; campos novos NÃO promovem comportamento
  antigo (goldens byte-a-byte intactos — wire é caso-a-caso onde a casa JÁ prova).
- **R2 (ponto único):** literais ASCII snake_case só em `proof_origin_name`; apresentação publica
  daqui, nunca texto próprio (`docs/politica_strings.md`).
- **R3 (append-only):** valores podem ser ACRESCENTADOS no fim; renumerar/remover é proibido
  (espelho DEC-35). Próximo candidato legítimo (só se implementado): `ReductionFromCertifiedTheorem`
  (aplicação de teorema decidível a dado certificado — ex.: ModPrimesJoint de A6 usa
  `ExactComputation` HOJE porque graus mod-p são computação exata; NÃO inventar valor especulativo).
- **R4 (força máxima):** um Result NUNCA alega origem mais forte do que a medição realizada:
  se o laço acabou por orçamento, é `Unverified`+condição, não `ExhaustiveEnumeration`.
- **R5 (desambiguação primalidade):** trial division até √n fecha `ExhaustiveEnumeration`; um futuro
  certificado Lucas (que VERIFICA uma fatoração claimada por substituição em n−1=∏…) fecharia
  `VerificationBySubstitution` — a distinção está na natureza da validação, não no tamanho do número.
- **R6 (conditions visíveis):** `conditions` não-vazio implica origem ∈ {`Unverified`,
  `UserAssumed`} OU explicação nombrada — resultado condicional nunca fecha canal de prova absoluta
  (I-2 do lote fundamentos: Γ⊨φ ⇔ Γ∪{¬φ} insatisfatível — hipótese mínima falla é informação publicada).
- **R7 (Def 9.1):** validar a prova não valida o enunciado — os pin GOLDENS continuam sendo a última
  fronteira humana; testes de origem fixam o PAR (valor, origem) como golden único.

### 4. EQUIVALÊNCIA MATHEMATICA
**'no-wl' JUSTIFICADO:** Mathematica não publica a origem da validação de seus resultados —
`Solve` devolve soluções sem metadado de prova; `TautologyQ` usa decisão interna opaca; não há
campo análogo a `ProofOrigin` em ninguna função pública (nem `Assuming`/`Verify` — que validam por
substituição mas sem ROTULAR o resultado). Este é um dos poucos pontos onde a CASA É MAIS ESTRITA
que WL: todo valor sai com procedência tipada. (`Verify[test]` WL é o gesto mais próximo — registrado.)

### 5. SINTAZE REPL proposta
Campos de origem já circulam nos selos (`[exato]`, `condicoes:`, `recusado: <literal>`). Proposta
minimalista append-only: quando um canal ganhar origem NOVA visível ao usuário, o selo existente
recebe sufixo estável — ex.: período de recorrência já publica detecção exaustiva; o rótulo hoje é
`[exato]`. **Proposta: NÃO criar sintaxe nova de origem no REPL nesta rodada** (selo `[exato]` +
refusals nomeados já transportam a informação essencial; expanding o protocolo de selos seria
break de golden em massa). Decisão registrada com alternativa: sufixo `[provado|por-substituicao]`
na borda — adiada até haver consumidor pedindo.

### 6. PLANO DE TESTES
- Unit: já existe `tests/proof_origin_test.cpp` (medido) — manter; adicionar cenário por canal novo
  à medida que entra (cada feature A2/A3/A5/A6 declara sua origem expected no scenario).
- **Invariant global (ctest dedicado):** varredura de Results amostrais asserts:
  origem ∉ força-máxima quando `rule_verified==false`; `conditions` não-vazio ⇒ R6.
- Corpus: sem linhas novas (metadado não muda gramática); goldens de selo existentes permanecem.

### 7. VIABILIDADE
Custo: **S** (disciplina, não código; enum 1 KiB obj medido). Dependências: nenhuma. Riscos:
wire incorreto inflar confiança — mitigado por R4 + ctest de invariant. ROM: **1 KiB medido**.
Demanda: é a espinha dorsal de confiança do lote inteiro — todas as demais features dependem dela.

---

<a id="feature-a5"></a>
## Feature A5 — Fragmento proposicional: `validate_formula` (tautologia por enumeração com orçamento)

### 1. DEFINIÇÃO matemática (fonte real)
F2 cap 1: fórmula/tabela-verdade; **Prop 1.28**: Γ⊨φ ⇔ Γ∪{¬φ} insatisfatível; tautologia ⇔ ¬φ
insatisfatível; funções-verdade 2^{2ⁿ}. F2 Prop 2.6: conversão em CNF PODE explodir — orçamentos
sempre visíveis. DPLL (Fig 2.1: 3 nós vs 16 linhas) e Horn Alg 2.27 ficam como segunda onda.

### 2. EQUIVALÊNCIA MATHEMATICA — medida (wl_taut_out.txt)

| WL medido | Valor | SymMath proposto |
|---|---|---|
| `TautologyQ[p \|\| !p]` | True | `taut(p \|\| !p)` → tautology=true |
| `TautologyQ[p && !p]` | False | `taut(p && !p)` → false, falsifiable=true |
| `TautologyQ[Implies[p, Implies[q,p]]]` | True | `taut(p -> (q -> p))` |
| `BooleanTable[p \|\| q, …]` | matriz {{T,T,T,T},…} | enumeração interna (matriz pública = segunda onda) |

Tradução direta; `'no-wl'` desnecessário. Nota medida: WL não expõe orçamento — a casa expõe
(`assignments_checked`), ecoando `EquivalenceQuery::max_nodes`.

### 3. API SymMath proposta (novo `core/logic.hpp` — fragmento, sem AST nova no core)

Representação mínima VIÁVEL sem tocar o core de Expression: fórmula é árvore de
`FormulaNode{kind ∈ {Var(idx), Not, And, Or, Impl, Iff}, kids}` — struct própria do módulo
(sorts LOCAIS, não Expression unificada — respeita a objeção estrutural registrada no lote
anterior: element≠scalar permanece fora; variáveis são INDEXADAS, nomes só na borda).

```cpp
struct FormulaVar { long long id; };  // símbolos da sessão; nomes via borda única

struct ValidityResult {
  bool tautology;             // true <=> TODAS as 2^n atribuições fecham (PROVA por enumeração)
  bool falsifiable;           // existe atribuição que falsifica — witness visível
  std::vector<bool> counterexample;  // primeira falsificação encontrada (empty se tautologia)
  long long assignments_checked;     // orçamento GASTO — visível (Prop 2.6: normalizar custa)
  long long variables_used;
  FailureKind failure;        // AssignmentBudgetExceeded nomeado (append-only)
  ProofOrigin origin;         // ExhaustiveEnumeration quando decidiu; Unverified senão
};
SYMMATH_API ValidityResult validate_formula(const Formula& phi,
                                            std::size_t assignment_budget /*default 1<<16*/);
```
Construtores da fórmula na borda C++: `fvar(i)`, `fneg(phi)`, `fand(a,b)`, `for_(a,b)`,
`fimplies(a,b)` (abreviações de fábrica; apêndices permitidos depois).

### 4. SINTAZE REPL proposta — DECISÃO SENSÍVEL DE GRAMÁTICA (medida M6: não há conectivos no léxico)

**Proposta primária — tokens append-only:** acrescentar `&&`/`||`/`!` ao léxico do parser
(`TK_AND`, `TK_OR`, `TK_NOT` após `TK_GE`) e nós `SYM_N_AND/OR/NOT` **append-after `SYM_N_GE`**
(valores históricos estáveis — precedente literal DESIG-FASE1 medido em parser.h), consumidos
SOMENTE pelo comando novo:
```
taut(expr)                    ; taut(p || !p)     -> tautologia: sim (atribuicoes: 4, origem: enumeration)
taut(p && !p)                 -> tautologia: nao; contraexemplo: p=true,q=false
```
Regras de escopo: conectivos fora de `taut(...)` ⇒ recusa nomeada `connectives_only_in_taut`
(o core de Expression NÃO ganha nós lógicos — a decisão que mantém a objeção estrutural fora).

**Alternativas e trade-offs:**
- (B) parser interno próprio do adaptador para fórmulas: zero tocar no parser do núcleo, mas cria
  SEGUNDA VERDADE gramatical — viola o princípio "fonte única" da casa. Rejeitada.
- (C) strings tipadas tipo `taut("p&&q")`: digável mas fora do modelo span-position do parser
  (erro posicional perdido). Rejeitada.
- Precedência: `!` > `&&` > `||` (padrão C, ensinado no F2 cap 1); parênteses livres.

**Decisões sensíveis heranças da fronteira (§7):** a mesma mecânica append-after serve para
futuros sorts (grupo/anel) SEM tocar Expression unificada — registrado, não usado agora.

### 5. PLANO DE TESTES
**Unit** (`tests/core_logic_test.cpp`):
- Positivos: `p∨¬p`; `p→(q→p)`; De Morgan dupla (F1 Prop 1.14); `((p→q)∧p)→q` (modus tollens-style).
- **Negativos importantes:** `p∧¬p` ⇒ false+falsifiable+witness; `p→q` NÃO tautologia (contraexemplo
  p=T,q=F exato); variável isolada `p` ⇒ false.
- Orçamento: fórmula com vars > log2(budget) ⇒ `assignment_budget_exceeded` (pin do Prop 2.6 —
  explosão visível, nunca hang).
- Invariant: tautology=true ⇒ origin==ExhaustiveEnumeration ∧ assignments_checked==2^n (teste de R4).

**Corpus REPL:**
```
NN_taut_de_morgan.in.txt:  taut(!(p && q) || (!p || !q))
NN_taut_neg.in.txt:        taut(p && !p)      expect: contraexemplo visível
NN_taut_budget.in.txt:     taut(...) com 20 vars  expect: recusado: ... <assignment_budget_exceeded>
.gt.wl: {TautologyQ[...]} — medido em wl_taut_out.txt
```

### 6. VIABILIDADE
Custo: **M** (léxico+nós append no parser C99 + tradutor + evaluador gray-code/bitmask trivial).
Dependências: nenhuma do core de Expression (deliberado). Riscos: tocar gramática do parser afeta
TUDO — mitigação: nós/tokens novos só são ACEITOS dentro de `taut(...)`; fuzz corpus existente deve
passar intacto (teste de regressão gramatical explícito no plano). ROM estimado **~10–20 KiB obj
host** [MEDIR-DEPOIS]. Demanda honesta: pedagógica (F2 cap 1 é porta de entrada declarada); nenhum
consumidor no pipeline de cálculo — registrar.

---

<a id="feature-a6"></a>
## Feature A6 — Certificado de irredutibilidade: `irreducibility_report` (ModPrimesJoint × Eisenstein)

### 1. DEFINIÇÃO matemática (fontes reais, verificadas em evidence/algebra_read/key_examples.txt)
A4 cap 6:
- **Ex 6.2** (x³−3x−1 sobre ℚ): sem raíz racional ⇒ irredutível (Thm 6.1) — scan de raízes já existe.
- **Ex 6.10 (a joia):** f=x⁵−x−1. Mod 2 os graus-de-fator são {2,3}; mod 23 são {1,4}. Conjuntos
  disjuntos (nenhum grau comum) ⇒ NÃO existe fator over ℤ de grau possível ⇒ f IRREDUTÍVEL.
  "Neither prime by itself proves this."
- **Ex 6.16:** nenhum shift f(x+a) é Eisenstein em qualquer p — pin negativo metodológico.
- Eisenstein (cap 6 §6.x) + primitividade (Gauss, cap 5) compõem o veredicto.

### 2. EQUIVALÊNCIA MATHEMATICA — medida (wl_irred2_out.txt, wl_perm_out.txt)

| WL medido | Valor | Tradução |
|---|---|---|
| `IrreduciblePolynomialQ[x^5-x-1]` | True | veredicto final |
| `FactorList[x^5-x-1, Modulus->2]` graus | **{2,3}** | exatamente o Ex 6.10 |
| `FactorList[x^5-x-1, Modulus->23]` graus | **{1,4}** | disjunto de {2,3} ⇒ PROVA |
| `IrreduciblePolynomialQ[x^3+x+1, Modulus->5]` | True | pin F₅ |
| `IrreduciblePolynomialQ[x^3-3x-1]` | True | Ex 6.2 |
| `IrreduciblePolynomialQ[x^2-1]` | False | NEGATIVO |
| `FactorList[x^5-x-1]` (ℚ) | ele próprio | confirma irredundância |

**Simetria notável:** a casa JÁ tem `FactorList`-análogo em QQ (`factor_complete`) e o scan de
raízes racionais (`factor_report` SHC-195) — falta apenas o laço mod-p + o certificado tipado. WL
computa os graus mas NÃO publica por qual Teorema decidiu (`IrreduciblePolynomialQ` é caixa-preta);
a casa publicará o METODO (I-4 do lote álgebra generalizado).

### 3. API SymMath proposta (sibling de `algebra/factor.hpp` — padrão DES12-F additive, já adotado)

```cpp
/// Evidência de UM primo: graus dos fatores irrredutíveis de f mod p (f monico ou com
/// content=1 sobre Z — leading-coef invertível mod p exigido; violação => recusa nomeada).
struct ModPrimeDegrees {
  long long p;                     // primo usado
  std::vector<long long> degrees;  // multiconjunto de graus mod p — a evidência CRUA
};

struct IrreducibilityReport {
  enum class Verdict : unsigned char {  // APPEND-ONLY
    None,                      // nada provedo (recusa/budget)
    IrreducibleProved,         // certificado completo — witness abaixo decide QUAL
    ReducibleFactorized,       // fatoração completa em QQ publicada (factor_complete path)
    Undecided                  // nem prova nem refuta — conditions carregam o faltante
  };
  enum class Certificate : unsigned char {   // APPEND-ONLY — materializa I-4/A4-§6.10
    None,
    RationalRootScan,          // scan completo de raízes racionais sem hit (deg>=1)
    EisensteinAt,              // Eisenstein direto em p (certifier = p)
    ShiftedEisenstein,         // f(x+a) Eisenstein (a, p publicados)
    ModPrimesJoint             // DOIS+ primos com conjuntos de graus disjuntos — Ex 6.10
  };
  Verdict verdict;
  Certificate certificate;
  std::vector<ModPrimeDegrees> evidence;   // TODOS os primos usados com seus graus (legível)
  Integer eisenstein_prime;                // quando aplicável
  FailureKind failure;             // budget/leading-coef-não-invertível/recusa de entrada
  ProofOrigin origin;             // ExactComputation (graus mod-p são aritmética exata) quando
                                  // provedo; ExhaustiveEnumeration para o scan de raízes; senão Unverified
};
SYMMATH_API IrreducibilityReport irreducibility_report(const Expression& poly);
```
Algoritmo da fatia: (1) primitividade+content via `factor_content_and_primitive` (medido);
(2) scan de raízes racionais (reuso de `factor_report` SHC-195, orçamento herdado);
(3) Eisenstein direto e shifts pequenos com orçamento nomeado;
(4) ModPrimesJoint: primos pequenos em ordem até conjuntos de graus SE DISJUNTAREM (fatoração
mod-p por Berlekamp-lite/enumeração de factores — para a fatia, graus obtidos por fatoração completa
mod-p com limite de grau pequeno; esgotou ⇒ `Undecided`+condições, nunca chute).
Fatias pequenas (grau ≥ 2, coeficientes em long long) — fora disso recusa nomeada.

### 4. SINTAZE REPL proposta
```
irred(x^5 - x - 1)      ; -> irreductivel PROVADO: mod-primes-joint {2:[2,3], 23:[1,4]}
irred(x^2 - 1)          ; -> REDUTIVEL: (-1 + x)*(1 + x) (fatoracao completa)
irred(x^3 + x + 2)      ; -> indeciso: ... <budget/undecided explícito> — ausencia honesta
```
- Reusa a linha `factor` existente para o caminho redutível (parity: `factor(x^2-1)` já funciona —
  medido); `irred` adiciona só o LAUDO com testemunho. Nome `irred` vs `is_irreducible`:
  **proposta `irred`** (catálogo curto; o retorno é laudo+técnica, não booleano puro).
- Recusas: `outside_polynomial_domain` (herdado), `budget_exceeded`, `leading_coef_not_invertible`.

### 5. PLANO DE TESTES
**Unit** (`tests/algebra_irred_cert_test.cpp`):
- **Golden principal (Ex 6.10):** `irreducibility_report(x⁵−x−1)` ⇒ IrreducibleProved +
  ModPrimesJoint + evidence [{2,{2,3}},{23,{1,4}}] — bytes exatos da figure 6.3 do livro.
- Ex 6.2 x³−3x−1 ⇒ RationalRootScan (sem hit); Ex 6.3 cubics over F₅ (x³+x+1 irred mod 5);
  Eisenstein positivo direto (ex.: x⁴+4p? usar pin do próprio livro se houver — senão x²+2x+2 @p=2
  Eisenstein? não; pin canônico: x^n − p via Eisenstein@p — construir minimal).
- **Negativos importantes:** x²−1 ⇒ ReducibleFactorized (NUNCA "irred"); **mod 2 SOLO em x⁵−x−1
  ⇒ NUNCA IrreducibleProved** (graus {2,3} sozinhos não provam — o teste fixa que um primo exige
  parceiro disjoint ou outro certificado); Ex 6.16 shift-Eisenstein em x⁵−x−1 falha sistemáticamente
  ⇒ pin de que o canal NÃO inventa Eisenstein aqui; grau 1 (x−2) ⇒ ReducibleFactorized; não-polinomial
  (1/x) ⇒ recusa nomeada.
- Concordância multi-canal (I-1 do lote álgebra): x³−3x−1 provado por RationalRootScan E checado
  contra `factor_complete` (que o retorna ir-reduto) — dois caminhos, mesmo veredicto.

**Corpus REPL:**
```
NN_irred_x5.in.txt:     irred(x^5 - x - 1)
NN_irred_x5.expect.txt: irreductivel provado ... mod-primes-joint {2: [2,3], 23: [1,4]}
NN_irred_neg.in.txt:    irred(x^2 - 1)  ; irred(x^3 + x + 2)
                        expect: redutivel fatorado ; indeciso nomeado (pin negativo forte)
.gt.wl: {IrreduciblePolynomialQ[x^5-x-1]; FactorList[x^5-x-1, Modulus->2];
         FactorList[x^5-x-1, Modulus->23]} — GT medido (graus {2,3}/{1,4} confirmados)
```

### 6. VIABILIDADE
Custo: **M** (fatoração mod-p completa é a peça cara — para a fatia limitada proposta basta obter
GRAUS: enumerar divisores de grau ≤ deg/2 e testar coprimalidade via gcd em F_p[x] sobre `Integer`/
Rational mod p — algoritmo simples e exato; sem Berlekamp nesta rodada). Dependências: `factor.hpp`
(content/primitive + scan SHC-195 medidos), `Integer`, `polynomial_gcd`. Riscos: budget mal posto
vira hang em grau alto — orçamento desde o dia 1; risk baixo de golden (laudo novo).
ROM estimado **~20–40 KiB obj host** [MEDIR-DEPOIS]. Demanda honesta: nenhum consumidor no pipeline
de cálculo; valor de CONFIANÇA (certificados) + ponte A4↔solver já citada no insight I-4.

---

<a id="7-fronteira"></a>
## §7 FRONTEIRA — avaliação argumentada (Smith normal form, ℤ/nℤ, tabelas de Cayley, Sₙ)
### ⚠️ NÃO É SPEC — decisão do dono pendente desde A3/A4 §5 do lote anterior. Este registro
### formaliza as três opções de sintaxe sensível pedidas pelo briefing, para decidir SEM reler os EPUBs.

**Medidas que alimentam a decisão:** M5 (todos os símbolos de grupo/anéis ausentes por erro nomeado),
M10 (`SmithNormalForm` non-evaluated até nesta instalação WL), objeção estrutural do lote anterior
(sorts tipados vs Expression unificada — elemento∈grupo ≠ escalar), e a posição registrada
(insights_algebra §5: "slice educativo ultra-mínimo" vs "biblioteca separada").

### 7.1 Avaliações individuais

| Item | WL (medido) | Vale no recorte? | Argumento central |
|---|---|---|---|
| **Smith normal form** (A4 cap 9) | `SmithNormalForm` non-evaluated (M10) — paridade WL MESQUINADA | Não agora | Consumidor zero hoje; o loop que ela fecha (Jordan/racional de A2) depende de backlog O1/O3 que nem foram aprovados; algoritmo de redução é L e compete por manutenção sem destravar núcleo |
| **ℤ/nℤ como objeto** (A4 cap 2/7) | WL usa `Mod[n]`/`Z[n]` implicitamente; sem objeto público análogo | Só como Função-utilitária (já coberta por A3: `invmod`/`crt`/`powmod` decidem em Z/nZ na prática) | Um TIPO `ElementOfZmod` é exatamente a objeção estrutural (sort novo); as PERGUNTAS úteis sobre Z/nZ (existe inverso? ordem? CRT?) já respondem por A3 com inteiros + witnesses |
| **Tabelas de Cayley** (A3 caps 1–2) | WL: `CayleyTable` não nativo (grpophy Pacote xtract); `GroupOrder`/`Order` existem | Não agora | Entrada exige nested lists + tipagem de operação (símbolo binário); verificação (associatividade? identidade?) é O(n²)/O(n³) sem consumidor; a casa não tem sort de "elemento de grupo" |
| **Sₙ / permutação como objeto** (A3 cap 6) | `Signature[{2,3,1}]=1` e `Permutations[Range[5]]`=120 Medidos — WL tem NATIVO rico | Parcialmente: CONTAGEM+já está em A2 (`binom`/`fact`); SIGNATURE/composição de permutação-lista é a ÚNICA extensão plausível de baixo custo | Representar permutação como `std::vector<long long>` local (sort LOCAL, não Expression) + `perm_sign(list)`/`perm_compose(a,b)` custaria ~S e serviria M_σM_τ=M_{στ} (A3 Ex 3.2) — mas SEM consumidor hoje; registrar como candidata nº1 SE o dono pedir a fatia educativa |

### 7.2 Opções de sintaze sensível (propostas para DECISÃO, não para implementação)
1. **ℤ/nℤ notation:** (A) nada novo — perguntas resolvidas por A3; **(B)** `zmod(a,m)` publicando
   par (representante, n) sem tipo; (C) tipo `ZmodElement` (rejeitado: sort novo, objeção estrutural).
   Recomendo (A) hoje; (B) só se demanda aparecer.
2. **Sₙ:** (A) só contagem (`fact(n)`, em A2); (B) listas-de-permutação locais com `perm_sign`/
   `perm_compose` (sort local, ~S de ROM); (C) grupo-tipado completo (rejeitado). Recomendo (A)
   agora, (B) como PACOTE educativo se o dono decidir abrir a fronteira.
3. **Group tables:** (A) rejeitar; (B) comando `cayley(...)` apenas-VERIFICAÇÃO sobre nested lists
   (identity/inversos/ordem de elemento — sem construir teoria). Recomendo (A); (B) condicionado a
   demanda explícita (mesmo gate do lote anterior).

### 7.3 Recomendação final (decisão fica com o dono)
**Manter a fronteira FECHADA nesta rodada; consumir o valor de A3/A4 através das features A2+A3,
que já exercitam 100% do uso prático desses capítulos (contagem, congruências, inversos, RSA,
certificados) sem inventar sorts.** Se o dono abrir a fronteira depois, o pacote mínimo recomendado
é: (B)-permutação-local (custo S) — todo o resto (Smith, Cayley-builder, ℤ/nℤ tipado) permanece
como biblioteca-separada-candidata com os argumentos CONTRA do lote anterior íntegros e agora com
evidência adicional (M5+M10).

---

<a id="8-tabela-mestra"></a>
## §8 Tabela-mestra WL ↔ SymMath ↔ REPL

| Conceito | WL (medido) | SymMath proposto/existente | REPL |
|---|---|---|---|
| Binomial | `Binomial[11,4]`=330 | `binomial_coefficient` (A2, novo) | `binom(11,4)` |
| Fatorial | `Factorial[11]` | `factorial` (A2, novo) | `fact(11)` |
| Multinomial | `Multinomial[1,4,4,2]`=34650 | `multinomial_coefficient` (A2, novo) | `multinomial([1,4,4,2])` |
| Permutações (contagem) | `Permutations[Range[5]]`=120 | via `factorial` (A2) | `fact(5)` |
| Signatura | `Signature[{2,3,1}]`=1 | fronteira §7 (não spec) | — |
| Potência modular | `PowerMod[7,100,10]`=1 | `mod_pow` (A3, novo) | `powmod(7,100,10)` |
| Primalidade | `PrimeQ[561]`=False | `primeQ`+Witness (A3, novo) | `isprime(561)` |
| φ de Euler | `EulerPhi[15]`=8 | `euler_phi` (A3, novo) | `phi(15)` |
| Inverso modular | `ModularInverse[17,3120]`=2753 | `modular_inverse` (A3, novo) | `invmod(17,3120)` |
| CRT | `ChineseRemainder[{2,3},{3,5}]`=8; não-coprimo NON-EVALUATED | `chinese_remainder`+recusa nomeada (A3) | `crt([2,3],[3,5])` |
| RSA ponta-a-ponta | cadeia Ex 9.31 (F1 §9.7) | golden integrador A3 | 6 linhas encadeadas |
| Recorrência linear | `RSolve`/`RecurrenceTable` | `solve_linear_recurrence` (**EXISTE**) | `recurrence(...)` (**EXISTE**) |
| Tautologia | `TautologyQ[p\|\|!p]`=True | `validate_formula`+orçamento (A5, novo) | `taut(p \|\| !p)` |
| Tabela-verdade | `BooleanTable[...]` | enumeração interna (A5) | — |
| Irredutível ℚ | `IrreduciblePolynomialQ[x^5-x-1]`=True | `factor` existe; laudo novo A6 | `irred(x^5-x-1)` (novo) |
| Graus mod-p | `FactorList[..., Modulus->2]`={2,3} | evidência do A6 | dentro do laudo |
| Eisenstein | sem nativo direto (heurístico) | A6 Certificate | dentro do laudo |
| Ordem de grupo | `GroupOrder[SymmetricGroup[5]]`=120 | fronteira §7 | — |
| Smith normal form | NÃO resolvida/symbolic (M10) | fronteira §7 | — |
| Origem da prova | **'no-wl'** (caixa-preta; `Verify` é o análogo mais próximo) | `ProofOrigin` (**EXISTE**, spec completa A4) | selos `[exato]`/recusas |

---

<a id="9-rom"></a>
## §9 ROM — âncoras medidas + estimativas (TODAS [MEDIR-DEPOIS] embed/stripped)

Âncoras medidas hoje (obj host pré-strip, build tree): `proof_origin.cpp.obj` = **1 KiB**;
`recurrence.cpp.obj` = **38 KiB**; `integer.cpp.obj` = **174 KiB** (base existente, reutilizada);
lib total pre-link ~506 KiB definidas (size_ledger §2.1). Estimativas do lote (ordem de grandeza,
flagradas para medição pós-implementação no perfil embed):

| Feature | Obj host estimado | Natureza |
|---|---|---|
| A2 combinatório | ~4–8 KiB | laços sobre Integer existente |
| A3 toolkit modular | ~15–30 KiB | square-and-multiply + Euclides + trial division + CRT |
| A4 ProofOrigin | 1 KiB (MEDIDO) | disciplina; wire incremental quase grátis |
| A5 fragmento lógica | ~10–20 KiB | parser-append + avaliador bitmask |
| A6 irredutibilidade | ~20–40 KiB | fatoração mod-p limitada + orçamento |

Nenhuma feature toca trig/integ rules (onde size_ledger §14 mostra mora o peso); sem porta nova
aceitando índice posicional cru (D-INDEX/DEC-48). Arbitragem fina (KiB-a-KiB) é etapa MEDIR-DEPOIS
com `tools/` existente — registrada, não feita aqui (restrição: só docs+probes).

---

<a id="10-corpus-consolidado"></a>
## §10 Plano de corpus REPL consolidado (.in/.expect/.gt.wl)

Nomenclatura da casa: `ui/tests/repl_corpus/NN_nome.{in,expect,gt.wl}` com `NN` contínua (medido:
~313 pares; numeração final na implementação). Resumo dos blocos propostos (conteúdo-bruto nas
features acima):

| Bloco | Casos | Pins negativos chave |
|---|---|---|
| Combinatório (A2) | binom básico/bordas, multinomial, Vandermonde | `multinomial_sum_mismatch`; `fact(-2)` recusa; k>n=0 é VALOR (não recusa — pin conceitual) |
| Modular (A3) | RSA golden 6 elos; pitfalls | `crt_insoluble` (paridade); `not_coprime`; 561 Carmichael; 3233 composto; φ não-multiplicativo ingenuamente |
| Lógica (A5) | De Morgan; p∨¬p; modus | `p∧¬p` com contraexemplo; budget exceeded visível |
| Irredutibilidade (A6) | x⁵−x−1 joint {2,23}; x³−3x−1 scan | x²−1 redutível; primo-único NÃO prova; Eisenstein-shift falho (Ex 6.16) |
| Recorrência (A1) | verificar 169–172 intactos | adicionar forcing fora-da-família com recusa nomeada |

GT externos (.gt.wl): TODOS já medidos nesta sessão (`wl_comb/wl_mod/wl_taut/wl_irred2/wl_perm/wl_rec_out.txt`)
— a implementação copya os números daqui, sem depender de rede.

---

<a id="11-top-5"></a>
## §11 Top-5 valor/viabilidade + recomendação final de fronteira

**Top-5 (ordenado por valor ÷ custo):**
1. **A4 `ProofOrigin` (spec completa)** — custo S, valor MÁXIMO de confiança; já existe o enum
   (1 KiB medido); o trabalho restante é DISCIPLINA de wiring + invariant ctest. Porta de entrada de tudo.
2. **A3 toolkit modular + golden RSA** — custo S-M, valor alto (caso-real citado nos livros, pins
   byte-a-byte prontos, WL medido concordante); pitfalls do cap 9 viram testes de comportamento.
3. **A2 núcleo combinatório** — custo S, zero dependências novas; quatro canais WL concordantes em
   MISSISSIPPI dão acceptance criteria raros de qualidade.
4. **A6 certificado de irredutibilidade (ModPrimesJoint)** — custo M, valor único de CONFIANÇA
   (nada em WL publica por qual teorema decidiu); golden Ex 6.10 é đẹp do método da casa.
5. **A1 recorrência: PARIDADE documentada** — custo zero (existe, medido) + A5 lógica como aposta
   pedagógica opcional (custo M).

**Recomendação final sobre a fronteira álgebra-abstrata (decisão do dono):**
Manter FECHADA nesta rodada. Argumentos: (i) as features A2+A3 absorvem o valor prático de A3/A4
(cap 6 permutações-counting, cap 7 CRT, cap 9 RSA) sem sort novo; (ii) a objeção estrutural
(sorts tipados) segue íntegra e agora com duas evidências medidas novas (M5: 15 símbolos ausentes
por projeto implícito; M10: até o WL não avalia SmithNormalForm — a paridade que justificaria o
esforço é parcial nem no padrão-ouro); (iii) ROM/manutenção competiriam com goldens existentes sem
destravar nada do pipeline; (iv) se aberta depois, o pacote mínimo é permutação-local `perm_sign`/
`perm_compose` (~S), com tabelas/Smith/Z-mod-tipado como biblioteca-separada-candidata. Os itens
§7.2 ficam tabelados para decisão sem nova pesquisa.

---

*Gerado por agente do lote "abstrata+fundamentos"; artefatos de medição em `evidence/design_abs_read/`
(probes .cpp/.exe, absence_results.txt, wl_*.wl/wl_*_out.txt). Nenhum código alterado; nada pushado.
Coordenação: não pisa `api_propostas_calculo.md` (irmão).*