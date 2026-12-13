# Notas de design — UNIDADE 6: linha √-quadrática (L6 núcleo)

Objetivo: resolver as formas G&R 2.2xx (√(a+bx+cx²)) hoje MISSING na amostra:
SR-07 (2.02-14), SR-27 (2.242-1), SR-30 (2.01-17), SR-31 (2.01-18), SR-32 (2.01-19),
SR-34/35 (2.252-1). Provas já destravadas pelo provador de radicais (Unidade 3):
log(x+√Q) e arcsin confirmam por derivação via relação S²=b.

## Reconhecimento (estrutural, genérico)
Integrando = numer · Pow(Q, −1/2) com Q quadrático denso [C,B,A] lido pela camada canônica
(univariate_coeffs / canon_polynomial) e numer polinomial grau ≤ 1 (senão ausência honesta).

## Algoritmo (regra única, três subformas mecânicas)
1. Decompor N(x) = s·Q′(x) + r (álgebra linear exata 2×2 sobre racionais; Q′ = B + 2A·x).
   - parcela s·Q′·Q^{−1/2}: jacobiana estrutural → composite existente propõe 2s·√Q ✓ (sem prova nova);
   - parcela r·Q^{−1/2}: continua no passo 2.
2. Completar quadrados em FORMA ESTRUTURAL (lê termos do Add, como scaled_quadratic_denominator):
   - P_soma: Q = T + m·u², T>0, m=k² (raiz racional EXATA via rational_square_root), u afim
     (slope α): primitiva log(k·u + √Q)/(k·α). Verificação à mão: d = kα/√Q ✓.
   - P_sub:  Q = T − m·u² (mesmas condições): primitiva asin(k·u/√T)/(k·α). Diferença: kα/√Q ✓.
   - P_diff: Q = m·u² − T (= −(T − m·u²) reordenado): mesma fórmula log de P_soma ✓.
   √(B/A) irracional (m não-perfeito-quadrado) → AUSÊNCIA honesta (política fold_exact do módulo).
3. Todo candidato passa pelo oráculo oficial (pernas radiciais confirmam as formas log/asin).

## Casos esperados (amostra)
- 1/√(1−x²) → asin(x)            [SR-30, G&R 2.01-17]
- 1/√(x²+1) → log(x+√(x²+1))     [SR-31, G&R 2.01-18]
- 1/√(x²−1) → log(x+√(x²−1))     [SR-32, G&R 2.01-19]
- x/√(x²+1) → √(x²+1)            [SR-07, G&R 2.02-14 — só parcela s·Q′]
- 1/√(x²+2x+5) → log(x+1+√Q)     [SR-34: completar (x+1)²+4 → T=4,k=2,u=x+1 → log(2(x+1)+√Q)/(2·1)?
  atenção: u=afim com slope 1; forma P_soma com base u=x+1: log(2(x+1)+√Q)/2 ≡ log-form a constante —
  equivalência até constante é aceitável pro oráculo MAS golden_case exige forma canônica equivalente();
  preferir normalizar k·u com k=√m absorvido: se m=4,k=2: primitiva alternativa log(u+√Q) quando k=1…
  DECISÃO: emitir log(k·u+√Q)/(k·α) sempre; nos goldens usar equivalent() ou a MESMA forma.]
- x/√(x²+2x+5) → √Q − log(...)   [SR-35: parcela s·Q′ (s=½) + constante → log-form]
- x/√(1+x) → (2x/3−4/3)√(1+x)?   [SR-27: Q LINEAR (ax+b) — fora do escopo quadrático! Requer a variação
  afim já coberta por row_affine_power_reduce quando p=−1/2… verificar por que SR-27 ainda falta:
  affine-reduce exige split_improper(numer,base) — numer x grau 1 ≥ base grau 1 ✓ deveria disparar;
  INVESTIGAR antes de codar (pode ser colapso/ordem de linhas).]

## Riscos / notas
- Ordem de linhas: inserir row_sqrt_quadratic DEPOIS de row_rational e ANTES de row_composite no
  case Mul (recíprocas específicas primeiro), e no case Pow após row_rational (Pow puro sem numerador).
- Ausência honesta mantida para: A≠1 não-perfeito (√A irracional), m não-perfeito, numer grau≥2,
  duas bases sqrt distintas (território de normalização multi-radical — gap nomeado).
- Testes: goldens citando cada G&R acima + ausências com razão (x²/√(x²+1): numer grau 2 → redução
  completa/Hermite pendente; 1/(√(1+x)·(1+x)) : duas bases).