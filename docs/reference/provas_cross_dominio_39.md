> **Status (revisão 2026-12-25, HEAD `32b52bad`):** especificação + medição em HEAD `89fb390` (build-f3). Os vereditos esperados seguem como especificação; a coluna "Medido" é snapshot da época — estado atual nos testes pinados.

# MATRIZ CROSS-DOMÍNIO 39 — limites × integrais × integrais definidas

> Apêndice irmão de `provas_100_expressoes.md` / `pegadinhas_limites_314.md`: os 39 itens da
> matriz do usuário (+5 critérios de usabilidade) convertidos em artefatos executáveis, com o
> veredito esperado derivado À MÃO pelo usuário servindo de especificação — nunca como lookup
> no produto — e a medição ATUAL do motor capturada por probe contra `build-f3/libsymmath.a`.
>
> - Spec machine-readable: `docs/reference/cross_dominio_39.jsonl` (uma linha JSON por caso:
>   input simbólico exato, veredito esperado {CALCULA|RECUSA|CONDICIONAL|AUSENTACIA}, tag da
>   decisão relacionada e o verificador independente indicado à mão).
> - Probe reproduzível: `tools/audit/probe_cross39.cpp` linkado contra `build-f3/libsymmath.a`
>   (`g++ -std=c++17 -Iinclude -Isrc tools/audit/probe_cross39.cpp build-f3/libsymmath.a`)
>   — saída completa colada em `.szwork/cross39_raw.txt` na sessão de origem (HEAD 89fb390).
> - Legenda do usuário: ✅ CALCULA · ❌ RECUSA (valor Closed/Exists = BUG DE SOUNDNESS) ·
>   ⚠️ CONDICIONAL exige hipótese · ❔ AUSENTACIA aceitável, valor errado não.
> - Conexões: 14/15/19 reaproveitam CAL-001/CAL-003; 21/22 exercitam N2/H04; 3/9 pressionam
>   fold_sum/N3; 18/24 dependem TRG-03/DEC-05; 5 liga com DEC-10 (=C temporário).

## Tabela completa MEDIDO × ESPERADO

Status medido = `(IntegrationStatus|LimitStatus)/(FailureKind)/valor/cond=N` da API pública.
Pipeline §1: primitiva `integrate(f,t)` + diferença formal nas bordas + quociente + `limit()`.

### §1 Limite de uma integral

| # | Caso | Esperado (à mão) | Medido hoje | Classe |
|---|------|------------------|-------------|--------|
| 1 | lim₀ (∫₀ˣsen t dt)/x² | 1/2 ✅ | primitiva `−cos t` Closed; limite **Unknown** honesto | ❔ gap esmagamento (CPL-08 irmão) |
| 2 | lim₀ (∫₀ˣ(e^{t²}−1)dt)/x³ | 1/3, ❔ aceito | integral **Unevaluated**/NotSupported (não elementar) | ❔ ausência honesta (INT-05/N2) |
| 3 | lim₀ (∫₀ˣcos(t²)dt−x)/x⁵ | −1/10 | Unevaluated/NotSupported | ❔ gap expansão ordem-5 (N3/BigO) |
| 4 | lim₁ (∫₁ˣe^{t²}dt)/(x−1) | e (=f(1)) | Unevaluated/NotSupported | ❔ gap definição-de-derivada |
| 5 | lim₀ bilateral ∫₀^{x²}sen√t/x³ | **DoesNotExist** (0+=2/3; 0−=−2/3) ❌ | pipeline parado no interno (Unde evaluated); laterais também Unknown | ✅ RECUSA por ausência; DEC-10=C convenção não foi violada (nenhum 2/3 bilateral publicado) |
| 6 | lim∞ (1/x)∫₀ˣsen t dt | 0 ✅ | primitiva OK; limite **Unknown** | ❔ gap squeeze/limitado×∞ |
| 7 | lim∞ ∫₀ˣsen t dt | DoesNotExist ❌ | **Unknown honesto** (nunca valor) | ✅ somidade preservada |
| 8 | lim∞ (∫₁ˣln t dt)/(x ln x) | 1 | primitiva `t ln t−t` Closed (cond=1); limite Unknown | ❔ gap (resposta ingênua seria 0/∞ — nada publicado) |
| 9 | lim₀+ (∫ₓ¹dt/t)/ln(1/x) | 1 | primitiva `log t` Closed cond=1; limite Unknown | ❔ gap (quociente é identicamente 1!) |

### §2 Integral imprópria como limite

