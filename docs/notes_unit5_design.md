# Notas de design — UNIDADE 5: reduções por recorrência (potências de trig/hiperbólicas)

Gatilho: amostra G&R trig-powers 6/14 e hyperbolic 5/13 travam em potências n≥2.
Nada de lookup: fórmulas de RECORRÊNCIA clássicas (mecânicas, citadas na tabela):

## Recorrências (base para a linha row_power_reduction)
- ∫sinⁿu dx = −(sinⁿ⁻¹u·cos u)/n + ((n−1)/n)·∫sinⁿ⁻²u dx   (G&R 2.511-2/3 família; pagina_0201)
- ∫cosⁿu dx = +(cosⁿ⁻¹u·sen u)/n + ((n−1)/n)·∫cosⁿ⁻²u dx   (G&R 2.512; pagina_0202)
- ∫sinhⁿu dx = +(sinhⁿ⁻¹u·cosh u)/n − ((n−1)/n)·∫sinhⁿ⁻²u dx (G&R 2.414; pagina_0160)
- ∫coshⁿu dx = +(coshⁿ⁻¹u·sinh u)/n + ((n−1)/n)·∫coshⁿ⁻²u dx (G&R 2.414)
Base: n=1 cai nas linhas existentes (Fn linear); n=0 constante. Terminação por n decrescente.
Também serve para expoentes ÍMPARES (reduz até n=1 sem identidade nenhuma) e PARES (reduce até
n=0 usando a prova pitagórica).

## Dependência de prova (oracle)
- casos ímpares: derivada estrutural casa SEM identidades extras ✓
- pares: exige cos²→1−sin² (JÁ existe pythagorean_rule) e cosh²→1+sinh²
  (FALTA — extensão de ~8 linhas em src/internal/trig_identities.cpp pythagorean_rule).
- tan²/tanh² exigem sec²/sech² (kind inexistente) → gap honesto documentado (SR-47/61).

## Afins
u=ax+b: recursão em u; divisão final pelo slope (padrão das linhas lineares existentes).

## Casos da amostra destravados (estimativa)
SR-38 sinh², SR-39 sinh³, SR-40 sinh⁴, SR-42 cosh², SR-43 cosh³ (hyperbolic +5)
SR-52 sin², SR-53 sin³, SR-54 sin⁴, SR-55 cos², SR-56 cos³, SR-59 sin²cos²(?) (trig +5..6)
→ projeção: 58–59/89 ≈ 65–66%

## Riscos
- equivalente() precisa fechar cos²↔1−sin² DENTRO de somas grandes — validar com probe antes
  de implementar a linha (provar que d[(x−sin x·cos x)/2] ≡ sen²x passa).
- function_length ≤30: extrair helper de recorrência para integ_detail ou novo arquivo privado.