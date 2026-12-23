# tmp/cot_sech_progress.md — missão cot/sech (D1+D2): estado, medições e plano ADIADO

## Estado entregues (pins em tests/integration_campaign_test.cpp, grupo campanha_cot_sech_dono)

| caso do dono | estado pós-fix | saída medida |
|---|---|---|
| intg(1/tan(x),x) | FECHOU (D2a) | log(sin(x)) + C, cond nonzero(sin(x)) (GT Wolfram: Log[Sin[x]]) |
| intg(tan(x)^(-1),x) | FECHOU | mesma rota definicional (forma-canônica Pow) |
| intg(1.0/(tan(x)),x) | FECHOU | MESMA primitiva byte-a-byte de 1/tan(x) — decimal exato dobra p/ 1 (lei da casa) |
| intg(cot(2x) via 1/tan(2x),x) | FECHOU | ½·log(sin(2x)) + C — afim herdado sem regra nova (espelho arq-coth ∫3coth(3x)) |
| intg(1.0/(tanh(x)),x) (caso a) | REGRESSÃO POSITIVA pinada | log(sinh(x)) + C |
| cosh(x)/sinh(x) (=coth definicional) | REGRESSÃO pinada | log(sinh(x)) + C (GT: Log[Sinh[x]]) |
| D1: toda recusa imediata nomeada | CORRIGIDO | intg(exp(x^2),x) → <no_verified_primitive> (antes cru) |
| 1/cosh² variante (caso c) | já fechava | tanh(x) + C (row_sech_squared intacta) |
| intg(1/cosh(x),x) (caso c) | [ADIADO COM PLANO] | recusa honesta agora NOMEADA <no_verified_primitive>; matemática: GT Integrate[Sech[x],x]=2*ArcTan[Tanh[x/2]] ≡ 2·arctan(eˣ)+C até constante |

## Causa-raiz D1 (documentada no commit)
classify_primitive_failure() (src/calculus/integrate.cpp) devolvia IntegrationRefusal::None para
TUDO fora da família quadrática-paramétrica; o adapter (ui/adapter/symmath_adapter.cpp integrate_one)
só publica qualifier quando r.refusal != None ⇒ 'recusado: operacao nao suportada' CRUA. Correção:
fallback NoVerifiedPrimitive (valor EXISTENTE do enum — zero churn append-only; literal canônico já
em integration_refusal_name()). Efeito colateral combinado com repl-corpus-mais: expect do corpus
11_intg_recusa_nao_elementar ganha <no_verified_primitive> (ele re-grava).

## Por que ∫sech ficou ADIADO (medições desta sessão, sondas tmp/cot_probe*.cpp)
1. O CÁLCULO geral funciona: substituição u=e^(ax+b) pelas definições puras sinh=(u−1/u)/2,
   cosh=(u+1/u)/2, tanh=(u²−1)/(u²+1); jacobiana dx=du/(a·u); together()+apart() reduzem
   ((u+u⁻¹)/2)⁻¹·u⁻¹ a racional limpo em u (=2/(u²+1)); machinery vigente fecha em u-space:
   MEDIDO intg(u·(½u³+½u)⁻¹, u) = 2·arctan(u)+C.
2. O PORTÃO DE PROVA barra a PUBLICAÇÃO: confirmed_antiderivative compara d/dx(2·arctan(eˣ)) com
   1/cosh(x) nas cinco pernas vigentes (expr_equal / equivalent / canon_rat_functions_equal /
   radical_forms_equal / power_basis_equal) e nenhuma alcança a identidade:
   - fold_exact(mul(1/2, pow(exp(x),-1))) REBOBINA para mul(1/2, exp(-x)) — a forma
     "potência de exp" não sobrevive à normalização canônica;
   - canon_rat_functions_equal trata exp(x) e exp(-x) como átomos INDEPENDENTES — falta
     eˣ·e⁻ˣ=1 (lei e^{a+b}=e^a·e^b no monômio), que vive em internal/poly_canon (território de
     outros agentes; coordenação necessária antes de tocar).
3. House rule "sem prova nada publicado" ⇒ linha removida do despacho (código preservado no desenho
   do bloco-comentário em src/calculus/integrate.cpp junto ao ponto de inserção histórico).
   Recusa permanece honesta — e agora NOMEADA gracias ao D1.

## Plano de desbloqueio (próxima missão)
Opção A (preferida): na camada de monômios de poly_canon, relação para pares exp(k·x)/exp(m·x) da
mesma família linear (normalizar exp(-x) como recíproco do átomo exp(x)); transforma este ADIADO
em fechamento sem tocar a matemática acima. Opção B: segundo verificador de identidades
exponenciais em calc_detail (perna seis do confirmed_antiderivative) usando a mesma relação.
Com GT pronto: Integrate[Sech[x],x]=2*ArcTan[Tanh[x/2]]; Integrate[Csch[x],x]=Log[Tanh[x/2]].

## Fatia ui coordenada (repl-corpus-mais aplica; spec enviado por agent_send)
Catálogo coth/sech/csch em ui/src/parser.c + alias definicional em symmath_adapter convert_fn
(padrão [LN-ALIAS]): coth(x)→cosh(x)/sinh(x), sech(x)→1/cosh(x), csch(x)→1/sinh(x).