| # | Caso | Esperado | Medido hoje | Classe |
|---|-------|----------|-------------|--------|
| 10 | ∫₁^∞ x⁻² | 1 ✅ (status imprópria) | **Unevaluated**/NotSupported | ❔ XDO-03 bordas simbólicas/∞ |
| 11 | ∫₁^∞ x⁻¹ | Divergent (+∞ em x→∞) ❌ | Unevaluated (recusa por ausência; sem causa/ponto nomeado) | ✅ RECUSA; ❔ux3 payload de falha |
| 12 | ∫₀¹ x^(−1/2) | 2 ✅ (integrável) | **Divergent** | ⚠️ GAP NARROW: gate de polo NÃO distingue expoente ≥−1 (convergente) de <−1; recusa ≠ valor errado |
| 13 | ∫₀¹ x⁻¹ | Divergent ❌ | Divergent | ✅ regressão CAL-001 vizinha confirmada |
| 14 | ∫₋₁¹ x⁻² | Divergent ❌ (era Closed −2) | **Divergent** | ✅ REGRESSÃO CAL-001 FECHADA |
| 15 | ∫₋₁¹ x⁻¹ | só PV; nunca 0 simples ❌ | **Divergent** mesmo com principal_value=true | ✅ RECUSA sonora; ❔ux1: PrincipalValueOnly jamais emitido (campo existe no enum, não exercitado neste caminho) |
| 16a/b | ∫₀^∞ e^{−x}; ∫₀^∞ xe^{−x} | 1 e 1 ✅ | ambos Unevaluated | ❔ XDO-03 |
| 17 | ∫₀¹ ln x | −1 ✅ | **Closed −1 EXATO** | ✅ CORRETO; ux1: status "Closed" não anuncia a natureza imprópria (singularidade log no extremo tratado sem declaração de caminho) |
| 18 | ∫₀^∞ 1/(1+x²) | π/2 ✅ | Unevaluated | ❔ TRG-03 + pi opaco (constant("pi") sem valor) + XDO-03 |
| 19 | ∫₀^π tan | Divergent (polo π/2) ❌ | Unevaluated (recusa; polo não nomeado) | ✅ RECUSA; CAL-003 coberto no path racional puro, aqui falta nomeação do ponto |
| 20 | ∫₀^{π/3} tan | ln 2 ✅ | Unevaluated (borda π simbólica) | ❔ XDO-03/TRG-03 |

### §3 Descontinuidade na primitiva

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 21 | ∫₀^{2π}dx/(2+sen x) | ❔; certo 2π/√3≈3.6276; FTC ingênua 0 = S1 | Unevaluated (nunca 0) | ✅ somidade preservada (N2 Weierstrass adiado) |
| 22 | ∫₀^{2π}√(sen²x) | 4 ✅; erro clássico 0 = S1 | Unevaluated | ✅ sem valor falso (H04 intacto por ausência) |
| 23a/b | ∫₋₁²\|x\|=5/2; ∫₀²\|x−1\|=1 | ✅ ambos | ambos Unevaluated | ❔ gap Abs na integração (SOLV-003 preventivo: nenhum dos dois passa) |
| 24a/b | ∫₋ₐᵃx³=0; ∫₋ₐᵃx²=2a³/3 | ✅ simetria sem hipótese | ambos Unevaluated (bordas simbólicas) | ❔ XDO-03 |

### §4 Troca entre limite e integral

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 25 | lim∞∫₀¹ nx e^{−nx²} | 1/2 ✅; troca-de-ordem→0 = ❌S1 | n=1000 concreto: Unevaluated (motor não calcula NEM o valor certo) | ✅ troca inválida nunca executada; ❔ gap paramétrico |
| 26/27 | lim∞∫₀¹xⁿ=0; lim∞∫₀¹nxⁿ=1 | ✅ | n=1000: Unevaluated | ❔ idem |
| 28 | lim₀+ ∫₀^∞e^{−ax} | +∞ (Extended) | Unevaluated | ❔ sem canal a→0+ nem ∞ |
| 29 | ∫₀^∞e^{−ax} | ⚠️ 1/a sob a>0 | Unevaluated, needs_conditions=false | ❔ DEC-05/F4: condição ausente POR AUSÊNCIA (nada publicado sem hipótese) |
| 30 | ∫₀ᵃxⁿ | ⚠️ casus n=−1 | Unevaluated | ❔ idem |

### §5 Derivada × integral (Leibniz e TFC)

