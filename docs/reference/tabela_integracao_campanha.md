> **Status (revisão 2026-12-25, HEAD `32b52bad`):** registro da campanha (~304 casos, snapshot da época); a suíte versionada `tests/integration_campaign_test.cpp` é a fonte do estado atual.

# Tabela de integração — campanha de integrais INDEFINIDAS (~304 casos)

> Missão ordenada pelo dono: "mais uns 300 casos que possivelmente a engine deveria resolver".
> Base canônica das famílias: `docs/reference/integral_tables/pagina_*.md` (Gradshteyn & Ryzhik,
> capítulo 2 *Indefinite Integrals of Elementary Functions* — páginas 0112–0295: racionais 2.1xx,
> binomios/radicais 2.2xx, exponenciais/log, hiperbólicas, trigonométricas 2.4xx–2.5xx, inversas).
> Docs secundários consultados: `provas_definitas_56.md`, `docs/api_reference/calculus.md`.
> Materialização versionada: `tests/integration_campaign_test.cpp` + alvo ctest
> `integration_campaign` (append-only); sondas da campanha em `evidence/campaign/` (não versionadas).

## Metodologia

1. **Corpus**: 304 casos em 11 famílias, cada um com entrada na DSL canônica dos testes
   (`tests/expr_parser.hpp`) e sintaxe Wolfram equivalente para o oráculo.
2. **GT**: `Integrate[expr, x]` via WolframScript 1.6.0 (oráculo aquecido com `-version`,
   corrida única rc=0, sem mudança de character no meio — nenhum skipped por travamento).
3. **Validade da engine (nunca comparação textual do GT)**: `d/dx(F) − f ≡ 0` conferido por
   (a) canonicalização interna (`simplify`/`equivalent`) e (b) amostragem numérica independente
   na stdlib do host em pontos mistos (lição OAS-001 §20 do dono aplicada aqui). Os 219+1 casos
   fechados passaram nas duas vias — **nenhuma resposta errada silenciosa encontrada**.
4. **Baldes (decisão do dono)**: PASS pode sair do teste final (fica só nesta matriz);
   BUG-INT-nn é pin de caracterização VERDE asserting a recusa ATUAL; TODO-INT-nn fica
   COMENTADO no teste final com a razão.

## Contagem final

| Balde | Quantidade | Destino no teste final |
|---|---|---|
| PASS | 244 | pin de status Closed/resolvido (matriz abaixo = registro completo; 220 originais + 24 resolvidos nos GRUPOS 1–6 dos BUG-INT) |
| BUG-INT-nn | 42 | pin de caracterização `[BUG-INT-nn]` da recusa atual (66 originais − 24 resolvidos; trig019 voltou a pin por ARQUITETURA-INT [ADIADO]) |
| TODO-INT-nn | 18 | comentário explicativo (fora do escopo legítimo hoje) |
| **Total** | **304** | suíte `integration_campaign` verde (295 checks assertados) |

## Bugs mais graves (destaque pedido)

**Respostas erradas silenciosas: NENHUMA.** Todos os 220 casos fechados verificaram
d/dx(F)=f independentemente. Os 66 bugs são TODOS recusas honestas
(`Unevaluated` + `NotSupported`, canal tipado sem literal exceto os três paramétricos de
quadrático com `QuadraticRuleAbsent`). Por severidade de capacidade, agrupados:

- **Formas circulares com escala** (inv005, inv009, inv010, rad015, rat017/019/020):
  arctan/arcsin com constantes irracionais — enquanto as versões monço-fecham.
- **Base-a exponencial** (exp007–exp010, exp017, exp020, par003): `a^(cx)` clássica de tabela.
- **sec/csc/cot** (trig014, trig015, trig018, trig019): básicas de log — assimetria com
  sec² que fecha.
- **Radicais quadráticos** (rad001–rad027 menos os fechados): formas artanh/log de G&R 2.2xx.
- **Reduções de potências trig/hiperbólicas** (trig025/043/044/045/047, hyp004/014/015).
- **Parciais de grau ≥ 3** (rat036, rat037) — com assimetria medida: 1/(x⁴−1) FECHA.
- **Paramétricas com hipótese declarada** (par001–par010 menos par002): linha de regra ausente
  mesmo com `a>0` declarado (canal tipado `quadratic_rule_absent` onde aplicável).

## Matriz completa (304 linhas)

`estado`: PASS = fecha e verifica; BUG-INT-nn = deveria resolver e recusa (pin vivo no teste
final); TODO-INT-nn = fora do escopo (comentado). GT = saída normalizada do WolframScript
(InputForm); constante +C omitida em ambos os lados (convenção da casa).

