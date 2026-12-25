> **Status (revisão 2026-12-25, HEAD `32b52bad`):** especificação de conformidade (vereditos esperados); estado atual do motor está nos testes pinados, não nesta tabela de origem.

# 100 expressões para o CAS provar — especificação de conformidade

Origem: definição do usuário (2026-12-13), organizada por capítulos do livro.
Tags determinam o que o motor precisa:
- **[P]** polinomial puro — deve passar no `equivalent()` público de hoje.
- **[Q]** aritmética racional literal — também deve passar de hoje.
- **[R]** função racional — só prova com domínio (DEC-01 opção B); no `equivalent()` booleano
  atual continua `false` por contrato (D01/D04).
- **[√]** radicais — precisa de regras de radicais e, quando indicado, hipóteses (DEC-05).

## Cap. 1.9: Propriedades dos reais [P]
1. x*y - y*x == 0        2. x + y == y + x         3. x*y == y*x
4. (x+y)+z == x+(y+z)    5. (x*y)*z == x*(y*z)     6. x*(y+z) == x*y + x*z
7. (x+y)*z == x*z + y*z  8. x + 0 == x             9. x*1 == x
10. x + (-x) == 0        11. x*0 == 0              12. -(-x) == x
13. -(x+y) == -x - y     14. -(x-y) == y - x       15. (-1)*x == -x

## Cap. 1: Aritmética literal [Q]
16. 1/2 + 1/3 == 5/6     17. 3/4 - 1/6 == 7/12     18. (2/3)*(9/10) == 3/5
19. (1/2)/(3/4) == 2/3   20. (-3)*(-4) == 12       21. -5 + 8 == 3
22. (-2)^3 == -8         23. 2^(-3) == 1/8         24. 2^3 * 2^4 == 2^7
25. 0.1 + 0.2 == 0.3 (exato em ℚ; em double daria falso — teste de honestidade numérica)

## Cap. 2 e 3: Distributiva e termos semelhantes [P]
26. 2*(x+3) == 2*x + 6   27. 3*(2*x-1) - 6*x == -3   28. (x+1) + (x-1) == 2*x
29. 5*(x-2) - 3*(x-2) == 2*x - 4  30. 4*(x+2) - 2*(x-1) == 2*x + 10
31. -3*(x-4) == -3*x + 12  32. 2*(3*x+1) + 4*(x-2) == 10*x - 6
33. 7*x - 3*(x+1) == 4*x - 3  34. x + x + x == 3*x  35. 2*(a+b) - 2*b == 2*a

## Cap. 6: Polinômios [P]
36. (x+1)*(x-1) == x^2 - 1  37. (x+y)^2 == x^2 + 2*x*y + y^2
38. (x-y)^2 == x^2 - 2*x*y + y^2  39. (x+2)*(x+3) == x^2 + 5*x + 6
40. (2*x+1)*(x-3) == 2*x^2 - 5*x - 3  41. (x+1)^3 == x^3 + 3*x^2 + 3*x + 1
42. (x-1)^3 == x^3 - 3*x^2 + 3*x - 1  43. (x^2+x+1)*(x-1) == x^3 - 1
44. (a+b)*(a^2-a*b+b^2) == a^3 + b^3  45. (x+y+z)^2 == x^2+y^2+z^2+2*x*y+2*x*z+2*y*z
46. (x^2+3*x-2) + (2*x^2-x+5) == 3*x^2 + 2*x + 3  47. (5*x^2-3*x+1) - (2*x^2+x-4) == 3*x^2 - 4*x + 5
48. x^2*x^3 == x^5  49. (x^2)^3 == x^6  50. (x*y)^3 == x^3*y^3
51. (2*x)^4 == 16*x^4  52. (x+2)^2 - (x-2)^2 == 8*x
53. (x+y)^2 - (x-y)^2 == 4*x*y  54. (x+1)*(x+2)*(x+3) == x^3 + 6*x^2 + 11*x + 6
55. (x^2-1)*(x^2+1) == x^4 - 1

