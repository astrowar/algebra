# Notas de design — UNIDADE 7: partes cíclico + normalizações mecânicas (reta final 80%)

Alvo (de docs/residual_inventory.md): SR-48/49, 59, 61, 62, 68–73, 75, 79 (+SR-86 investigate).
Projeção: 65 → ~76–77/89 (85–86%).

## 7a. PARTES CÍCLICO (trig-exp; G&R 2.66x)
Mecanismo em row_parts/integrate.cpp: quando a recursão de LIATE reencontra um integrando já
visto na trilha ATE ESCALA RACIONAL (I′ = q·I com q racional ≠ 1), resolve-se a equação linear:
  I原始 = uV − ∫V du  e  ∫(resto proporcional a I原始) = q·I原始
  ⇒ I原始 = (uV − R_constante...) / (1 − q)   [q≠1 sempre: q=1 seria ciclo sem dissipação].
Implementação proposed: em row_parts, ANTES de recursar em ∫V·du, verificar se ∫V·du é
proporcional (proportional_scale) ao integrando ORIGINAL e, nesse caso, montar:
  I = (u·V − s·I)/(1)... algebraicamente: I = uV − s·I ⇒ I(1+s) = uV ⇒ I = uV/(1+s),
onde s = escala com que ∫V·du = s·I. Exemplo e^x·sin x: u=sin x? DV=e^x → ∫V du = ∫e^x cos x;
segunda iteração detecta proporcionalidade com o original (−1·original via trail+escala) →
I = (sin x·e^x − (−1)·I)/... fechar símbolo a símbolo com trail armazenando o par (I_base, escala).
Risco médio; alternativa mais simples: linha dedicada para produto exp×Fn com coeficientes
rationais resolvendo o sistema 2×2 das duas iterações LIATE fixas (ainda genérico: vale para
qualquer par (exp(ax+b), Fn(kx+m)) por derivação simbólica das constantes). DECIDIR NA CODIFICAÇÃO.
Casos: SR-68/69 (1 volta), SR-70 (recorrência U5 + ciclo), SR-71 (produto-ângulo + ciclo),
SR-72/73 (partes repetidas grau↓ + ciclo).

## 7b. DISTRIBUIÇÃO DE RECÍPROCA (fold ou colapso canônico)
pow(Mul(f1..fn), k) com k INTEIRO NEGATIVO → Mul{pow(f1,k)..pow(fn,k)} (sound no domínio comum;
política idêntica à fusão de torre). Local provável: collapse_tower/canon (expoente inteiro).
Destrava SR-79: mul(1,pow(mul(log,x),-1)) vira pow(log,-1)*pow(x,-1) → composite kernel
(log x)^{-1} com jacobiana 1/x → log(log x) ✓.

## 7c. NORMALIZADOR PRODUTO-ÂNGULO-DUPLO (extensão de integ_trigpow)
Regras mecânicas (definições/triangulação adição, incondicionais):
- sen(u)·cos(v) → ½[sen(u+v) + sen(u−v)];  cos(u)·cos(v) → ½[cos(u−v)+cos(u+v)];
  sen(u)·sen(v) → ½[cos(u−v)−cos(u+v)]  (nas bases Sen/Cos apenas; hiperbólicas análogas opcional).
- pow(sin u,2)·pow(cos u,2) → via piragráfica+já coberto pela cadeia de renormalização.
Aplicar como REGRA DE REESCRITA candidata no integrate_node (retry com integrando reescrito;
oráculo confirma contra o ORIGINAL — segurança preservada). Casos: SR-59, SR-62; alimenta 71.

## 7d. CONVERSÃO DEFINICIONAL Hiperbólica→exp (SR-48/49)
sinh u=(e^u−e^{−u})/2, cosh u=(e^u+e^{−u})/2 como regra MECÂNICA de pré-reescrita (retry+candidato,
mesmo padrão de 7c). cosh−sinh = e^{−u} ⇒ integrando algébrico-exponencial → linhas existentes.
Cuidado: equivalente/identidades já tratam exp atoms; prova deve fechар por RatZ/poly_canon.

## 7e. IBP-alone para potências de log/inversas (SR-75)
ibp_alone_row hoje exige nó Fn direto; estender para Pow(Fn(Log|ArcTan|ArcSin|ArcCos), n≥1):
u = esse_pow, dv = dx. ∫log²x fecha em 2 iterações LIATE existentes (remainder vira potência).

## 7f. tan²/tanh² (SR-61, decide na codificação)
Candidato: reescrita tan→sin/cos (já existe tangent_quotient_rule no motor) aplicada como
pré-reescrita candidate; pow(sin/cos,2) cai na piragráfica U5. Se a prova não fechar, gap honesto.

## Ordem de implementação e portões
7b (barato) → 7e (barato) → 7d → 7c → 7a (mais caro). Cada sub-lote: goldens citando G&R +
ausências honestas + portões (ctest/function_length/module_budget) + ciclo QC com revisor.