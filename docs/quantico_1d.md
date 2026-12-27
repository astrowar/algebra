# quântico-1d — coeficiente paramétrico e funções especiais de EDO

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: Bessel/parabólicas cilíndricas seguem `[ADIADO]` (L-QUANTICO).

Missão ordenada pelo dono (frente 'quântico-1d'), branch v2. Documento registra a MATRIZ
caso→estado com as saídas REAIS medidas no REPL (`ui/build-adapter/smu_adapter.exe --script`),
a PROVA usada por cada publicação e o limite declarado de cada recusa. Disciplina da casa:
sem prova nada publicado; recusas nomeadas append-only; ausência ≠ palpite.

Sintaxe canônica: `D(y,x,n)`. Testes: `tests/quantico_1d_test.cpp` (alvo ctest
`math_quantico`, suíte `quantico_1d`); corpus REPL `ui/tests/repl_corpus/91..101`.

## ITEM 1 — coeficiente PARAMÉTRICO simbólico (classe `ParametricCoefficients`)

Generalização da rota constant-coefficients para coeficientes SIMBÓLICOS constantes em x.
Constância em x é PROVADA por derivação (derivada identicamente nula ⇔ constante no domínio
conectado — mesma técnica da detecção Cauchy-Euler da borda). O mundo aproximado
(Numeric/Extended) fica FORA por construção (promoção silenciosa proibida; characterization
pin de `tests/numeric_injection_test.cpp` permanece verde — a classe raiz
`ConstantCoefficients` não mudou comportamento).

Regras de forma (ordem determinística; cada proposta só publica sob prova de resíduo da EDO
ORIGINAL — mesmo portão da classe raiz, mais uma segunda chance de canonicalização com dobra
de potências de mesma base `(√S)²=S`, identidade exata do ramo principal da casa):

| forma do coeficiente monizado P | família publicada | condição append-only |
|---|---|---|
| P = m²·u² (m∈ℚ>0 quadrado perfecto, u símbolo) | C₁cos(m·u·x)+C₂sin(m·u·x) | nonzero(u) |
| P = −m²·u² | C₁e^{m·u·x}+C₂e^{−m·u·x} | nonzero(u) |
| caso geral P≠0 | C₁cos(√P·x)+C₂sin(√P·x) | nonzero(P) |

Independência da base exige o parâmetro não-nulo (Wronskiano ∝ u ou √P) — condição que VIAJA
com o resultado via machinery de Assumptions existente (`nonzero(...)`, nunca renumerado).

### Matriz medida (saídas REAIS do REPL após a mudança)

| entrada | estado | saída medida | GT Wolfram | prova |
|---|---|---|---|---|
| `dsolve(D(y,x,2)+4*y==0,y)` | FECHADO (rota antiga, INTACTA byte-a-byte) | `[exato] <constcoef> cos(2 * x) * C1 + sin(2 * x) * C2` | `C[1]Cos[2x]+C[2]Sin[2x]` ✓ | resíduo zero (EDO-006.4) |
| `dsolve(D(y,x,2)+k^2*y==0,y)` | FECHADO | `[exato] <parametric-coefficients> cos(k * x) * C1 + sin(k * x) * C2` + `condicoes: nonzero(k)` | IDÊNTICA ✓ | resíduo zero sobre a equação ORIGINAL |
| `dsolve(D(y,x,2)-(q*V-E)*y==0,y)` | FECHADO | `[exato] <parametric-coefficients> cos((-V * q + E)^(1/2) * x) * C1 + sin(...) * C2` + `nonzero(-V * q + E)` | `E^(Sqrt[-E+q V] x)C[1]+C[2]/E^(...)` — MESMO espaço-solução (span{cos,sin}(t)=span{e^t,e^{−t}}, t≠0; divergência de spelling declarada) | resíduo zero com dobra `(√S)²=S` provada estruturalmente |
| `dsolve(D(y,x,2)+sin(k)*y==0,y)` | FECHADO | `cos(sin(k)^(1/2) * x) * C1 + sin(sin(k)^(1/2) * x) * C2` + `nonzero(sin(k))` | exponenciais com i (mesmo span) | resíduo zero + constância de sin(k) em x provada por derivação |
| `dsolve(D(y,x,2)+(2*k+1)*y==0,y)` | FECHADO | `cos((1 + 2 * k)^(1/2) * x) * C1 + sin(...) * C2` + `nonzero(1 + 2 * k)` | mesmo span | idem |
| `dsolve(D(y,x,2)+k*x*y==0,y)` | RECUSA (negativo correto) | `recusado: ... <coefficient_unsupported_form>` | — | coeficiente DEPENDENTE de x não é parâmetro livre; recusa nomeada preservada |
| `dsolve(D(y,x,2)+0.4*y==0,y)` | INTACTO (não-regressão) | `[exato] <constcoef> cos((2/5)^(1/2) * x) * C1 + ...` (golden pré-existente) | — | caminho antigo byte-idêntico |

