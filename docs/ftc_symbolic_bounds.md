# FTC com limites simbólicos ([FTC-PARAM]) — docs/ftc_symbolic_bounds.md

Estado: **implementado** (branch v2, suíte `calculus_pole_audit`, pins `ftc_param_*`).
Ordem do dono: "a API já deveria ter suporte a FTC" — publicar integrais definidas com LIMITES
SIMBÓLICOS via Teorema Fundamental do Cálculo na face `integrate_definite` / `integrate_iterated`.

## Semântica implementada

Quando alguma borda de `IteratedRange` contém símbolo livre (`'a'`, `'b'`, `'x'`…) e não é infinita
nem autorreferência à variável de integração, a face definida tenta a classe paramétrica:

1. **Primitiva verificada pelo oráculo de derivação** (`verified_primitive` — mesma base de confiança
   das demais rotas; sem prova nada publicado).
2. **Veto DEC-55**: malha de polos de catálogo (`tan`, recíprocos de `sin`/`cos`/`tan`) ⇒ recusa.
3. **Avaliação nas bordas** (`eval_at`) + dobra exata `F(upper) − F(lower)` (`fold_exact`).
4. **Guarda de colisão de borda** (`pole_collides_with_bound`): se a substituição deixa base de
   `Log`/potência negativa canonicamente zero, a singularidade senta NA borda ⇒ recusa.
5. Publicação conforme o gate estrutural de continuidade `integrand_continuous_em_todo_R`:
   - integrando construído só de aritmética (+,−,×, potência inteira positiva) e funções inteiras
     (`sin`, `cos`, `exp`): composição/produto de contínuas é contínua ⇒ a FTC vale em qualquer
     intervalo real ⇒ **status `Closed`**, `refusal = None`, hipóteses do chamador viajam em
     `conditions`;
   - caso contrário (domínio depende do parâmetro/ponto — `log`, raízes, denominatedores):
     **status `ConditionalUnchecked`** + causa tipada `FormalSubstitutionUnverified`
     (literal `formal_substitution`) — convergência **assumida**, nunca rotulada `[exato]`. MESMA
     semântica da via de bordas π/e vigente (`[SYM-BOUND]`).

Toda falha dos gates acima devolve a recusa **atual intacta**: `IntegrationRefusal::SymbolicBounds`
(literal `symbolic_bounds_not_rational`). Ausência ≠ palpite; nenhum valor novo foi adicionado ao
enum `IntegrationRefusal` (append-only respeitado — a pendência de domínio já tinha causa própria).

## Matriz casos → saída REAL (medições `evidence/ftc_matrix.cpp` / `evidence/ftc_probe.cpp`)

GT = testemunhas Mathematica 12.3 medidas pela missão (`Integrate[u²,{u,0,x}]→x³/3`,
`Solve[…==9,x]→{x→3}`, `f[x]=Integrate[Sin[u],{u,0,x}]→1−Cos[x]`, `D[f,x]→Sin[x]`).

| Caso (`integrate_definite`) | Status | Refusal | Valor publicado | GT WL |
|---|---|---|---|---|
| `u² , u ∈ [0,x]` | **closed** | none | `mul(1/3,pow(x,3))` | `x^3/3` ✓ |
| `cos(u) , u ∈ [0,x]` | **closed** | none | `sin(x)` | `Sin[x]` ✓ |
| `sin(u) , u ∈ [0,x]` | **closed** | none | `add(1,mul(-1,cos(x)))` | `1-Cos[x]` ✓ |
| `e^{−u²} , u ∈ [0,x]` | **closed** | none | `mul(1/2,pow(pi,1/2),erf(x))` | `Sqrt[Pi]/2 Erf[x]` ✓ |
| `u² , u ∈ [0,a+b]` | **closed** | none | `(a+b)³/3` expandido na camada canônica | `(a+b)^3/3` ✓ |
| `log(u) , u ∈ [1,x]` | conditional-unchecked | formal_substitution | `add(1,mul(log(x),x),mul(-1,x))` = `x ln x − x + 1` | forma equivalente (WL publica `1 + x Log[x] − x` sob condições) |
| `log(u) , u ∈ [a,b]` | conditional-unchecked | formal_substitution | `b·log b − b − (a·log a − a)` | `b Log[b] − a Log[a] − b + a` ✓ |
| `1/x , x ∈ [1,a]` | conditional-unchecked | formal_substitution | `log(a)` | `Log[a]` ✓ (validade exige `a>0` — rótulo CU carrega a pendência) |
| `√u , u ∈ [0,x]` | conditional-unchecked | formal_substitution | `mul(2/3,pow(x,3/2))` | `(2/3) x^(3/2)` ✓ |
| `1/(u²+1) , u ∈ [0,x]` | conditional-unchecked | formal_substitution | `arctan(x)` | `ArcTan[x]` ✓ |
| `tan(u) , u ∈ [0,x]` | unevaluated | **symbolic_bounds** | — | veto DEC-55 (polo π/2 atravessável; WL geraria condições) |
| `e^{u²} , u ∈ [0,x]` | unevaluated | **symbolic_bounds** | — | sem primitiva elementar verificável |
| `u^{−2} , u ∈ [0,x]` | unevaluated | **symbolic_bounds** | — | `eval_at` em 0 não dobra (polo na borda inferior) |
| `u² , u ∈ [0,u]` (autorref.) | unevaluated | **symbolic_bounds** | — | fora da fatia (caso patológico) |
| `u² , u ∈ [0,+∞]` | divergent | none | — | caminho `DI-INTEG` anterior, inalterado |
| `1/(u²+1) , u ∈ [−∞,0]` | unevaluated | symbolic_bounds | — | borda infinita inferior segue fora |

