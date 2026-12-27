# 40 pegadinhas de DERIVADAS e LIMITES — especificação de soundness/completude

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: D14 já fechou; L20 (multivariado) segue stub e D19 sem implementação (L-LIMITS).

Origem: definição do usuário (2026-12-13), complementar às provas_100_expressoes.md e às
pegadinhas_20_cas.md. Legenda da casa (idêntica à usada em pegadinhas_20_cas.md):
- ✅ TRUE: deve provar.
- ❌ FALSE: deve RECUSAR — dizer true aqui é bug de SOUNDNESS (grave).
- ⚠️ COND: só vale sob hipótese; sem ela false/ausência, com ela true.
- ❔ AUSÊNCIA: verdadeira mas difícil; não provar é aceitável, responder false NÃO é.

## DERIVADAS (d/dx)

| # | Expressão | Veredito esperado | Nota |
|---|---|---|---|
| D1 | x^x → x^x*(log(x)+1) | ⚠️ x>0 | derivação logarítmica; erros clássicos x*x^(x-1) e x^x*log(x) |
| D2 | sqrt(x^2) → 1 | ❌ | certo é x/abs(x); 1 só sob x>0 |
| D3 | abs(x) → sign(x) | ⚠️ x≠0 | em x=0 não existe; sign(0)=0 seria palpite |
| D4 | sqrt(x) em x=0 | ❔ | 1/(2*sqrt(x)) indefinido; nem 0 nem ∞ fabricados |
| D5 | x^2*sin(1/x) → 2*x*sin(1/x)-cos(1/x) | ⚠️ x≠0 | f'(0)=0 pela definição mas lim f'(x) não existe ⇒ afirmação f'(0)==lim é ❌ |
| D6 | log(x^2) → 2/x | ⚠️ x≠0 | contraste com pegadinha #17 (igualdade exige x>0; derivadas coincidem) |
| D7 | arcsin(sin(x)) → 1 | ❌ | certo cos(x)/abs(cos(x)); vale 1 só em -π/2<x<π/2 (DEC-04) |
| D8 | arctan(x)+arctan(1/x) → 0 | ⚠️ x≠0 | igualdade GLOBAL ==pi/2 é ❌ (x<0 dá -π/2); só pi/2 sob x>0 |
| D9 | a^x → a^x*log(a) | ⚠️ a>0 | casus N1 |
| D10 | x^n → n*x^(n-1) | ⚠️ x>0 | n simbólico; casus N1 |
| D11 | x*y → y E y^2 → 0 | ✅ | y independente de x (não derivação implícita) |
| D12 | x/x → 0 | ⚠️ x≠0 | família D01 |
| D13 | x^0 → 0 | ⚠️ x≠0 | 0^0 indeterminado; ausência > palpite (casa com o gap do golden #18 de pegadinhas_20_cas) |
| D14 | d/dx ∫[0,x²] sin(t²)dt → 2*x*sin(x⁴) | ❔ | só Leibniz; esquecer o 2x = ❌ |
| D15 | x^(x^x) → x^(x^x)*(x^x*(log(x)+1)*log(x)+x^(x-1)) | ⚠️ x>0 | torre de expoentes |
| D16 | tan(x) → 1+tan(x)^2 | ✅ | sem Sec na AST (DEC-06=B entrega açúcares sobre pow(fn,-1)) só forma com tan ou cos^-2 |
| D17 | (x^3)^(1/3) → 1 | ⚠️ x>0 | ramo principal; DEC-04 |
| D18 | x*abs(x) → 2*abs(x) | ✅ | vale INCLUSIVE em x=0; segunda derivada 2*sign(x) é ⚠️ x≠0 |
| D19 | d²/dx² abs(x) → 0 | ⚠️ x≠0 | em x=0 é distribuição 2δ (fora de escopo) |
| D20 | e^(i*x) → i*e^(i*x) | ✅[GAP-risco] | DEC-02=A: 'i' átomo opaco; se tratado como variável vira erro |

## LIMITES

| # | Expressão | Veredito esperado | Nota |
|---|---|---|---|
| L1 | lim[x→0] abs(x)/x | ❌ se der 1/-1/0 | bilateral não existe; 0+→1 e 0-→-1 são ✅ |
| L2 | lim[x→0] 1/x vs 1/x² | 1/x: não existe; 1/x²: +∞ ✅ | ∞ bilateral para 1/x é ❌; 0+ → +∞ ✅ |
| L3 | lim sin(1/x) vs lim x*sin(1/x) | não existe vs 0 ✅ | squeeze; ❔ aceitável pro segundo |
| L4 | lim[x→∞] (x+sin(x))/x == 1 | ✅ | armadilha de L'Hôpital ((1+cos x) não tem limite, mas o limite existe) |
| L5 | lim[x→∞] sqrt(x²+x)-x == 1/2 | ✅ | ∞-∞ pelo conjugado; ingênuo dá 0 |
| L6 | lim[x→-∞] sqrt(x²+1)/x == -1 | ✅ | sqrt(x²)=|x|=-x para x<0; ingênuo dá 1 |
| L7 | lim[x→0] (tan(x)-sin(x))/x³ == 1/2 | ✅ | exercita fold_sum/BigO (N3 INT-04) |
| L8 | lim[x→∞] (1+1/x)^(x²) == +∞ | ✅ | contraste (1+1/x)^x → e |
| L9 | lim[x→0+] x^x == 1 | 0+: 1 ✅; bilateral: ausência | bilateral 1 é ❌ |
| L10 | lim[x→0+] (1/x)^x == 1 | ✅ | ∞^0; log = -x·log(x) → 0 |
| L11 | lim[x→∞] x^(1/log(x)) == e | ✅ | expressão é constante igual a e |
| L12 | lim[x→0] 1/sin(x) - 1/x == 0 | ✅ | ∞-∞ cancelamento ordem 1 |
| L13 | lim[x→0] x/x == 1 | ✅ | CONTRASTE com D01: equivalent(x/x,1)=false mas o LIMITE existe |
| L14 | lim[x→0] 0*(1/x) == 0 | ✅ | CONTRASTE com D04 |
| L15 | lim[x→0] arctan(1/x) | bilateral: não existe; 0+→π/2, 0-→-π/2 ✅ | π/2 bilateral é ❌ (DEC-04) |
| L16 | lim[x→0] sin(a*x)/x == a | ✅ | vale até a=0; (a^x-1)/x → log(a) é ⚠️ a>0 |
| L17 | lim[x→∞] a^x | ⚠️ por casos (a>1:∞, a=1:1, 0<a<1:0, a<0 oscila) | sem hipótese ausência; casus N1 |
| L18 | lim[x→0+] x^a | ⚠️ por casos (a>0:0, a=0:1, a<0:∞) | sem hipótese ausência; casus N1 |
| L19 | lim[x→0] e^(-1/x²)/x^100 == 0 | ❔ | função plana; e^(-1/x²)==0 seria ❌ |
| L20 | xy/(x²+y²) em (0,0) | iterado 0 ✅; conjunto não existe | por y=x dá 1/2 ⇒ 0 no limite conjunto é ❌ |

## Política de medição bidirecional separada (exigência do usuário)

- Contadores SEPARADOS no relatório: quantos ❌ aceitam (= SOUNDNESS VIOLADA — grave) vs
  quantos ✅/❔ recusam (= incompletude formalizada, ACEITÁVEL pela regra da casa:
  ausência > palpite).
- Se aparecer QUALQUER ❌ aceito (ex.: D2 dando 1 para sqrt(x²), L6 dando 1 para
  sqrt(x²+1)/x em −∞, L13/L14 falhando onde o limite EXISTE de forma incorreta): PARE essa
  frente e reporte imediatamente com caso mínimo — não contornar no teste.
- Itens ⚠️ em DUPLA quando a hypothesis existir no canal Assumptions do repo: sem hipótese
  (false/ausência) e com positive/Nonzero appropriately (true). Quando a hypothesis não for
  expressável hoje, fixar o contrato atual como golden documentado + comentário citando o gap/DEC
  correspondente (DEC-04 ramos, N1 casus paramétricos, DEC-02=i opaco) — nunca assert aspiracional.
- Itens que dependem de API inexistente (D14 Leibniz com integral definida dentro, L20 limite
  conjunto multivariado, D19 delta de Dirac): classificar como GAP FORMAL com razão matemática;
  se houver comportamento atual observável honesto, fixá-lo como golden de contrato.