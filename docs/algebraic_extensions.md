# Extensões algébricas exatas — Fases A e B

> **Status:** Fases **A e B implementadas e commitadas** em `85d8b0ad`
> (`feat(algebraic): Phases A and B - exact field arithmetic Q[t]/m and real
> root isolation`). Fases **C, D e E não implementadas**: os pontos de entrada
> presentes na API devolvem `Unsupported` explicitamente; nada simula suporte.
> **Integração com expressões** (`solve`/`at`/`numv` sobre números algébricos)
> também **não** é alegada nesta entrega.
>
> **API pública:** `include/symmath/algebra/algebraic.hpp`
> (namespace `symmath::algebraic`).
> **Especificação:** `docs/symmath_v2_extensoes_algebricas_exatas.md`
> (Fase A em §4.1–§4.3 e §8; Fase B em §4.4 e §9).
> **Relatório de implementação e medições:** `docs/symmath_v2_algebraic_implementation_report.md`.

## 1. Visão geral

A entrega A/B transforma raízes nomeadas em objetos operacionais, sem
introduzir um segundo BigInt, um segundo simplificador ou uma tabela de
casos. A aritmética é sobre `symmath::Rational` existente, com polinômios
densos em ordem crescente. Não há `Context`/arena/handle neste repositório:
`Field` e `Element` são tipos de **valor** imutáveis. "Mesmo corpo" significa
mesmo módulo mônico normalizado; operações entre módulos diferentes falham
com `DomainMismatch` (nunca viram zero).

| Artefato | Papel |
|---|---|
| `include/symmath/algebra/algebraic.hpp` | API pública das Fases A/B e stubs C/D/E. |
| `src/algebra/algebraic_field.cpp` | Fase A: corpo, aritmética, norma/traço/mínimo. |
| `src/algebra/algebraic_root.cpp` | Fase B: isolamento real de raízes e `Number`. |
| `tests/algebraic_field_test.cpp` | Suíte fixa: casos A01–A74 e B01–B35. |
| `tests/algebraic_harness.cpp` | Harness diferencial (oráculo SymPy, host-only). |
| `tools/gen_algebraic_cases.py` | Gerador de casos do harness; não é ligado ao produto. |

Oráculos de teste são vetores de coeficientes racionais exatos e intervalos
certificados, nunca `simplify`/`eq` do próprio CAS. O código de produção não
contém tabelas de polinômios mínimos, listas de raízes nem regras para os
exemplos da especificação.

## 2. Fase A — corpos `Q[t]/m`

### 2.1 Representação

- `QPoly` = `std::vector<Rational>`, coeficientes em ordem crescente
  (`c0 + c1·t + …`), zeros finais removidos; o vetor vazio é o zero.
- `Field` guarda o módulo **mônico** sobre `Q`, de grau ≥ 1. Entradas não
  mônicas são normalizadas dividindo pelo coeficiente líder (ex.: `2t²−1`
  vira `t²−1/2`); sinais e conteúdo são normalizados na construção.
- `Element` guarda o `Field` de origem e coeficientes de grau `< deg(m)`,
  com zeros finais removidos (vazio == zero). Entradas de grau arbitrário
  são reduzidas por `m` em `from_coefficients`.
- Grau 1 é um caso válido (extensão trivial): o gerador vale um racional.

### 2.2 Irredutibilidade certificada

`make_field` só constrói o corpo após **prova** de irredutibilidade:

- grau 1 e grau 2 (discriminante/raiz racional);
- Eisenstein, incluindo Eisenstein após translação;
- fatoração modular completa: fatoração mod `p`, levantamento de Hensel e
  limite de Mignotte, com verificação exata por divisão. A fatoração é feita
  sobre a transformada mônica `F(t) = L^{n−1}·f(t/L)` e os fatores são
  mapeados de volta com busca de divisores de `L`.

Falhas são tipadas, nunca aceitas por hipótese (não há flag
`assume_irreducible`):