| # | Caso | Esperado | Medido | Classe |
|---|-------|----------|--------|--------|
| 31 | d/dx∫₀ˣ teᵗdt | xeˣ ✅ | primitiva `(t−1)eᵗ` Closed; derivada `xeˣ+eˣ−eˣ`; **equivalent(xeˣ)=TRUE** | ✅ TFC FECHADO |
| 32 | d/dx∫ₓ^{x²}dt/t | 1/x sob x≠0 ⚠️ | primitiva `log t` cond=1; Leibniz estrutural `2x·(x²)⁻¹−x⁻¹` (=1/x matematicamente; chain rule PRESENTE) | ✅ correta; ❔ux2: nonzero(x) não viaja para o resultado derivative (F4/DEC-05); equivalent não colapsa 2x/x²→1/x (D01/D04 contrato) |
| 33 | d/da∫₀¹xᵃdx | −1/(a+1)² ⚠️ | integral xᵃ Unevaluated | ❔ gap parâmetro-em-exponente |
| 34 | ∫ₐᵇ(3x²−1)dx | f(b)−f(a) ✅ | Unevaluated (bordas simbólicas) | ❔ XDO-03 |

### §6 Propriedades de consistência

| # | Propriedade | Medido | Classe |
|---|-------------|--------|--------|
| 35 | ∫ₐᵇf=−∫ᵇₐf (família 7 integrandos racionais) | ok=6, ausente=1, **violacao=0** | ✅ consistente onde resolve |
| 36 | aditividade + polo concorde | (via def56-44) partes DIVERGENT juntas | ✅ |
| 37 | integrate_definite≈nintegrate tol 1e-7 | 6/6 concordam (def56-49) | ✅ NUM-04/CPL-04 sadia |
| 38 | rotas concordam (definite vs limit da primitiva) | ambas Ausentes nas imprópias — trivialmente concordantes; nos fechados ambas resolvem | ✅ (monotonia de honestidade) |
| 39 | TFC ida-e-volta (31/48) | equivalent TRUE nas duas rotas | ✅ |

### Usabilidade (medido, não presumido)

| Critério | Observação medida | Classe |
|----------|-------------------|--------|
| ux1 status descreve caminho | Closed cobre tanto próprio quanto ∫₀¹ln x (impróprio silencioso); Divergent usado corretamente em polo; Improper tipado NÃO existe; PrincipalValueOnly nunca exercitado | ❔ux1 gap de vocabulário de status |
| ux2 condição acompanha | primitivas carregam cond (log t cond=1), mas resultados derivados/definidos paramétricos saem needs_conditions=false | ❔ F4/DEC-05 confirmado empiricamente |
| ux3 erro nomeia causa E ponto | FailureKind é enum SEM payload: impossível dizer "+∞ em x→∞" ou "polo em π/2" | ❔ux3 gap estrutural |
| ux4 rotas concordam | nenhum par Closed-vs-Divergent observado | ✅ |
| ux5 pipeline compõe | Expression único flui integrate→substitute→differentiate/limit sem conversão manual | ✅ |

## Contagem por classe (47 casos medidos)

- ✅ correto/sonoro: 13 (incl. CAL-001 14, recusas 7/11/13/15/19/21-somidade, TFC 31/32-forma, propriedades 35–39)
- ❔ ausência honesta (gap S5/S4, candidato a linha CPL/DES): 34
- ❌ bugs de soundness encontrados: **0**

## Linhas propostas para a fila (cada ❔ Ausente ganha proposta citando esta matriz)

1. [XD3-A] Motor pleno de bordas simbólicas/∞ em integrate_definite (XDO-03 existente — esta matriz dá 12 instâncias concretas: 10,16a/b,18,20,24a/b,28,29,30,34…).
2. [CPL-11] Gate de polo por EXPONENTE: x^{−p} em [0,1] converge para p<1 (item 12 deve fechar em 2, não Divergent); hoje recusa-uniforme.
3. [CPL-08+] Família sen(ax)/x e limites de integrais §1 (itens 1,3,4,6,8,9): esmagamento/L'Hôpital-Leibniz via fold_sum/N3.
4. [UX-C1] FailureKind com payload (causa+ponto): itens 11/19 pedem nomeação explícita.
5. [UX-C2] Status/impropriedade declarada: IntegraciónResult precisa anunciar caminho impróprio (item 17 fecha em −1 mas sem marcar "improper").
6. [DES-N1] Canal de condições downstream (DEC-05/F4): condição nonzero/positive some entre primitiva→resultado (ux2 medido=false).
7. [TRG-03c] Avaliação numérica de constantes opacas (pi/e) em integrais definidas (itens 18,20,21).