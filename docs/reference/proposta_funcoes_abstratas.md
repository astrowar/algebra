> **Status (revisão 2026-12-25, HEAD `32b52bad`):** proposta **implementada** — Fase 1 (`abstract_function`, `include/symmath/core/expression.hpp:495`), derivada (`diff_abstract_fn`, `src/calculus/diff_detail.cpp:252`) e propriedades declaráveis (`even`/`odd`/`periodic` sobre `abstract_function`, pinadas em `tests/algebra_simplify_rational_test.cpp`). Documento mantido como registro da proposta (citado por `docs/tests/calculus.md`).

# Proposta: Funções abstratas no SymMath

> Texto canônico fornecido pelo usuário (proposta de design, nada implementado). Registrada verbatim com nota de status do orquestrador no topo. Validação contra o código-fonte em andamento — ver tabela de confirmação quando o recon fechar.

---

Documento de design e de uso. Estado: proposta, nada aqui foi implementado. Escrito a partir do comportamento do Mathematica e das regras da casa do SymMath. Não li o código-fonte: onde o texto cita arquivos ou tipos do SymMath, são hipóteses a confirmar.

## 1. Conceito

Uma função abstrata é um símbolo de função (f, g, F) sem corpo definido. O CAS sabe apenas que f é uma função aplicável a argumentos, e opcionalmente algumas propriedades declaradas pelo usuário (paridade, continuidade, positividade etc.). Com isso, as operações que dependem só da estrutura (derivação, regra da cadeia, substituição, linearidade da integral) funcionam, e as que dependem do valor de f ficam sem avaliar.

Exemplo central:

```
d/dx f(x)        →  f'(x)
d/dx f(x)^2      →  2·f(x)·f'(x)
d/dx f(g(x))     →  f'(g(x))·g'(x)
d/dx x·f(x)      →  f(x) + x·f'(x)
```

### Por que isso importa

- Edições e demonstrações simbólicas: regra da cadeia, regra de Leibniz, integração por partes com f genérica.
- EDOs: y(x) é uma função abstrata até ser resolvida.
- Física e engenharia: leis escritas para um campo u(x,t) qualquer.
- Testes de usabilidade: hoje, muita matemática simbólica de livro-texto usa f genérica e o CAS responde ausência.

### Relação com a regra da casa

A função abstrata combina bem com ausência > palpite: um resultado que dependa do valor de f nunca é fabricado, fica como expressão simbólica ou como ausência. O que exige cuidado é não assumir propriedades que o usuário não declarou (continuidade, diferenciabilidade), tema da seção 7.

## 2. Representação proposta (additive-only)

Três pontos de decisão. A regra "include/symmath/** só recebe declarações novas" limita as opções.

| Peça | Opção recomendada | Alternativa |
|---|---|---|
| Símbolo f | Fábrica aditiva `abstract_function("f")` que produz um nó de função com identidade por nome, sem novo enumerador se o nó Fn já aceitar identidade nomeada | Novo `FnKind::Abstract` (mexe no enum público, o ativo mais caro) |
| Aplicação f(x) | Nó de aplicação existente com f como cabeça | Nó novo |
| Derivada f'(x), f''(x) | Cabeça `Derivative(f, n)` aplicada a argumentos, como no Mathematica (`Derivative[1][f][x]`) | Armazenar ordem dentro do nome ("f'"), frágil |

A ordem de derivação fica como inteiro na cabeça, para que f' e f'' sejam distintos e a regra da cadeia gere a ordem certa.

Regras de identidade:

- Duas funções abstratas são iguais se têm o mesmo nome e a mesma aridade. f e g nunca são iguais (já é o comportamento de expr_equal para funções, confirmado na auditoria, caso EQ-F7).
- f(x) e f(y) são distintos.
- A chave de átomo do poly_canon precisa ser injetiva: f(x) vira átomo opaco com chave própria. f(x)+f(x) canoniza para 2·f(x), e f(x)·f(y) não colapsa.

## 3. Propriedades declaráveis

O Mathematica não tem declaração nativa de continuidade ou diferenciabilidade. No SymMath, o vocabulário de Assumptions já é compartilhado por simplify, integrate, solve, limit, series e factor, então as propriedades devem entrar como predicados de Assumptions, sem canal novo.