| Situação | Erro |
|---|---|
| Módulo zero ou constante | `InvalidPolynomial` |
| Módulo provadamente redutível | `ReducibleModulus` |
| Irredutibilidade não demonstrada | `UnknownIrreducibility` ou `BudgetExceeded` |
| Operandos de corpos diferentes | `DomainMismatch` |
| Inversão/divisão por zero | `DivisionByZero` |

Desligar todos os controles de prova (`use_eisenstein`,
`use_translation`, `use_modular_factorization`) faz `t⁴+1` ser recusado
— ver exemplo verificado na §5.

### 2.3 Aritmética e invariantes

- Soma/subtração/negação: coeficiente a coeficiente.
- Multiplicação: convolução seguida de resto por `m`, com redução inteira
  (`mul_mod`); custo `O(n²)` em operações sobre `Q`.
- Inversão: Euclides estendido fraction-free (`bezout_s`), rastreando só
  o cofator `s`; `div` é `a · inv(b)`.
- `pow`: quadrados sucessivos; expoentes negativos usam o inverso e a
  magnitude de `INT64_MIN` é tratada sem overflow de sinal.
- `norm` e `trace`: relativos ao corpo base, pela matriz de multiplicação
  por `a` (norma = determinante, via Bareiss fraction-free; traço = soma
  da diagonal). Não são a norma do corpo mínimo do elemento.
- `minpoly`: primeira dependência linear exata entre `1, a, a², …`.
  Não confundir com o polinômio característico (que pode ser potência do
  mínimo).
- `eval` (Horner no próprio corpo) e `as_rational` (só quando o vetor tem
  no máximo um coeficiente).

## 3. Fase B — isolamento real e `Number`

### 3.1 Isolamento real

- `rootof(p, k)`: `k`-ésima raiz **distinta** de `p`, zero-based, em ordem
  crescente. Multiplicidades são reportadas por `roots_real`, não pelo índice.
- O algoritmo usa a parte square-free de `p`, uma sequência de Sturm exata,
  limite racional de Cauchy e bisseção racional. A completude de
  `roots_real` (inclusive "não há raízes reais") é certificada por contagem
  de Sturm, não por ausência de evidência numérica.
- `root_in_interval(p, lo, hi)`: exige exatamente uma raiz distinta no
  intervalo aberto `(lo, hi)` (ou singleton exato quando `lo == hi`);
  0 ou ≥ 2 raízes, ou endpoint raiz, devolvem `InvalidCertificate`.
- `isolate_real(a, bits)` refina até largura `≤ 2^-bits` ou
  `BudgetExceeded`; `sign` e `compare_real` decidem por refinamento de
  intervalos (nunca por `double`).

### 3.2 Representação de `Number`

Um `Number` é um número algébrico **real** embutido, representado por:

- um polinômio mínimo mônico irredutível;
- um intervalo isolante aberto (ou singleton para raiz racional,
  `point_exact()`), com endpoints não-raízes;
- coeficientes expressando o valor como polinômio na raiz isolada.

A forma canônica produzida pela API tem coeficientes `[0, 1]`: o valor **é**
a raiz isolada. Por isso, resultados de operações são
**recanonicalizados**: por exemplo, `sqrt(2) + 1` devolve coeficientes
`[0, 1]` relativos ao *novo* mínimo `t²−2t−1` — não `[1, 1]` na base de
`sqrt(2)` (ver exemplo na §5).

- `is_zero_at`/`eval_at` testam `p(a) == 0` por resto exato.
- `equal` é ternário (`Truth::{True, False, Unknown}`); `Unknown` nunca é
  promovido a `False`.
- Aritmética de `Number` é suportada quando ambos os operandos têm o mesmo
  mínimo e o mesmo embedding, ou quando um operando é racional (coerção).
  Mínimos/embeddings diferentes exigem compositum (Fase C) e devolvem
  `Unsupported`.