| id | integrando (DSL) | estado | GT normalizado (Wolfram) | SymMath saída | observação |
|----|------------------|--------|--------------------------|---------------|------------|
| pol001 | `x` | PASS | `x^2/2` | `add(mul(1/2,pow(x,2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol002 | `x^2` | PASS | `x^3/3` | `add(mul(1/3,pow(x,3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol003 | `x^3` | PASS | `x^4/4` | `add(mul(1/4,pow(x,4)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol004 | `x^4` | PASS | `x^5/5` | `add(mul(1/5,pow(x,5)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol005 | `x^5` | PASS | `x^6/6` | `add(mul(1/6,pow(x,6)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol006 | `x^6` | PASS | `x^7/7` | `add(mul(1/7,pow(x,7)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol007 | `x^7` | PASS | `x^8/8` | `add(mul(1/8,pow(x,8)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol008 | `x^8` | PASS | `x^9/9` | `add(mul(1/9,pow(x,9)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol009 | `x^9` | PASS | `x^10/10` | `add(mul(1/10,pow(x,10)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol010 | `x^10` | PASS | `x^11/11` | `add(mul(1/11,pow(x,11)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol011 | `x^11` | PASS | `x^12/12` | `add(mul(1/12,pow(x,12)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol012 | `x^12` | PASS | `x^13/13` | `add(mul(1/13,pow(x,13)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol013 | `x^-2` | PASS | `-x^(-1)` | `add(mul(-1,pow(x,-1)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol014 | `x^-3` | PASS | `-1/2*1/x^2` | `add(mul(-1/2,pow(x,-2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol015 | `x^-4` | PASS | `-1/3*1/x^3` | `add(mul(-1/3,pow(x,-3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol016 | `x^(-1/2)` | PASS | `2*Sqrt[x]` | `add(mul(2,pow(x,1/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol017 | `x^(1/2)` | PASS | `(2*x^(3/2))/3` | `add(mul(2/3,pow(x,3/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol018 | `x^(3/2)` | PASS | `(2*x^(5/2))/5` | `add(mul(2/5,pow(x,5/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol019 | `x^(5/2)` | PASS | `(2*x^(7/2))/7` | `add(mul(2/7,pow(x,7/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol020 | `x^(-3/2)` | PASS | `-2/Sqrt[x]` | `add(mul(-2,pow(x,-1/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol021 | `(2*x+1)^2` | PASS | `x + 2*x^2 + (4*x^3)/3` | `add(mul(1/6,pow(add(1,mul(2,x)),3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol022 | `(2*x+1)^3` | PASS | `(1 + 2*x)^4/8` | `add(mul(1/8,pow(add(1,mul(2,x)),4)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol023 | `(x-3)^4` | PASS | `(-3 + x)^5/5` | `add(mul(1/5,pow(add(-3,x),5)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol024 | `(3*x+2)^5` | PASS | `(2 + 3*x)^6/18` | `add(mul(1/18,pow(add(2,mul(3,x)),6)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol025 | `(1-x)^3` | PASS | `-1/4*(1 - x)^4` | `add(mul(-1/4,pow(add(1,mul(-1,x)),4)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol026 | `x*(x+1)^2` | PASS | `x^2/2 + (2*x^3)/3 + x^4/4` | `add(add(add(mul(1/4,pow(x,4)),pow(x,3),mul(3/2,pow(x,2)),x,1/4),add(mul(-1/3,pow(x,3)),mul(-1,pow(x,2)),mul(-1,x),-1/3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol027 | `(x^2+1)^2` | PASS | `x + (2*x^3)/3 + x^5/5` | `add(add(x,mul(2/3,pow(x,3)),mul(1/5,pow(x,5))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol028 | `(x+1)*(x-2)*(x+3)` | PASS | `-6*x - (5*x^2)/2 + (2*x^3)/3 + x^4/4` | `add(add(mul(-6,x),mul(-5/2,pow(x,2)),mul(2/3,pow(x,3)),mul(1/4,pow(x,4))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol029 | `pow(x+1,1/2)` | PASS | `(2*(1 + x)^(3/2))/3` | `add(mul(2/3,pow(add(1,x),3/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol030 | `pow(2*x-5,3/2)` | PASS | `(-5 + 2*x)^(5/2)/5` | `add(mul(1/5,pow(add(-5,mul(2,x)),5/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol031 | `pow(x,7/2)` | PASS | `(2*x^(9/2))/9` | `add(mul(2/9,pow(x,9/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol032 | `pow(x,1/3)` | PASS | `(3*x^(4/3))/4` | `add(mul(3/4,pow(x,4/3)),C)` | expoente fracionario 1/3 fecha (gap antigo de provas_definitas_56 SUPERADO) |
| pol033 | `(x^2-x)^2` | PASS | `x^3/3 - x^4/2 + x^5/5` | `add(add(mul(1/3,pow(x,3)),mul(-1/2,pow(x,4)),mul(1/5,pow(x,5))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol034 | `x^2*(x^3+1)` | PASS | `x^3/3 + x^6/6` | `add(mul(1/6,pow(add(1,pow(x,3)),2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol035 | `(2*x)^3` | PASS | `2*x^4` | `add(mul(1/8,pow(mul(2,x),4)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol036 | `(x^2+2*x+1)^2` | PASS | `(1 + x)^5/5` | `add(add(x,mul(2,pow(x,2)),mul(2,pow(x,3)),pow(x,4),mul(1/5,pow(x,5))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol037 | `x*(x^2+1)^2` | PASS | `x^2/2 + x^4/2 + x^6/6` | `add(mul(1/6,pow(add(1,pow(x,2)),3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| pol038 | `(x-1)^2*(x+1)^2` | PASS | `x - (2*x^3)/3 + x^5/5` | `add(add(x,mul(-2/3,pow(x,3)),mul(1/5,pow(x,5))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat001 | `1/x` | PASS | `Log[x]` | `add(log(x),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat002 | `1/x^2` | PASS | `-x^(-1)` | `add(mul(-1,pow(x,-1)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat003 | `1/x^3` | PASS | `-1/2*1/x^2` | `add(mul(-1/2,pow(x,-2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat004 | `1/(2*x+1)` | PASS | `Log[1 + 2*x]/2` | `add(mul(1/2,log(add(1,mul(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat005 | `1/(3*x-2)` | PASS | `Log[-2 + 3*x]/3` | `add(mul(1/3,log(add(-2,mul(3,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat006 | `1/(x+1)^2` | PASS | `-(1 + x)^(-1)` | `add(mul(-1,pow(add(1,x),-1)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat007 | `1/(2*x+1)^2` | PASS | `-1/2*1/(1 + 2*x)` | `add(mul(-1/2,pow(add(1,mul(2,x)),-1)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat008 | `1/(x-3)^3` | PASS | `-1/2*1/(-3 + x)^2` | `add(mul(-1/2,pow(add(-3,x),-2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat009 | `1/(x^2+1)` | PASS | `ArcTan[x]` | `add(arctan(x),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat010 | `1/(x^2+4)` | PASS | `ArcTan[x/2]/2` | `add(mul(1/2,arctan(mul(1/2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat011 | `1/(9+x^2)` | PASS | `ArcTan[x/3]/3` | `add(mul(1/3,arctan(mul(1/3,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat012 | `1/(25+x^2)` | PASS | `ArcTan[x/5]/5` | `add(mul(1/5,arctan(mul(1/5,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat013 | `4/(x^2+25)` | PASS | `(4*ArcTan[x/5])/5` | `add(mul(4/5,arctan(mul(1/5,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat014 | `1/(x^2-1)` | PASS | `Log[1 - x]/2 - Log[1 + x]/2` | `add(add(mul(1/2,log(add(-1,x))),mul(-1/2,log(add(1,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat015 | `1/(4*x^2-9)` | PASS | `Log[3 - 2*x]/12 - Log[3 + 2*x]/12` | `add(add(mul(1/12,log(add(-3/2,x))),mul(-1/12,log(add(3/2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat016 | `1/(x^2-16)` | PASS | `Log[4 - x]/8 - Log[4 + x]/8` | `add(add(mul(1/8,log(add(-4,x))),mul(-1/8,log(add(4,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat017 | `1/(x^2+x+1)` | **PASS** (corrigido: era BUG-INT-01, GRUPO 1) | `(2*ArcTan[(1 + 2*x)/Sqrt[3]])/Sqrt[3]` | `add(mul(2,pow(3,-1/2),arctan(mul(add(1,mul(2,x)),pow(3,-1/2)))),C)` | CORRIGIDO: linha row_atan_general (discriminante B²−4AC<0 → 2/√T·atan((2Ax+B)/√T)); √3 via pow(3,-1/2) exato; resíduo d/dx(F)-f≡0 provado pelo provador de radicais. Antes: `null` (recusa honesta) |
| rat018 | `1/(x^2+2*x+5)` | PASS | `ArcTan[(1 + x)/2]/2` | `add(mul(1/2,arctan(mul(1/2,add(1,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat019 | `1/(2*x^2-x+3)` | **PASS** (corrigido: era BUG-INT-02, GRUPO 1) | `(2*ArcTan[(-1 + 4*x)/Sqrt[23]])/Sqrt[23]` | `add(mul(2,pow(23,-1/2),arctan(mul(add(-1,mul(4,x)),pow(23,-1/2)))),C)` | CORRIGIDO: row_atan_general (T=23); resíduo provado pelo provador de radicais. Antes: `null` |
| rat020 | `1/(3*x^2+6*x+10)` | **PASS** (corrigido: era BUG-INT-03, GRUPO 1) | `ArcTan[Sqrt[3/7]*(1 + x)]/Sqrt[21]` | `add(mul(2,pow(84,-1/2),arctan(mul(add(6,mul(6,x)),pow(84,-1/2)))),C)` | CORRIGIDO: row_atan_general (T=84; forma equivalente exata ao GT: 2/√84·atan((6x+6)/√84) ≡ atan(√(3/7)(1+x))/√21); resíduo provado. Antes: `null` |
| rat021 | `(x+1)/(x^2-1)` | PASS | `Log[-1 + x]` | `add(log(add(-1,x)),C)` | cancelamento (x+1)/(x^2-1)=1/(x-1) — fold correto |
| rat022 | `(2*x+3)/(x^2-4)` | PASS | `(7*Log[2 - x])/4 + Log[2 + x]/4` | `add(add(mul(7/4,log(add(-2,x))),mul(1/4,log(add(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat023 | `x/(x^2+3*x+2)` | PASS | `-Log[1 + x] + 2*Log[2 + x]` | `add(add(mul(-1,log(add(1,x))),mul(2,log(add(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat024 | `1/(x*(x+1))` | PASS | `Log[x] - Log[1 + x]` | `add(add(log(x),mul(-1,log(add(1,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat025 | `1/(x^2*(x+1))` | PASS | `-x^(-1) - Log[x] + Log[1 + x]` | `add(add(mul(-1,pow(x,-1)),mul(-1,log(x)),log(add(1,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat026 | `(x^2+1)/(x+1)` | PASS | `(-3 - 2*x + x^2 + 4*Log[1 + x])/2` | `add(add(mul(1/2,pow(x,2)),mul(-1,x),mul(2,log(add(1,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat027 | `x/(x-1)^2` | PASS | `-(-1 + x)^(-1) + Log[-1 + x]` | `add(add(log(add(-1,x)),mul(-1,pow(add(-1,x),-1))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat028 | `1/((x-1)^2*(x+2))` | PASS | `(-3/(-1 + x) - Log[-1 + x] + Log[2 + x])/9` | `add(add(mul(-1/3,pow(add(-1,x),-1)),mul(-1/9,log(add(-1,x))),mul(1/9,log(add(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat029 | `(x+2)/(x^2+4)` | PASS | `ArcTan[x/2] + Log[4 + x^2]/2` | `add(add(mul(1/2,log(add(4,pow(x,2)))),arctan(mul(1/2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat030 | `(3*x-1)/(x^2-x-2)` | PASS | `(5*Log[2 - x])/3 + (4*Log[1 + x])/3` | `add(add(mul(4/3,log(add(1,x))),mul(5/3,log(add(-2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat031 | `x/(x^2+1)` | PASS | `Log[1 + x^2]/2` | `add(mul(1/2,log(add(1,pow(x,2)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat032 | `x/(x^2+1)^2` | PASS | `-1/2*1/(1 + x^2)` | `add(mul(-1/2,pow(add(1,pow(x,2)),-1)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat033 | `x/(x^2+4)^2` | PASS | `-1/2*1/(4 + x^2)` | `add(mul(-1/2,pow(add(4,pow(x,2)),-1)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat034 | `1/(x*(x^2+1))` | PASS | `Log[x] - Log[1 + x^2]/2` | `add(add(log(x),mul(-1/2,log(add(1,pow(x,2))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat035 | `(x^3+1)/(x+1)` | PASS | `x - x^2/2 + x^3/3` | `add(add(mul(1/3,pow(x,3)),mul(-1/2,pow(x,2)),x),C)` | (x^3+1)/(x+1)=x^2-x+1 — cancelamento exato antes de integrar |
| rat036 | `1/(1+x^4)` | BUG-INT-04 | `(-2*ArcTan[1 - Sqrt[2]*x] + 2*ArcTan[1 + Sqrt[2]*x] - Log[1 - Sqrt[2]*x + x^2] + Log[1 + Sqrt[2]*x + x^2])/(4*Sqrt[2])` | `null` | parciais de grau >= 3 (elementar); nota: 1/(x^4-1) FECHA — assimetria |
| rat037 | `1/(x^3+1)` | **PASS** (corrigido: era BUG-INT-05, GRUPO 5) | `ArcTan[(-1 + 2*x)/Sqrt[3]]/Sqrt[3] + Log[1 + x]/3 - Log[1 - x + x^2]/6` | `add(add(mul(1/3,log(add(1,x))),mul(-1/6,log(add(1,mul(-1,x),pow(x,2)))),mul(pow(3,-1/2),arctan(mul(2,pow(3,-1/2),add(-1/2,x))))),C)` | CORRIGIDO: x³+1=(x+1)(x²−x+1) tem raiz racional (cover-up existente); perna NOVA atan_piece_radical na parcela quadrática irredutível (T=3 não-quadrado-perfeito → T^(−1/2) simbólico; oráculo confirma). Antes: `null` |
| rat038 | `x^2/(x^3+1)` | PASS | `Log[1 + x^3]/3` | `add(mul(1/3,log(add(1,pow(x,3)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat039 | `(2*x)/(x^2+1)^3` | PASS | `-1/2*1/(1 + x^2)^2` | `add(mul(-1/2,pow(add(1,pow(x,2)),-2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat040 | `1/(2*x^2+8)` | PASS | `ArcTan[x/2]/4` | `add(mul(1/4,arctan(mul(1/2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat041 | `(x^2-1)/(x-1)` | PASS | `x + x^2/2` | `add(add(mul(1/2,pow(x,2)),x),C)` | (x^2-1)/(x-1)=x+1 — cancelamento exato antes de integrar |
| rat042 | `(x+3)/(x^2+9)` | PASS | `ArcTan[x/3] + Log[9 + x^2]/2` | `add(add(mul(1/2,log(add(9,pow(x,2)))),arctan(mul(1/3,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat043 | `(x-1)/(x^2+2*x+2)` | PASS | `-2*ArcTan[1 + x] + Log[2 + 2*x + x^2]/2` | `add(add(mul(1/2,log(add(2,mul(2,x),pow(x,2)))),mul(-2,arctan(add(1,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat044 | `1/(x^4-1)` | PASS | `-1/2*ArcTan[x] + Log[1 - x]/4 - Log[1 + x]/4` | `add(add(mul(1/4,log(add(-1,x))),mul(-1/4,log(add(1,x))),mul(-1/2,arctan(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rat045 | `2*x/(x^2-9)` | PASS | `Log[-9 + x^2]` | `add(log(add(-9,pow(x,2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp001 | `exp(x)` | PASS | `E^x` | `add(exp(x),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp002 | `exp(-x)` | PASS | `-E^(-x)` | `add(mul(-1,exp(mul(-1,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp003 | `exp(2*x)` | PASS | `E^(2*x)/2` | `add(mul(1/2,exp(mul(2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp004 | `exp(-3*x)` | PASS | `-1/3*1/E^(3*x)` | `add(mul(-1/3,exp(mul(-3,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp005 | `exp(2*x+1)` | PASS | `E^(1 + 2*x)/2` | `add(mul(1/2,exp(add(1,mul(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp006 | `exp(x/2)` | PASS | `2*E^(x/2)` | `add(mul(2,exp(mul(1/2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp007 | `pow(2,x)` | **PASS** (corrigido: era BUG-INT-06, GRUPO 2) | `2^x/Log[2]` | `add(mul(pow(2,x),pow(log(2),-1)),C)` | CORRIGIDO: row_pow_base_a (G&R 2.31x a^(mx+b) → a^(mx+b)/(m·ln a)); resíduo provado pelo oráculo. Antes: `null` |
| exp008 | `pow(3,x)` | **PASS** (corrigido: era BUG-INT-07, GRUPO 2) | `3^x/Log[3]` | `add(mul(pow(3,x),pow(log(3),-1)),C)` | CORRIGIDO: row_pow_base_a; resíduo provado. Antes: `null` |
| exp009 | `pow(2,3*x)` | **PASS** (corrigido: era BUG-INT-08, GRUPO 2) | `8^x/Log[8]` | `add(mul(pow(2,mul(3,x)),pow(mul(3,log(2)),-1)),C)` | CORRIGIDO: row_pow_base_a (m=3; forma equivalente exata ao GT: 2^(3x)/(3ln2) ≡ 8^x/ln8); resíduo provado. Antes: `null` |
| exp010 | `pow(5,x/2)` | **PASS** (corrigido: era BUG-INT-09, GRUPO 2) | `(2*5^(x/2))/Log[5]` | `add(mul(pow(5,mul(1/2,x)),pow(mul(1/2,log(5)),-1)),C)` | CORRIGIDO: row_pow_base_a (m=1/2); resíduo provado. Antes: `null` |
| exp011 | `exp(x)*exp(2*x)` | PASS | `E^(3*x)/3` | `add(mul(1/3,exp(mul(3,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp012 | `2*exp(3*x)` | PASS | `(2*E^(3*x))/3` | `add(mul(2/3,exp(mul(3,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp013 | `exp(x)+exp(2*x)` | PASS | `E^x + E^(2*x)/2` | `add(add(exp(x),mul(1/2,exp(mul(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp014 | `exp(x)-exp(-x)` | PASS | `E^(-x) + E^x` | `add(add(exp(x),exp(mul(-1,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp015 | `pow(exp(x),2)` | BUG-INT-10 | `E^(2*x)/2` | `null` | (e^x)^n sem fold para exp(n x) |
| exp016 | `exp(-2*x)` | PASS | `-1/2*1/E^(2*x)` | `add(mul(-1/2,exp(mul(-2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp017 | `pow(10,x)` | **PASS** (corrigido: era BUG-INT-11, GRUPO 2) | `10^x/Log[10]` | `add(mul(pow(10,x),pow(log(10),-1)),C)` | CORRIGIDO: row_pow_base_a; resíduo provado. Antes: `null` |
| exp018 | `(exp(x)+1)^2` | BUG-INT-12 | `2*E^x + E^(2*x)/2 + x` | `null` | expansao trivial de (e^x+1)^2 — polinomio em e^x |
| exp019 | `pow(exp(x),3)` | BUG-INT-13 | `E^(3*x)/3` | `null` | (e^x)^n sem fold para exp(n x) |
| exp020 | `pow(2,-x)` | **PASS** (corrigido: era BUG-INT-14, GRUPO 2) | `-(1/(2^x*Log[2]))` | `add(mul(pow(2,mul(-1,x)),pow(mul(-1,log(2)),-1)),C)` | CORRIGIDO: row_pow_base_a (m=−1; forma equivalente exata ao GT); resíduo provado. Antes: `null` |
| exp021 | `exp(5*x)-exp(3*x)` | PASS | `-1/3*E^(3*x) + E^(5*x)/5` | `add(add(mul(1/5,exp(mul(5,x))),mul(-1/3,exp(mul(3,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| exp022 | `e^(x)` | BUG-INT-15 | `E^x` | `null` | euler()^x nao canoniza para exp(x) |
| trig001 | `sin(x)` | PASS | `-Cos[x]` | `add(mul(-1,cos(x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig002 | `cos(x)` | PASS | `Sin[x]` | `add(sin(x),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig003 | `sin(2*x)` | PASS | `-1/2*Cos[2*x]` | `add(mul(-1/2,cos(mul(2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig004 | `sin(3*x)` | PASS | `-1/3*Cos[3*x]` | `add(mul(-1/3,cos(mul(3,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig005 | `sin(4*x)` | PASS | `-1/4*Cos[4*x]` | `add(mul(-1/4,cos(mul(4,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig006 | `sin(5*x)` | PASS | `-1/5*Cos[5*x]` | `add(mul(-1/5,cos(mul(5,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig007 | `sin(6*x)` | PASS | `-1/6*Cos[6*x]` | `add(mul(-1/6,cos(mul(6,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig008 | `cos(2*x)` | PASS | `Sin[2*x]/2` | `add(mul(1/2,sin(mul(2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig009 | `cos(3*x)` | PASS | `Sin[3*x]/3` | `add(mul(1/3,sin(mul(3,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig010 | `cos(4*x)` | PASS | `Sin[4*x]/4` | `add(mul(1/4,sin(mul(4,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig011 | `cos(5*x)` | PASS | `Sin[5*x]/5` | `add(mul(1/5,sin(mul(5,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig012 | `cos(6*x)` | PASS | `Sin[6*x]/6` | `add(mul(1/6,sin(mul(6,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig013 | `tan(x)` | PASS | `-Log[Cos[x]]` | `add(mul(-1,log(cos(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig014 | `1/cos(x)` | BUG-INT-16 | `-Log[Cos[x/2] - Sin[x/2]] + Log[Cos[x/2] + Sin[x/2]]` | `null` | sec/csc basicas (formulas de log classicas G&R 2.4xx) |
| trig015 | `1/sin(x)` | BUG-INT-17 | `-Log[Cos[x/2]] + Log[Sin[x/2]]` | `null` | sec/csc basicas (formulas de log classicas G&R 2.4xx) |
| trig016 | `cos(x)/sin(x)` | PASS | `Log[Sin[x]]` | `add(log(sin(x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig017 | `1/cos(x)^2` | PASS | `Tan[x]` | `add(tan(x),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig018 | `1/sin(x)^2` | **PASS** (corrigido: era BUG-INT-18, GRUPO 3) | `-Cot[x]` | `add(mul(-1,cos(x),pow(sin(x),-1)),C)` | CORRIGIDO: row_csc_squared — cot em forma estrutural cos/sin (sem enum Cot); resíduo provado pelo oráculo. Antes: `null` |
| trig019 | `(cos(x)/sin(x))^2` | **BUG-INT-19** ([ADIADO] pela ARQUITETURA-INT §3 do dono) | `-x - Cot[x]` | `null` | A row específica temporária foi APOSENTADA (anti-casuísmo); caminho geral exige identidades PROPOSITIVAS (cot²=csc²−1 no proponente + linearidade) — plano em evidence/bugint_progress.md. Pin caracteriza a recusa honesta atual |
| trig020 | `sin(x)^2` | PASS | `x/2 - Sin[2*x]/4` | `add(add(mul(-1/2,sin(x),cos(x)),mul(1/2,x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig021 | `cos(x)^2` | PASS | `x/2 + Sin[2*x]/4` | `add(add(mul(1/2,sin(x),cos(x)),mul(1/2,x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig022 | `sin(x)^3` | PASS | `(-3*Cos[x])/4 + Cos[3*x]/12` | `add(add(mul(-1/3,pow(sin(x),2),cos(x)),mul(-2/3,cos(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig023 | `cos(x)^3` | PASS | `(3*Sin[x])/4 + Sin[3*x]/12` | `add(add(mul(1/3,sin(x),pow(cos(x),2)),mul(2/3,sin(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig024 | `sin(x)^4` | PASS | `(3*x)/8 - Sin[2*x]/4 + Sin[4*x]/32` | `add(add(mul(-1/4,pow(sin(x),3),cos(x)),add(mul(-3/8,sin(x),cos(x)),mul(3/8,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig025 | `cos(x)^4` | **PASS** (corrigido: era BUG-INT-20, GRUPO 4) | `(3*x)/8 + Sin[2*x]/4 + Sin[4*x]/32` | `add(add(mul(1/4,sin(x),pow(cos(x),3)),add(mul(3/8,sin(x),cos(x)),mul(3/8,x))),C)` | CORRIGIDO: recorrência U5 já propunha; a prova emperrava na piragráfica (só cos²→1−sin²) — tentativa espelho sen²→1−cos² em power_basis_equal (aditiva); forma equivalente exata ao GT. Antes: `null` |
| trig026 | `sin(x)*cos(x)` | PASS | `-1/2*Cos[x]^2` | `add(mul(1/2,pow(sin(x),2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig027 | `sin(x)^2*cos(x)` | PASS | `Sin[x]^3/3` | `add(mul(1/3,pow(sin(x),3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig028 | `cos(x)^2*sin(x)` | PASS | `-1/3*Cos[x]^3` | `add(mul(-1/3,pow(cos(x),3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig029 | `sin(x)^3*cos(x)` | PASS | `Sin[x]^4/4` | `add(mul(1/4,pow(sin(x),4)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig030 | `sin(x)*cos(x)^3` | PASS | `-1/4*Cos[x]^4` | `add(mul(-1/4,pow(cos(x),4)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig031 | `sin(x)^2*cos(x)^2` | PASS | `x/8 - Sin[4*x]/32` | `add(add(add(mul(-1/2,sin(x),cos(x)),mul(1/2,x)),mul(-1,add(mul(-1/4,pow(sin(x),3),cos(x)),mul(-3/8,sin(x),cos(x)),mul(3/8,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig032 | `(sin(x)/cos(x))/cos(x)` | PASS | `Sec[x]` | `add(pow(cos(x),-1),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig033 | `(sin(x)/cos(x))^2/cos(x)` | BUG-INT-21 | `-1/2*ArcTanh[Sin[x]] + (Sec[x]*Tan[x])/2` | `null` | tan^2*sec — reducao classico |
| trig034 | `1/(sin(x)*cos(x))` | BUG-INT-22 | `-Log[Cos[x]] + Log[Sin[x]]` | `null` | 1/(sen.cos) = log(tan x) — classico |
| trig035 | `sin(x)/(1+cos(x))` | PASS | `-2*Log[Cos[x/2]]` | `add(mul(-1,log(add(1,cos(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig036 | `sin(x)*sin(2*x)` | BUG-INT-23 | `Sin[x]/2 - Sin[3*x]/6` | `null` | produto de angles multiplos — produto-soma elementar |
| trig037 | `cos(x)*cos(3*x)` | PASS | `Sin[2*x]/4 + Sin[4*x]/8` | `add(add(mul(1/4,sin(mul(2,x))),mul(1/8,sin(mul(4,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig038 | `sin(2*x)*cos(2*x)` | PASS | `-1/8*Cos[4*x]` | `add(mul(1/4,pow(sin(mul(2,x)),2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig039 | `sin(x)*cos(2*x)` | BUG-INT-24 | `Cos[x]/2 - Cos[3*x]/6` | `null` | produto de angles multiplos — produto-soma elementar |
| trig040 | `sin(x)*sin(x+1)` | PASS | `(x*Cos[1])/2 - Sin[1 + 2*x]/4` | `add(add(mul(-1/4,sin(add(1,mul(2,x)))),mul(1/2,cos(1),x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig041 | `cos(2*x+1)` | PASS | `Sin[1 + 2*x]/2` | `add(mul(1/2,sin(add(1,mul(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig042 | `sin(3*x)*cos(3*x)` | PASS | `-1/12*Cos[6*x]` | `add(mul(1/6,pow(sin(mul(3,x)),2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig043 | `tan(x)^3` | BUG-INT-25 | `Log[Cos[x]] + Sec[x]^2/2` | `null` | tan^3 — reducao via sec^2-1 |
| trig044 | `(1/cos(x))^3` | BUG-INT-26 | `(-Log[Cos[x/2] - Sin[x/2]] + Log[Cos[x/2] + Sin[x/2]] + Sec[x]*Tan[x])/2` | `null` | sec^3/csc^3 — reducoes classicas (alta dificuldade) |
| trig045 | `(1/sin(x))^3` | BUG-INT-27 | `-1/8*Csc[x/2]^2 - Log[Cos[x/2]]/2 + Log[Sin[x/2]]/2 + Sec[x/2]^2/8` | `null` | sec^3/csc^3 — reducoes classicas (alta dificuldade) |
| trig046 | `sin(x)^5` | PASS | `(-5*Cos[x])/8 + (5*Cos[3*x])/48 - Cos[5*x]/80` | `add(add(mul(-1/5,pow(sin(x),4),cos(x)),add(mul(-4/15,pow(sin(x),2),cos(x)),mul(-8/15,cos(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig047 | `cos(x)^5` | **PASS** (corrigido: era BUG-INT-28, GRUPO 4) | `(5*Sin[x])/8 + (5*Sin[3*x])/48 + Sin[5*x]/80` | `add(add(mul(1/5,sin(x),pow(cos(x),4)),add(mul(4/15,sin(x),pow(cos(x),2)),mul(8/15,sin(x)))),C)` | CORRIGIDO: U5 + piragráfica espelho (simetria com sin^5); forma equivalente exata ao GT. Antes: `null` |
| trig048 | `sin(x)^6` | PASS | `(5*x)/16 - (15*Sin[2*x])/64 + (3*Sin[4*x])/64 - Sin[6*x]/192` | `add(add(mul(-1/6,pow(sin(x),5),cos(x)),add(mul(-5/24,pow(sin(x),3),cos(x)),mul(-5/16,sin(x),cos(x)),mul(5/16,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig049 | `sin(x)^2*sin(3*x)` | BUG-INT-29 | `Cos[x]/4 - Cos[3*x]/6 + Cos[5*x]/20` | `null` | produto de angles multiplos — produto-soma elementar |
| trig050 | `cos(x)^2*cos(2*x)` | BUG-INT-30 | `x/4 + Sin[2*x]/4 + Sin[4*x]/16` | `null` | produto de angles multiplos — produto-soma elementar |
| trig051 | `sin(x)/(1-cos(x))` | PASS | `2*Log[Cos[x/2]] + 2*Log[Tan[x/2]]` | `add(log(add(1,mul(-1,cos(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| trig052 | `1/(sin(x)^2+1)` | BUG-INT-31 | `ArcTan[Sqrt[2]*Tan[x]]/Sqrt[2]` | `null` | 1/(1+sen^2) — substituicao t=tan xclassica |
| inv001 | `arcsin(x)` | PASS | `Sqrt[1 - x^2] + x*ArcSin[x]` | `add(add(mul(arcsin(x),x),pow(add(1,mul(-1,pow(x,2))),1/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv002 | `arctan(x)` | PASS | `x*ArcTan[x] - Log[1 + x^2]/2` | `add(add(mul(arctan(x),x),mul(-1/2,log(add(1,pow(x,2))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv003 | `arccos(x)` | PASS | `-Sqrt[1 - x^2] + x*ArcCos[x]` | `add(add(mul(arccos(x),x),mul(-1,pow(add(1,mul(-1,pow(x,2))),1/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv004 | `1/sqrt(1-x^2)` | PASS | `ArcSin[x]` | `add(arcsin(x),C)` | circulo unidade canonico — referencia da familia arccos/arcsen |
| inv005 | `1/sqrt(9-x^2)` | **PASS** (corrigido: era BUG-INT-32, GRUPO 1) | `ArcSin[x/3]` | `add(arcsin(mul(1/3,x)),C)` | CORRIGIDO: linha asin-form já propunha arcsin(x/3); a prova emperrava em bases proporcionais √(1−x²/9) vs √(9−x²) — absorção de base escalada (fator 1/9 quadrado-perfeito) adicionada na perna de radicais do provador; resíduo provado. Antes: `null` |
| inv006 | `2/sqrt(1-x^2)` | PASS | `2*ArcSin[x]` | `add(mul(2,arcsin(x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv007 | `x/sqrt(1-x^2)` | PASS | `-Sqrt[1 - x^2]` | `add(mul(-1,pow(add(1,mul(-1,pow(x,2))),1/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv008 | `x/sqrt(9-x^2)` | PASS | `-Sqrt[9 - x^2]` | `add(mul(-1,pow(add(9,mul(-1,pow(x,2))),1/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv009 | `sqrt(1-x^2)` | BUG-INT-33 | `(x*Sqrt[1 - x^2] + ArcSin[x])/2` | `null` | sqrt(a^2-x^2) direta — forma de circulo |
| inv010 | `sqrt(4-x^2)` | BUG-INT-34 | `(x*Sqrt[4 - x^2])/2 + 2*ArcSin[x/2]` | `null` | sqrt(a^2-x^2) direta — forma de circulo |
| inv011 | `x*sqrt(1-x^2)` | PASS | `-1/3*(1 - x^2)^(3/2)` | `add(mul(-1/3,pow(add(1,mul(-1,pow(x,2))),3/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv012 | `x^2/sqrt(1-x^2)` | BUG-INT-35 | `-1/2*(x*Sqrt[1 - x^2]) + ArcSin[x]/2` | `null` | x^2/sqrt(1-x^2) — reducao clasica |
| inv013 | `1/sqrt(x^2+1)` | PASS | `ArcSinh[x]` | `add(log(add(x,pow(add(1,pow(x,2)),1/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv014 | `x/sqrt(x^2+1)` | PASS | `Sqrt[1 + x^2]` | `add(pow(add(1,pow(x,2)),1/2),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv015 | `x*sqrt(x^2+1)` | PASS | `(1 + x^2)^(3/2)/3` | `add(mul(1/3,pow(add(1,pow(x,2)),3/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv016 | `x^2*sqrt(x^2+1)` | BUG-INT-36 | `(Sqrt[1 + x^2]*(x + 2*x^3) - ArcSinh[x])/8` | `null` | x^2*sqrt(x^2+1) — reducao classica |
| inv017 | `1/sqrt(x^2-1)` | PASS | `-1/2*Log[1 - x/Sqrt[-1 + x^2]] + Log[1 + x/Sqrt[-1 + x^2]]/2` | `add(log(add(x,pow(add(-1,pow(x,2)),1/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv018 | `x/sqrt(x^2-1)` | PASS | `Sqrt[-1 + x^2]` | `add(pow(add(-1,pow(x,2)),1/2),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv019 | `x*sqrt(x^2-1)` | PASS | `(-1 + x^2)^(3/2)/3` | `add(mul(1/3,pow(add(-1,pow(x,2)),3/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv020 | `x*arcsin(x)` | BUG-INT-37 | `(x*Sqrt[1 - x^2] + (-1 + 2*x^2)*ArcSin[x])/4` | `null` | x*arcsen(x) — partes classico |
| inv021 | `x*arctan(x)` | PASS | `-1/2*x + ArcTan[x]/2 + (x^2*ArcTan[x])/2` | `add(add(mul(1/2,arctan(x),pow(x,2)),add(mul(-1/2,x),mul(1/2,arctan(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv022 | `x^2*arctan(x)` | PASS | `(-x^2 + 2*x^3*ArcTan[x] + Log[1 + x^2])/6` | `add(add(mul(1/3,arctan(x),pow(x,3)),add(mul(-1/6,pow(x,2)),mul(1/6,log(add(1,pow(x,2)))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv023 | `arcsin(x)^2` | PASS | `-2*x + 2*Sqrt[1 - x^2]*ArcSin[x] + x*ArcSin[x]^2` | `add(add(mul(pow(arcsin(x),2),x),mul(-1,add(mul(-2,arcsin(x),pow(add(1,mul(-1,pow(x,2))),1/2)),mul(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv024 | `arctan(x)^2` | TODO-INT-01 | `(-I)*ArcTan[x]^2 + x*ArcTan[x]^2 + 2*ArcTan[x]*Log[1 + E^((2*I)*ArcTan[x])] - I*PolyLog[2, -E^((2*I)*ArcTan[x])]` | `null` | GT contem PolyLog[2,...]: nao elementar propria (dilogaritmo) — fora do catalogo |
| inv025 | `arctan(2*x)` | PASS | `x*ArcTan[2*x] - Log[1 + 4*x^2]/4` | `add(add(mul(arctan(mul(2,x)),x),mul(-1/4,log(add(1,mul(4,pow(x,2)))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv026 | `1/(x^2-6*x+13)` | PASS | `ArcTan[(-3 + x)/2]/2` | `add(mul(1/2,arctan(mul(1/2,add(-3,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| inv027 | `arccos(3*x)` | PASS | `-1/3*Sqrt[1 - 9*x^2] + x*ArcCos[3*x]` | `add(add(mul(arccos(mul(3,x)),x),mul(-1/3,pow(add(1,mul(-9,pow(x,2))),1/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log001 | `log(x)` | PASS | `-x + x*Log[x]` | `add(add(mul(log(x),x),mul(-1,x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log002 | `log(2*x)` | PASS | `-x + x*Log[2*x]` | `add(add(mul(log(mul(2,x)),x),mul(-1,x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log003 | `log(x+1)` | PASS | `-x + Log[1 + x] + x*Log[1 + x]` | `add(add(mul(log(add(1,x)),x),add(mul(-1,x),log(add(1,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log004 | `log(3*x+2)` | PASS | `-x + (2/3 + x)*Log[2 + 3*x]` | `add(add(mul(log(add(2,mul(3,x))),x),add(mul(-1,x),mul(2/3,log(add(2,mul(3,x)))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log005 | `log(x)/x` | PASS | `Log[x]^2/2` | `add(mul(1/2,pow(log(x),2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log006 | `log(x)^2/x` | PASS | `Log[x]^3/3` | `add(mul(1/3,pow(log(x),3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log007 | `log(x)^3/x` | PASS | `Log[x]^4/4` | `add(mul(1/4,pow(log(x),4)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log008 | `log(x)^2` | PASS | `2*x - 2*x*Log[x] + x*Log[x]^2` | `add(add(mul(pow(log(x),2),x),add(mul(-2,log(x),x),mul(2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log009 | `x*log(x)` | PASS | `-1/4*x^2 + (x^2*Log[x])/2` | `add(add(mul(1/2,log(x),pow(x,2)),mul(-1/4,pow(x,2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log010 | `x^2*log(x)` | PASS | `-1/9*x^3 + (x^3*Log[x])/3` | `add(add(mul(1/3,log(x),pow(x,3)),mul(-1/9,pow(x,3))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log011 | `1/(x*log(x))` | PASS | `Log[Log[x]]` | `add(log(log(x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log012 | `log(x^2)` | PASS | `-2*x + x*Log[x^2]` | `add(add(mul(log(pow(x,2)),x),mul(-2,x)),C)` | log(x^2) integrado como estrutura log(pow(x,2)) sem reduzir 2*log(x) |
| log013 | `x*log(x^2)` | BUG-INT-38 | `-1/2*x^2 + (x^2*Log[x^2])/2` | `null` | x*log(x^2) — linearidade/fold de coeficiente |
| log014 | `log(1+x)` | PASS | `-x + Log[1 + x] + x*Log[1 + x]` | `add(add(mul(log(add(1,x)),x),add(mul(-1,x),log(add(1,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| log015 | `log(x)/x^2` | BUG-INT-39 | `-x^(-1) - Log[x]/x` | `null` | log(x)/x^n — partes classico |
| log016 | `log(x)/x^3` | BUG-INT-40 | `-1/4*1/x^2 - Log[x]/(2*x^2)` | `null` | log(x)/x^n — partes classico |
| log017 | `1/log(x)` | TODO-INT-02 | `LogIntegral[x]` | `null` | GT = LogIntegral[x]: integral logaritmica, funcao especial propria |
| log018 | `log(sin(x))` | TODO-INT-03 | `-(x*Log[1 - E^((2*I)*x)]) + x*Log[Sin[x]] + (I/2)*(x^2 + PolyLog[2, E^((2*I)*x)])` | `null` | GT contem PolyLog/Clausius: nao elementar propria |
| mix001 | `x*exp(x)` | PASS | `E^x*(-1 + x)` | `add(add(mul(exp(x),x),mul(-1,exp(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix002 | `x*exp(-x)` | PASS | `(-1 - x)/E^x` | `add(add(mul(-1,exp(mul(-1,x)),x),mul(-1,exp(mul(-1,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix003 | `x^2*exp(x)` | PASS | `E^x*(2 - 2*x + x^2)` | `add(add(mul(exp(x),pow(x,2)),add(mul(-2,exp(x),x),mul(2,exp(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix004 | `x*exp(2*x)` | PASS | `E^(2*x)*(-1/4 + x/2)` | `add(add(mul(1/2,exp(mul(2,x)),x),mul(-1/4,exp(mul(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix005 | `x*exp(-3*x)` | PASS | `(-1/9 - x/3)/E^(3*x)` | `add(add(mul(-1/3,exp(mul(-3,x)),x),mul(-1/9,exp(mul(-3,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix006 | `x*sin(x)` | PASS | `-(x*Cos[x]) + Sin[x]` | `add(add(mul(-1,cos(x),x),sin(x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix007 | `x*cos(x)` | PASS | `Cos[x] + x*Sin[x]` | `add(add(mul(sin(x),x),cos(x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix008 | `x^2*sin(x)` | PASS | `-((-2 + x^2)*Cos[x]) + 2*x*Sin[x]` | `add(add(mul(-1,cos(x),pow(x,2)),add(mul(2,sin(x),x),mul(2,cos(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix009 | `x^2*cos(x)` | PASS | `2*x*Cos[x] + (-2 + x^2)*Sin[x]` | `add(add(mul(sin(x),pow(x,2)),add(mul(2,cos(x),x),mul(-2,sin(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix010 | `exp(x)*sin(x)` | PASS | `(E^x*(-Cos[x] + Sin[x]))/2` | `add(add(mul(sin(x),exp(x)),add(mul(-1/2,exp(x),cos(x)),mul(-1/2,sin(x),exp(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix011 | `exp(x)*cos(x)` | PASS | `(E^x*(Cos[x] + Sin[x]))/2` | `add(add(mul(exp(x),cos(x)),add(mul(-1/2,exp(x),cos(x)),mul(1/2,sin(x),exp(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix012 | `exp(2*x)*sin(3*x)` | PASS | `(E^(2*x)*(-3*Cos[3*x] + 2*Sin[3*x]))/13` | `add(add(mul(1/2,sin(mul(3,x)),exp(mul(2,x))),add(mul(-3/13,exp(mul(2,x)),cos(mul(3,x))),mul(-9/26,sin(mul(3,x)),exp(mul(2,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix013 | `exp(-x)*sin(x)` | PASS | `-1/2*(Cos[x] + Sin[x])/E^x` | `add(add(mul(-1,sin(x),exp(mul(-1,x))),add(mul(-1/2,exp(mul(-1,x)),cos(x)),mul(1/2,sin(x),exp(mul(-1,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix014 | `exp(-x)*cos(x)` | PASS | `(-Cos[x] + Sin[x])/(2*E^x)` | `add(add(mul(-1,exp(mul(-1,x)),cos(x)),add(mul(1/2,exp(mul(-1,x)),cos(x)),mul(1/2,sin(x),exp(mul(-1,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix015 | `x^2*exp(-x)` | PASS | `(-2 - 2*x - x^2)/E^x` | `add(add(mul(-1,exp(mul(-1,x)),pow(x,2)),add(mul(-2,exp(mul(-1,x)),x),mul(-2,exp(mul(-1,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix016 | `x*sin(2*x)` | PASS | `-1/2*(x*Cos[2*x]) + Sin[2*x]/4` | `add(add(mul(-1/2,cos(mul(2,x)),x),mul(1/4,sin(mul(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix017 | `x*cos(3*x)` | PASS | `Cos[3*x]/9 + (x*Sin[3*x])/3` | `add(add(mul(1/3,sin(mul(3,x)),x),mul(1/9,cos(mul(3,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix018 | `x^3*exp(x)` | PASS | `E^x*(-6 + 6*x - 3*x^2 + x^3)` | `add(add(mul(exp(x),pow(x,3)),add(mul(-3,exp(x),pow(x,2)),mul(6,exp(x),x),mul(-6,exp(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix019 | `x*sin(x)*cos(x)` | PASS | `-1/4*(x*Cos[2*x]) + Sin[2*x]/8` | `add(add(mul(1/2,pow(sin(x),2),x),add(mul(1/4,sin(x),cos(x)),mul(-1/4,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix020 | `exp(x)*(sin(x)+cos(x))` | PASS | `E^x*Sin[x]` | `add(add(add(mul(exp(x),cos(x)),mul(sin(x),exp(x))),mul(-1,exp(x),cos(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix021 | `(x+1)*exp(x)` | PASS | `E^x*x` | `add(add(add(mul(exp(x),x),exp(x)),mul(-1,exp(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix022 | `x^2*exp(2*x)` | PASS | `(E^(2*x)*(1 - 2*x + 2*x^2))/4` | `add(add(mul(1/2,exp(mul(2,x)),pow(x,2)),add(mul(-1/2,exp(mul(2,x)),x),mul(1/4,exp(mul(2,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix023 | `sin(2*x)*exp(x)` | PASS | `(E^x*(-2*Cos[2*x] + Sin[2*x]))/5` | `add(add(mul(sin(mul(2,x)),exp(x)),add(mul(-2/5,exp(x),cos(mul(2,x))),mul(-4/5,sin(mul(2,x)),exp(x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix024 | `cos(x)*exp(-2*x)` | PASS | `(-2*Cos[x] + Sin[x])/(5*E^(2*x))` | `add(add(mul(-1/2,exp(mul(-2,x)),cos(x)),add(mul(1/10,exp(mul(-2,x)),cos(x)),mul(1/5,sin(x),exp(mul(-2,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix025 | `x*cos(2*x)` | PASS | `Cos[2*x]/4 + (x*Sin[2*x])/2` | `add(add(mul(1/2,sin(mul(2,x)),x),mul(1/4,cos(mul(2,x)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix026 | `x^2*exp(-2*x)` | PASS | `-1/4*(1 + 2*x + 2*x^2)/E^(2*x)` | `add(add(mul(-1/2,exp(mul(-2,x)),pow(x,2)),add(mul(-1/2,exp(mul(-2,x)),x),mul(-1/4,exp(mul(-2,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| mix027 | `sin(x)*exp(3*x)` | PASS | `-1/10*(E^(3*x)*(Cos[x] - 3*Sin[x]))` | `add(add(mul(1/3,sin(x),exp(mul(3,x))),add(mul(-1/10,exp(mul(3,x)),cos(x)),mul(-1/30,sin(x),exp(mul(3,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad001 | `sqrt(x+1)/x` | BUG-INT-41 | `2*Sqrt[1 + x] - 2*ArcTanh[Sqrt[1 + x]]` | `null` | forma artanh de G&R 2.26x (sqrt(ax+b) sobre x) |
| rad002 | `x^2/sqrt(x+1)` | PASS | `(2*Sqrt[1 + x]*(8 - 4*x + 3*x^2))/15` | `add(add(mul(2,pow(x,2),pow(add(1,x),1/2)),mul(-1,add(mul(8/5,pow(add(1,x),5/2)),mul(-8/3,pow(add(1,x),3/2))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad003 | `1/(x*sqrt(x+1))` | **PASS** (corrigido: era BUG-INT-42, GRUPO 6) | `-2*ArcTanh[Sqrt[1 + x]]` | `add(log(mul(add(-1,pow(add(1,x),1/2)),pow(add(1,pow(add(1,x),1/2)),-1))),C)` | CORRIGIDO: fatia log mônica de G| rad003 | `1/(x*sqrt(x+1))` | BUG-INT-42 | `-2*ArcTanh[Sqrt[1 + x]]` | `null` | forma artanh de G&R 2.26x (sqrt(ax+b) sobre x) |R 2.263 (r=(√c exato); raiz irracional segue ausência honesta); resíduo provado. Antes: `null` |
| rad004 | `x/sqrt(2*x+1)` | PASS | `((-1 + x)*Sqrt[1 + 2*x])/3` | `add(add(mul(1/6,pow(add(1,mul(2,x)),3/2)),mul(-1/2,pow(add(1,mul(2,x)),1/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad005 | `x^2/sqrt(2*x+1)` | PASS | `(Sqrt[1 + 2*x]*(2 - 2*x + 3*x^2))/15` | `add(add(mul(pow(x,2),pow(add(1,mul(2,x)),1/2)),mul(-1,add(mul(1/5,pow(add(1,mul(2,x)),5/2)),mul(-1/3,pow(add(1,mul(2,x)),3/2))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad006 | `sqrt(x)/sqrt(x+1)` | BUG-INT-43 | `(Sqrt[x/(1 + x)]*(Sqrt[x]*(1 + x) - Sqrt[1 + x]*ArcSinh[Sqrt[x]]))/Sqrt[x]` | `null` | produto de radicais lineares — G&R 2.2xx |
| rad007 | `sqrt(1+x^2)` | BUG-INT-44 | `(x*Sqrt[1 + x^2] + ArcSinh[x])/2` | `null` | sqrt(a+x^2) direta — G&R 2.26x |
| rad008 | `sqrt(x^2-1)` | BUG-INT-45 | `(x*Sqrt[-1 + x^2])/2 - Log[x + Sqrt[-1 + x^2]]/2` | `null` | sqrt(x^2-a^2) com forma log — G&R 2.26x |
| rad009 | `sqrt(4+x^2)` | BUG-INT-46 | `(x*Sqrt[4 + x^2])/2 + 2*ArcSinh[x/2]` | `null` | sqrt(a+x^2) direta — G&R 2.26x |
| rad010 | `1/sqrt(x^2+4)` | PASS | `ArcSinh[x/2]` | `add(log(add(x,pow(add(4,pow(x,2)),1/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad011 | `x*sqrt(4+x^2)` | PASS | `(4 + x^2)^(3/2)/3` | `add(mul(1/3,pow(add(4,pow(x,2)),3/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad012 | `x/sqrt(x^2-4)` | PASS | `Sqrt[-4 + x^2]` | `add(pow(add(-4,pow(x,2)),1/2),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad013 | `x*sqrt(x^2-4)` | PASS | `(-4 + x^2)^(3/2)/3` | `add(mul(1/3,pow(add(-4,pow(x,2)),3/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad014 | `(x+1)/sqrt(x^2-1)` | PASS | `Sqrt[-1 + x^2] + ArcTanh[x/Sqrt[-1 + x^2]]` | `add(add(pow(add(-1,pow(x,2)),1/2),log(add(x,pow(add(-1,pow(x,2)),1/2)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad015 | `x^2/sqrt(4-x^2)` | BUG-INT-47 | `-1/2*(x*Sqrt[4 - x^2]) + 2*ArcSin[x/2]` | `null` | x^2/sqrt(a^2-x^2) — reducao |
| rad016 | `x*sqrt(9-x^2)` | PASS | `-1/3*(9 - x^2)^(3/2)` | `add(mul(-1/3,pow(add(9,mul(-1,pow(x,2))),3/2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad017 | `1/(x^2*sqrt(x^2-1))` | BUG-INT-48 | `Sqrt[-1 + x^2]/x` | `null` | 1/(x^2 sqrt(x^2-1)) = sqrt(x^2-1)/x — simples! |
| rad018 | `1/(x*sqrt(x^2-1))` | **PASS** (corrigido: era BUG-INT-49, GRUPO 6) | `ArcTan[Sqrt[-1 + x^2]]` | `add(arctan(pow(add(pow(x,2),mul(-1,1)),1/2)),C)` | CORRIGIDO: fatia arcsec MÔNICA de G| rad018 | `1/(x*sqrt(x^2-1))` | BUG-INT-49 | `ArcTan[Sqrt[-1 + x^2]]` | `null` | 1/(x sqrt(x^2-1)) — forma arcsec/artanh |R 2.27x (precedente SQ-CIRCLE para slices monônicos); resíduo provado. Antes: `null` |
| rad019 | `sqrt(2*x)*sqrt(x+3)` | BUG-INT-50 | `(Sqrt[x]*Sqrt[3 + x]*(3 + 2*x) - 9*ArcSinh[Sqrt[x]/Sqrt[3]])/(2*Sqrt[2])` | `null` | produto de radicais lineares — G&R 2.2xx |
| rad020 | `(2*x+3)/sqrt(x+1)` | PASS | `(2*Sqrt[1 + x]*(5 + 2*x))/3` | `add(add(mul(4/3,pow(add(1,x),3/2)),mul(2,pow(add(1,x),1/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad021 | `sqrt(x+1)*(x+2)` | PASS | `(2*(1 + x)^(3/2)*(8 + 3*x))/15` | `add(add(mul(2/5,pow(add(1,x),5/2)),mul(2/3,pow(add(1,x),3/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad022 | `x^3/sqrt(x^2+1)` | BUG-INT-51 | `((-2 + x^2)*Sqrt[1 + x^2])/3` | `null` | x^3/sqrt(x^2+1) — substitucao direta (u=x^2+1) |
| rad023 | `x*sqrt(1-x)` | PASS | `(-2*(1 - x)^(3/2)*(2 + 3*x))/15` | `add(add(mul(2/5,pow(add(1,mul(-1,x)),5/2)),mul(-2/3,pow(add(1,mul(-1,x)),3/2))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad024 | `1/sqrt(2*x+3)` | PASS | `Sqrt[3 + 2*x]` | `add(pow(add(3,mul(2,x)),1/2),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| rad025 | `pow(x+2,1/2)*pow(x+3,1/2)` | BUG-INT-52 | `((10 + 9*x + 2*x^2)/Sqrt[(2 + x)/(3 + x)] - ArcSinh[Sqrt[2 + x]])/4` | `null` | produto de radicais lineares — G&R 2.2xx |
| rad026 | `sqrt(x)*sqrt(1-x)` | BUG-INT-53 | `(Sqrt[-((-1 + x)*x)]*(-1 + 2*x) - ArcSin[Sqrt[1 - x]])/4` | `null` | produto de radicais lineares — G&R 2.2xx |
| rad027 | `x^2*sqrt(x^2-1)` | BUG-INT-54 | `(x*Sqrt[-1 + x^2]*(-1 + 2*x^2) - Log[x + Sqrt[-1 + x^2]])/8` | `null` | x^2*sqrt(x^2-1) — reducao |
| hyp001 | `sinh(x)` | PASS | `Cosh[x]` | `add(cosh(x),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp002 | `cosh(x)` | PASS | `Sinh[x]` | `add(sinh(x),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp003 | `tanh(x)` | PASS | `Log[Cosh[x]]` | `add(log(cosh(x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp004 | `1/tanh(x)` | **PASS** (corrigido: era BUG-INT-55, GRUPO 4) | `Log[Sinh[x]]` | `add(log(sinh(x)),C)` | CORRIGIDO: row_coth_log (∫coth = log sinh, G&R 2.513); resíduo provado. Antes: `null` |
| hyp005 | `1/cosh(x)^2` | PASS | `Tanh[x]` | `add(tanh(x),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp006 | `tanh(x)^2` | PASS | `x - Tanh[x]` | `add(add(x,mul(-1,tanh(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp007 | `cosh(x)^2` | PASS | `x/2 + Sinh[2*x]/4` | `add(add(mul(1/2,sinh(x),cosh(x)),mul(1/2,x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp008 | `sinh(x)^2` | PASS | `-1/2*x + Sinh[2*x]/4` | `add(add(mul(1/2,sinh(x),cosh(x)),mul(-1/2,x)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp009 | `sinh(x)*cosh(x)` | PASS | `Cosh[x]^2/2` | `add(mul(1/2,pow(sinh(x),2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp010 | `sinh(x)^2*cosh(x)` | PASS | `Sinh[x]^3/3` | `add(mul(1/3,pow(sinh(x),3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp011 | `cosh(x)^2*sinh(x)` | PASS | `Cosh[x]^3/3` | `add(mul(1/3,pow(cosh(x),3)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp012 | `sinh(2*x)` | PASS | `Cosh[2*x]/2` | `add(mul(1/2,cosh(mul(2,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp013 | `cosh(3*x)` | PASS | `Sinh[3*x]/3` | `add(mul(1/3,sinh(mul(3,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp014 | `1/cosh(x)` | BUG-INT-56 | `2*ArcTan[Tanh[x/2]]` | `null` | sech — forma 2*arctan(tanh(x/2)) classica |
| hyp015 | `tanh(x)^3` | BUG-INT-57 | `Log[Cosh[x]] + Sech[x]^2/2` | `null` | tanh^3 — reducao via sech^2 |
| hyp016 | `x*sinh(x)` | PASS | `x*Cosh[x] - Sinh[x]` | `add(add(mul(cosh(x),x),mul(-1,sinh(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp017 | `x*cosh(x)` | PASS | `-Cosh[x] + x*Sinh[x]` | `add(add(mul(sinh(x),x),mul(-1,cosh(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp018 | `exp(x)*sinh(x)` | PASS | `E^(2*x)/4 - x/2` | `add(add(mul(exp(x),sinh(x)),add(mul(-1/2,x),mul(-1/4,exp(mul(2,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp019 | `exp(x)*cosh(x)` | PASS | `E^(2*x)/4 + x/2` | `add(add(mul(exp(x),cosh(x)),add(mul(1/2,x),mul(-1/4,exp(mul(2,x))))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp020 | `sinh(x)^4` | PASS | `(3*x)/8 - Sinh[2*x]/4 + Sinh[4*x]/32` | `add(add(mul(1/4,pow(sinh(x),3),cosh(x)),add(mul(-3/8,sinh(x),cosh(x)),mul(3/8,x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp021 | `tanh(x)/cosh(x)^2` | PASS | `-1/2*Sech[x]^2` | `add(mul(1/2,pow(tanh(x),2)),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| hyp022 | `cosh(x)^3` | PASS | `(3*Sinh[x])/4 + Sinh[3*x]/12` | `add(add(mul(1/3,sinh(x),pow(cosh(x),2)),mul(2/3,sinh(x))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| nel001 | `exp(-x^2)` | PASS | `(Sqrt[Pi]*Erf[x])/2` | `add(mul(1/2,pow(pi,1/2),erf(x)),C)` | engine fecha com erf(x): GT = Sqrt[Pi]*Erf[x]/2 — PASS com funcao especial do catalogo |
| nel002 | `exp(x^2)` | TODO-INT-04 | `(Sqrt[Pi]*Erfi[x])/2` | `null` | GT = Erfi[x]: funcao especial imaginary-erf — fora do escopo |
| nel003 | `sin(x)/x` | TODO-INT-05 | `SinIntegral[x]` | `null` | GT = SinIntegral[x]: integral senoidal, funcao especial propria |
| nel004 | `cos(x)/x` | TODO-INT-06 | `CosIntegral[x]` | `null` | GT = CosIntegral[x]: integral cosenoidal, funcao especial propria |
| nel005 | `1/log(x)` | TODO-INT-07 | `LogIntegral[x]` | `null` | GT = LogIntegral[x] (alias de log017 sob outra forma) |
| nel006 | `sqrt(sin(x))` | TODO-INT-08 | `-2*EllipticE[(Pi/2 - x)/2, 2]` | `null` | GT = EllipticE: integral eliptica — fora do escopo declarada (G&R 2.5xx) |
| nel007 | `sqrt(1+x^4)` | TODO-INT-09 | `(x + x^5 - 2*(-1)^(1/4)*Sqrt[1 + x^4]*EllipticF[I*ArcSinh[(-1)^(1/4)*x], -1])/(3*Sqrt[1 + x^4])` | `null` | GT = EllipticF/hipergeometrica: eliptica propria |
| nel008 | `sin(x^2)` | TODO-INT-10 | `Sqrt[Pi/2]*FresnelS[Sqrt[2/Pi]*x]` | `null` | GT = FresnelS: integral de Fresnel — fora do escopo |
| nel009 | `1/sqrt(1-x^4)` | TODO-INT-11 | `EllipticF[ArcSin[x], -1]` | `null` | GT = EllipticF (lemniscatica): eliptica propria |
| nel010 | `x*tan(x)` | TODO-INT-12 | `(I/2)*x^2 - x*Log[1 + E^((2*I)*x)] + (I/2)*PolyLog[2, -E^((2*I)*x)]` | `null` | GT contem PolyLog complexo: nao elementar propria |
| nel011 | `tan(x)/x` | TODO-INT-13 | `Integrate[Tan[x]/x, x]` | `null` | O proprio GT fica AVALIADA no Mathematica — nem o oráculo fecha |
| nel012 | `sqrt(x^3+1)` | TODO-INT-14 | `x*Hypergeometric2F1[-1/2, 1/3, 4/3, -x^3]` | `null` | GT = Hypergeometric2F1: hipergeometrica — fora do catalogo |
| nel013 | `exp(sin(x))` | TODO-INT-15 | `Integrate[E^Sin[x], x]` | `null` | O proprio GT fica AVALIADA no Mathematica — nem o oráculo fecha |
| nel014 | `1/sqrt(x^3-1)` | TODO-INT-16 | `(x*Sqrt[1 - x^3]*Hypergeometric2F1[1/3, 1/2, 4/3, x^3])/Sqrt[-1 + x^3]` | `null` | GT = Hypergeometric2F1: hipergeometrica — fora do catalogo |
| nel015 | `x/sqrt(1-x^3)` | TODO-INT-17 | `(x^2*Hypergeometric2F1[1/2, 2/3, 5/3, x^3])/2` | `null` | GT = Hypergeometric2F1: hipergeometrica — fora do catalogo |
| nel016 | `pow(x,x)` | TODO-INT-18 | `Integrate[x^x, x]` | `null` | x^x: fora do catalogo elementar da lib (sem fabrica/parser) e sem primitiva elementar |
| par001 | `1/(x^2+a^2)` | **PASS** (corrigido: era BUG-INT-58, GRUPO 6) | `ArcTan[x/a]/a` | `add(mul(arctan(mul(pow(a,-1),x)),pow(a,-1)),C)` | CORRIGIDO sob a>0 DECLARADO: row_atan_declared_square (gate pelo canal de hipoteses; contrato DEC-29 intacto); resíduo provado. Antes: recusa tipada quadratic_rule_absent |
| par002 | `1/(x^2-a^2)` | PASS | `-(ArcTanh[x/a]/a)` | `add(add(mul(pow(mul(2,a),-1),log(add(x,mul(-1,a)))),mul(pow(mul(-2,a),-1),log(add(x,a)))),C)` | verificado: d/dx(F)-f==0 (canonico/numerico independente) |
| par003 | `pow(a,x)` | **PASS** (corrigido: era BUG-INT-59, GRUPO 6) | `a^x/Log[a]` | `add(mul(pow(a,x),pow(log(a),-1)),C)` | CORRIGIDO sob a>0 declarado: row_pow_base_a generalizada à base simbólica positivamente declarada; resíduo provado. Antes: recusa | 
| par004 | `exp(a*x)` | **PASS** (corrigido: era BUG-INT-60, GRUPO 6) | `E^(a*x)/a` | `add(mul(pow(a,-1),exp(mul(a,x))),C)` | CORRIGIDO: FIX do wrap-around uint32 em monomial_ratio_scale (expoente −1 virava pow(a,4294967295) não-diferenciável — medido via trace build) destravou a jacobiana paramétrica das linhas vigentes; resíduo provado. Antes: recusa | 
| par005 | `(a*x+b)^2` | **PASS** (corrigido: era BUG-INT-61, GRUPO 6) | `(b + a*x)^3/(3*a)` | `add(mul(1/3,pow(a,-1),pow(add(mul(a,x),b),3)),C)` | CORRIGIDO: mesmo FIX uint32 (row_pow_parametric SHC-098 agora confirmável); forma idêntica ao GT. Antes: recusa | 
| par006 | `1/sqrt(a^2-x^2)` | BUG-INT-62 | `ArcTan[x/Sqrt[a^2 - x^2]]` | `null` | parametrico: recusa TIPADA quadratic_rule_absent com a>0 declarado |
| par007 | `pow(a*x+b,1/2)` | **PASS** (corrigido: era BUG-INT-63, GRUPO 6) | `(2*(b + a*x)^(3/2))/(3*a)` | `add(mul(2/3,pow(a,-1),pow(add(mul(a,x),b),3/2)),C)` | CORRIGIDO: mesmo FIX uint32 (u-sub paramétrica confirmável); forma equivalente exata ao GT. Antes: recusa | 
| par008 | `x*exp(a*x)` | BUG-INT-64 | `(E^(a*x)*(-1 + a*x))/a^2` | `null` | parametrico sob hipoteses a>0/x real — linha de regra ausente |
| par009 | `1/(a^2+x^2)` | **PASS** (corrigido: era BUG-INT-65, GRUPO 6) | `ArcTan[x/a]/a` | `add(mul(arctan(mul(pow(a,-1),x)),pow(a,-1)),C)` | CORRIGIDO sob a>0 declarado: row_atan_declared_square; resíduo provado. Antes: recusa tipada quadratic_rule_absent | 
| par010 | `sin(a*x)` | **PASS** (corrigido: era BUG-INT-66, GRUPO 6) | `-(Cos[a*x]/a)` | `add(mul(-1,pow(a,-1),cos(mul(a,x))),C)` | CORRIGIDO: FIX uint32 → jacobiana paramétrica (mesma rota de par004); resíduo provado. Antes: recusa | 
