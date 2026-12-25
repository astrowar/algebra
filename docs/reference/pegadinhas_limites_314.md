> **Status (revisão 2026-12-25, HEAD `32b52bad`):** c (`(1+z/x)^x`) e e (`e^{−2x}√x`) re-verificados como `unknown` — seguem abertos; a/b/d/f já estavam resolvidos no documento.

# Pegadinhas — Example 3.1.4 (seis limites do texto didático do usuário)

Apêndice irmão de `pegadinhas_20_cas.md` e `pegadinhas_40_deriv_limit.md`, aditivo e autocontido:
os seis limites do **Example 3.1.4** pinados no comportamento ATUAL do motor, com vereditos
esperados derivados **à mão** pelo orquestrador da missão (nunca como lookup de `src`) e status
medido empiricamente pela API pública.

- Probe reproduzível: `.szwork/probe_ex314.cpp` linkado contra `build-f3/libsymmath.a`
  (perfil NO_EXCEPTIONS). Saída colada no relatório do worker.
- Goldens pinados em `tests/modules/deriv_limit_pegadinhas_test.cpp`, cenário
  `"Limites Example 3.1.4 (seis casos, comportamento atual pinado)"`, rótulos `EX314-a…f`.
- Probe da onda CPL-09 (família exp-log): `.szwork/probe_cpl09.cpp` (antes/depois da regra,
  incluindo adversariais z=0, a=0, zero-duplo e oscilação D5).

## Tabela caso → esperado (à mão) → medido → classe do gap

| # | Caso | Esperado (derivação à mão) | Medido hoje | Status | Classe do gap |
|---|------|---------------------------|-------------|--------|---------------|
| a | lim_{x→−5/3} (3x²−7x−20)/(21x²+14x−35) | **17/56** exato em ℚ — 0/0 clássico; num=3(x−4)(x+5/3), den=7(x−1)(3x+5), cancelado (x−4)/(7(x−1)) → (−17/3)/(7·(−8/3)) = 17/56 | Exists, value=**17/56**, failure=None | ✅ FECHADO | — |
| b | lim_{x→0} sin x / x | **1** (esmagamento padrão) | **Exists, value=1** [CPL-08] | ✅ RESOLVIDO | — (regra por fator principal em src/calculus/limit_detail.cpp) |
| c | lim_{x→∞} (1+z/x)^x, z simbólico | **e^z** (forma 1^∞) | Unknown honesto, failure=None | ❔ ausente | 1^∞ (vizinho L8/L11, exp-log N1) |
| d | lim_{x→0} (e^{3x}−1)/x | **3** (derivada de e^{ax} em 0) | **Exists, value=3** [CPL-09] | ✅ RESOLVIDO | — (regra por fator principal de Exp em src/calculus/limit_detail.cpp; paramétrico (e^{ax}−1)/x→a e coerência a=0→0 também fecham) |
| e | lim_{x→∞} e^{−2x}√x | **0** (dominância exponencial sobre potência) | Unknown honesto, failure=None | ❔ ausente | dominância e^{−ax}·x^p (vizinho L19) |
| f | lim_{x→1⁺} (1/ln x − 1/(x−1)) | **1/2** (∞−∞ exigindo expansão até ordem 2) | **Exists, value=1/2** [CPL-10] | ✅ RESOLVIDO | — (regra assintótica por coeficientes diferenciais em src/calculus/limit_detail.cpp; sub-lote derivado L12 → 0 também fechado) |

## Observações de auditoria