- Serialização `ALG1` (`serialize_number`/`deserialize_number`) inclui
  mínimo, intervalo e flag de ponto exato; a desserialização revalida
  irredutibilidade e o certificado de isolamento. Na Fase B todo `Number`
  é real por construção, logo `is_real` sempre devolve `true`.

## 4. Resumo da API

Todos os métodos devolvem `Result<T>` (valor ou `Error` com código
`ErrorCode`); a biblioteca é `-fno-exceptions`. Assinaturas resumidas de
`include/symmath/algebra/algebraic.hpp`:

**Fase A — corpos e elementos**

```cpp
Result<Field>    make_field(const QPoly& modulus, const Limits& limits = {});
Result<QPoly>    modulus_of(const Field& f);
Result<uint32_t> degree_of(const Field& f);
Result<Element>  zero(const Field& f), one(const Field& f), generator(const Field& f);
Result<Element>  from_rational(const Field& f, const Rational& r);
Result<Element>  from_coefficients(const Field& f, const QPoly& coeffs,
                                   const Limits& limits = {});
Result<Element>  add/sub/neg/mul/inv/div(const Element& a, ...);
Result<Element>  pow(const Element& a, int64_t exponent);
Result<bool>     is_zero(const Element& a);
Result<bool>     equal_same_field(const Element& a, const Element& b);
Result<Rational> norm(const Element& a), trace(const Element& a);
Result<QPoly>    minpoly(const Element& a);
Result<Element>  eval(const QPoly& p, const Element& a);
Result<std::optional<Rational>> as_rational(const Element& a);
```

**Fase B — números algébricos reais**

```cpp
Result<Number> rootof(const QPoly& p, uint32_t distinct_index,
                      const Limits& limits = {});
Result<Number> root_in_interval(const QPoly& p, const Rational& lo,
                                const Rational& hi, const Limits& limits = {});
Number from_rational_number(const Rational& r);
Result<QPoly> minpoly(const Number& a);
Result<Number> eval_at(const Number& a, const QPoly& p);
Result<bool>   is_zero_at(const Number& a, const QPoly& p);
Result<Truth>  equal(const Number& a, const Number& b);
Result<bool>   is_real(const Number& a);
Result<Ordering> compare_real(const Number& a, const Number& b,
                              const Limits& limits = {});
Result<int>    sign(const Number& a);
Result<RationalInterval> isolate_real(const Number& a, uint32_t bits,
                                      const Limits& limits = {});
Result<std::vector<RealRoot>> roots_real(const QPoly& p,
                                         const Limits& limits = {});
std::string serialize_number(const Number& a);
Result<Number> deserialize_number(const std::string& text,
                                  const Limits& limits = {});
Result<Number> add/sub/neg/mul/inv/div/pow(const Number& a, ...);
```

**Orçamentos (`Limits`)**: padrões `max_degree = 64`,
`max_coeff_bits = 65536`, `max_refine_steps = 100000`,
`max_work = 1000000`, `max_temp_bytes = 64 MiB`,
`max_modular_primes = 16`, `max_factor_subsets = 4096`, com os controles
de prova da §2.2. Estouro devolve `BudgetExceeded` em vez de trabalhar
sem limite.

## 5. Exemplos verificados

Os exemplos abaixo foram obtidos executando o build existente
(`build-v2`, Release): os binários `symmath_algebraic` e
`symmath_algebraic_harness`, e um programa scratch em `/tmp` linkado a
`build-v2/libsymmath.a` (não parte do repositório). Os blocos de saída
são transcrições da execução — nenhum resultado foi inventado ou
calculado à mão para esta página. Notação: polinômios em coeficientes
ascendentes, ex.: `[-2, 0, 1]` é `t² − 2`; racionais como `num/den`.

**Corpo `Q[t]/(t²−2)` e aritmética (Fase A)**

