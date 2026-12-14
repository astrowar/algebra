# Pegadinhas — Example 3.1.4 (seis limites do texto didático do usuário)

Apêndice irmão de `pegadinhas_20_cas.md` e `pegadinhas_40_deriv_limit.md`, aditivo e autocontido:
os seis limites do **Example 3.1.4** pinados no comportamento ATUAL do motor, com vereditos
esperados derivados **à mão** pelo orquestrador da missão (nunca como lookup de `src`) e status
medido empiricamente pela API pública.

- Probe reproduzível: `.szwork/probe_ex314.cpp` linkado contra `build-f3/libsymmath.a`
  (perfil NO_EXCEPTIONS). Saída colada no relatório do worker.
- Goldens pinados em `tests/modules/deriv_limit_pegadinhas_test.cpp`, cenário
  `"Limites Example 3.1.4 (seis casos, comportamento atual pinado)"`, rótulos `EX314-a…f`.

## Tabela caso → esperado (à mão) → medido → classe do gap

| # | Caso | Esperado (derivação à mão) | Medido hoje | Status | Classe do gap |
|---|------|---------------------------|-------------|--------|---------------|
| a | lim_{x→−5/3} (3x²−7x−20)/(21x²+14x−35) | **17/56** exato em ℚ — 0/0 clássico; num=3(x−4)(x+5/3), den=7(x−1)(3x+5), cancelado (x−4)/(7(x−1)) → (−17/3)/(7·(−8/3)) = 17/56 | Exists, value=**17/56**, failure=None | ✅ FECHADO | — |
| b | lim_{x→0} sin x / x | **1** (esmagamento padrão) | Unknown honesto, failure=None | ❔ ausente | esmagamento (irmão L3-smash/L16-c) |
| c | lim_{x→∞} (1+z/x)^x, z simbólico | **e^z** (forma 1^∞) | Unknown honesto, failure=None | ❔ ausente | 1^∞ (vizinho L8/L11, exp-log N1) |
| d | lim_{x→0} (e^{3x}−1)/x | **3** (derivada de e^{ax} em 0) | Unknown honesto, failure=None | ❔ ausente | derivada exponencial (vizinho L16-log) |
| e | lim_{x→∞} e^{−2x}√x | **0** (dominância exponencial sobre potência) | Unknown honesto, failure=None | ❔ ausente | dominância e^{−ax}·x^p (vizinho L19) |
| f | lim_{x→1⁺} (1/ln x − 1/(x−1)) | **1/2** (∞−∞ exigindo expansão até ordem 2) | Unknown honesto, failure=None | ❔ ausente | ∞−∞ ordem-2 (vizinho fold_sum/N3 INT-04, BigO; irmão L7/L12) |

## Observações de auditoria

1. **Nenhum valor FABRICADO**: os cinco casos abertos devolvem `Unknown` + `FailureKind::None`
   — ausência estruturada, nunca palpite. Isso foi verificado caso a caso no probe, não presumido.
2. **Caso (a) sensível às pegadinhas D01/D04**: o limite resolve 17/56 SEM que o motor prove
   o cancelamento estrutural (x/x≡1 / 0·(1/x)≡0) — mesma lição do contraste L13/L14 do arquivo
   de pegadinhas de derivadas. Cancelamento sem hypothesis continua NÃO provado em `equivalent()`.
3. **Correção ao briefing**: (b) e (d) NÃO resolvem por substituição direta hoje (indeterminação
   0/0 exige regra própria); ambos estão pinados como Unknown honesto, não como valores.
4. Gaps b–f **não** entram em `docs/TODO.md` automaticamente: proposta de linhas PENDENTE fica
   para confirmação do autopiloto/orquestrador (ver relatório do worker). Classes propostas:
   - [Ex3.1.4-b] motor de limites: esmagamento sen(ax)/x → a;
   - [Ex3.1.4-c/d/e] família exp-log: 1^∞ simbólico, (e^{ax}−1)/x → a, e^{−ax}·x^p → 0;
   - [Ex3.1.4-f] ∞−∞ ordem-2 via expansão assintótica (fold_sum/BigO N3).