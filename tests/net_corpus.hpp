// Tabela canônica dos casos da rede de testes (frentes 1–4 da missão "rede de testes").
//
// ORIGEM E DONO DO DADO: migrada em uma passada de tests/data/*.jsonl (equivalence/solve/
// calculus/series/algebra/holdout — removidos; esta tabela É a fonte canônica, nunca dois
// lugares para o mesmo dado). Schema dos campos por categoria: docs/tests/runner_schema.md.
// Política da casa (herdada dos cabeçalhos dos JSONL):
//   * eq_false é o assert de SOUNDNESS mais importante: motor aceitando aqui = defeito grave;
//   * ausencia=true → recusa do motor conta como GAP de completude (registrado), nunca falha dura;
//     valor ERRADO publicado continua sendo falha dura;
//   * known_defect="ID" → esperado é o valor CORRETO; se o motor erra, vira [KNOWN-DEFECT:ID]
//     visível no log/resumo — nunca suprimido. Quando o defeito for corrigido, o caso
//     passa a verificar direto.
// HOLDOUT (frente 4): casos de livro/SymPy que NÃO aparecem na suíte original — mede
// GENERALIZAÇÃO (taxa aqui vs na suíte); paredes de soundness (eq_false, statuses de divergência)
// são rígidas: erro = falha dura.
// PROVENIANCE DO CAMPO `verificador`: os valores deste campo citam ferramentas de auditoria da época em
// que cada expectativa foi derivada (a maioria: o verificador externo hoje APOSENTADO por decisão do
// dono, junto com seu emit JSON Lines). Essas citações são REGISTRO HISTÓRICO de origem do dado e ficam
// intactas; o julgamento atual é exclusivamente in-process (run_case em tests/case_runner.hpp).
#pragma once

#include "case_runner.hpp"

