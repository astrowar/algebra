> **Status (revisão 2026-12-25, HEAD `32b52bad`):** snapshot medido em `381389f` — a fila §3 foi re-verificada: **C2** (`sin²/cos²` afim), **C3** (hiperbólicas afins) e **C7** (`x²/(ax+b)²`) já fecham; **C1** (`1/cos(2x+1)`), **C4** (`√(9−4x²)`), **C5** (produto→soma) e **C6** (`log²(afim)`) seguem recusados. O resultado central (zero erros silenciosos em 2048 casos) segue como registro da medição.

# Fronteira de cobertura de integrais INDEFINIDAS — medição empírica (Entregáveis 1+2)

> Missão ordenada pelo dono: *"não sei se uma integral que seria resolvida pela engine vai mesmo
> ser resolvida"* — dois entregáveis empíricos, READ-ONLY quanto a src/include:
> **Entregável 1** fuzz-diferencial (caça de erros SILENCIOSOS) e **Entregável 2** fronteira de
> cobertura (quanto da resolver é resolvido DO QUE DEVERIA), com taxonomia estrutural de recusas.
> Materialização versionada: `tests/integration_frontier_test.cpp` + alvo ctest
> `integration_frontier`; geradores FORA do projeto (arbitragem: sem Python) — arquivados em evidence/; sondas brutas em `evidence/fuzzint/`
> (não versionadas, padrão casa); progresso anti-bloqueio em `evidence/integ_verification_progress.md`.

## Resposta direta à pergunta central

**ERROS SILENCIOSOS ENCONTRADOS: ZERO.** Em 2048 integrandos compostos determinísticos
(seed fixo `0x5EED20261701`, superconjunto das 512 primeiras), a engine publicou primitiva em
1737 casos; TODOS verificaram d/dx(F)−f≡0 por via canônica (397), oráculo do módulo (1340) ou
amostragem numérica adversarial independente na stdlib do host — incluindo pontos Adversariais
(vizinhança ±1e-3/±0.05 de polos e fronteiras de ramo calculadas pelo gerador; onde f existe mas
F pode ter ramo errado). O detector foi META-VALIDADO (`--selftest`: primitivas erradas injetadas
de propósito são flagradas; corretas não). Nas 503 formas novas da fronteira, igualmente zero
suspeitos. A dúvida do dono sobre RESPOSTAS ERRADAS está respondida empiricamente: as engine
erra para mais lado — RECUSA honesta — não publicação falsa.

A outra metade da resposta: **daquilo que deveria resolver, resolve 85%** — e as 71 recusas
elementares restantes têm causas estruturais CONHECIDAS e priorizáveis (§3).

## Metodologia

1. **Gerador determinístico** (`evidence/fuzzint/fuzz_probe.cpp`, seed documentado): famílias de
   integrandos compostos — polinomiais/afins potência inteira, racionais lineares/quadráticos
   (irredutíveis e fatorados), exponenciais afins, base-a, trig/hyp compostos u=a·x+b (todos os
   sinais e escalas Q ∈ {-3,-2,-1,1,2,3,5,1/2,2/3,3/2,-1/3,5/2}), produtos de frequências
   distintas, radicais lineares/circulares DESLOCADOS c²−(ax+b)², log afins, exp×trig mistos,
   potências fracionárias (iscas). Todos os parâmetros racionais EXATOS (a casa não tem floats no
   corpus; ~double rotulado fica fora — registrado como decisão).
2. **Verificação dupla** (nunca comparação textual): (a) canônica `simplify(differentiate(F)-f)==0`
   com fallback ao oráculo `calc_detail::confirms_antiderivative`; (b) amostragem numérica
   independente na stdlib do host em pontos adversariais + uniformes, MAIS prova por diferenças
   finitas em F (independente até do `differentiate` da lib).