## ITEM 2a — AIRY (camada da classe `SpecialODE`, nó/função própria `AiryAi`/`AiryBi`)

Representação na casa: nós Fn custom de ARIDADE 1 (`airy_function(SpecialFunction::AiryAi|x, arg)`,
adição append-only ao enumerador público `SpecialFunction`; FnKind NÃO recebeu enumeradores —
vedado por decisão registrada em expression.hpp). A função especial É definida pela própria EDO
(filosofia EDO-008): o descritor declara ESTRUTURALMENTE

```
d/dt Ai(t) = AiP(t)          d/dt AiP(t) = t·Ai(t)     ⟹  D²Ai(t) = t·Ai(t)
(idênticas para Bi)
```

e o verificador de resíduo da classe audita a família substituindo-a na equação ORIGINAL usando
essas regras (baldes estruturais por átomo + argumento; só publica se TODOS os coeficientes
canonicalizam a zero). Nível de prova aceito pelo dono: verificação estrutural da identidade
declarada (não numérica). NENHUM valor numérico de Ai/Bi é publicado — sem face de avaliação,
ausência honesta (lei da casa).

| entrada | estado | saída medida | GT Wolfram | prova |
|---|---|---|---|---|
| `dsolve(D(y,x,2)-x*y==0,y)` | FECHADO | `[exato] <special-ode> AiryAi(x) * C1 + AiryBi(x) * C2` | IDÊNTICA ✓ | D²Ai=u·Ai (declarada+auditada) |
| `dsolve(D(y,x,2)+x*y==0,y)` | FECHADO | `[exato] <special-ode> AiryAi(-x) * C1 + AiryBi(-x) * C2` | `AiryAi[(-1)^(1/3)x]...` — MESMA EDO, ambos resolvem (cadeia pinada: D²[Ai(−x)]=−x·Ai(−x)); forma canônica determinística da casa | idem |
| SpecialODE sem parâmetro fora das formas ±x | RECUSA preservada | `invalid-argument` | — | contrato pré-existente intacto |

## ITEM 2b — HERMITE / autovalor do oscilador quântico 1D (classe `HermiteEigenfunction`)

Forma casada: coeficiente monizado ≡ (2n+1)−x² IDENTICAMENTE (igualdade PROVADA por
canonicalização da diferença a zero — não casamento pontual), com n∈[0,64] (teto
determinístico documentado no código). Família publicada: UM membro da subfamília quantizada,
via RECORTÊNCIA DE HERMITE em aritmética exacta (Integer da casa):

```
H₀=1, H₁=2x, H_{k+1}=2x·H_k − 2k·H_{k−1}   presentation: expand() canônico sob prova própria
ψ = H_n(x)·e^(−x²/2)                        família = C#1·ψ
```

RÓTULO HONESTO: `<hermite-eigenfunction>` declara que o objeto é o AUTOESTADO (família
uniparamétrica), NÃO o espaço-solução completo — a segunda solução linearmente independente não
é polinomial (série não-elementar); sua ausência nunca é fingida (status `Generic`, jamais
`Complete`).

