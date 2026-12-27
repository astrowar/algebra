# 20 pegadinhas para o CAS — especificação de soundness/completude

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: DEC-04 já fechou; DEC-02 (`i` opaco) e desaninhamento seguem abertos (L-DEC02).

Origem: definição do usuário (2026-12-13), complementar às provas_100_expressoes.md.
Vereditos esperados:
- ✅ TRUE: deve provar.
- ❌ FALSE: deve RECUSAR — dizer true aqui é bug de SOUNDNESS (grave).
- ⚠️ COND: só vale sob hipótese; sem ela false/ausência, com ela true.
- ❔ AUSÊNCIA: verdadeira mas difícil; não provar é aceitável, responder false NÃO é.

| # | Expressão | Esperado | Pegadinha |
|---|---|---|---|
| 1 | x^4+4*y^4 == (x^2+2*x*y+2*y^2)*(x^2-2*x*y+2*y^2) | ✅ | Sophie Germain; parece "soma de potências não fatora" |
| 2 | (a^2+b^2)*(c^2+d^2) == (a*c-b*d)^2+(a*d+b*c)^2 | ✅ | Brahmagupta–Fibonacci; quatro símbolos, cancelamentos cruzados |
| 3 | (x+1)^3 == x^3+1+3*x*(x+1) | ✅ | Parece errada, mas 3x(x+1)=3x²+3x fecha |
| 4 | sqrt(5-2*sqrt(6)) == sqrt(3)-sqrt(2) | ✅ | Desaninhamento; exige √n·√n=n e checagem de sinal |
| 5 | sqrt(5-2*sqrt(6)) == sqrt(2)-sqrt(3) | ❌ | Sinal trocado; RHS negativo, sqrt nunca é negativo |
| 6 | cbrt(2+sqrt(5))+cbrt(2-sqrt(5)) == 1 | ❔ | Verdadeira (a³+3a−4=0) com raiz REAL de negativo; nunca false |
| 7 | (x-y)^3 == (y-x)^3 | ❌ | Expoente ímpar: certo é == -(y-x)^3; contraste com o nº 78 anterior (par) |
| 8 | x^3-y^3 == (x-y)*(x^2+y^2) | ❌ | Falta x*y no segundo fator |
| 9 | 2^3^2 == 512 | ✅ | ^ associativo à DIREITA (2^9, não 64) |
| 10 | (-2)^2 == -2^2 | ❌ | Precedência: -2^2 = -(2^2) = -4 ≠ 4 |
| 11 | (-8)^(1/3) == -2 | ❌ | Ramo principal: 1+i√3; só true se raiz real documentada (DEC-04) |
| 12 | ((-1)^2)^(1/2) == (-1)^(2*(1/2)) | ❌ | (a^b)^c=a^(bc) falsa em geral: esquerda 1, direita −1 |
| 13 | arcsin(sin(pi)) == pi | ❌ | Valor é 0 pelo intervalo principal; ==0 depende sin(pi)=0 (TRG-03) |
| 14 | arctan(tan(x)) == x | ❌ | Assimétrica: tan(arctan x)=x é ✅ incondicional; inversa depende de ramo |
| 15 | sqrt(x^2) == x | ⚠️ | Com x≥0; sem hipótese o certo é abs(x) |
| 16 | sqrt(-1)*sqrt(-1) == sqrt((-1)*(-1)) | ❌ | Esquerda −1, direita 1; √a·√b=√(ab) exige a,b≥0 |
| 17 | log(x^2) == 2*log(x) | ⚠️ | Exige x>0; x<0 pede 2·log\|x\| |
| 18 | x^0 == 1 | ⚠️ | Exige x≠0; 0^0 indeterminado — ausente > fabricado |
| 19 | (x+i)*(x-i) == x^2+1 | ✅[GAP] | i átomo opaco hoje (DEC-02=A): false por limitação, não falsidade — marcar [GAP] |
| 20 | (10^20+1)-10^20 == 1 | ✅ | Estoura 64 bits e double; só aritmética exata acerta — MAIS RELEVANTE P/ ESP32 |

## Política de medição (do usuário)
- Medir as duas direções SEPARADAMENTE: true nos ❌ = unsound (grave); false nos ✅/❔ = incompleto (aceitável pela regra da casa).
- Itens 11–14: veredito definido só após DEC-04 — fixar contrato de ramos como golden documentado no teste.
- Itens 15/17/18: testar em DUPLA — sem hipótese (false/ausência esperado) e com positive/x≥0 (true esperado).
- Item 20: se passar em host x86 e falhar no dispositivo, há diferença de largura de inteiro — rodar a comparação embarcada.
- Itens 4/5/6 dependem do tratamento de sqrt/cbrt em poly_canon; átomos opacos ⇒ nenhum dos três passa (classificar como gap até regra existir).