3. **Corpus de fronteira** (gerador removido do projeto conforme arbitragem do dono — sem Python versionado; cópia temporária em `evidence/integ_fronteira_archive/` até nova edição do corpus): 513 formas geradas por
   varredura paramétrica sistemática (forma clássica × escalas × composições afins × sinais),
   deduplicadas contra a tabela campanha (~304 medidas em `tabela_integracao_campanha.md`) por
   normalização WL + equivalência estrutural ⇒ **503 formas NOVAS**. GT: `Integrate[expr,x]` via
   WolframScript 1.6.0/Engine 12.3 do host (InputForm; nota de ambiente: o lookup por chave-string
   em associações quebra neste WolframScript — contorno medido em `evidence/fuzzint/t5.wl`/`t6.wl`,
   lotes gerados como linhas diretas, `gt_fronteira_*.wl`). SymMath rodado em snapshot t0 =
   HEAD `381389f` (pós grupos BUG-INT 1–6 do irmão corrigidor).
4. **Baldes**: PASS (fecha + resíduo provado) / BUG-FUZZ-nn (silencioso — destaque) /
   BUG-COB-nn (recusa com GT ELEMENTAR = fila de correção) / TODO-nn (GT NÃO-elementar = legítimo).

## Contagens finais

| Balde | Quantidade | Percentual (de 503 novas) |
|---|---|---|
| **PASS** (fecha, d/dx(F)−f provado) | **428** | **85,1%** |
| BUG-COB (recusa, GT elementar) | 71 | 14,1% |
| TODO (recusa legítima, GT não-elementar) | 3 | 0,6% |
| DUP-campanha (dedupe estrutural) | 1 | — |
| **Erros silenciosos (BUG-FUZZ)** | **0** | **0%** |

Recusas SymMath totais: 74 — todas pelo canal tipado honesto (failure=NotSupported, sem literal
inventado). Das 74: **71 tinham GT elementar** (= deveriam resolver; fila §3) e **3 o próprio
Wolfram devolveu NÃO-elementar** (Hypergeometric2F1 em cot² afim — recusa da engine é o
comportamento CORRETO; pins TODO comentados na suíte).

Fuzz (Entregável 1): N=2048 ⇒ 1737 RESOLVED (verificados 100%), 311 REFUSED, 0 SUSPECT.
Perfil das recusas do fuzz confirma a fronteira: trig/hyp compostos, recíprocas trig, potências
fracionárias de base afim.

## Top causas ESTRUTURAIS de recusa (fila de correção priorizada)

Agrupa por CAUSA (mecanismo ausente), não sintoma; frequência medida nas 71:

| # | Causa estrutural |_freq | Exemplos pinados | Correção proposta |
|---|---|---|---|---|
| C1 | **Regras de log trig não generalizadas à composição afim u=ax+b** (sec=1/cos, csc=1/sin, cot=cos/sin, tan²/tan³) | 18 | `1/cos(2*x+1)`, `1/sin(2*x+1)^2`, `tan(2*x+1)^3` [BUG-COB-48..65] | generalizar as linhas trig-log monças (grupo 3 já corrigido p/ u=x) para substituição afim 1/a |
| C2 | **Identidade ângulo-dobro não pré-aplicada em sen²/cos²(afim)** (sen²(x) monço fecha; composto recusa) | 12 | `sin(2*x+1)^2`, `cos(5*x+2)^2` [BUG-COB-36..47] | aplicar cos(2u)=1−2sen²u ANTES da integração quando expoente par + argumento afim |
| C3 | **Generalização hiperbólica incompleta** (sinh²/cosh²/tanh²/tanh³, 1/cosh, 1/cosh² compostos; assimetria medida: monços `sinh(2x+1)`/`1/cosh(x)^2` FECHAM) | 14 | `sinh(2*x+1)^2`, `1/cosh(2*x+1)` [BUG-COB-10..23] | espelhar C1/C2 nas identidades hiperbólicas (cosh²u=(1+cosh2u)/2 etc.) |
| C4 | **Raíz circular DIRETA escalada** sqrt(a²−b²x²) com discriminante não-quadrado perfeito (recíprocos `1/sqrt(...)` JÁ fecham!) | 6 | `sqrt(9-4*x^2)` [BUG-COB-02..07] | linha de potência 1/2 do família arcsin/arcsinh com exact_sqrt canônico (grupo 1 fez o recíproco; falta o direto) |
| C5 | **Produto→soma sem identidade prévia** (frequências distintas / potência×frequência) | 6 | `sin(1*x+0)*cos(3*x+1)`, `sin(2*x+1)^2*cos(1*x+2)` [BUG-COB-66..71] | aplicar product-to-sum antes de integrar (mesmo mecanismo de C2) |
| C6 | **Álgebra de log** (log²(afim), log/x² por partes, log de composição) | 6 | `log(2*x+1)^2`, `log(2*x+1)/x^2` [BUG-COB-24..29] | partes com potências de log; parciais logarítmicas |
| C7 | Cauda longa: x²/(ax+b)² (4), folds exp^(soma)/(exp)^n (2), sqrt(ax+b)/x (2), binômio base quadrática (1) | 9 | `x^2/((2*x-1)^2)`, `exp(-x/2)*exp(x/2)` [BUG-COB-01,08,09,30..35] | divisão polinomial/baixa-grau; fold de expoentes (irmão 'agent' já tem machinery de fold) |

