# Progresso da missão FTC-limites-simbolicos ([FTC-PARAM])

Estado: CONCLUÍDA — nada adiado. Regra anti-bloqueio do dono não foi acionada.

## O que foi feito (RED-first)

1. Probe RED `tmp/ftc_probe.cpp` mediu o comportamento ANTES:
   - `integrate_definite(u²,{u,0,x})` → unevaluated/symbolic_bounds_not_rational (alvo);
   - `integrate_iterated(u²,{{u,0,x}})` → conditional-unchecked x³/3 (predecessor iterado já publicava);
   - guards `[7] 1/x@[1,a]`, `[8] −inf`, `[9] pi/e` medidos como linha de base.
2. Pins RED no golden (`tests/calculus_pole_audit_test.cpp`): 7 falhas antes da implementação
   (medido: `suite_resumo: suites=2 verificacoes=133 falhas=7`).
3. Implementação em `src/calculus/integrate.cpp`:
   - gate estrutural `integrand_continuous_em_todo_R` (namespace anônimo): aritmética + potências
     inteiras positivas + {sin, cos, exp}; todo o resto fail-closed;
   - bloco `[FTC-PARAM]` em `integrate_definite` entre a via π/e e a recusa SymbolicBounds:
     primitiva de oráculo + veto DEC-55 + eval_at nas bordas + guarda de colisão ⇒ Closed
     (gate de continuidade) ou ConditionalUnchecked + FormalSubstitutionUnverified; toda falha
     mantém SymbolicBounds intacto. Nenhum valor novo no enum IntegrationRefusal.
4. Goldens ANTIGOS atualizados por ordem direta do dono (2 casos, justificativa escrita nos pins):
   - `test_defnamed_causas_distintas`: log(x) com bordas 'a','b' — SymbolicBounds → CU+formal;
   - `test_symbound_guardas`: 1/x em [1,a] — SymbolicBounds → CU+formal `log(a)` (WL witness Log[a]).
5. Docs: `docs/ftc_symbolic_bounds.md` (matriz casos→saída REAL + limites + pins) e comentário do
   enum/header em `include/symmath/calculus/integrate.hpp` (só documentação; const-ref-audit
   avisado e confirmou que não toca integrate.hpp).

## Item 4 (iteradas) — funcionou de graça, SEM adiamento

Medição pós-fix: faixa única herda Closed da definida; dupla iterada com dependência entre faixas
(`integrate_iterated(u·v, {{u,0,x},{v,0,u}})`) sai `mul(1/8,pow(x,4))` = x⁴/8 pelo caminho
pré-existente `formal_stage_result` — composição automática, nada implementado extra.

## Verificações finais

- ctest raiz: 17/17 verdes (após rebuild limpo de libs — archive tinha membro duplicado
  composition.cpp.obj obsoleto, resolvido sem tocar arquivos).
- tools/check_internal_strings.sh: verde (nenhum std::string novo).
- Sem lock introduzido; sem push.