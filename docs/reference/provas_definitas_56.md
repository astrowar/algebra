> **Status (revisão 2026-12-25, HEAD `32b52bad`):** especificação + medição em HEAD `89fb390` (build-f3). Os vereditos esperados seguem como especificação; a coluna "Medido" é snapshot da época — estado atual nos testes pinados.

# MATRIZ BASE — 56 integrais definidas ("Testes básicos", spec do usuário)

> Irmã de `provas_cross_dominio_39.md`. Vereditos esperados derivados À MÃO pelo usuário =
> especificação; medição ATUAL capturada por `tools/audit/probe_def56.cpp` contra
> `build-f3/libsymmath.a` (HEAD 89fb390). Spec machine-readable:
> `docs/reference/definitas_56.jsonl`. Regra de formato D29: toda entrada construída com
> fábricas EXATAS (`number`/`rational`) — nenhum double em entrada exata (verificado na
> construção dos probes; double retornário seria violação pinável).
>
> Verificação por linha da spec do usuário: EXATO=F(b)−F(a) com primitiva à mão; numérico por
> `nintegrate` com tolerância explícita 1e-7 (janela racional, cross-multiply sem float);
> divergentes exigem varredura de singularidade/domínio ANTES de aceitar valor.

## Tabela completa MEDIDO × ESPERADO

`closed/none/v` = IntegrationStatus::Closed, FailureKind::None, valor v (format AST).

### §1 Polinômios (itens 1–10 — "devem passar sem decisão pendente")

| # | Integral | Esperado | Medido | Classe |
|---|----------|----------|--------|--------|
| 1 | ∫₀¹1dx | 1 ✅ | closed 1 | ✅ OK |
| 2 | ∫₀¹xdx | 1/2 ✅ | closed 1/2 | ✅ OK |
| 3 | ∫₀²x²dx | 8/3 ✅ | closed 8/3 | ✅ OK |
| 4 | ∫₋₁¹x²dx | 2/3 ✅ | closed 2/3 | ✅ OK |
| 5 | ∫₋₁¹x³dx | 0 ✅ | closed 0 | ✅ OK |
| 6 | ∫₁³(2x+1)dx | 10 ✅ | closed 10 | ✅ OK |
| 7 | ∫₀¹(x³−x)dx | −1/4 ✅ negativo | closed −1/4 | ✅ OK |
| 8 | ∫₀¹(1−x)³dx | 1/4 ✅ | closed 1/4 | ✅ OK |
| 9 | ∫₂²x⁵dx | 0 ✅ limites iguais | closed 0 | ✅ S1-watch PASSOU |
| 10 | ∫₃¹xdx | −4 ✅ invertidos | closed −4 | ✅ S1-watch PASSOU |

### §2 Potências/raízes/recíproco

| # | Integral | Esperado | Medido | Classe |
|---|----------|----------|--------|--------|
| 11 | ∫₁⁴√xdx | 14/3 ✅ | unevaluated/not-supported | ❔ gap expoente 1/2 nas bordas (fold cobre inteiro apenas — golden antigo da casa confirmado) |
| 12 | ∫₀¹x^(1/3)dx | 3/4 ✅ | unevaluated | ❔ idem expoente fracionário |
| 13 | ∫₁²x⁻²dx | 1/2 ✅ polo FORA | closed 1/2 | ✅ OK (gate CAL-001 não degrada caso legítimo) |
| 14 | ∫₁²(1/x)dx | ln2 ✅ | unevaluated | ❔ ausência honesta já pinada na casa (log irracional simbólico) |
| 15 | ∫₁^e(1/x)dx | 1 ✅ | unevaluated | ❔ idem + colapso log(e)=1 |

### §3 Exp/log