| Propriedade | Predicado sugerido | O que habilita |
|---|---|---|
| Valor real | `real(f)` | conjugate(f(x)) = f(x), abs(f(x)) quando também positiva |
| Positiva | `positive(f)` | log(f(x)) sem hipótese extra, sqrt(f(x)^2) = f(x) |
| Não nula | `nonzero(f)` | f(x)/f(x) = 1 (família D01) |
| Par / ímpar | `even(f)`, `odd(f)` | f(-x) = f(x) ou -f(x); integral simétrica; f' com paridade oposta |
| Periódica de período T | `periodic(f, T)` | f(x+T) = f(x) |
| Contínua em intervalo | `continuous(f, I)` | limit por substituição, FTC |
| Diferenciável de classe Cⁿ | `differentiable(f, n, I)` | validade de f', Leibniz, série de Taylor até ordem n |
| Monótona / injetiva | `increasing(f, I)`, `injective(f)` | solve(f(x)=f(y)) dá x=y; sinal de f' |
| Valor pontual | regra f(0) = 1, f'(0) = 2 | série de Taylor, limites, substituição |

Fatos pontuais (f(0)=1) são regras de substituição e não predicados; ficam em um conjunto de regras passado como entrada (Assumptions-like ou DefinitionSet), e nunca são globais.

**Regra importante**: sem declaração, nenhuma propriedade é assumida. Nem continuidade, nem diferenciabilidade.

## 4. Funções do SymMath afetadas

Colunas: Sem propriedades é o comportamento mínimo seguro; Com propriedades é o que a declaração habilita.

| Função | Sem propriedades | Com propriedades |
|---|---|---|
| differentiate | f'(x), regra da cadeia, produto, quociente | A derivada só é válida sob differentiable; ver limitação 7.1 |
| substitute | f(x)→f(2) troca o argumento; f'(x) com x→2 dá f'(2) | Regras pontuais (f(0)=1) aplicam |
| simplify / expand | Linearidade: f(x)+f(x) = 2f(x); sem identidades dependentes de valor | Paridade, periodicidade, positividade |
| equivalent | Igualdade estrutural e polinomial sobre átomos f(x) | Idem com regras; f(x)/f(x)≡1 só com nonzero |
| poly_canon (kernel) | f(x) como átomo opaco, chave injetiva | Sem mudança no kernel; propriedades entram na camada acima |
| integrate | ∫f'(x)dx = f(x); linearidade ∫(a·f+g); resto fica sem avaliar | Simetria par/ímpar em limites simétricos |
| integrate_definite | ∫ₐᵇ f'(x)dx = f(b)−f(a) só com f' contínua | Idem |
| limit | limit(f(x), x→a) fica sem avaliar | continuous(f) ⇒ f(a); regras de composição |
| series | f(a) + f'(a)(x−a) + f''(a)/2·(x−a)² + … até a ordem pedida | Ordem máxima limitada por differentiable(f, n) |
| solve | f(x)=0 não resolve; sem valor nenhum | injective(f) permite f(x)=f(y) ⇒ x=y |
| evaluate_numeric | Ausência (sem corpo, sem valor) | Só com valor pontual declarado |
| format / parser | Imprime f(x), f'(x), f''(x); lê f'(x) | Sem mudança |
| trig_identities | Nenhuma regra dispara sobre f | Nenhum |

Áreas que não mudam: aritmética racional, polinômios puros, o oráculo de derivação (ele valida primitivas por derivação, e como f' é um átomo, a verificação de F'−f≡0 funciona estruturalmente).

## 5. Exemplos de uso

Notação neutra; os nomes de função são ilustrativos, a API real será definida na implementação.

### 5.1 Derivação e regra da cadeia

```
f = abstract_function("f")
g = abstract_function("g")

differentiate( f(x),         x )   →  f'(x)
differentiate( f(2*x),       x )   →  2·f'(2x)
differentiate( f(g(x)),      x )   →  f'(g(x))·g'(x)
differentiate( f(f(x)),      x )   →  f'(f(x))·f'(x)
differentiate( f(x)^2,       x )   →  2·f(x)·f'(x)
differentiate( f(x^2),       x )   →  2x·f'(x²)
differentiate( x*f(x),       x )   →  f(x) + x·f'(x)
differentiate( f(x)*g(x),    x )   →  f'(x)·g(x) + f(x)·g'(x)
```

### 5.2 Substituição

```
substitute( differentiate(f(x), x), x→2 )   →  f'(2)
differentiate( f(0), x )                   →  0      (f(0) é constante em x)
```

A diferença entre f'(0) e d/dx f(0) é a pegadinha clássica: substituir antes ou depois de derivar muda o resultado.

### 5.3 Integração

```
integrate( f'(x), x )                      →  f(x)
integrate( 3*f(x) + g(x), x )              →  3·∫f(x)dx + ∫g(x)dx   (sem avaliar as partes)
integrate_definite( f'(x), x, a, b )       →  f(b) − f(a)    [somente com continuous(f')]
```

### 5.4 Série de Taylor