0. **[CPL-08] caso b RESOLVIDO pelo motor** (lote posterior a fd86277): regra genérica por
   fator principal — expr = sin(u)·R com u = coef·x¹, R colapsável, expoente líquido zero e
   zero estrutural do argumento no alvo; publica o produto dos coeficientes (sen(a·x)/x → a).
   Sonoridade via |sin u| ≤ |u| e sen(u)/u → 1 — SEM tabela de formas famosas (classe
   anti-SOLV-003 da casa; argumento completo comentado na implementação). Adversariais
   pinados como Ausentes COM RAZÃO: sen(x)/x², sen(x)/x@+∞, cos(a·x)/x@0 (polo), sen(a·x)/y
   (gate variável livre DEC-11=A), sen(x)/x@x→2 (guarda de zero estrutural), sen²(x)/x²,
   sen(x²)/x (fator principal quadrático — classe futura). Pins virados resolvidos com rótulo
   [CPL-08]: EX314-b, L16 paramétrico, L16-c (+ pins diretos nos binários de cenários).

1. **Nenhum valor FABRICADO**: os cinco casos abertos devolvem `Unknown` + `FailureKind::None`
   — ausência estruturada, nunca palpite. Isso foi verificado caso a caso no probe, não presumido.
2. **Caso (a) sensível às pegadinhas D01/D04**: o limite resolve 17/56 SEM que o motor prove
   o cancelamento estrutural (x/x≡1 / 0·(1/x)≡0) — mesma lição do contraste L13/L14 do arquivo
   de pegadinhas de derivadas. Cancelamento sem hypothesis continua NÃO provado em `equivalent()`.
3. **Correção ao briefing**: (b) e (d) NÃO resolvem por substituição direta hoje (indeterminação
   0/0 exige regra própria); ambos estão pinados como Unknown honesto, não como valores.
4. Gaps c/d/e/f **não** entram em `docs/TODO.md` automaticamente (b saiu da lista — resolvido
   por CPL-08; linhas remanescentes já syncadas centralmente pelo autopiloto como CPL-09/CPL-10):
   - ~~[Ex3.1.4-b] motor de limites: esmagamento sen(ax)/x → a~~ **RESOLVIDO [CPL-08]**;
   - ~~[Ex3.1.4-c/d/e] família exp-log~~ **(d) RESOLVIDO [CPL-09]** por fator principal de Exp
     (`(s·e^{cu·x}+S)/(dv·x)` com s+S==0 ⇒ s·cu/dv; classes disjuntas do CPL-08);
     **(c)** gap formal 1^∞ — exige análise do log-principal composto na fronteira ∞
     (substância t=1/x + série de log; machinery assintótico inexistente no motor hoje);
     **(e)** gap formal dominância — argumento de ORDEM comparativo de crescimento (decisão sobre
     o sinal do parâmetro + comparison of growth rates), não cociente de fator principal;
     publicar exigiria famous-form disfarçada ou motor assintótico novo (fora do orçamento CPL-09);
   - ~~[Ex3.1.4-f] ∞−∞ ordem-2 via expansão assintótica~~ **RESOLVIDO [CPL-10]** pela regra
   assintótica de diferença de recíprocos (`difference_of_reciprocals`): classe estrutural
   s₁/D₁+s₂/D₂ com zero simples comum EXATO em t; guard M′(t)=s₁a₂+s₂a₁==0 em ℚ cancela o
   dominante e publica o cociente dos líderes de Taylor (s₁c₂+s₂c₁)/(2·a₁a₂), com coeficientes
   vindos das PRÓPRIAS derivadas do motor (differentiate público duas vezes + eval_at racional —
   sem lookup de formas famosas, anti-SOLV-003). Paridade h²/h² ⇒ valor independente da lateral.
   Sub-lote DERIVADO (crédito separado na fila): L12 (família 1/sen x − 1/x@0) fecha em 0 por
   M″(0)=0 — prova estrutural pinada com dupla verificação host + caminho formal de séries.
   Gaps formais remanescentes documentados como incompletude ACEITÁVEL (limite real existe, dobra
   não cobre): ordem-3 com resíduo transcendental (sen x/x³ − 1/x²@0 = −1/6), potências recíprocas
   ≠ −1 (1/sen²x − 1/x²@0 = 2/3), M′(t)≠0 (divergência), >2 termos, avaliações inexatas.