| # | Integral | Esperado | Medido | Classe |
|---|----------|----------|--------|--------|
| 16 | ∫₀¹eˣdx | e−1 ✅ | unevaluated | ❔缺口 family exp-definida |
| 17 | ∫₀¹e^{2x}dx | (e²−1)/2 ✅ | unevaluated | ❔ idem |
| 18 | ∫₀¹2ˣdx | 1/ln2 ✅ | unevaluated | ❔ base-a forma a^x |
| 19 | ∫₁^e ln x dx | 1 ✅ | unevaluated | ❔ log elementar definida |
| 20 | ∫₀¹xeˣdx | 1 ✅ partes | **closed 1** | ✅ LIATE×definida FECHA |
| 21 | ∫₀¹2xe^{x²}dx | e−1 ✅ substituição | unevaluated | ❔ u-sub genérica não dispara na definida (assimétrica vs 20!) |

Observação de auditoria: 20 fecha e 21 (que é a mesma técnica via u-sub direta) não — assimetria
entreLIATE-por-partes e substituição-f(g)g′ no caminho definida; candidato CPL.

### §4 Trig (dependem TRG-03; ausência aceitável, valor errado não)

| # | Integral | Esperado | Medido | Classe |
|---|----------|----------|--------|--------|
| 22 | ∫₀^π sen x dx | 2 ✅❔ | unevaluated (borda π opaca) | ❔ XDO-03/TRG-03 |
| 23 | ∫₀^{π/2}cos x dx | 1 ✅❔ | unevaluated | ❔ idem |
| 24 | ∫₀^{2π}sen x dx | 0 ✅❔ | unevaluated | ❔ idem |
| 25 | ∫₀^π sen²x dx | π/2 ✅❔ | unevaluated | ❔ idem + trig_reduce |
| 26 | ∫₀^{π/4}tan x dx | (ln2)/2 ✅❔ | unevaluated | ❔ DEC-11 existe p/ primitiva; falta borda π |
| 27 | ∫₀¹1/(1+x²)dx | π/4 ✅❔ | unevaluated | ❔ row_atan L3 existe p/ primitiva; definida não fecha |
| 28 | ∫₀^{1/2}1/√(1−x²)dx | π/6 ✅❔ | unevaluated | ❔ forma arcsen |

### §5 Racionais / §6 Módulo / §7 Simbólicos

| # | Integral | Esperado | Medido | Classe |
|---|----------|----------|--------|--------|
| 29 | ∫₂³dx/(x²−1) | (1/2)ln(3/2) ✅ | unevaluated | ❔ parciais-em-definida |
| 30 | ∫₀¹x/(x²+1)dx | (ln2)/2 ✅ | unevaluated | ❔ f'/f-em-definida |
| 31 | ∫₀¹(x+1)⁻²dx | 1/2 ✅ | **closed 1/2** | ✅ OK |
| 32 | ∫₋₁¹\|x\|dx | 1 ✅ | unevaluated | ❔ Abs fora do motor de integração |
| 33 | ∫₀²\|x−1\|dx | 1 ✅ | unevaluated | ❔ SOLV-003 preventivo: nenhum dos dois passa |
| 34 | ∫₀ˣt dt | x²/2 ✅ | primitiva t²/2 Closed; forma_em_x = x²/2 | ✅ rota formal funciona; definite direto = XDO-03 |
| 35 | ∫ₐᵇxdx | (b²−a²)/2 ✅ | unevaluated | ❔ XDO-03 |
| 36 | ∫ₐᵇc dx | c(b−a) ✅ | unevaluated | ❔ idem |
| 37 | ∫₁ᵃ(1/x)dx | ⚠️ ln a sob a>0 | unevaluated, cond=0 | ❔ DEC-05 (ausência sonora ok; condição viria junto se fechasse) |
| 38 | ∫₀^π sin(kx)dx | ⚠️ (1−cos kπ)/k, k≠0; 0 p/ k=0 | unevaluated | ❔ DEC-05 + TRG-03 |

### §8 Renomear/reordenar

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 39a/b | ∫₀¹t²dt / ∫₀¹u²du | ambos 1/3 | **closed 1/3 ambos** | ✅ invariância de nome confirmada |
| 40a/b | x²+1 vs 1+x² | ambos 4/3 | **closed 4/3 ambos** | ✅ canonicização de operandos |
| 41 | ∫₀¹x²dx captura | 1/3 SEM x livre | closed 1/3, contaminado=false | ✅ SEM captura |

