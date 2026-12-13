# Inventário dos casos residuais da amostra G&R — reta final para 80%

Base: tools/gr_sample.tsv (89 casos), medição atual 58/89 = 65% (gr_probe.exe vs build-f3).
31 casos pendentes classificados por técnica exigida. Legenda de classificação:
- **U6/U7**: resolvido pelas Unidades 6/7 já planejadas (técnica genérica mecânica);
- **ESFORÇO**: alcançável com generalização honesta, mas custo desproporcional à amostra (decisão);
- **FORA**: fora do escopo elementar (não-elementar / decisão registrada).

## Unidade 6 — linha √-quadrática (design: docs/archive/notes_unit6_design.md)
| id | G&R | integrando | técnica exigida | classificação |
|----|-----|-----------|------------------|---------------|
| SR-27 | 2.242-1 | x/sqrt(1+x) | Q LINEAR afim: investigacao da ordem das linhas (affine-reduce já existe — provável bug de precedência/colapso) | U6 (correção, barato) |
| SR-30 | 2.01-17 | 1/sqrt(1-x^2) | P_sub: asin(k·u/√T)/(kα) — prova via radical prover ✓ | U6 |
| SR-31 | 2.01-18 | 1/sqrt(x^2+1) | P_soma: log(k·u+√Q)/(kα) — prova ✓ | U6 |
| SR-32 | 2.01-19 | 1/sqrt(x^2-1) | P_diff: log-form — prova ✓ | U6 |
| SR-34 | 2.252-1 | 1/sqrt(x^2+2x+5) | completar quadrado estrutural (T=4,k=2,u=x+1) | U6 |
| SR-35 | 2.252-1 | x/sqrt(x^2+2x+5) | decomposição N = s·Q′ + r + constante | U6 |

Projeção U6: +5..6 → 63–64/89 (71–72%).

## Unidade 7 — partes cíclico + normalizações de produto reescrita
Mecanismos (todos genéricos, citações mecânicas):
1. **Partes cíclico**: quando a recursão de partes reencontra o integrando (até escala racional),
   resolve-se a equação linear I = a·U + b·I ⇒ I = aU/(1−b) — técnica clássica (fundamento das
   fórmulas 2.66x da tabela; verificação final sempre pelo oráculo).
2. **Distribuição de recíproca**: pow(Mul,f,−n) → Mul{pow(f_i,−n)} (somente expoente inteiro
   negativo; sound no domínio comum) — dá ao composite o par (log x)^{-1}·x^{-1} separado.
3. **Normalizador produto-ângulo-duplo** (extensão natural de integ_trigpow): sen·cos→½sum,
   produtos de quadrados → cos(2x)/cos(4x); tan/tanh² → forma quociente onde a piragráfica prova.
4. **IBP-alone para potências de log/inversas**: Pow(Fn(Log|ArcTan|ArcSin|ArcCos), n≥1) como
   semente de partes com dv=dx (fecha ∫log²x em duas iterações LIATE existentes).

| id | G&R | integrando | técnica | classificação |
|----|-----|-----------|---------|---------------|
| SR-68 | 2.663-1 | exp(x)*sin(x) | partes cíclico (I aparece 2×) | U7 |
| SR-69 | 2.663-3 | exp(x)*cos(x) | partes cíclico | U7 |
| SR-70 | 2.663-2 | exp(x)*sin(x)^2 | recorrência par (U5 ✓) + cíclico | U7 |
| SR-71 | 2.664-1 | exp(x)*sin(x)*cos(2x) | produto-ângulo + cíclico | U7 |
| SR-72 | 2.666-1 | x*exp(x)*sin(x) | partes repetidas (grau↓) + cíclico | U7 |
| SR-73 | 2.666-1 | x*exp(x)*cos(x) | idem | U7 |
| SR-59 | 2.513-21 | sin^2*cos^2 | produto-ânguo-duplo (cos4x) | U7 |
| SR-62 | 2.533-1 | sin(2x)*cos(x) | produto-ângulo → soma de sen | U7 |
| SR-61 | 2.527-3 | tan(x)^2 | reescrita quociente + piragráfica (provar por sin/cos) | U7 (se prova fechar; senão ESFORÇO) |
| SR-75 | 2.711 | log(x)^2 | IBP-alone potência de log | U7 |
| SR-79 | 2.721-3 | 1/(x*log(x)) | distribuição de recíproca + composite | U7 |
| SR-48 | 2.447-3 | sinh(x)/(cosh(x)-sinh(x)) | conversão hiperbólica→exp pelas DEFINIÇÕES ((eˣ±e⁻ˣ)/2): denominador vira e^{−x}, tudo algébrico-exponencial | U7-extra (normalizador def-exp; mecânico) |
| SR-49 | 2.448-3 | cosh(x)/(cosh(x)-sinh(x)) | idem (numerador vira (eˣ+e⁻ˣ)/2) | U7-extra |

