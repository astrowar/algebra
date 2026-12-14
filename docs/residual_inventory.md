# Inventário dos casos residuais da amostra G&R

Base: tools/gr_sample.tsv (89 casos). Medição canônica atual: **79/89 = 88%** (pós-INT-01 `2bf3869`). Legenda de classificação:
- **ESFORÇO**: alcançável com generalização honesta, mas custo desproporcional à amostra (decisão);
- **FORA**: fora do escopo elementar (não-elementar / decisão registrada).

## Plano histórico U6/U7 (entregue na íntegra)
As tabelas-alvo das Unidades 6/7 (SR-27/30/31/32/34/35 e SR-48/49/59/61/62/68–73/75/79) foram
todas resolvidas — história do plano: `git log --follow docs/residual_inventory.md` +
`docs/archive/notes_unit{5,6,7}_design.md`. O único alvo dessa onda ainda ausente é SR-70, listado
na seção viva abaixo.

## Residuais — 11 casos ausentes (79/89 = 88%)
Ausentes: SR-14, 29, 33, 47, 66, 67, 70, 85, 87, 88, 89. Candidata futura antes de órbita genérica: SR-70 (meia-ângulo).
Advisory registrado na revisão da U7e: promover src/linalg/rat_detail → src/internal quando houver janela (agora com 3 módulos consumidores — linalg + solver + calculus).
| id | G&R | integrando | técnica exigida | classificação |
|----|-----|-----------|------------------|---------------|
| SR-47 | 2.424-3 | tanh(x)^2 | identidade tanh²=1−sech² exige kind Sec/Csc na AST (não existe; header público intocável) ou prova via exp-átomos (e^x·e^{−x} não funde) | FORA (kind ausente — decisão de superfície pública) OU ESFORÇO |
| SR-29 | 2.211 | 1/((1+x)*sqrt(x)) | substituição RACIONALIZADORA u=√x (L10 roadmap, fase exploratória): motor de substituição com jacobiano em expressão | ESFORÇO (mecanicamente possível, ~nova infraestrutura de subst) |
| SR-85 | 2.833-3 | x^2*arcsin(x) | IBP → resto x³/√(1−x²): redução completa de numerador sobre √Q (família Hermite-parcial) | ESFORÇO (extensão U6; médio) |
| SR-14 | 2.173-1 | 1/((x^2+4x+5)^2) | recorrência de potências de quadrática (motor pronto `84af878`) | PENDENTE-só-roteamento (split_reciprocal aceitar Pow(base,−k)) |
| SR-33 | 2.271-3 | sqrt(4+x^2) | redução de expoente POSITIVO de √Q (2.27x): I_m recorrente via partes | ESFORÇO (médio; estende U6) |
| SR-66 | 2.551-3 | 1/(5+4*sin(x)) | WEIERSTRASS t=tan(x/2): subst simbólica + reconstrução | ESFORÇO-alto (framework novo; secao grande na tabela real, só 2 casos na amostra) |
| SR-67 | 2.553-3 | 1/(5+3*cos(x)) | Weierstrass | ESFORÇO-alto (idem) |
| SR-87 | 2.290 | 1/sqrt(1-x^4) | ELÍPTICA (não-elementar por Liouville) | FORA (registrado) |
| SR-88 | 2.291-1 | 1/sqrt(1-x^6) | ELÍPTICA | FORA |
| SR-89 | 2.583-1 | sqrt(1-(1/4)sin^2) | ELÍPTICA completa | FORA |

| SR-70 | meia-ângulo | formas de meio-ângulo trig | candidate dedicada antes de órbita genérica | U-extra candidata |


## Curva
- Atual: **79/89 = 88%** ✔ (gr_probe vs build-f3 pós-INT-01). Teto real: 86/89 (elípticas fora por Liouville) = 96,6%.

## Necessidade de Unidade 8?
NÃO para a meta. Opcional (decisão do usuário/sessão seguinte), em ordem de retorno/esforço:
1. SR-14 roteamento (split_reciprocal Pow(base,−k)) + SR-33: recorrências sobre quadrática/√Q (média, +2);
2. SR-29: substituição racionalizadora (média-alta, +1, destrava família 2.21x);
3. Weierstrass (SR-66/67): framework dedicado (alto, +2) — recomendação: decisão dedicada.