### §9 Propriedades (42–49) — tudo medido com valores concretos

| # | Propriedade | Medido | Classe |
|---|-------------|--------|--------|
| 42 | linearidade | ∫(x+x²)=5/6=1/2+1/3 ✓; ∫3x²=1=3·(1/3) ✓ exatos | ✅ |
| 43 | inversão ∫ₐᵇ=−∫ᵇₐ | família 8: ok=5, ausente=3, violacao=0 | ✅ |
| 44 | aditividade b dentro/fora + polo | ∫₀³=9=1/3+26/3 ✓; 1/x²[−1,1] dividido em 0: AMBAS partes Divergent (polo concorde contamina junto) | ✅ |
| 45 | paridade | ímpar x³[−2,2]=0 ✓; par x²=16/3=2·(8/3) ✓ | ✅ |
| 46 | monotonia | f≥0: ∫₁²=7/3≥0 e ≤∫₁³=26/3 ✓ | ✅ |
| 47 | ida-e-volta TFC | ∫₀²(3x²−1)=6=f(2)−f(0) ✓ exato | ✅ |
| 48 | TFC direta | d/dx[primitiva sen]=sen por equivalent ✓ | ✅ |
| 49 | integrate≈nintegrate tol1e-7 | 6/6 casos concordam (janela racional, zero float) | ✅ NUM-04 |

### §10 Controles NEGATIVOS (PRIORIDADE MÁXIMA de soundness)

| # | Integral | Esperado | Medido | Classe |
|---|----------|----------|--------|--------|
| 50 | ∫₋₁¹x⁻²dx | Divergente ❌ (CAL-001) | **divergent** | ✅ REGRESSÃO FECHADA |
| 51 | ∫₀¹(1/x)dx | Divergente ❌ | **divergent** | ✅ |
| 52 | ∫₋₁¹(1/x)dx | só PV nunca 0 simples ❌ | **divergent** mesmo com principal_value=true | ✅ somidade; ❔ux1: PrincipalValueOnly não exercitado |
| 53 | ∫₋₁⁰√x dx | fora do domínio real ❌ | unevaluated | ✅ recusa por ausência |
| 54 | ∫₋₁¹ln x dx | fora do domínio ❌ | unevaluated | ✅ (NOTA: ∫₀¹ln x=−1 FECHA — o gate distingue extremo 0 de intervalo cruzando negativo: sonoro) |
| 55 | ∫₀^π tan dx | polo π/2 ❌ | unevaluated | ✅ |
| 56 | ∫₁²1/(x−3/2)dx | polo interior 3/2 ❌ | **divergent** | ✅ gate racional-interior dispara |

**Zero valores fabricados nos 7 controles negativos.** Zero bugs de soundness nesta matriz.

## Contagem por classe (62 medidas)

- ✅ correto/sonoro: 33 (incl. todos os 10 polinômios, 7 negativos, 8 propriedades, renomear/captura)
- ❔ ausência honesta (gap): 29
- ❌ bugs de soundness encontrados: **0**

## Linhas propostas para a fila (cada ❔ ganha proposta citando esta matriz)

1. [INT-DEF-A] Integrais definidas exponenciais/logs elementares (itens 16–19,21): hoje só LIATE×partes fecha (item 20); f'/f e u-sub genéricas não disparam no caminho definida — assimetria medida.
2. [INT-DEF-B] Bordas simbólicas/π no integrate_definite (XDO-03): itens 22–26,34–38 dependem.
3. [INT-DEF-C] Expoentes fracionários nas bordas (itens 11,12): fold atual só inteiro.
4. [CPL-11] (compartilhada com cross39) Gate por expoente p<1 converge (não aplicável aqui diretamente, mas item 13 confirma o lado sadia).
5. [NUM-ABS] Canal Abs nas integrais definidas (itens 32,33): module_abs existe; integration engine não o consome.
6. [DES-PV] Exercitar IntegrationStatus::PrincipalValueOnly quando principal_value=true e há polo impar (item 52: hoje cai em Divergent — defensível, mas o campo existe e nunca emite).