Projeção U7: +11..13 → 75–77/89 (84–86%). **META 80% ALCANÇÁVEL SEM FAMÍLIAS DURAS.**
**MEDIDO REAL pós-U7 (lote INT-01, commit `2bf3869`): 79/89 = 88%** — gr_probe contra libsymmath.a de build-f3 pós-lote (re-medição independente do orquestrador nesta árvore; trig-powers 14/14 = 100%). Flips desta onda: SR-61 (G&R 2.527-3 — piragórica circular com recíproco derivada de sen²+cos²÷cos²) e SR-86 (G&R 2.837-1 — classificação LIATE "Radicate", expoente racional não-inteiro genérico). SR-14 permanece MISSING APENAS POR ROTEAMENTO (motor pronto desde INT-03 `84af878`; pin de ausência honesto na forma pelada Pow(q,−2)).

## Residuais pós-U7e — 13 casos ausentes (medido: 76/89 = 85% ≥ META) 
Ausentes re-meditados nesta árvore via tools/gr_probe.cpp: SR-14, 29, 33, 47, 61, 66, 67, 70, 85, 86, 87, 88, 89. Candidata futura antes de órbita genérica: SR-70 (meia-ângulo).
**ATUALIZAÇÃO pós-INT-01 (`2bf3869`): SR-61 e SR-86 FLIPARAM para RESOLVED ⇒ ausentes agora 11 casos (79/89 = 88%); SR-14 segue na lista apenas por gap de ROTEAMENTO (split_reciprocal/integrate.cpp — motor ready desde `84af878`).**
Advisory registrado na revisão da U7e: promover src/linalg/rat_detail → src/internal quando houver janela (agora com 3 módulos consumidores — linalg + solver + calculus).
| id | G&R | integrando | técnica exigida | classificação |
|----|-----|-----------|------------------|---------------|
| SR-47 | 2.424-3 | tanh(x)^2 | identidade tanh²=1−sech² exige kind Sec/Csc na AST (não existe; header público intocável) ou prova via exp-átomos (e^x·e^{−x} não funde) | FORA (kind ausente — decisão de superfície pública) OU ESFORÇO |
| SR-29 | 2.211 | 1/((1+x)*sqrt(x)) | substituição RACIONALIZADORA u=√x (L10 roadmap, fase exploratória): motor de substituição com jacobiano em expressão | ESFORÇO (mecanicamente possível, ~nova infraestrutura de subst) |
| SR-85 | 2.833-3 | x^2*arcsin(x) | IBP → resto x³/√(1−x²): redução completa de numerador sobre √Q (família Hermite-parcial) | ESFORÇO (extensão U6; médio) |
| SR-86 | 2.837-1 | x*arcsin(x)/sqrt(1-x^2) | LIATE com 3 núcleos — investigar precedência (pode ser correção barata tipo SR-27) | U7-extra (investigação) |
| SR-14 | 2.173-1 | 1/((x^2+4x+5)^2) | recorrência de potências de QUADRÁTICA irreducível (2.173 família; extensão natural de L8/L9) | ESFORÇO (médio; unidade 8 candidata) |
| SR-33 | 2.271-3 | sqrt(4+x^2) | redução de expoente POSITIVO de √Q (2.27x): I_m recorrente via partes | ESFORÇO (médio; estende U6) |
| SR-66 | 2.551-3 | 1/(5+4*sin(x)) | WEIERSTRASS t=tan(x/2): subst simbólica + reconstrução | ESFORÇO-alto (framework novo; secao grande na tabela real, só 2 casos na amostra) |
| SR-67 | 2.553-3 | 1/(5+3*cos(x)) | Weierstrass | ESFORÇO-alto (idem) |
| SR-87 | 2.290 | 1/sqrt(1-x^4) | ELÍPTICA (não-elementar por Liouville) | FORA (registrado) |
| SR-88 | 2.291-1 | 1/sqrt(1-x^6) | ELÍPTICA | FORA |
| SR-89 | 2.583-1 | sqrt(1-(1/4)sin^2) | ELÍPTICA completa | FORA |

| SR-61 | — | família log/inversas residual (re-medição pós-U7e; ver tabela acima para a lista canônica) | investigação de precedência/colapso | ESFORÇO (investigação) |
| SR-70 | meia-ângulo | formas de meio-ângulo trig | candidate dedicada antes de órbita genérica | U-extra candidata |

(Contagem: 13 ausentes re-meditados pós-U7e; classificação detalhada dos blocos acima segue valendo.)

## Curva projetada
- Atual (REAL MEDIDO pós-INT-01, `2bf3869`): **79/89 = 88%** ✔ (gr_probe vs build-f3; método e flips citados acima).
- Atual (RE-MEDIDO pós-U7e): **76/89 = 85%** ✔ meta atingida.
- Pós-U6: ~64/89 = 72%.
- Pós-U7: ~75–77/89 = **84–86% ≥ META 80%** ✔.
- Tetos reais: 86/89 (elípticas permanentemente fora) = 96,6%.

## Necessidade de Unidade 8?
NÃO para a meta. Opcional (decisão do usuário/sessão seguinte), em ordem de retorno/esforço:
1. SR-86/SR-27-type: investigating precedências (barato, pode render +1..2 sem código novo);
2. SR-14 + SR-33: recorrências de potência sobre quadrática/√Q (média, +2);
3. SR-29: substituição racionalizadora (média-alta, +1, destrava família 2.21x);
4. Weierstrass (SR-66/67): framework dedicado (alto, +2) — recomendação: decisão dedicada.