### Composição (item 3 da diretriz — funciona de graça, pin `ftc_param_seno_composicao_solve_e_derivada`)

- `solve(cond_equal(F(x), 9), {x})` sobre a forma `x³/3` fecha **`x→3` exato** (+ duas raízes
  complexas — o solve público é completo, como `Solve` do WL): medição `[4]` do probe.
- `differentiate(forma_publicada, x)` → `simplify` devolve **`sin(x)`** para o caso do seno:
  invertibilidade FTC observável na superfície pública com derivação NOVA (independente do oráculo).

### Integrales iteradas (item 4)

Já funcionavam por herança — nenhuma mudança adicional foi necessária (nada adiado):

- Faixa única `integrate_iterated(f, {{u,0,x}})` delega à definida pública e agora herda o rótulo
  merecido: `u²` sai **closed** (antes era conditional-unchecked sem refusal — mesma forma, rótulo
  com prova, pin `ftc_param_iterada_unica_delega_para_definida`).
- Dupla iterada com dependência entre faixas: `integrate_iterated(u·v, {{u,0,x},{v,0,u}})` sai
  `mul(1/8,pow(x,4))` (= x⁴/8, hand-check: ∫₀ᵘ v dv = u²/2; ∫₀ˣ u³/2 du = x⁴/8) — status
  conditional-unchecked pelo caminho pré-existente `formal_stage_result` (convergência assumida).

## Limites honestos (documentados, não são bugs)

1. **Rótulo `Closed` exige gate estrutural de continuidade**: denominores racionais mesmo nunca-nulos
   em ℝ (ex.: `1/(u²+1)`) publicam `ConditionalUnchecked` porque o gate structural não decide
   positividade de denominadores — um dia, hipóteses tipo `denominator_positive_under` (já usadas na
   rota `[DEF-REAL]` de bordas racionais) podem promover esses casos a `Closed`. Hoje: ausência de
   rótulo forte ≠ ausência de valor; a forma está publicada.
2. **Malhas de catálogo (DEC-55)** permanecem vetadas à publicação simbólica: `tan`/recíprocos não
   têm fatos de ordem de polo contra símbolo livre; recusa nomeada atual preservada.
3. **Bordas infinitas** seguem nos caminhos próprios (`improper_upper_limit`/`DI-INTEG`); a classe
   paramétrica as exclui explicitamente (fail-closed).
4. A etapa externa de iteradas MÚLTIPLAS mantém a semântica `formal_stage_result` vigente
   (`conditional-unchecked`, `refusal=None` — pré-existente, não tocado); a pendência de domínio
   ali continua assinalada pelo próprio status.
5. Numéricas (`n_integrate`) e todos os caminhos de bordas RACIONAIS não mudaram comportamento:
   ctest completo verde byte-a-byte após a mudança (goldens de status/refusal/forma inalterados —
   única exceção são os DOIS goldens de borda símbolo-livre que esta ordem substituiu, com
   justificativa escrita nos respectivos pins: `test_defnamed_causas_distintas` e
   `test_symbound_guardas`).

## Pins (tests/calculus_pole_audit_test.cpp)

- `ftc_param_quadrado_closed` — u²/0..x fecha Closed `mul(1/3,pow(x,3))` (RED-first demonstrado).
- `ftc_param_seno_composicao_solve_e_derivada` — seno Closed + composição solve x=3 + derivada volta a sen(x).
- `ftc_param_log_formal_condicional` — log/1..x publica CU + forma `x·log x − x + 1`.
- `ftc_param_iterada_unica_delega_para_definida` — iterada única herda Closed.
- `symbound_guardas` / `defnamed_causas_distintas` — goldens antigos atualizados por ordem do dono
  (recusa SymbolicBounds → publicação condicional) + guardas novas (autorreferência, −inf, tan veto).