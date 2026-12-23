# LOTE PÓS-REVISÃO — numv distributivo + fold exp(0·x) (progresso)

Agente: numv-expfold. Branch v2 sobre c19424c (HEAD ao iniciar: b910f06 docs do irmão).
Dois itens ordenados pelo dono, um commit cada. Territory: src/numeric/, src/core/numeric_*,
include correlatos, ui/adapter (+ corpus REPL). NÃO toca src/solver/* (irmão de famílias de EDO ativo).

## Estado RED medido ANTES (b910f06, binário reconstruído incrementalmente)

Repl (`ui/build-adapter/smu_adapter.exe --no-banner`):

```
> numv(pi*pi)   recusado: operacao nao suportada pelo motor <transcendent_not_digitized>
> numv(2*pi)    recusado: operacao nao suportada pelo motor <transcendent_not_digitized>
> numv(pi+1)    recusado: operacao nao suportada pelo motor <transcendent_not_digitized>
> numv(x)       recusado: operacao nao suportada pelo motor        <- causa MUDA (empty qualifier)
> dsolve(D(y,x,2)+0*x*y==0,y)      [exato] <constcoef> exp(0 * x) * C1 + exp(0 * x) * C2 * x
> dsolve(D(y,x,2)+0*y==0,y)        [exato] <constcoef> exp(0 * x) * C1 + exp(0 * x) * C2 * x
> dsolve(D(y,x,2)+0*x*D(y,x,1)==0,y) [exato] <constcoef> exp(0 * x) * C1 + exp(0 * x) * C2 * x
> dsolve(D(y,x,2)==0,y)            [exato] <direct> C1 + C2 * x     <- rota que o degenerado DEVE atingir
```

Biblioteca: transcendental_digits fecha só em constantes BRUTAS (pin td09: composed_transcendent_deferred);
não há avaliador recursivo estrutural (grep numv_eval/NumvRefusal = nada). Compilação dos novos
pins nv01..nv10 FALHA antes da implementação (molde do pin (a) de machine_precision_test / header
de transcendent.hpp na frente td01–td09).

GT Wolfram (oráculo RESPONSEDOR — medição própria, outro meio M1):
- N[Pi*Pi,17]  = 9.86960440108935861883...
- N[2*Pi,17]   = 6.28318530717958647692...
- N[2*(Pi+1),17]= 8.28318530717958647692... (= N[2Pi+2]; Lei da distributividade confirmada pelo oráculo)
- N[Pi^3,17]   = 31.00627668029982017547...
- N[1/Pi,17]   = 0.31830988618379067153...

## ITEM 1 — DESIGN (numv como avaliador recursivo estrutural)

API append-only em include/symmath/numeric/transcendent.hpp (MESMO módulo da digitização; sem tocar
CMakeLists raiz — arquivo já compilado pela lib; evita colisão com o irmão que adiciona alvo lá):

- `enum class NumvRefusal { SymbolNotBound, DivisionByZero, DenominatorNearZero,
  FunctionOutsideRoute, ExponentBeyondCap, BindingCycle, UnsupportedForm }` + nomes canônicos;
- `struct NumvEvaluated` (witness pattern recognize_rational/R5): value via facade NumericValue,
  origin DERIVADO (numeric_origin_of — sem segunda verdade), absolute_error_bound, dígitos
  solicitados-vs-efetivos, mantissa/decimal consultados de machine_precision(), method por operador,
  fn_name para o motivo nomeado por caso em FunctionOutsideRoute, rounding declarado;
- `numv_eval(root, digits, bindings*)` — REUSANDO Replacement de algebra/structural.hpp para os
  bindings numéricos da sessão (sem segundo tipo).

Homomorfismo (dono: 'numv(x*y)=numv(x)*numv(y)... distributivas muito simples'):
- DUAS trilhas independentes por nó: EXATA (facade numeric_add/sub/mul/div/neg via canon_rat_* —
  racionais/inteiros dobram SEM erro, cota 0) e APROXIMADA (double, sempre válida quando as folhas
  cabem em double). Resultado: trilha exata disponível ⇒ publica exato (promotion proibida nos DOIS
  sentidos — folha aproximada torna resultado aproximado; composição-wise, garantido porque π/e/Numeric
  NÃO têm trilha exata).
- Propagação de erro DOCUMENTADA por operador (pior-caso afim, + passo de arredondamento da máquina
  eps·|saída|):
  soma/produto: Δout = |a|Δb + |b|Δa + ΔaΔb + eps·|out| (produto: cota via valores parciais);
  quociente:    Δout = (|a|Δb + |b|Δa + ΔaΔb)/q² + eps·|out|, guarda honesta denominador≈0
                (|q| ≤ eps·max(|num|,1) ⇒ recusa nomeada; q==0 exato ⇒ divisão_by_zero distinto);
  potência inteira n: produto iterado |n| vezes aplicando a regra do produto (teto cap documentado ⇒
  exponent_beyond_recursive_cap); n<0 via 1/(base^|n|) com a mesma guarda.
- Folhas: Rational ⇒ exato; Constant pi/e ⇒ transcendental_digits (digitiza pela infra
  machine_precision, commit bdf3f2f, nunca hardcoded); Numeric ilha ⇒ approximate com cota de
  representação ulp convenção; Symbol com binding ⇒ valor do binding (cycle guard); livre ⇒
  symbol_not_bound (ausência legítima).
- Dígitos efetivos: trilha exata ⇒ min(pedido, working) com cota 0; aproximada ⇒ clamp(floor(log10(|v|/Δ)),
  0, working) — floor(-log10(erro relativo)) é a definição clássica de dígitos significativos corretos.
- <transcendent_not_digitized> ENCOLHE: sobrevive só no resíduo real — árvore carrega π/e mas uma
  FUNÇÃO (sin/exp/log…) bloqueia a rota numérica ⇒ FunctionOutsideRoute(fn_name nomeado por caso);
  a borda REPL escreve causa:funcao=<nome> nas condições. Símbolo livre/viram nomes próprios.

Face REPL (ui/adapter/symmath_adapter.cpp — op_numeric e numv-da-rota-expressão):
- ordem preservada p/ goldens byte-a-bit: n_evaluate primeiro (sen/exp closes seguem INTACTOS, corpus
  32/34), digitizador bruto pi/e depois (corpus 69/110 intactos), NOVO passo numv_eval apenas onde
  hoje havia recusa — compostas fecham rotuladas; puro-exato segue recusando (corpus 33 intacto);
- refusals mapeados: symbol_not_bound / denominator_near_zero / division_by_zero /
  exponent_beyond_recursive_cap; residual function⇒ transcendent_not_digitized + causa nomeada.
- Corpus: 111 repurinado (composta FECHADA — era ADIADO), novos 115 (pi*pi), 116 (2*pi),
  117 (distributividade: emissão dos dois lados + lei pinada no teste C++ nv03 com tolerância
  reportada), 118 (símbolo livre), 119 (resíduo sen/exp de não-numérico com causa). GT Wolfram gerado.

Pins biblioteca nv01..nv10 em tests/transcendent_test.cpp (arquivo JÁ linkado no exe core — sem
mudança de CMake): homomorfismo π²/2π contra literais independentes + cotas contendo o desvio real;
LEI distributividade sob tolerância SOMADA reportada; exatos dobram sem erro (5/3, cota 0); símbolo
livre/binding/cycle; denominador≈0 vs zero exato; promoção proibida nos dois sentidos; potência
inteira (π³, π⁻¹ contra GT) + cap; dígitos/cotas witness + binary32 simulada move a precisão.

## ITEM 2 — DESIGN (folds degenerados)

Local: SÓ a borda dsolve em ui/adapter/symmath_adapter.cpp (precedente EDO-2A deq_drop_zero_terms;
src/solver/* é território do irmão):
(a) DESCARTE de termos de coeficiente zero ANTES da classificação (classify_deq_equation): termo cujo
    coeficiente dobra em racional zero sai da lista de termos ⇒ y''+0·x·y==0 chega como y''==0 ⇒
    rota <direct> ⇒ C1 + C2*x (mesma saída já provada de 'dsolve(D(y,x,2)==0,y)', medida acima);
(b) FOLD exp(0·t)→1 na canonicalização da publicação (deq_publish): nó Fn::Exp cujo argumento dobra
    em racional zero vira number(1) (identidade; aritmética via expand/try_rational — zero segunda
    verdade), aplicado ANTES da poda; cobre variantes '+0*y', '+0*x*y'' e qualquer família que chegue
    com expoente nulo;
(c) Varredura pinada: +0*y / +0*x*y' / coeficientes nulos em outras rotas (solve quadrático a=0,
    linear P=0) / Airy k=0 degenerado ⇒ C1+C2·x SEM singularidade artificial (referência arbitragem
    airy do dono); goldens restantes byte-a-byte intactos.

## Coordenação
- Irmão de famílias de EDO confirmado via agent_send: rebuilds compartilhados avisados; janela
  combinada antes do ctest completo do commit-item.

## Registro por fase
- [x] Fase RED: pins library (compila-falha medido em tmp/numv_red.o) + saídas REPL acima +
      corpus expects desdobrados (89/111 divergiam do estado anterior — medido via ctest)
- [x] ITEM 1 implementado + verdes + COMMIT 1:
      * lib: 79/79 verificações da suíte transcendent (td01–td09 + nv01–nv10) verdes;
      * ui: 130/130 (127 base + 3 casos novos; 89/111 regrava­dos com justificativa no INDEX);
      * guard tools/check_internal_strings.sh verde;
      * ctest raiz: VERDE exceto math_ode_target_families/math_ode_adversarial — WIP do irmão de
        famílias de EDO em src/solver/* (Riccati), combinado via agent_send; minha mudança é
        aditiva (numeric) e não toca solver.
      * Saídas reais dos casos do dono:
        numv(pi*pi) → [aproximado] <machine-approximation> ~9.869604 (cota 3.0e-15, GT N[Pi*Pi]=9.8696044…)
        numv(2*pi)  → [aproximado] <machine-approximation> ~6.283185 (cota 1.6e-15, GT 6.2831853…)
        numv(2*(pi+1)) → ~8.283185 (GT 8.2831853…); LEI pinada na lib nv03 sob tolerância reportada
        numv(x+y) → <symbol_not_bound>; numv(exp(pi))/numv(sin(pi)) → <transcendent_not_digitized>
        (resíduo encolhido; fn_name 'exp'/'sin' nomeia o caso na lib, pin nv08)
- [x] ITEM 2 implementado + verdes + COMMIT 2 (1d339bf):
      * RED medido: corpus 118 com expect do dono divergia na linha 1 (obtido o ruído exp(0*x)*C);
      * descarte de coeficientes zero ANTES da classificação + fold exp(0·t)→1 na publicação
        (poda de fatores unitários por PROVENIÊNCIA — goldens 39/66 byte-a-byte intactos,
        medição corrigiu a primeira versão genérica que os alterava);
      * saídas reais: y''+0xy=0 / +0*y / +0*x·y' → <direct> C1 + C2*x; y'+0*y=0 → <direct> C1;
        solve(0·x²+2x+1) → x=−1/2; solve(0·x²+x) → x=0 (rotas já dobravam, pineadas);
      * ui 131/131 verde (130 base + corpus 118); corpus 113 atualizado com justificativa no INDEX;
        guard strings verde; ctest raiz 22 alvos: VERDE exceto math_ode_target_families e
        math_ode_adversarial (WIP Riccati do irmão — confirmado por ele via agent_send: pins antigos
        de Riccati q1≡0 sendo atualizados pela spec do dono; nada de src/numeric no commit dele).

## Commits locais (push NÃO autorizado)
- 6dbbd12 feat(numeric+ui): [NUMV-DISTRIB] item 1 — numv avaliador recursivo estrutural
- 1d339bf fix(ui): [EXP-FOLD-ZERO] item 2 — folds degenerados (descarte pré-classificação + fold exp(0)=1)