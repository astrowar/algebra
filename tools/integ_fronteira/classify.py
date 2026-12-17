#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Classifica a matriz FRONTEIRA: cruza frontier_sm_t0.tsv (SymMath) com gt_fronteira_*.out (Wolfram).
# Baldes (disciplina da casa; sonda NUNCA compara textual p/ veredito de equivalência):
#   PASS              — SymMath fecha E d/dx(F)-f verificado (canon/oráculo/número independente);
#   BUG-FUZZ-nn       — SymMath publicou F com d/dx(F)!=f (ERRO SILENCIOSO — destaque do dia);
#   BUG-COB-nn        — recusa onde o GT é elementar (= deveria resolver; fila de correção);
#   TODO-nn           — recusa legítima (GT não-elementar: funções especiais próprias);
#   DUP-CAMPANHA      — forma já coberta pela tabela campanha (fora da contagem de novidade).
# Causa estrutural por família/forma (taxonomia p/ plano de correção priorizado).
import glob, re, json

sm = {}
with open("tmp/fuzzint/frontier_sm_t0.tsv", encoding="utf-8") as fh:
    for linha in fh:
        c = linha.rstrip("\n").split("\t")
        if len(c) >= 9:
            sm[c[0]] = c

gt = {}
for f in glob.glob("tmp/fuzzint/gt_fronteira_*.out"):
    with open(f, encoding="utf-8") as fh:
        for linha in fh:
            p = linha.rstrip("\n").split("|", 1)
            if len(p) == 2:
                gt[p[0]] = p[1].strip()

SPECIAL = re.compile(r"(Erf|Erfi|ExpIntegralEi|LogIntegral|SinIntegral|CosIntegral|Fresnel|"
                     r"EllipticF|EllipticE|EllipticPi|Hypergeometric|PolyLog|BesselAiry|"
                     r"IncompleteBeta|IncompleteGamma|InverseFunctionData|DawsonF|Chi\[|Shi\[)")
PIECEWISE = re.compile(r"(Piecewise|ConditionalExpression)")

CAUSA_POR_FAM = {
    "ra": "escala em racionais lineares (log/(ax+b)^n)",
    "ra2": "numerador x sobre racional linear elevado",
    "qd1": "arctan/log com escala no quadrático irredutível",
    "qd2": "quadrático geral (completa quadrados/regra artanh-arctan)",
    "qd3": "parciais grau>=3 / raízes múltiplas com escala",
    "fc1": "parciais fatoradas c/ parâmetro (grau>=3)",
    "fc2": "parciais quarticos x^4-b^4 (fatoração completa)",
    "fc3": "parciais cúbico irreducível/múltiplo",
    "rl1": "radical linear (ax+b)^(p/q) — regra de potência composta",
    "rl2": "radical linear em denominador/fracionário",
    "cr1": "circular a^2-b^2x^2 com escala nos DOIS lados",
    "cr2": "circular b^2x^2-a^2 (ramo log/artanh) com escala",
    "cr3": "circular b^2x^2+a^2 (arcsinh/log) com escala",
    "cr4": "circular DESLOCADA c^2-(ax+b)^2 — composição afim dentro do radical",
    "ex1": "exp afim exp(ax+b) — substituição linear",
    "ex2": "polinômio × exp afim — partes generalizadas",
    "ex3": "base-a exponencial c^(ax+b) — regra a^x=e^(x ln a)",
    "ex4": "fold de produtos/potências de exponenciais",
    "tg1": "sen/cos(ax+b) e potências — identidades ângulo-dobro antes de integrar",
    "tg2": "tan/sec/csc/cot compostos afins — regras de log básicas",
    "tg3": "produto de frequências distintas — identidade produto→soma prévia",
    "tg4": "potências trig mistas com afins distintos",
    "hy1": "sinh/cosh/tanh(ax+b) e potências",
    "hy2": "sech/coth/recíprocas hiperbólicas compostas",
    "hy3": "hiperbólicas de frequências distintas",
    "at1": "família ARTANH escalada c/(c^2-u^2)",
    "at2": "arctan escalado/deslocado c/(c^2+u^2)",
    "at3": "arctan composto 1/(1+(ax+b)^2)",
    "lg1": "log afim e produtos com log",
    "lg2": "log/x — partes + parciais logarítmicas",
    "lg3": "log de composición (sqrt/racionalidade)",
    "bn1": "binômio (ax+b)^(p/q) — regra de potência fracionária composta",
    "bn2": "potência fracionária de base não-linear (dura/NEL provável)",
    "mx1": "exp×trig com escalas independentes",
    "mx2": "exp×trig deslocado/polinomial",
}

contagem = {"PASS": 0, "BUG-FUZZ": 0, "BUG-COB": 0, "TODO": 0, "DUP": 0, "PARSE-ERR": 0, "OUTRO": 0}
cob_ids, fuzz_ids, todo_ids = [], [], []
causas = {}
matriz = []
bug_cob_n = bug_fuzz_n = todo_n = 0
for cid in sorted(sm):
    row = sm[cid]
    fam, dsl = row[1], row[2]
    status, verify = row[4], row[5]
    g = gt.get(cid, "<SEM-GT>")
    causa = CAUSA_POR_FAM.get(fam, "?")
    classe = ""
    if status == "DUP-CAMPANHA":
        classe, contagem["DUP"] = "DUP", contagem["DUP"] + 1
    elif status == "CLOSED":
        if verify.startswith("SUSPECT"):
            bug_fuzz_n += 1
            classe = f"BUG-FUZZ-{bug_fuzz_n:02d}"
            contagem["BUG-FUZZ"] += 1
            fuzz_ids.append((classe, cid, dsl, row))
        else:
            classe = "PASS"; contagem["PASS"] += 1
    elif status == "REFUSED":
        if SPECIAL.search(g):
            todo_n += 1
            classe = f"TODO-{todo_n:02d}"
            contagem["TODO"] += 1
            todo_ids.append((classe, cid, dsl, g))
        elif PIECEWISE.search(g):
            bug_cob_n += 1
            classe = f"BUG-COB-{bug_cob_n:02d}"
            contagem["BUG-COB"] += 1
            causas.setdefault("domínio/condição (Piecewise) não modelada", []).append(cid)
        else:
            bug_cob_n += 1
            classe = f"BUG-COB-{bug_cob_n:02d}"
            contagem["BUG-COB"] += 1
            causas.setdefault(causa, []).append(cid)
    else:
        contagem["OUTRO"] += 1
        classe = "OUTRO"
    matriz.append((cid, fam, dsl, classe, verify, g[:60]))

with open("tmp/fuzzint/matriz_fronteira.tsv", "w", encoding="utf-8", newline="\n") as fh:
    fh.write("id\tfamilia\tdsl\tclasse\tverify\tgt\n")
    for m in matriz:
        fh.write("\t".join(m) + "\n")

print(json.dumps(contagem, ensure_ascii=False))
print("\n== causas estruturais (top) ==")
for k, v in sorted(causas.items(), key=lambda kv: -len(kv[1])):
    print(f"{len(v):3d}  {k}")
print("\n== BUG-FUZZ ==")
for c in fuzz_ids: print(c[0], c[1], c[2])
print("\n== TODO (não-elementares) ==")
for t in todo_ids: print(t[0], t[1], t[2], "->", t[3][:70])