| entrada | estado | saída medida (expansão real) | GT Wolfram | prova |
|---|---|---|---|---|
| `dsolve(D(y,x,2)+(1-x^2)*y==0,y)` | FECHADO | `[exato] <hermite-eigenfunction> exp(-1/2 * x^2) * C1` | `E^(-x^2/2)` ✓ | resíduo zero (recorrência exacta + substituição) |
| `dsolve(D(y,x,2)+(3-x^2)*y==0,y)` | FECHADO | `2 * exp(-1/2 * x^2) * C1 * x` | `(2x)/E^(x^2/2)` ✓ | idem |
| `dsolve(D(y,x,2)+(5-x^2)*y==0,y)` | FECHADO | `-2 * exp(...) * C1 + 4 * exp(...) * C1 * x^2` | `(-2+4x^2)/E^(x^2/2)` ✓ | idem |
| `dsolve(D(y,x,2)+(7-x^2)*y==0,y)` | FECHADO | `-12 * exp(...) * C1 * x + 8 * exp(...) * C1 * x^3` | `(-12x+8x^3)/E^(x^2/2)` ✓ | idem |
| coeff com termo linear (ex.: 7−x+x²) | RECUSA | `not-supported` (forma ≠ (2n+1)−x²) | — | identidade da forma não prova |
| E fora de ℤ+½ (ex.: 1/3) | RECUSA | `not-supported` | — | quantização exige n∈ℕ₀ exacto em Q |
| n>64 | RECUSA | `not-supported` (teto determinístico) | — | orçamento declarado |

## ITEM 2c — BESSEL / parabólicas cilíndricas: [ADIADO] com justificativa

INVESTIGAÇÃO (não implementado — regra anti-bloqueio do dono):

1. **Cobertura já existente**: as famílias de Bessel J/Y e I/K MODIFICADOS já vivem na classe
   `SpecialODE` (EDO-008): casamento Laurent + transformações paramétricas peso/escala/mudança
   `y=x^a·{Z_ν(b·x^c)}`, com prova por recorrência de ordem no auditório
   (`src/solver/ode_special.cpp`). O que FALTA para "parabólicas cilíndricas" é a família de
   WEBER/parabólica-cilindrica D_ν (equação y″+(ν+½−z²/4)y=0 — exatamente a forma do oscilador
   em coordenada escalada).
2. **Por que a dedicação é grande** (medido contra a arquitetura atual):
   - o descritor atual codifica recorrências de ORDEM do tipo Z_{ν±1}=(2ν/x)Z_ν SOMENTE com
     argumentos em b·x^c; D_ν tem regra de derivação COM POSTA (`D'_ν = zD_ν − D_{ν+1}`-type,
     sinal dependente da convenção) E janela de colapso própria {D_ν, D_{ν+1}} — extensão real do
     auditório, não tabela;
   - o casamento paramétrico precisaria de uma nova camada (coeficiente (ν+½−x²/4) tem termo
     quadrático POSITIVO — oposto ao sinal do casamento Bessel existente), tocando o verificador compartilhado;
   - o sub-caso FISICAMENTE relevante (autovalores quantizados do oscilador) JÁ está publicado
     pelo ITEM 2b nesta missão — a margem incremental de D_ν genérico é a solução não-quantizada,
     sem consumidor medido no corpus REPL nem nos exemplos.
3. **Decisão**: [ADIADO] justificado; desbloqueia quando houver demanda concreta (ex.:forcing
   não-homogêneo com coordenada parabólica ou pedida do dono), e o ponto de entrada natural é a
   mesma cascata `solve_special_ode` (nova linha na tabela de descritores + camada de casamento).

## Contagens de gate (medidas)

- Suíte dedicada: `symmath_math_quantico` — 43 verificações, 0 falhas (ctest `math_quantico`).
- ctest raiz (extracao isolada desta frente, worktree limpo + apenas arquivos da missão):
  19/19 verdes (18 existentes + math_quantico). No momento do commit a árvore compartilhada
  continha WIP concorrente da frente 'desigualdades' (contract_core vermelho POR CAUSA DELA,
  pins de bijeção FnKind — comunicação registrada via agent_send); stage explícito usou apenas
  arquivos desta frente.