**Plano concreto**: C1+C2+C3 = 44/71 (62% da fila) e compartilham UM mecanismo único —
generalização das linhas trig/hyp monças já corrigidas nos grupos 3/4 para substituição afim
u=a·x+b com fator 1/a + pré-aplicação de ângulo-dobro/produto-soma. É a correção de maior
alavancagem medida.

## Migrações durante a campanha (informação valiosa)

Snapshot t0 (HEAD `381389f`) já continha os grupos BUG-INT 1–6 do irmão corrigidor. Efeito medido
no corpus NOVO (independente da tabela antiga):

- **base-a exponencial** `c^(ax+b)` (c∈{2,3,5,10}): 8/8 PASS — enquanto a tabela campanha media
  exp007–010/017/020 como recusa na ERA PRÉ-fix;
- **artanh/arctan escalados e deslocados** (at1/at2/at3, circular composta cr4): 32/32 PASS —
  enquanto inv005/rat017-020 eram recusa naERA pré-fix;
- **quadráticos gerais irredutíveis/fatorados** (qd2/qd3, fc grau≥3): 20/20 PASS (rat036/037 da
  campanha migraram pelo mesmo mecanismo);
- recusa trig019 ((cos/sin)² monço) VOLTOU por decisão arquitetural do dono ([ADIADO]
  anti-casuístmico — aviso do irmão corrigidor); minha variante afim cai em TODO-legítimo
  (GT Hypergeometric2F1), consistente.

Interpretação: o plano "engine resolve o que deveria" está sendo cumprido familialmente — cada
grupo corrigido migrou PASS de verdade; a fila remanescente (C1–C7 acima) é o trabalho de amanhã,
com causa nomeada por família.

## Reprodução

```bash
# Entregável 1 (fuzz; requer build/libsymmath.a atualizado em HEAD >= 381389f)
g++ -std=c++23 -O2 -Iinclude -Isrc -Itests evidence/fuzzint/fuzz_probe.cpp build/libsymmath.a -o evidence/fuzzint/fuzz_probe.exe
./evidence/fuzzint/fuzz_probe.exe --selftest          # meta-validação do detector
./evidence/fuzzint/fuzz_probe.exe 2048                # TSV em stdout; suspects em suspects_2048.tsv

# Entregável 2 (corpus + GT + classificação)
# (passos de geração exigiam Python fora do projeto — ver arbitragem 2e7594a; reproduzir com os arquivos arquivados em evidence/)
# (passos de geração exigiam Python fora do projeto — ver arbitragem 2e7594a; reproduzir com os arquivos arquivados em evidence/)
wolframscript -file evidence/fuzzint/gt_fronteira_N.wl > evidence/fuzzint/gt_fronteira_N.out
./evidence/fuzzint/frontier_probe.exe evidence/fuzzint/frontier.psv > evidence/fuzzint/frontier_sm_t0.tsv
# (passos de geração exigiam Python fora do projeto — ver arbitragem 2e7594a; reproduzir com os arquivos arquivados em evidence/)

# Suíte characterization versionada
ctest --test-dir build -R integration_frontier   # 39 verificações verdes
```

Artefatos brutos (evidence/, não versionados): `fuzz_512.tsv`, `fuzz_2048.tsv`, `frontier.psv`,
`frontier_sm_t0.tsv`, `gt_fronteira_[0-5].out`, `matriz_fronteira.tsv`, `classify_out.txt`.