```
series( f(x), x, 0, 3 )
  →  f(0) + f'(0)·x + f''(0)/2·x² + f'''(0)/6·x³ + O(x⁴)

series( f(x), x, 0, 3 ) com  f(0)=1, f'(0)=2
  →  1 + 2x + f''(0)/2·x² + f'''(0)/6·x³ + O(x⁴)
```

### 5.5 Propriedades declaradas

```
assume  even(f)
simplify( f(-x) )            →  f(x)
differentiate( f(-x), x )    →  −f'(−x)   e, com even(f), f' é ímpar:  f'(x)

assume  nonzero(f)
simplify( f(x)/f(x) )        →  1

(sem a hipótese)
simplify( f(x)/f(x) )        →  f(x)/f(x)   (domínio: família D01, sem fabricar 1)
```

### 5.6 Leibniz

```
differentiate( integrate_definite( f(t), t, 0, x^2 ), x )   →  2x·f(x²)
differentiate( integrate_definite( f(t), t, x, x^2 ), x )   →  2x·f(x²) − f(x)
```

## 6. Casos de teste

| # | Teste | Esperado |
|---|---|---|
| 1 | d/dx f(x) | f'(x) |
| 2 | d/dx f(2x) | 2·f'(2x) (esquecer o 2 é ❌) |
| 3 | d/dx f(f(x)) | f'(f(x))·f'(x) |
| 4 | d/dx f(x)² vs d/dx f(x²) | 2f(x)f'(x) e 2x·f'(x²), formas diferentes |
| 5 | d/dx (f(x)/f(x)) | 0 só sob nonzero(f); sem hipótese, não provar (D01) |
| 6 | f(x) + f(x) | 2·f(x) |
| 7 | f(x)·f(y) com x≠y | não colapsa |
| 8 | equivalent(f(x), g(x)) | false |
| 9 | equivalent(f(x), f(y)) | false |
| 10 | limit(f(x), x→0) | ausência |
| 11 | evaluate_numeric(f(2)) | ausência |
| 12 | ∫ₐᵇ f'(x)dx sem continuidade | não fechar como f(b)−f(a) |
| 13 | series(f(x), x, 0, 3) | os quatro termos da seção 5.4 |
| 14 | f abstrata renomeada (f→h) | resultado equivalente |
| 15 | d/dx f(x) após substitute x→x+1 | comuta com a regra da cadeia |
| 16 | Ida e volta: d/dx ∫f e ∫ f' | f(x) nos dois sentidos |

Propriedades gerais: linearidade da derivada, regra do produto, e consistência differentiate ↔ series.

## 7. Limitações e riscos

### 7.1 Diferenciabilidade implícita

O Mathematica devolve f'(x) sem checar nada. Isso é conveniente e não é rigoroso: se f não for diferenciável, f'(x) não existe. Para o SymMath há três políticas:

- **A. Permissiva** (estilo Mathematica): f'(x) sai sempre; a condição de diferenciabilidade é implícita. Mais usável, menos honesta.
- **B. Conservadora**: f'(x) sai com differentiable(f) na lista de condições do resultado (canal da DEC-05).
- **C. Híbrida**: política A por padrão, com um modo estrito que produz B.

A regra da casa aponta para B ou C. Decisão aberta (seção 9).

### 7.2 O que a função abstrata não resolve