- ui/build-adapter: 114/114 verdes (103 anteriores + 11 casos corpus novos 91–101).
- tools/check_internal_strings.sh: verde após as mudanças.
- GT Wolfram: oráculo RESPONDED nesta corrida — todos os .gt.txt gerados (nenhum GT-SKIPPED).
## ROADMAP PASSO 4 — ESCALAMENTO AIRY PARAMÉTRICO (aprovação do dono, rodada de consolidação)

Fórmula fixada pelo dono (docs/arbitragem_rodada_consolidacao.md):

```
y'' + k·x·y = 0   ⇒   y = C₁·Ai(−k^(1/3)·x) + C₂·Bi(−k^(1/3)·x)      com k ≠ 0
```

Generalização da camada Airy (`solve_airy_layer` em src/solver/ode_special.cpp) sobre o machinery
existente: leitura Laurent já lia coeficientes em Q(átomos); a camada passou a aceitar Q = K·x com
K simbólico não-unitário (formas literais ±x preservam o caminho anterior BYTE-A-BYTE — goldens
95/96 intactos). Label novo no classificador da borda: `<airy-parametric>` (detecção por derivação:
P/x tem derivada PROVADAMENTE nula em x ⇔ P ≡ K·x com K constante; mesma técnica dos detectores
vizinhos — rotula só, publica somente mediante prova).

### Os três condicionantes amarrados (requisitos do dono)

- **(a) k≠0 obrigatório**: `nonzero(K)` viaja APPEND-ONLY em `result.conditions` (machinery
  `Assumptions` existente; espelho do padrão nonzero(c) da rota ParametricCoefficients). Motivo
  matemático: K=0 colapsaria o argumento (Ai/Bi deixariam ser base independente).
- **(b) k=0 cai no CAS SEPARADO**: a rota paramétrica NÃO engole o degenerado. Dupla garantia:
  (i) na borda, `0*x*y` dobra para racional ANTES da detecção — a forma degenerada segue as rotas
  antigas (medido: `dsolve(D(y,x,2)==0,y)` → `<direct> C1 + C2 * x`;
  `dsolve(D(y,x,2)+0*x*y==0,y)` → `<constcoef> exp(0 * x) * C1 + exp(0 * x) * C2 * x`, que é a
  família linear C₁+C₂·x escrita na forma exp do CAS de coeficientes constantes);
  (ii) na lib, K PROVADAMENTE nulo faz a camada DECLINAR (pin dedicado em
  tests/quantico_1d_test.cpp: ausência honesta, jamais família Ai(0·x)).
- **(c) ramos da potência fracionária — escolha de ramo CANÔNICA documentada**: a casa publica
  λ = −K^(1/3) com `pow(K, 1/3)` como nó EXATO e AVALIAÇÃO NUNCA executada — isto é, a RAIZ
  PRINCIPAL da potência complexa (convenção canônica; nenhuma ambiguidade silenciosa). Qualquer
  das três raízes de λ³ = −K resolve a EDO (o resíduo é provado para a raiz publicada), então a
  escolha do ramo principal seleciona UM elemento válido da base sem perda de verdade. Para K real
  positivo coincide com a raiz real usual; para K negativo (ex.: sinal trocado da equação) a raiz
  principal é complexa — o par {Ai,Bi} avaliado nela continua sendo base do espaço-solução.

### Prova por substituição (porta de resíduo vigente, reusada)

A derivação dupla de Ai(−K^(1/3)x) usa as regras DECLARADAS do descritor (composição D²Ai=u·Ai) e
deve canonicalizar para −K·x·Ai(...). Dois emperramentos foram medidos e corrigidos DENTRO do
auditório da camada Airy (nenhuma mudança no portão shared):

1. o `expand`/`distribute_sum` deixava um ADD-de-termo-único vivo como fator opaco dentro do
   produto (medido: d²[Ai(−k^(1/3)x)] chegava embrulhado) — resolvido com uma segunda passada
   distributiva local que descasca add(t) ≡ t e trata mudança de forma de fator como soma visível;