```text
make_field(t^2-2) ok=1
modulus(t^2-2) = [-2/1, 0/1, 1/1]
degree(t^2-2) = 2
(3+5a)*(1+2a) = [23/1, 11/1]
inv(1+a) = [-1/1, 1/1]
trace(1+a) = 2/1
norm(1+a) = -1/1
minpoly(1+a) ok=1 minpoly(1+a) = [-1/1, -2/1, 1/1]
inv(a-1) in t^3-2 = [1/1, 1/1, 1/1]
make_field(2t^2-1) ok=1 degree=2 modulus(2t^2-1) = [-1/2, 0/1, 1/1]
```

**Recusas certificadas (Fase A)**

```text
make_field(t^2-1) ok=0 code=4 message=quadratic with rational root
make_field(t^4+1, no proof controls) ok=0 code=5
```

Código 4 é `ReducibleModulus` e código 5 é `UnknownIrreducibility`
(`ErrorCode`, nesta ordem no header).

**Raízes reais (Fase B)**

```text
rootof(t^2-2,0) ok=1 interval=(-2/1, -1/1) sign=-1
rootof(t^2-2,1) ok=1 interval=(1/1, 2/1) sign=1
is_zero_at(rootof(t^2-2,1), t^2-2) = 1
pow(rootof(t^2-2,1),2) ok=1 minpoly ok=1 minpoly(sqrt(2)^2) = [-2/1, 1/1]
compare_real(sqrt(2), 7/5) = 2 (0=Less,1=Equal,2=Greater per header order Less,Equal,Greater,Unordered,Unknown)
add(rootof(t^2-2,1), 1) ok=1 coefficients(1+sqrt(2)) = [0/1, 1/1]
root_in_interval(t^3-2, 1, 2) ok=1 isolate_real(...,20) ok=1 interval=(660561/524288, 1321123/1048576) is_zero_at(p)= 1
roots_real(t^3-3t+1) ok=1 count=3  (-2/1, -1/1) mult=1  (0/1, 1/1) mult=1  (1/1, 2/1) mult=1
roots_real(t^6+2t+2) ok=1 count=0
serialize_number(rootof(t^2-2,0)) = ALG1;minpoly=-2,0,1;interval=-2,-1;point=0
deserialize_number(...) ok=1 sign=-1
```

Note o `add`: os coeficientes `[0, 1]` são relativos ao novo mínimo
`t²−2t−1` de `1+sqrt(2)` (recanonicalização da §3.2), e a
desserialização preserva o embedding negativo.

**Pontos de entrada C/D/E devolvem `Unsupported` (código 13)**

```text
root_in_box(t^2+1, {}, {}) ok=0 code=13
cyclotomic(12) ok=0 code=13
compose_fields(t^2-2, t^2-3) ok=0 code=13
make_prime_field(7) ok=0 code=13
expression_integration_supported() = 0
```

**Suíte e harness (binários `build-v2`)**

```text
$ ./build-v2/symmath_algebraic algebraic
suite_resumo: suites=2 verificacoes=392 falhas=0

$ python3 tools/gen_algebraic_cases.py --seed 0xA19EB4 --count 100 \
    > /tmp/alg_cases100.jsonl
$ ./build-v2/symmath_algebraic_harness --input /tmp/alg_cases100.jsonl
algebraic_harness: cases=120 checks=4700 failures=0

$ python3 tools/gen_algebraic_cases.py --seed 0xA19EB4 --count 500 \
    > /tmp/alg_cases500.jsonl
$ ./build-v2/symmath_algebraic_harness --input /tmp/alg_cases500.jsonl
algebraic_harness: cases=600 checks=23516 failures=0
```

(`--count 100` gera 120 linhas — 20 fixtures negativas redutíveis extras;
idem 500 → 600 linhas. Detalhes e tempos: relatório, §4 e §8.)

## 6. Limites

- Só coeficientes **exatos** (`Rational`/`Integer`): sem floats, `NaN`,
  símbolos livres ou funções como coeficientes de `QPoly`.
- Corpos são apenas **simples sobre `Q`** na forma `Q[t]/m`; torres,
  compositum e corpos de funções são Fases C/E.