- Limites, valores numéricos e soluções de equações dependem do corpo da função. Sem propriedades, ficam sem avaliar.
- Integral indefinida só resolve o que depende da estrutura (∫f', linearidade).
- Desigualdades (f(x)>0) só valem com a hipótese declarada.

### 7.3 Aridade

f(x) e f(x,y) são funções diferentes. A aridade deve estar na identidade do símbolo, ou o motor confunde f'(x,y) (derivada em qual variável?). Derivadas parciais exigem notação própria (`Derivative(1,0)(f)(x,y)`), fora do escopo da primeira fase.

### 7.4 Interação com símbolos livres

d/dx f(x,a) onde a é independente de x e d/dx f(a) onde a é parâmetro: o segundo é 0 só se f for realmente uma função de uma variável. Se f pode depender de x por fora (campos, EDOs), é preciso declarar a dependência. Convenção sugerida: a dependência é sempre explícita nos argumentos.

### 7.5 Custo de flash e pilha no ESP32

- Orçamento atual: 44.046 B de 65.536 B. Funções abstratas devem custar poucas centenas de bytes se reaproveitarem o nó Fn e a regra da cadeia existente.
- A regra da cadeia com f(f(f(x))) recursa: validar a profundidade contra o limite de pilha (tasks de 3,5 a 8 KB) e usar o abort de profundidade já planejado.
- Evitar std::string por nó: nomes de função devem ser internados (ponteiro ou índice), para a comparação ser barata.

### 7.6 O que não copiar do Mathematica

- Atribuições globais (`f[x_] := ...` mudando o estado do sistema). No SymMath, as regras de f entram como entrada explícita, sem estado global, para manter determinismo e reprodutibilidade.
- Regras funcionais com possível laço (`f[x_+y_] := f[x] f[y]`): exigem proteção contra reescrita infinita, e o motor já tem fuel e budget para isso.

## 8. Fases de implementação sugeridas

1. **Fase 1, mínima**: `abstract_function`, aplicação, `Derivative(f,n)`, differentiate com regra da cadeia, formatação, equivalent e poly_canon como átomo opaco. Sem propriedades. É o suficiente para os testes 1 a 9 e 14 a 16.
2. **Fase 2, substituição e série**: substitute com f'(2), regras pontuais, series de f.
3. **Fase 3, propriedades**: even, odd, nonzero, positive, continuous, differentiable como predicados de Assumptions. Depende parcialmente da DEC-05 (canal de condições).
4. **Fase 4, integrais com f**: ∫f', Leibniz e simetria par/ímpar.
5. **Fase 5, EDOs**: y(x) abstrata como base para dsolve (liga com DEC-S3).

A Fase 1 pode ser feita sem tocar nenhuma assinatura pública existente.

## 9. Decisões abertas

**DEC-A. Representação do símbolo.**
- [x] **A1: nó Fn com identidade nomeada, sem novo enumerador — DECIDIDO PELO USUÁRIO** ('viável, confirmado em expression.hpp:87': fn_identity já existe para função definida pelo usuário; Fase 1 não toca nenhum enum público; Derivative(f,n) sobre HeadKind::Functional fecha a representação)
- [ ] A2: novo FnKind::Abstract
- [ ] A3: símbolo atômico especial

**DEC-B. Política de diferenciabilidade (7.1).**
- [ ] B1: permissiva (estilo Mathematica)
- [ ] B2: conservadora (sempre publica differentiable(f) nas condições)
- [x] **B3: híbrida — DECIDIDA PELO USUÁRIO** (questionário v2 resposta 7: permissiva default na Fase 1; modo estrito posterior sem impacto de assinatura)

**DEC-C. Onde vivem as propriedades.**
- [x] **C1-enumerada — DECIDIDA (resposta 8)** com fatia reduzida: só EVEN/ODD (+PERIODIC) nesta rodada; Continuous/Differentiable (campo de intervalo em Assumption) fica para quando houver consumidor. Property-paramétrico REFUTADO e aceito.
- [ ] C2: tipo próprio de declaração de função

> **Diretriz do usuário (fatia proposta)**: Real/Positive/Nonzero JÁ EXISTEM em PredicateKind — a parte da Fase 3 que cobre positive/nonzero(D01)/real não exige nada novo; falta even, odd, periodic, continuous, differentiable. Adicionar enumeradores é aditivo pela regra da casa mas OBSERVÁVEL: switches exaustivos geram -Wswitch e api_surface_signatures precisa regen. Fatia: **(1)** Even/Odd primeiro (algébricos puros, sem parâmetros, resolvem f(-x) e simetria de integrais); **(2)** Periodic (período como argumento); **(3)** Continuous/Differentiable por último (intervalo+ordem). Verificação pendente: Greater/Less já carregam limite como argumento? Se sim, intervalo reaproveita o formato; se não, considerar UM predicado paramétrico único (Property com tag+argumentos) em vez de quatro enumeradores novos.

**Verificações obrigatórias da Fase 1 (diretriz do usuário — incorporadas ao recon):**
1. A identidade nomeada inclui ARIDADE? Se f(x) e f(x,y) compartilham fn_identity, a derivada fica ambígua (§7.3).
2. Colisão com catálogo: abstract_function("sin") deve ser RECUSADA — senão vira um sin que nenhuma regra trig reconhece.
3. Chave de átomo do poly_canon distingue fn_identity entre funções diferentes? expr_equal foi auditado (EQ-F7) mas o canon tem chave própria — golden f(x)+f(x)→2f(x) e f(x)·f(y) sem colapso.

**DEC-D. Derivadas parciais na primeira entrega.**
- [x] **D1: só uma variável (aridade 1) na Fase 1 — DECIDIDA (resposta 9)**
- [ ] D2: já suportar Derivative(n1,n2,...)

## 10. Resumo

- Função abstrata = símbolo de função sem corpo, com propriedades opcionais declaradas.
- Derivação, regra da cadeia, substituição, linearidade e série de Taylor funcionam só pela estrutura.
- Limite, avaliação numérica e solve ficam sem avaliar, por ausência > palpite.
- O ponto delicado é diferenciabilidade implícita: decidir se f'(x) sai com condição ou sem.
- A Fase 1 é aditiva, barata em flash e destrava a maior parte da matemática simbólica de livro-texto.