2. o simplify da casa NÃO funde potências separadas por átomo opaco em soma (emperra em
   mul(-1,k^(1/3),k^(2/3),AiryAi(..),x)) — resolvido com a dobra de cadeia de potências local
   (R1: pow(pow(b,e₁),e₂) ⇒ pow(b,e₁·e₂) com expoentes racionais exatos; R2: fusão de fatores de
   MESMA base com ≥1 expoente fracionário). Mesma família de identidades que o próprio simplify já
   publica sem hipótese (medido: pow(pow(k,1/3),3) → k). Sem prova fechando ⇒ ResourceLimit honesto.

### Matriz medida nesta missão (oráculo Wolfram RESPONDU — corpus 112/113/114)

| entrada | estado | saída REAL medida | GT Wolfram | veredito |
|---|---|---|---|---|
| `dsolve(D(y,x,2)+k*x*y==0,y)` | FECHADO | `[exato] <airy-parametric> AiryAi(-k^(1/3) * x) * C1 + AiryBi(-k^(1/3) * x) * C2` + `nonzero(k)` | `AiryAi[-((k*x)/(-k)^(2/3))]...` | MESMA EDO: λ_casa=−k^(1/3) e λ_GT=−k/(−k)^(2/3) são raízes de λ³=−k — mesmo padrão documentado do corpus 96 |
| `dsolve(D(y,x,2)-k*x*y==0,y)` | FECHADO | `[exato] <airy-parametric> AiryAi(-(-1 * k)^(1/3) * x) * C1 + ...` + `nonzero(-k)` | `AiryAi[k^(1/3)*x]...` | idem: [−(−k)^(1/3)]³=k=λ_GT³ |
| `dsolve(D(y,x,2)==0,y)` | INTACTO | `[exato] <direct> C1 + C2 * x` | `C[1] + x*C[2]` ✓ | pin dedicado do degenerado (b) |
| `dsolve(D(y,x,2)+0*x*y==0,y)` | INTACTO | `[exato] <constcoef> exp(0 * x) * C1 + exp(0 * x) * C2 * x` | `C[1] + x*C[2]` | CAS separado; exp(0)=1 ⇒ família linear; NUNCA <airy-parametric> |
| `dsolve(D(y,x,2)±x*y==0,y)` | REGRESSÃO byte-a-byte | goldens 95/96 inalterados | — | formas literais ±1 seguem o caminho antigo |
| `dsolve(D(y,x,2)+2*x*y==0,y)` | RECUSA (escopo) | `<coefficient_unsupported_form>` | — | detector de borda exige K SIMBÓLICO (disciplina do detector vizinho); K racional ≠ ±1 reachable via API direta da lib COM prova — fora do escopo aprovado |
| `dsolve(D(y,x,2)+x^2*y==0,y)` | RECUSA preservada | `<coefficient_unsupported_form>` | — | P=x²·x não é proporcional a x com fator constante (derivação reprova) |

Nota histórica: a linha negativa do ITEM 1 acima (`dsolve(D(y,x,2)+k*x*y==0,y)` → recusa) foi
SUPERADA por aprovação explícita do dono neste passo (roadmap 4); o modo ParametricCoefficients
CONTINUA recusando coeficiente dependente de x (pin de lib preservado — o caso agora vive na
classe SpecialODE/Airy, não no modo paramétrico de coeficientes constantes). O golden do corpus
101 foi substituído pela digitação aprovada com justificativa no INDEX (mesmo padrão do corpus 69
na frente transcendentes).

### Contagens de gate (medidas)

- `symmath_math_quantico`: 61 verificações, 0 falhas (+18 pins novos; RED-first medido antes da
  implementação: 5 falhas nominais nos casos k-symbol/sinal-negativo/identidade).
- ctest raiz: 21/21 verdes. ui/build-adapter ctest: 127/127 verdes (124 anteriores + corpus
  112/113/114; expect do 101 atualizado com justificativa).
- tools/check_internal_strings.sh: verde. contract_core: 17 suítes / 1.400 verificações, 0 falhas.