- Raízes são apenas **reais** na Fase B; não há ordenação certificada de
  raízes complexas nem isolamento complexo.
- Aritmética de `Number` não atravessa corpos diferentes (sem compositum).
- Integração com expressões não está implementada:
  `expression_integration_supported() == false`. `rootof` operacional
  existe apenas na API C++ acima; `solve`/`at`/`numv` não a usam.
  `Q(i)` é acessível apenas como o campo `t²+1`, sem isolamento de `±i`.
- Orçamentos de `Limits` podem recusar graus, bits por coeficiente,
  passos de refinamento e trabalho total com `BudgetExceeded`.
- Resultados de `Number` são recanonicalizados para o mínimo próprio do
  resultado (§3.2); o vetor de coeficientes não é comparável
  diretamente com o da representação de entrada.

## 7. O que não é suportado (restante)

| Item | Estado |
|---|---|
| Composição de corpos (`compose_fields`, `compose_embedded`, elemento primitivo, embeddings) | Implementado (`algebraic_compositum.cpp`); `compose_fields` abstrato e `compose_embedded` com seleção de embedding certificada. |
| Fatoração completa sobre `K[x]` (Trager) | Implementado (`factor_trager`); `Complete` só com irredutibilidade provada e reconstrução exata, senão `Partial` honesto. |
| `nth_root`/`pow` genéricos com políticas de ramo (RealRoot, PrincipalComplex, ExplicitRoot) | Implementado (`algebraic_nthroot.cpp`). |
| Integração com a expression engine (`to_algebraic`, `from_algebraic`, `algebraic_reduce`, `is_algebraic`, `algebraic_equal`) | Implementado (`algebraic_expression.cpp`); `from_algebraic` de complexos grau >= 3 segue `Unsupported`. |
| Integração com assumptions | Implementado em nível `QPoly` (`algebraic_assumptions.cpp`): redução em anel quociente, consistência, seleção por sinal; wrapper de `Expression`/`Assumptions` pendente. |
| Corpos de funções algébricas `F[t]/(m)` (`F = Q(x)` etc.), diferenciação algébrica | Implementado para grau arbitrário em `y` (`algebraic_function_field.cpp`), com diferenciação implícita genérica. `make_prime_field` (Fase E) devolve `Unsupported`. |
| `root_of_unity`, integração algébrica (Hermite/Risch), campos finitos | `Unsupported`/não iniciados. |

A suíte fixa pinam esses stubs como recusas explícitas (ver
`tests/algebraic_field_test.cpp`, seção "Stubs"). Prometer qualquer item
acima como implementado é erro de documentação — a API deve recusar,
nunca simular.

## 8. Como testar

```sh
cmake --build build-v2 --target symmath_algebraic symmath_algebraic_harness -j14
./build-v2/symmath_algebraic algebraic
python3 tools/gen_algebraic_cases.py --seed 0xA19EB4 --count 100 \
  > /tmp/alg_cases100.jsonl
./build-v2/symmath_algebraic_harness --input /tmp/alg_cases100.jsonl
```

Medições de qualidade (ASan/UBSan, ROM de `embedded_min`, subconjuntos
`ctest`) estão no relatório, §6 e §8 — não são repetidas aqui para não
divergir de fonte única.

## 9. Próximos passos (integração com o restante do CAS)

O núcleo algébrico (Fases A–D) está validado e as prioridades P1–P5
abaixo foram implementadas (commits `014ade84`–`e93d741e`) e
auditadas contra a especificação de correção matemática
(`compose_embedded` com embeddings, `nth_root`/`pow` com políticas de
ramo, Trager F01–F12, assumptions A01–A30). O que segue é o que
restou pendente:

### P1 — Composição de corpos e elemento primitivo — implementado