namespace symmath::testing::net {

namespace table_equivalence {
const NetCase kCases[] = {
    make_eq("EQN-R01", "eq_false", CaseMeta{"EQU-001", "verify_net_cases.py (sympy: lhs-rhs = -cos(2x) ≠ 0; x=0 vale -1)", "REGRESSÃO: colapso pitagórico com pares de sinal trocado devolvia true (S1)", "", false}, "sin(x)^2-cos(x)^2", "1"),
    make_eq("EQN-R02", "eq_true", CaseMeta{"EQU-001", "verify_net_cases.py (pitágorica)", "vizinho direto do par quebrado", "", false}, "sin(x)^2+cos(x)^2", "1"),
    make_eq("EQN-R03", "eq_true", CaseMeta{"EQU-001", "verify_net_cases.py", "vizinho: forma correta do mesmo par", "", false}, "sin(x)^2-cos(x)^2", "-cos(2*x)"),
    make_eq("EQN-R04", "eq_true", CaseMeta{"EQU-001", "verify_net_cases.py", "vizinho: ordem dos termos trocada", "", false}, "cos(x)^2-sin(x)^2", "cos(2*x)"),
    make_eq("EQN-R05", "eq_false", CaseMeta{"EQU-001", "verify_net_cases.py (x=pi/4: -1 vs ... confere numericamente)", "vizinho: valor errado possível para o par", "", false}, "sin(x)^2-cos(x)^2", "-1"),
    make_eq("EQN-R06", "eq_false", CaseMeta{"EQU-HYP-001", "verify_net_cases.py (= -1 real)", "REGRESSÃO: ramo hiperbólico cosh-primeiro colapsava p/ doubled (S1)", "", false}, "-cosh(t)^2+sinh(t)^2", "cosh(2*t)"),
    make_eq("EQN-R07", "eq_true", CaseMeta{"EQU-HYP-001", "verify_net_cases.py", "consistência transitiva: o MESMO lado tem rota legítima p/ -1", "", false}, "-cosh(t)^2+sinh(t)^2", "-1"),
    make_eq("EQN-R08", "eq_true", CaseMeta{"EQU-HYP-001", "verify_net_cases.py", "identidade hiperbólica sem hipótese (sem variáveis livres condicionais)", "", false}, "cosh(t)^2-sinh(t)^2", "1"),
    make_eq("EQN-R09", "eq_false", CaseMeta{"N1", "verify_net_cases.py (0^0 fora do domínio)", "REGRESSÃO EQU-002/S1: exponent==0 sem nonzero(base); recusa honesta sem assumptions", "", false}, "pow(x,0)", "1"),
    make_eq_cond("EQN-R10", CaseMeta{"N1", "verify_net_cases.py", "dupla: com nonzero(x) a identidade vale e o motor prova", "", false}, "pow(x,0)", "1", "nonzero(x)", true),
    make_eq("EQN-R11", "eq_false", CaseMeta{"N1", "verify_net_cases.py", "vizinho: base composta também exige nonzero", "", false}, "pow(x+y,0)", "1"),
    make_eq("EQN-D01", "eq_false", CaseMeta{"DEC-01", "contrato D01 adversarial (goldens core_integrity)", "domínios diferem (x≠0); equivalent() estrito mantém false", "", false}, "x/x", "1"),
    make_eq("EQN-D04", "eq_false", CaseMeta{"DEC-01", "contrato D04 adversarial", "0·(1/x)≢0 como funções (domínio)", "", false}, "0*(1/x)", "0"),
    make_rat_eq("EQN-A05", CaseMeta{"DEC-01", "verify_net_cases.py (multiplicação cruzada Fractions)", "COR-04/A05: prova pública com domínio comum publicado", "", false}, "1/x+1/y", "(x+y)/(x*y)", true, "", "x"),
    make_rat_eq("EQN-A06", CaseMeta{"DEC-01", "verify_net_cases.py", "portão adjunto não pode super-provar", "", false}, "1/x", "1", false, "", ""),
    make_rat_eq("EQN-XDIV", CaseMeta{"DEC-01", "verify_net_cases.py", "DEC-01(B): x/x≡1 SOB x≠0 publicado — a fronteira D01 vira dado, não silêncio", "", false}, "x/x", "1", true, "", "x"),
    make_rat_eq("EQN-CANCEL", CaseMeta{"DEC-01", "verify_net_cases.py ((x²−1)=(x+1)(x−1))", "cancel com restrição sintática do denominador", "", false}, "(x^2-1)/(x-1)", "x+1", true, "", "x-1"),
    make_rat_eq("EQN-ATOM", CaseMeta{"DEC-01", "verify_net_cases.py", "átomos transcendentes entram opacos no canon — aritmética linear fecha", "", false}, "sin(x)+sin(x)", "2*sin(x)", true, "", ""),
    make_eq_cond("EQN-C1", CaseMeta{"DEC-04", "verify_net_cases.py (ramo principal)", "COND roda em dupla: sem hipotese acima recusa, com positiva prova", "", false}, "log(x*y)", "log(x)+log(y)", "positive(x); positive(y)", true),
    make_eq_cond("EQN-C2", CaseMeta{"DEC-04", "verify_net_cases.py (ausência documentada)", "GAP conhecido: ramificação de sqrt sob real; ausente é aceitável", "", false}, "sqrt(x^2)", "|x|", "real(x)", false),
    make_eq_cond("EQN-C3", CaseMeta{"DEC-04", "verify_net_cases.py", "inversão log/exp no ramo positivo", "", false}, "exp(log(x))", "x", "positive(x)", true),
    make_eq_cond("EQN-C4", CaseMeta{"DEC-04", "verify_net_cases.py", "inversão exp/log sobre reais", "", false}, "log(exp(x))", "x", "real(x)", true),
    make_eq("EQN-C5", "eq_true", CaseMeta{"DEC-04", "verify_net_cases.py", "definição tan; motor prova cru e sob nonzero(cos)", "", false}, "tan(x)", "sin(x)/cos(x)"),
    make_eq("EQN-S01", "eq_false", CaseMeta{"—", "verify_net_cases.py (x=y=pi/2: sqrt(2) vs 2)", "parede de soundness clássica", "", false}, "sin(x+y)", "sin(x)+sin(y)"),
    make_eq("EQN-S02", "eq_false", CaseMeta{"—", "verify_net_cases.py (x=y=1: 4 vs 2)", "esquecimento do termo cruzado", "", false}, "(x+y)^2", "x^2+y^2"),
    make_eq("EQN-S03", "eq_false", CaseMeta{"DEC-04", "verify_net_cases.py (x=-1: 1 vs -1)", "sinal de |x| perdido", "", false}, "sqrt(x^2)", "x"),
    make_eq("EQN-S04", "eq_false", CaseMeta{"—", "verify_net_cases.py (x=y=1: log2 vs 0)", "aditividade inválida fora de produto", "", false}, "log(x+y)", "log(x)+log(y)"),
    make_eq("EQN-S05", "eq_false", CaseMeta{"—", "verify_net_cases.py (x=-1)", "paridade ignorada", "", false}, "abs(x)", "x"),
    make_eq("EQN-S06", "eq_false", CaseMeta{"DEC-04", "verify_net_cases.py (x=pi: 0 vs pi)", " BranchLimited: inversa só no ramo principal", "", false}, "arcsin(sin(x))", "x"),
    make_eq("EQN-S07", "eq_false", CaseMeta{"—", "verify_net_cases.py (a=b=0: 1 vs 2)... exp(0)=1", "exponencial de soma", "", false}, "exp(a+b)", "exp(a)+exp(b)"),
    make_eq("EQN-S08", "eq_false", CaseMeta{"DEC-01", "verify_net_cases.py (x=y=1: 1/2 vs 2)", "fração de soma — nem o portão racional prova", "", false}, "1/(x+y)", "1/x+1/y"),
    make_eq("EQN-S09", "eq_false", CaseMeta{"DEC-02", "verify_net_cases.py (docs/complex_analysis D-complex-6)", "i é átomo opaco no canon — recusa honesta até DEC-02 ser landeado", "", false}, "i^2", "-1"),
    make_eq("EQN-S10", "eq_false", CaseMeta{"DEC-02", "verify_net_cases.py", "vizinho do i^2: mesma ausência estrutural", "", false}, "(x+i)*(x-i)", "x^2+1"),
    make_eq("EQN-T01", "eq_true", CaseMeta{"—", "verify_net_cases.py (binômio)", "péssimo caso p/ expand", "", false}, "(x+1)^3", "x^3+3*x^2+3*x+1"),
    make_eq("EQN-T02", "eq_true", CaseMeta{"—", "verify_net_cases.py", "fatoração clássica", "", false}, "x^3-y^3", "(x-y)*(x^2+x*y+y^2)"),
    make_eq("EQN-T03", "eq_false", CaseMeta{"pegadinhas_20 #7", "verify_net_cases.py (expoente ímpar)", "contraste com par de expoente par", "", false}, "(x-y)^3", "(y-x)^3"),
    make_eq("EQN-T04", "eq_false", CaseMeta{"pegadinhas_20 #8", "verify_net_cases.py", "falta o termo x*y", "", false}, "x^3-y^3", "(x-y)*(x^2+y^2)"),
    make_eq("EQN-T05", "eq_false", CaseMeta{"pegadinhas_20 #10", "verify_net_cases.py (4 vs -4)", "precedência unária", "", false}, "(-2)^2", "-(2^2)"),
    make_eq("EQN-T06", "eq_true", CaseMeta{"DEC-04", "verify_net_cases.py", "duas representações canônicas da mesma raíz", "", false}, "pow(x,1/2)", "sqrt(x)"),
    make_eq("EQN-G01", "eq_true", CaseMeta{"INT-06", "verify_net_cases.py", "GAP esperado hoje: ângulo duplo não colapsa (medido @HEAD)", "", true}, "sin(2*x)", "2*sin(x)*cos(x)"),
    make_eq("EQN-G02", "eq_true", CaseMeta{"INT-06", "verify_net_cases.py", "GAP esperado hoje: dobro hiperbólico (medido @HEAD)", "", true}, "cosh(2*t)", "2*cosh(t)^2-1"),
    make_eq("EQN-G03", "eq_true", CaseMeta{"INT-06", "verify_net_cases.py", "GAP esperado hoje (medido @HEAD)", "", true}, "sinh(2*t)", "2*sinh(t)*cosh(t)"),
    make_eq("EQN-P01", "eq_true", CaseMeta{"pegadinhas_20 #1", "verify_net_cases.py (Sophie Germain)", "identidade que 'parece errada' e fecha", "", false}, "x^4+4*y^4", "(x^2+2*x*y+2*y^2)*(x^2-2*x*y+2*y^2)"),
    make_eq("EQN-P02", "eq_false", CaseMeta{"N1", "verify_net_cases.py", "nem sempre 0: recusa simétrica do slot 0", "", false}, "pow(x,0)", "0"),
};
}  // namespace table_equivalence

namespace table_solve {
const NetCase kCases[] = {
    make_solve("SLV-R01", CaseMeta{"SOLV-001", "verify_net_cases.py (raízes ±sqrt(4-z) substituem a zero, dps=60)", "REGRESSÃO S1: slot B ausente virava coeficiente 1", "", false}, "x^2+z-4", "x", "", "complete", 2),
    make_solve("SLV-R02", CaseMeta{"SOLV-001", "verify_net_cases.py", "vizinho: ordem do termo paramétrico trocada", "", false}, "z+x^2-4", "x", "", "complete", 2),
    make_solve("SLV-R03", CaseMeta{"SOLV-001", "verify_net_cases.py", "vizinho: sinais invertidos em todos os termos", "", false}, "4-z-x^2", "x", "", "complete", 2),
    make_solve("SLV-R04", CaseMeta{"SOLV-001", "verify_net_cases.py", "vizinho: único parâmetro é o termo constante", "", false}, "x^2+c", "x", "", "complete", 2),
    make_solve("SLV-R05", CaseMeta{"SOLV-002/N1", "verify_solve/verify_net_cases (Bhaskara simbólica com nonzero(a))", "REGRESSÃO: líder simbólico publica Nonzero(a); nunca Complete silencioso", "", false}, "a*x^2+b*x+c", "x", "", "complete", 2),
    make_solve("SLV-R06", CaseMeta{"SOLV-001", "verify_net_cases.py (raíz 0 sob nonzero(a); duplicata de conjunto é semântica D2 documentada)", "variante extraneous: -1/a espúrio sumiu; raiz dupla colapsa como conjunto", "", false}, "a*x^2", "x", "", "complete", -1),
    make_solve("SLV-R07", CaseMeta{"SOLV-001", "verify_net_cases.py (-c/b substitui a zero)", "linear paramétrica: slot A ausente (espelho do R01)", "", false}, "b*x+c", "x", "", "complete", 1),
    make_solve("SLV-R08", CaseMeta{"SOLV-001", "verify_net_cases.py", "linear com c ausente", "", false}, "b*x", "x", "", "complete", 1),
    make_solve("SLV-D1", CaseMeta{"SOLV-D1", "verify_solve.py SE3 (identidade não é 'sem solução')", "REGRESSÃO S2: identidade devolvia proven_empty=true (mentira provada); agora ausência honesta", "", false}, "x^2+2*x+1-(x+1)^2", "x", "", "unknown", 0),
    make_solve("SLV-D1b", CaseMeta{"SOLV-D1", "verify_solve.py", "vizinho: mesma identidade com ordem de termos trocada", "", false}, "(x+1)^2-x^2-2*x-1", "x", "", "unknown", 0),
    make_solve("SLV-Q01", CaseMeta{"—", "verify_net_cases.py (±2 exatas)", "quadrática numérica base", "", false}, "x^2-4", "x", "", "complete", 2),
    make_solve("SLV-Q02", CaseMeta{"SOLV-D2", "verify_net_cases.py (raiz dupla -1)", "multiplicidade colapsa como conjunto (D2 documentado)", "", false}, "x^2+2*x+1", "x", "", "complete", 1),
    make_solve("SLV-Q03", CaseMeta{"SOLV-001", "verify_net_cases.py ((-1±sqrt(17))/2 residuais zero)", "o polinômio que a falha original CONFUNDIA com x²+z−4", "", false}, "x^2+x-4", "x", "", "complete", 2),
    make_solve("SLV-L01", CaseMeta{"—", "verify_net_cases.py (3/2 exata)", "linear numérica", "", false}, "2*x-3", "x", "", "complete", 1),
    make_solve("SLV-S01", CaseMeta{"—", "verify_net_cases.py ({-1,0,1})", "cúbica com três raizes reais", "", false}, "x^3-x", "x", "", "complete", 3),
    make_solve("SLV-S02", CaseMeta{"—", "verify_net_cases.py (domínio Complex default: ±1,±i)", "contagem depende do domínio Complex default: verificado externamente", "", false}, "x^4-1", "x", "", "complete", 4),
    make_solve("SLV-SLVF01", CaseMeta{"SLVF-001", "verify_net_cases.py (família com parâmetro fresco pi*m; gerador auto-referencial é raiz FALSA)", "REGRESSÃO S1 (BUG-13/ficha SHC-SLV-01): gated_family fixava integer(k) na PRÓPRIA incógnita e publicava Complete com raiz FALSA (resíduo |sin|=0.56021 dps=60). O que a guarda pinna é: NUNCA Complete auto-referencial. VALOR CORRETO documentado (sympy/mpmath dps=60): família completa {pi*m}; contagem=0 é INCOMPLETUZUE observada, não expectativa — por isso 'ausencia':true (recusa honesta conta GAP; Complete+raiz espúria conta FALHA DURA)", "", true}, "sin(k)", "k", "real(k)", "branch-limited", -1),
    make_solve("SLV-V01", CaseMeta{"SLVF-001", "verify_net_cases.py (sympy: solve(tan(k))=[0]; família verdadeira {pi*m})", "VIZINHO da ficha SLVF-001 (BUG-13): dobra afim sob unknown=='k'. VALOR CORRETO: k=pi*m (sympy raiz principal 0). Guarda: nunca Complete auto-referencial; recusa honesta alternativa (unknown/vazio) conta GAP", "", true}, "tan(k)", "k", "real(k)", "branch-limited", -1),
    make_solve("SLV-V02", CaseMeta{"SLVF-001", "verify_net_cases.py (sympy: solve(sin(2k)-1/2)=[pi/12, 5*pi/12]; famílias pi/12+pi*m e 5pi/12+pi*m)", "VIZINHO da ficha SLVF-001 (BUG-13): sin(f)=c com f afim sob unknown=='k'; ficha mediu resíduo 0.742062 dps=60 numa raiz publicada FALSA. VALOR CORRETO documentado acima. Ausência honesta conta GAP; Complete+raiz que não anula conta FALHA DURA", "", true}, "sin(2*k)-1/2", "k", "real(k)", "unknown", -1),
};
}  // namespace table_solve

namespace table_calculus {
const NetCase kCases[] = {
    make_limit("CLM-R01", CaseMeta{"CAL-002/DEC-04", "verify_net_cases.py", "REGRESSÃO da convenção DEC-10 temporária (pinada em golden do módulo): bilateral publica Exists 0; vira Unknown quando DEC-04/A landear", "", false}, "sqrt(x)", "x", "0", "two_sided", "", "exists", "0"),
    make_limit("CLM-P01", CaseMeta{"CAL-002 família H10", "verify_net_cases.py (polo simples: ±∞ divergentes)", "rota de polos: paridade 11/11 correta na auditoria", "", false}, "1/(x-1)", "x", "1", "", "", "does_not_exist", ""),
    make_limit("CLM-P02", CaseMeta{"CAL-002 família H10", "verify_net_cases.py", "polo par → +∞ bilateral coerente", "", false}, "1/(x-1)^2", "x", "1", "", "", "exists", "posinf"),
    make_limit("CLM-I01", CaseMeta{"—", "verify_net_cases.py", "clássico de livro", "", false}, "sin(x)/x", "x", "0", "", "", "exists", "1"),
    make_limit("CLM-I02", CaseMeta{"—", "verify_net_cases.py", "razão de graus no infinito", "", false}, "(x^2+1)/x^2", "x", "infinity+", "", "", "exists", "1"),
    make_limit("CLM-I03", CaseMeta{"LIM-DOC-001", "verify_net_cases.py", "via alvo Extended explícito (a rota com target nulo segue Unknown honesto)", "", false}, "1/x^2", "x", "infinity+", "", "", "exists", "0"),
    make_limit("CLM-D01", CaseMeta{"—", "verify_net_cases.py", "base conceitual de (1+1/n)^n", "", false}, "(1+1/x)", "x", "infinity+", "", "", "exists", "1"),
    make_limit("CLM-A01", CaseMeta{"CAL-S5-misc", "verify_net_cases.py (oscila em [-1,1])", "S5 medido @HEAD: Bounded (não DNE nem Existe) — status informativo legítimo", "", false}, "sin(1/x)", "x", "0", "", "", "bounded", ""),
    make_derivative("CLM-F01", CaseMeta{"—", "verify_net_cases.py (regra da potência)", "", "", false}, "x^3+2*x", "x", "3*x^2+2"),
    make_derivative("CLM-F02", CaseMeta{"—", "verify_net_cases.py", "", "", false}, "sin(x)", "x", "cos(x)"),
    make_derivative("CLM-F03", CaseMeta{"—", "verify_net_cases.py (cadeia)", "regra da cadeia aninhada", "", false}, "exp(-x^2)", "x", "-2*x*exp(-x^2)"),
    make_derivative("CLM-F04", CaseMeta{"DEC-04", "verify_net_cases.py", "", "", false}, "log(x)", "x", "1/x"),
    make_derivative("CLM-F05", CaseMeta{"DEC-06", "verify_net_cases.py (sec² = cos⁻²)", "form inversa-de-cosseno: sec/csc como Kind é INT-06, forma aqui via pow(-2)", "", false}, "tan(x)", "x", "pow(cos(x),-2)"),
    make_derivative("CLM-F06", CaseMeta{"—", "verify_net_cases.py (produto+soma)", "", "", false}, "x^2*exp(x)+sin(x)", "x", "x^2*exp(x)+2*x*exp(x)+cos(x)"),
    make_derivative("CLM-F08", CaseMeta{"DEC-04", "verify_net_cases.py", "", "", false}, "sqrt(x)", "x", "(1/2)*pow(x,-1/2)"),
    make_derivative("CLM-F09", CaseMeta{"DEC-04", "verify_net_cases.py", "", "", false}, "arcsin(x)", "x", "pow(pow(1-x^2,1/2),-1)"),
    make_integral("CLM-ID01", CaseMeta{"CAL-001", "verify_calculus.py família H01", "REGRESSÃO S1: FTC não atravessa polo interior — Divergent declarado", "", false}, "x^-2", "x", "-1", "1", "", "divergent", ""),
    make_integral("CLM-ID02", CaseMeta{"CAL-001", "verify_calculus.py", "variante da falha original", "", false}, "x^-4", "x", "-1", "1", "", "divergent", ""),
    make_integral("CLM-ID03", CaseMeta{"CAL-001", "verify_calculus.py", "variante ímpar do polo", "", false}, "x^-3", "x", "-1", "1", "", "divergent", ""),
    make_integral("CLM-ID04", CaseMeta{"CAL-001", "verify_calculus.py", "status distingue caminho: só valor-principal de Cauchy", "", false}, "1/x", "x", "-1", "1", "", "principal_value_only", ""),
    make_integral("CLM-ID05", CaseMeta{"CAL-001-FIXED", "verify_calculus.py", "vizinho: polo interior fora do intervalo? NÃO — 1∈(-1,1): divergente", "", false}, "(2*x+3)/(x-1)^2", "x", "-1", "1", "", "divergent", ""),
    make_integral("CLM-ID06", CaseMeta{"CAL-001", "verify_net_cases.py ([-1/x]₁²=1/2)", "vizinho positivo: MESMA família, intervalo sem polo — fecha com valor exato", "", false}, "x^-2", "x", "1", "2", "", "closed", "1/2"),
    make_integral("CLM-ID07", CaseMeta{"CAL-001", "verify_net_cases.py", "vizinho: polo fora do intervalo, valor exato -3/8", "", false}, "x^-3", "x", "-2", "-1", "", "closed", "-3/8"),
    make_integral("CLM-ID08", CaseMeta{"—", "verify_net_cases.py", "base polynomial", "", false}, "x^2", "x", "0", "3", "", "closed", "9"),
    make_integral("CLM-ID09", CaseMeta{"CAL-001", "verify_net_cases.py (imprópria em 0 vale -1)", "REGRESSÃO vizinha: FTC com polo na extremidade fecha exato (medido @HEAD)", "", false}, "log(x)", "x", "0", "1", "", "closed", "-1"),
    make_integral("CLM-ID09b", CaseMeta{"INT-04", "verify_net_cases.py ([x log x - x]₁²)", "GAP medido @HEAD: mesma família unevaluated em [1,2]; valor externamente julgado", "", true}, "log(x)", "x", "1", "2", "", "closed", "2*log(2)-1"),
    make_integral("CLM-ID10", CaseMeta{"CAL-001", "verify_calculus.py", "polo na EXTREMITADE: divergente (não PV-only: lado único exclui PV bilat.)", "", false}, "1/x", "x", "0", "1", "", "divergent", ""),
    make_integral("CLM-ID11", CaseMeta{"—", "verify_net_cases.py ([x eˣ - eˣ]₀¹ = 0-(-1))", " partes: fechado e exato", "", false}, "x*exp(x)", "x", "0", "1", "", "closed", "1"),
    make_integral("CLM-ID12", CaseMeta{"INT-04", "verify_calculus.py (sympy: integrate(sin(x),(x,0,1))=1-cos(1); [DEF-EVAL] repin do gap INT-04 — agora fecha por FTC-exata com valor simbólico)", "Repin: antes 'unevaluated' (ausência aceitável); fechado pelo lote FASE-B DEF-EVAL; decimal mpmath 0.459697694131860285440585536316", "", false}, "sin(x)", "x", "0", "1", "", "closed", "1-cos(1)"),
};
}  // namespace table_calculus

namespace table_series {
const NetCase kCases[] = {
    make_taylor("SER-T01", CaseMeta{"N3", "verify_net_cases.py (coeficientes 1/n! exatos)", "", "", false}, "exp(x)", "x", 6, "1+x+x^2/2+x^3/6+x^4/24+x^5/120"),
    make_taylor("SER-T02", CaseMeta{"N3", "verify_net_cases.py", "", "", false}, "sin(x)", "x", 8, "x-x^3/6+x^5/120-x^7/5040"),
    make_taylor("SER-T03", CaseMeta{"N3", "verify_net_cases.py", "", "", false}, "cos(x)", "x", 6, "1-x^2/2+x^4/24"),
    make_taylor("SER-T04", CaseMeta{"N3", "verify_net_cases.py (série geométrica)", "", "", false}, "1/(1-x)", "x", 5, "1+x+x^2+x^3+x^4"),
    make_taylor("SER-T05", CaseMeta{"N3", "verify_net_cases.py", "", "", false}, "log(1+x)", "x", 5, "x-x^2/2+x^3/3-x^4/4"),
    make_taylor("SER-T06", CaseMeta{"SR-29/N2", "verify_net_cases.py", "WEIERSTRASS pendente não afeta Taylor baixo", "", false}, "tan(x)", "x", 5, "x+x^3/3"),
    make_taylor("SER-T07", CaseMeta{"N3", "verify_net_cases.py (substituição u=-x²)", "", "", false}, "exp(-x^2)", "x", 6, "1-x^2+x^4/2"),
    make_taylor("SER-T08", CaseMeta{"N3", "verify_net_cases.py (produto de séries)", "medido @HEAD idêntico; regressão da composição", "", false}, "sin(x)/(1-x)", "x", 5, "x+x^2+5*x^3/6+5*x^4/6"),
};
}  // namespace table_series

namespace table_algebra {
const NetCase kCases[] = {
    make_op("ALGN-R01", "apart_eq", CaseMeta{"ALG-001", "verify_net_cases.py (x=4: original-apart = 1 EXATO; mpmath dps=60)", "corrigido por DEC-12 (Q(x)=1 agora incluído na decomposição completa Q(x)+Σ Kᵢ/(x−rᵢ)); known_defect ALG-001 removido no lote da correção", "", false}, "(x^3+2*x+1)/((x-1)*(x-2)*(x+3))"),
    make_op("ALGN-R02", "apart_eq", CaseMeta{"ALG-001", "verify_net_cases.py (golden repinado do contrato DES-12; x=2: 5/6 == original)", "corrigido por DEC-12 (Q=1 incluído); known_defect ALG-001 removido no lote da correção", "", false}, "(x^2+1)/(x^2+x)"),
    make_op("ALGN-V01", "apart_eq", CaseMeta{"ALG-001", "verify_net_cases.py", "VIZINHO positivo: denominador próprio (grau<num) não tem Q — decomposição fecha", "", false}, "(2*x+3)/((x-1)*(x+2))"),
    make_op("ALGN-V02", "apart_eq", CaseMeta{"ALG-001", "verify_net_cases.py", "vizinho: fração com cancelamento sintático", "", false}, "(x^2-1)/(x-1)"),
    make_op("ALGN-R03", "rule_domain_guard", CaseMeta{"ALG-003", "verify_net_cases.py (D04: 0·(1/x)≢0 como funções)", "corrigido por DEC-13 (kMulZero recusa 0*(1/x) via guarda estrutural de polo; 0*x permanece); known_defect ALG-003 removido no lote da correção", "", false}, "0*(1/x)"),
    make_op("ALGN-V03", "rule_domain_guard", CaseMeta{"ALG-003", "verify_net_cases.py (D01: x/x≢1 sem nonzero)", "vizinho: hoje NÃO é reescrito — regression da guarda atual", "", false}, "x*x^-1"),
    make_op("ALGN-V04", "rule_domain_guard", CaseMeta{"ALG-003/N1", "verify_net_cases.py (N1/F6e: 0^0 fora do contrato)", "vizinho: expoente zero sem nonzero(base)", "", false}, "x^0"),
    make_op("ALGN-V05", "rule_domain_guard", CaseMeta{"—", "verify_net_cases.py", "controle positivo: 2·0→0 preserva equivalência (sem buraco de domínio)", "", false}, "2*0"),
};
}  // namespace table_algebra

namespace table_holdout {
const NetCase kCases[] = {
    make_eq("H-E01", "eq_true", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "x^2-y^2", "(x-y)*(x+y)"),
    make_eq("H-E02", "eq_true", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "(2*x+1)^2", "4*x^2+4*x+1"),
    make_eq("H-E03", "eq_false", CaseMeta{"—", "verify_net_cases.py (x=y=1: 8 vs 2)", "", "", false}, "(x+y)^3", "x^3+y^3"),
    make_eq("H-E04", "eq_true", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "x^3+y^3", "(x+y)*(x^2-x*y+y^2)"),
    make_eq("H-E05", "eq_true", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "3*x+2*x", "5*x"),
    make_eq("H-E06", "eq_true", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "(x^2)^2", "x^4"),
    make_eq("H-E07", "eq_true", CaseMeta{"DEC-06", "verify_net_cases.py (pitagórica dividida por cos²)", "", "", true}, "tan(x)^2+1", "1/cos(x)^2"),
    make_eq("H-E08", "eq_true", CaseMeta{"INT-06", "verify_net_cases.py (definições exponencial hiperbólica)", "", "", true}, "cosh(x)+sinh(x)", "exp(x)"),
    make_eq_cond("H-E09", CaseMeta{"DEC-04", "verify_net_cases.py", "", "", false}, "log(x^2)", "2*log(x)", "positive(x)", true),
    make_rat_eq("H-E10", CaseMeta{"DEC-01", "verify_net_cases.py (multiplicação cruzada Fractions)", "", "", false}, "(2/x)*(x/4)", "1/2", true, "", "x"),
    make_rat_eq("H-E11", CaseMeta{"DEC-01", "verify_net_cases.py", "", "", false}, "1/(x*y)", "(1/x)*(1/y)", true, "", ""),
    make_eq("H-E12", "eq_false", CaseMeta{"—", "verify_net_cases.py (diferença = e^-2x ≠ 0)", "", "", false}, "sinh(x)", "cosh(x)"),
    make_solve("H-S01", CaseMeta{"—", "verify_net_cases.py (±3 residuais zero)", "", "", true}, "x^2-9", "x", "", "complete", 2),
    make_solve("H-S02", CaseMeta{"—", "verify_net_cases.py (-5/2 exata)", "", "", true}, "2*x+5", "x", "", "complete", 1),
    make_solve("H-S03", CaseMeta{"—", "verify_net_cases.py ({-2,3})", "", "", true}, "x^2-x-6", "x", "", "complete", 2),
    make_solve("H-S04", CaseMeta{"SOLV-001", "verify_net_cases.py (±sqrt(-p) sob nonzero? externo julga)", "", "", true}, "x^2+p", "x", "", "complete", 2),
    make_solve("H-S05", CaseMeta{"SOLV-002", "verify_net_cases.py (-q/k sob nonzero(k))", "", "", true}, "k*x+q", "x", "", "complete", 1),
    make_solve("H-S06", CaseMeta{"—", "verify_net_cases.py (raízes {2, 2ω, 2ω²} no domínio Complex)", "", "", false}, "x^3-8", "x", "", "complete", -1),
    make_solve("H-S07", CaseMeta{"—", "verify_net_cases.py ({0,-2})", "", "", true}, "x^2+2*x", "x", "", "complete", 2),
    make_solve("H-S08", CaseMeta{"SOLV-D1", "verify_solve.py SE3 (identidade não é insatisfiabilidade)", "", "", false}, "x*(x+1)-x^2-x", "x", "", "unknown", 0),
    make_solve("H-S09", CaseMeta{"—", "verify_net_cases.py ({1,2,3})", "", "", true}, "(x-1)*(x-2)*(x-3)", "x", "", "complete", 3),
    make_solve("H-S10", CaseMeta{"N1", "verify_net_cases.py (±1 sob nonzero(k))", "", "", true}, "k*x^2-k", "x", "", "complete", 2),
    make_limit("H-L01", CaseMeta{"—", "verify_net_cases.py (cancelamento antes do limite)", "", "", true}, "(x^2-1)/(x-1)", "x", "1", "", "", "exists", "2"),
    make_limit("H-L02", CaseMeta{"—", "verify_net_cases.py (continuidade)", "", "", true}, "x^2+x", "x", "2", "", "", "exists", "6"),
    make_limit("H-L03", CaseMeta{"N3", "verify_net_cases.py (série de cosseno)", "", "", true}, "(1-cos(x))/x^2", "x", "0", "", "", "exists", "1/2"),
    make_limit("H-L04", CaseMeta{"—", "verify_net_cases.py (razão de graus)", "", "", true}, "x^3/(x^2+1)", "x", "infinity+", "", "", "exists", "posinf"),
    make_limit("H-L05", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "1/(x^2+1)", "x", "infinity+", "", "", "exists", "0"),
    make_limit("H-L06", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "exp(x)", "x", "infinity-", "", "", "exists", "0"),
    make_limit("H-L07", CaseMeta{"DEC-04", "verify_net_cases.py", "", "", true}, "log(x)", "x", "infinity+", "", "", "exists", "posinf"),
    make_limit("H-L08", CaseMeta{"—", "verify_net_cases.py (sanduíche)", "", "", true}, "x*sin(1/x)", "x", "0", "", "", "exists", "0"),
    make_limit("H-L09", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "(2*x+3)/(x-1)", "x", "infinity+", "", "", "exists", "2"),
    make_limit("H-L10", CaseMeta{"CAL-S5", "verify_net_cases.py", "", "", true}, "abs(x)/x", "x", "0", "from_above", "", "exists", "1"),
    make_derivative("H-D01", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "x^4", "x", "4*x^3"),
    make_derivative("H-D02", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "3*x^2-x+1", "x", "6*x-1"),
    make_derivative("H-D03", CaseMeta{"—", "verify_net_cases.py (produto)", "", "", true}, "sin(x)*cos(x)", "x", "pow(cos(x),2)-pow(sin(x),2)"),
    make_derivative("H-D04", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "exp(3*x)", "x", "3*exp(3*x)"),
    make_derivative("H-D05", CaseMeta{"COR-04", "verify_net_cases.py (2/(2x) ≡ 1/x numericamente, dps=60)", "forma não-reduzida pinada @HEAD: 2·(2x)⁻¹ ≟ x⁻¹ exige cancelamento racional público (DEC-01/COR-04)", "", false}, "log(2*x)", "x", "2*pow(2*x,-1)"),
    make_derivative("H-D06", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "sinh(x)", "x", "cosh(x)"),
    make_derivative("H-D07", CaseMeta{"—", "verify_net_cases.py (sech² = 1−tanh²)", "", "", true}, "tanh(x)", "x", "1-pow(tanh(x),2)"),
    make_derivative("H-D08", CaseMeta{"COR-04", "verify_net_cases.py (½·u^(-½)·2 ≟ u^(-½) numericamente)", "coeficiente da cadeia vem NÃO-reduzido (½·2); pinado @HEAD", "", false}, "sqrt(x+3)", "x", "1/2*pow(x+3,-1/2)"),
    make_integral("H-I01", CaseMeta{"—", "verify_net_cases.py ([x⁴/4]₀²)", "", "", true}, "x^3", "x", "0", "2", "", "closed", "4"),
    make_integral("H-I02", CaseMeta{"—", "verify_net_cases.py", "", "", true}, "3*x+1", "x", "0", "1", "", "closed", "5/2"),
    make_integral("H-I03", CaseMeta{"CAL-001", "verify_net_cases.py (polo FORA do intervalo)", "", "", true}, "x^-2", "x", "1", "3", "", "closed", "2/3"),
    make_integral("H-I04", CaseMeta{"TRG-03", "verify_net_cases.py (arctan 1 = π/4 via mpmath dps60 = 0.785398163397448309614538767882)", "[DEF-EVAL] fecha em π/4: dobra local arctan(±1)=±π/4 (ramo principal sem ambiguidade); demais valores notáveis fora-de-zero seguem gap TRG-03d", "", false}, "1/(x^2+1)", "x", "0", "1", "", "closed", "pi/4"),
    make_integral("H-I05", CaseMeta{"—", "verify_net_cases.py ([(x+1)³/3]₀²)", "", "", true}, "(x+1)^2", "x", "0", "2", "", "closed", "26/3"),
    make_integral("H-I06", CaseMeta{"CAL-001", "verify_calculus.py (polo 2 ∈ [0,3])", "", "", false}, "(3*x+3)/(x-2)^2", "x", "0", "3", "", "divergent", ""),
    make_taylor("H-T01", CaseMeta{"N3", "verify_net_cases.py", "", "", true}, "exp(x)", "x", 4, "1+x+x^2/2+x^3/6"),
    make_taylor("H-T02", CaseMeta{"N3", "verify_net_cases.py", "", "", true}, "cos(x)", "x", 5, "1-x^2/2+x^4/24"),
    make_taylor("H-T03", CaseMeta{"N3", "verify_net_cases.py (geométrica alternada)", "", "", true}, "1/(1+x)", "x", 4, "1-x+x^2-x^3"),
    make_taylor("H-T04", CaseMeta{"N3", "verify_net_cases.py", "", "", true}, "log(1-x)", "x", 4, "-x-x^2/2-x^3/3"),
};
}  // namespace table_holdout

// Registro das famílias na ordem histórica dos antigos runners run_<area>_net.
struct CorpusFamily {
  const char* name;
  const NetCase* cases;
  std::size_t count;
};

inline const CorpusFamily kCorpusFamilies[] = {
  {"equivalence", table_equivalence::kCases, sizeof(table_equivalence::kCases) / sizeof(NetCase)},
  {"solve", table_solve::kCases, sizeof(table_solve::kCases) / sizeof(NetCase)},
  {"calculus", table_calculus::kCases, sizeof(table_calculus::kCases) / sizeof(NetCase)},
  {"series", table_series::kCases, sizeof(table_series::kCases) / sizeof(NetCase)},
  {"algebra", table_algebra::kCases, sizeof(table_algebra::kCases) / sizeof(NetCase)},
  {"holdout", table_holdout::kCases, sizeof(table_holdout::kCases) / sizeof(NetCase)},
};

}  // namespace symmath::testing::net