## Cap. 7: Fatoração (forma fatorada ≡ expandida) [P]
56. x^2 + 5*x + 6 == (x+2)*(x+3)  57. x^2 + x - 12 == (x+4)*(x-3)
58. 2*x^2 + 7*x + 3 == (2*x+1)*(x+3)  59. 6*x^2 - 5*x - 6 == (2*x-3)*(3*x+2)
60. x^2 - 49 == (x-7)*(x+7)  61. 4*x^2 - 12*x + 9 == (2*x-3)^2
62. x^3 + 8 == (x+2)*(x^2-2*x+4)  63. 8*x^3 + 1 == (2*x+1)*(4*x^2-2*x+1)
64. x^4 - 16 == (x-2)*(x+2)*(x^2+4)  65. 6*x^2 + 9*x == 3*x*(2*x+3)
66. x^3 + 2*x^2 + 3*x + 6 == (x+2)*(x^2+3) (agrupamento)
67. x*y + 2*x + 3*y + 6 == (x+3)*(y+2) (agrupamento)
68. x^4 - 5*x^2 + 4 == (x-1)*(x+1)*(x-2)*(x+2)
69. 2*x^3 - 8*x == 2*x*(x-2)*(x+2)
70. x^2 + 2*x*y + y^2 - 9 == (x+y-3)*(x+y+3)

## Cap. 3 a 5: Sistemas, retas e aplicações [P]
71. y - 3 - 2*(x-1) == y - 2*x - 1 (ponto-inclinação)
72. (2*x+3*y) - 2*(x+y) == y (eliminação)
73. 2*(x+y) + (x-y) == 3*x + y (eliminação)
74. 3*(2*y+1) - 2*y == 4*y + 3 (substituição)
75. (a+b)^2 - 2*a*b == a^2 + b^2 (Pitágoras/geometria)
76. (1/4)*x + (1/10)*(100-x) == (3/20)*x + 10 (mistura)
77. (r+2)*t - r*t == 2*t (movimento uniforme)
78. (x1-x2)^2 == (x2-x1)^2 (distância)

## Cap. 10: Completar quadrado [P]
79. x^2 + 6*x + 5 == (x+3)^2 - 4
80. x^2 - 8*x + 3 == (x-4)^2 - 13
81. 2*x^2 + 4*x + 5 == 2*(x+1)^2 + 3
82. x^2 + b*x == (x + b/2)^2 - b^2/4

## Cap. 8: Expressões racionais [R] — exigem domínio (DEC-01=B)
83. x/x == 1 [x≠0]           84. (x^2-1)/(x-1) == x + 1 [x≠1]
85. 1/x + 1/y == (x+y)/(x*y) [x≠0,y≠0]  86. x^5/x^2 == x^3 [x≠0]
87. (x^2+5*x+6)/(x+2) == x + 3 [x≠-2]   88. 1/x - 1/y == (y-x)/(x*y) [x≠0,y≠0]
89. (a/b)/(c/d) == (a*d)/(b*c) [b,c,d≠0]  90. 1/(x-1) + 1/(x+1) == 2*x/(x^2-1) [x≠±1]
91. (1+1/x)/(1-1/x) == (x+1)/(x-1) [x≠0,x≠1]  92. (x^2-4)/(x^2+4*x+4) == (x-2)/(x+2) [x≠-2]

## Cap. 9: Radicais e expoentes racionais [√]
93. sqrt(12) == 2*sqrt(3)   94. sqrt(8) + sqrt(18) == 5*sqrt(2)
95. (sqrt(2)+1)*(sqrt(2)-1) == 1  96. (sqrt(3)+sqrt(2))^2 == 5 + 2*sqrt(6)
97. 1/(sqrt(3)+1) == (sqrt(3)-1)/2 (racionalização)
98. sqrt(x)^2 == x [x ≥ 0]  99. sqrt(x)*sqrt(y) == sqrt(x*y) [x ≥ 0, y ≥ 0]
100. 8^(2/3) == 4

## Controles negativos (devem continuar false/ausência — contrato da casa)
- x/x == 1 sem condição → false (D01)
- 0*(1/x) == 0 sem condição → false (D04)
- (x+y)^2 == x^2 + y^2 → false
- sqrt(x^2) == x sem hipótese x≥0 → false
- sqrt(x)^2 == x sem hipótese x≥0 → false
- x^2 == x → false

## Observações da origem
- Cobertura esperada: ~78 das 100 passam só com o núcleo polinomial atual — conjunto ideal de
  regressão ESP32 (não exige decisão pendente).
- Item 25 é teste de honestidade numérica: 0.1+0.2==0.3 VERDADEIRO porque o CAS usa ℚ exato.
- Itens 93–97 dependem do tratamento de sqrt(n) em poly_canon (átomo opaco exige regra √n·√n=n —
  verificar no código antes de classificar).