Operar em `Q(√2, √3)`, `Q(√2, ³√2)`, `Q(√2, i)`, `Q(√2, √3, √5)`
automaticamente, sem assumir que o grau da composta seja o produto dos
graus (`[Q(√2, √8) : Q] = 2`, não 4). Estratégia prevista: álgebra
tensor `Q[x,y]/(m₁(x), m₂(y))`, mínimo de `α + cβ` por primeira
dependência linear sobre `Q`, e verificação de que `α` e `β` são
polinômios em `θ` (sistema linear) antes de aceitar `θ` como elemento
primitivo. API alvo: `compose_fields`, `primitive_element`, `embed`,
`field_embedding`, `coerce`, `common_field`, `belongs_to_field`,
`reduce_field`.

### P2 — Conversão entre expressões e números algébricos — implementado (exceto `from_algebraic` de complexos grau >= 3)

`to_algebraic`, `from_algebraic`, `algebraic_reduce`, `is_algebraic`,
`algebraic_equal`: detectar radicais/pennas racionais na expression
engine, construir o corpo comum sob demanda (evitar explosão de grau),
reduzir exata e devolver `RootOf`/expressão. `is_algebraic` deve
distinguir provado-negativo de indeterminação.

### P3 — Integração com assumptions — implementado em nível `QPoly` (wrapper de `Expression`/`Assumptions` pendente)

Relatos do tipo `assume(a² == 2)` devem permitir `simplify(a⁴) → 4`,
`simplify(1/a) → a/2`, e `a² == 2, a > 0` deve determinar `a = √2`
(sem o sinal, `a == √2` não é conclusão válida). Casos: `a²=b, b²=2 →
a⁴=2`; `a²=2, b²=3 → (a+b)² = 5+2ab`.

### P4 — Fatoração completa sobre extensões (Trager) — implementado

Usar normas/resultantes para transferir a fatoração para `Q[x]` e
recuperar fatores sobre `K`. Ex.: `x²−2` em `Q(√2)`, `x⁴−2` em
`Q(⁴√2)`, `x⁴+1` em `Q(i)`, `x³−2` em `Q(∛2)` e no corpo de
decomposição. Até lá, `factor` permanece `Partial` honesto.

### P5 — Corpos de funções algébricas — implementado (grau arbitrário em `y`)

Generalizar `Q[t]/(m)` para `F[t]/(m)` com `F = Q(x)` etc.:
`y² = x³+x+1`, redução exata (`y⁴ = (x³+x+1)²`) e diferenciação
(`dy/dx = (3x²+1)/(2y)`). Horizonte: diferenciação de funções
implícitas, Risch, expansões de Puiseux, curvas algébricas.

### Testes de stress de integração (S01–S20)

Compor corpos com subcorpos comuns (S01), ordem de composição (S02),
igualdade de raízes de polinômios distintos (S03), conjugados (S04),
round-trip de serialização (S05), conversão expressão↔número (S06),
invariância por mudança de gerador (S07), raízes próximas (S08),
fronteiras complexas (S09), refinamento repetido (S10), solver (S11),
reconstrução de fatoração (S12), GCD entre corpos distintos (S13),
autovalores algébricos (S14), simplificação com radicais/variáveis
(S15), budget excedido (S16), serialização inválida (S17), assumptions
contraditórias (S18), transcendentes+algébricas (S19), estabilidade
por representação (S20).

### Perfis de ROM

Separar recursos por perfil de compilação para não inflar binários
embarcados: **Minimal** (aritmética + isolamento real), **Standard**
(+ complexo, composição, ciclotômicos), **Full** (+ Trager, corpos de
funções, integração algébrica).

## Referências

- Especificação: `docs/symmath_v2_extensoes_algebricas_exatas.md`
  (§4 algoritmos, §5 API proposta, §8 casos A, §9 casos B, §15.2 checklist).
- Implementação e medições:
  `docs/symmath_v2_algebraic_implementation_report.md`.
- API: `include/symmath/algebra/algebraic.hpp`.
- Testes: `tests/algebraic_field_test.cpp`,
  `tests/algebraic_harness.cpp`, `tools/gen_algebraic_cases.py`.
