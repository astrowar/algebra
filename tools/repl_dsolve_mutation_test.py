#!/usr/bin/env python3
"""Mutação de EDOs no REPL: detecção automática de famílias.

Classe de bug que esta suíte caça: `dsolve` por equação só reconhecia formas
lineares ligadas por sintaxe (direct/constcoef/Euler/linear). Separável,
homogênea, Bernoulli e exata exigiam o nome da classe; coeficientes disfarçados
(`cos(0*x)`, `(x+1)/(x+cos(0*x))`) não dobravam; e o lado direito com soma
(`D(y,x)==sin(x)*y+cos(x)`) caía em `nonlinear_dependent_term` sem nunca
chegar a uma detecção de primeira ordem.

Estratégia (mesmo molde de tools/repl_variable_mutation_test.py):
  * gerar EDOs "estranhas" por mutação determinística: renomear variáveis
    independentes/dependentes, misturar variável com parâmetro, embrulhar
    coeficientes em disfarces que dobram para constantes simples, trocar a
    forma (soma no lado direito, quociente, potência);
  * exigir que a família detectada use o nome mutado e o rótulo da classe
    certa (`<separable>`, `<bernoulli>`, `<homogeneous>`, `<exact>`, ...);
  * controles negativos: funções NÃO declaradas recusam limpo (sem `[exato]`,
    sem crash), dependente/variável trocadas recusam, formas sem família
    (solver sem prova) recusam honestamente — nunca publicam família errada.

Uso: python3 tools/repl_dsolve_mutation_test.py [--exe ...] [--only PREFIX]
Exit 0 somente se nenhum caso falhar.
"""
import argparse
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_EXE = os.path.join(ROOT, "ui/build-adapter/smu_adapter")


def run(exe, command, timeout=30.0):
    try:
        proc = subprocess.run([exe, "-c", command], capture_output=True, text=True,
                              timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired:
        return -1, ""
    return proc.returncode, proc.stdout.replace("\r\n", "\n") + proc.stderr.replace("\r\n", "\n")


def run_session(exe, lines, timeout=30.0):
    """Sessão interativa (stdin): declarações de função precisam de turnos."""
    try:
        proc = subprocess.run([exe], input="\n".join(lines) + "\n", capture_output=True,
                              text=True, timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired:
        return -1, ""
    return proc.returncode, proc.stdout.replace("\r\n", "\n") + proc.stderr.replace("\r\n", "\n")


def expect(problems, label, exe, command, must_contain, must_not_contain=(), timeout=30.0):
    rc, out = run(exe, command, timeout)
    if rc != 0:
        problems.append(f"{label}: {command}: rc={rc} (esperado sucesso) out={out.strip()!r}")
        return
    for needle in must_contain:
        if needle not in out:
            problems.append(f"{label}: {command}: esperado {needle!r} em {out.strip()!r}")
    for needle in must_not_contain:
        if needle in out:
            problems.append(f"{label}: {command}: proibido {needle!r} em {out.strip()!r}")


def expect_refuse(problems, label, exe, command, timeout=30.0):
    """Recusa limpa: rc != 0 e NUNCA uma família [exato] publicada."""
    rc, out = run(exe, command, timeout)
    if rc == 0 or "[exato]" in out:
        problems.append(f"{label}: {command}: esperado recusa, obtido rc={rc} out={out.strip()!r}")


def expect_session(problems, label, exe, lines, must_contain, must_not_contain=()):
    rc, out = run_session(exe, lines)
    for needle in must_contain:
        if needle not in out:
            problems.append(f"{label}: {lines}: esperado {needle!r} em {out.strip()!r}")
    for needle in must_not_contain:
        if needle in out:
            problems.append(f"{label}: {lines}: proibido {needle!r} em {out.strip()!r}")


# ------------------------------------------------------------------ famílias --
def check_families(exe):
    """Detecção automática: separável, Bernoulli, homogênea, exata, linear-por-slope."""
    problems = []
    # Separável y' = v/y renomeando a independente (a dependente continua y).
    for v in ["x", "t", "rho", "s", "u"]:
        expect(problems, f"sep-{v}", exe, f"dsolve(D(y,{v})=={v}/y, y)",
               [f"<separable>", f"1/2 * y^2==1/2 * {v}^2 + C1"], [f"1/2 * x^2"] if v != "x" else [])
    # Separável renomeando dependente E independente.
    for dep, ind in [("z", "t"), ("F", "rho"), ("u", "s")]:
        expect(problems, f"sep-{dep}-{ind}", exe, f"dsolve(D({dep},{ind})=={ind}/{dep}, {dep})",
               [f"<separable>", f"1/2 * {dep}^2==1/2 * {ind}^2 + C1"])
    # Separável autônoma y' = y*(1-y) (fator comum por somando).
    expect(problems, "sep-logistic", exe, "dsolve(D(y,x)==y*(1-y), y)",
           ["<separable>", "log(y) - log(y - 1)==x + C1"])
    expect(problems, "sep-y2", exe, "dsolve(D(y,x)==y^2, y)",
           ["<separable>", "-y^(-1)==x + C1"])
    expect(problems, "sep-1-over-y", exe, "dsolve(D(y,x)==1/y, y)",
           ["<separable>", "1/2 * y^2==x + C1"])
    expect(problems, "sep-(y2-1)/y", exe, "dsolve(D(y,x)==(y^2-1)/y, y)",
           ["<separable>", "1/2 * log(y + 1) + 1/2 * log(y - 1)==x + C1"])
    expect(problems, "sep-(y2+1)/y", exe, "dsolve(D(y,x)==(y^2+1)/y, y)",
           ["<separable>", "1/2 * log(y^2 + 1)==x + C1"])
    # Bernoulli y' + P*y = Q*y^2 (com e sem termo linear; P simbólico-constante).
    expect(problems, "bern-1", exe, "dsolve(D(y,x)+y==x*y^2, y)", ["<bernoulli>"])
    expect(problems, "bern-2", exe, "dsolve(D(y,x)+2*y==x*y^2, y)", ["<bernoulli>"])
    expect(problems, "bern-Q2", exe, "dsolve(D(y,x)+y==2*x*y^2, y)", ["<bernoulli>"])
    expect(problems, "bern-t", exe, "dsolve(D(y,t)+y==t*y^2, y)", ["<bernoulli>", "exp(t)"])
    # Homogênea y' = F(y/x) por teste de grau 0.
    expect(problems, "homog-1", exe, "dsolve(D(y,x)==(y^2-x^2)/(x*y), y)",
           ["<homogeneous>", "-1/2 * (y * x^(-1))^2==C1 + log(x)"])
    expect(problems, "homog-2", exe, "dsolve(D(y,x)==(x^2+y^2)/(x*y), y)",
           ["<homogeneous>", "1/2 * (y * x^(-1))^2==C1 + log(x)"])
    expect(problems, "homog-3", exe, "dsolve(D(y,x)==(x+y)/(x-y), y)",
           ["<homogeneous>", "arctan(y * x^(-1))"])
    # Exata M*dx + N*dy = 0 com exatidão provada por derivação (M,N misturam x e y).
    expect(problems, "exact-1", exe, "dsolve(2*x+y+(x-2*y)*D(y,x)==0, y)",
           ["<exact>", "-y^2 + x^2 + x * y==C1"])
    expect(problems, "exact-renamed", exe, "dsolve(2*t+u+(t-2*u)*D(u,t)==0, u, t)",
           ["<exact>", "-u^2 + t^2 + t * u==C1"], ["cos(x)", "sin(x)", "exp(x)"])
    # Linear por slope: RHS com soma (antes: nonlinear_dependent_term).
    expect(problems, "lin-slope", exe, "dsolve(D(y,x)==cos(x)-y, y)",
           ["<constcoef>", "exp(-x)"])
    expect(problems, "lin-slope-2", exe, "dsolve(D(y,x)==y/x+1/x, y)",
           ["<linear>", "x^1 * (C1 - x^(-1))"])
    expect(problems, "lin-slope-3", exe, "dsolve(D(y,x)==(2*y+1)/x, y)",
           ["<linear>", "x^2 * (C1 - 1/2 * x^(-2))"])
    return problems


# ------------------------------------------------------------------ disfarces --
def check_disguises(exe):
    """Termos que parecem complexos mas são simples: dobram antes de classificar."""
    problems = []
    # cos(0*v) -> 1, sin(0*v) -> 0, exp(0*v) -> 1 (segunda ordem e primeira).
    for v in ["x", "t", "rho"]:
        expect(problems, f"cos0-{v}", exe, f"dsolve(D(y,{v},2)+cos(0*{v})*y==0, y)",
               ["<constcoef>", f"cos({v}) * C1 + sin({v}) * C2"], [f"cos(x)"] if v != "x" else [])
        expect(problems, f"sin0-{v}", exe, f"dsolve(D(y,{v},2)+(1+sin(0*{v}))*y==0, y)",
               ["<constcoef>", f"cos({v}) * C1"])
        expect(problems, f"exp0-{v}", exe, f"dsolve(D(y,{v},2)+exp(0*{v})*y==0, y)",
               ["<constcoef>", f"cos({v}) * C1"])
        expect(problems, f"direct-cos0-{v}", exe, f"dsolve(D(y,{v})==cos(0*{v}), y)",
               ["<direct>", f"{v} + C1"])
    # (v+1)/(v+cos(0*v)) -> 1: par recíproco cancelado, não distribuído.
    expect(problems, "quo-1", exe, "dsolve(D(y,x,2)+((x+1)/(x+cos(0*x)))*y==0, y)",
           ["<constcoef>", "cos(x) * C1 + sin(x) * C2"], ["(x + 1)"])
    expect(problems, "quo-2", exe, "dsolve(D(y,x,2)+y==((x+1)/(x+cos(0*x)))*sin(x), y)",
           ["<constcoef>", "-1/2 * cos(x) * x"])
    expect(problems, "quo-3", exe, "dsolve(D(y,x)==((x+1)/(x+cos(0*x)))*y, y)",
           ["<constcoef>", "exp(x) * C1"], ["(x + 1)"])
    expect(problems, "quo-4", exe, "dsolve(D(y,x)==((x+1)/(x+cos(0*x)))*sin(x), y)",
           ["<direct>", "C1 - cos(x)"])
    expect(problems, "quo-5", exe, "dsolve(D(y,x)==((x+1)/(x+cos(0*x)))*x, y)",
           ["<direct>", "1/2 * x^2 + C1"])
    expect(problems, "quo-renamed", exe, "dsolve(D(z,t,2)+((t+1)/(t+cos(0*t)))*z==0, z, t)",
           ["<constcoef>", "cos(t) * C1 + sin(t) * C2"], ["cos(x)"])
    # Disfarce multiplicando um fator separável: exp(0*x)*x/y continua x/y.
    expect(problems, "disguise-sep", exe, "dsolve(D(y,x)==exp(0*x)*x/y, y)",
           ["<separable>", "1/2 * y^2==1/2 * x^2 + C1"])
    expect(problems, "disguise-lin", exe, "dsolve(D(y,x)==(1+sin(0*x))*y, y)",
           ["<constcoef>", "exp(x) * C1"])
    expect(problems, "disguise-const", exe, "dsolve(D(y,x,2)+2*((x+1)/(x+cos(0*x)))*y==0, y)",
           ["<constcoef>", "cos(2^(1/2) * x) * C1"])
    # Coeficiente zero disfarçado: 0*x*y some, sobra y'=y.
    expect(problems, "disguise-zero", exe, "dsolve(D(y,x)==0*x*y+y, y)",
           ["<constcoef>", "exp(x) * C1"])
    return problems


# ------------------------------------------------------------ variáveis misturadas --
def check_mixed(exe):
    """Variável independente vs. parâmetro: x/t/z podem ser parâmetro constante."""
    problems = []
    # D(y,t) com x como parâmetro (constante em t) e vice-versa.
    expect(problems, "mix-param-x", exe, "dsolve(D(y,t)==x*y, y)",
           ["<linear>", "exp(x * t) * C1"], ["exp(1/2 * x^2)"])
    expect(problems, "mix-param-t", exe, "dsolve(D(y,x)==t*y, y)",
           ["<linear>", "exp(t * x) * C1"], ["exp(1/2 * x^2)"])
    expect(problems, "mix-dep-ind", exe, "dsolve(D(z,t)==t*z, z)",
           ["<linear>", "exp(1/2 * t^2) * C1"], ["exp(1/2 * x^2)"])
    # Terceiro argumento explícito rebaixa x a parâmetro.
    expect(problems, "mix-explicit", exe, "dsolve(D(z,t)==t*z, z, x)",
           ["<linear>", "exp(t * x) * C1"])
    # Sem terceiro argumento, a variável vem do primeiro D(...) — não do default x.
    expect(problems, "mix-first-D", exe, "dsolve(D(F,rho)==rho*F, F)",
           ["<linear>", "exp(1/2 * rho^2) * C1"], ["exp(1/2 * x^2)"])
    # Separável com independente mutada e dependente mutada (sem vazamento de x/y).
    expect(problems, "mix-sep", exe, "dsolve(D(u,s)==s/u, u)",
           ["<separable>", "1/2 * u^2==1/2 * s^2 + C1"], ["1/2 * x^2", "1/2 * y^2"])
    # Trocas erradas: dependente/variável declarados diferentes dos de D(...) recusam.
    expect_refuse(problems, "mix-dep-wrong", exe, "dsolve(D(y,x)==x*y, z)")
    expect_refuse(problems, "mix-ind-wrong", exe, "dsolve(D(y,x)==(z^2-t^2)/(t*z), z, t)")
    expect_refuse(problems, "mix-dep-is-var", exe, "dsolve(D(y,x)==x*y, y, y)")
    return problems


# ------------------------------------------------------------ funções não definidas --
def check_undefined_functions(exe):
    """Funções não declaradas: recusa limpa (erro nomeado), nunca família fabricada."""
    problems = []
    for label, cmd in [
        ("undef-direct", "dsolve(D(y,x)==f(x), y)"),
        ("undef-linear", "dsolve(D(y,x)==f(x)*y, y)"),
        ("undef-linear2", "dsolve(D(y,x)==y*g(x)+1, y)"),
        ("undef-sep", "dsolve(D(y,x)==f(x)/y, y)"),
        ("undef-quo", "dsolve(D(y,x)==y/(1+g(x)), y)"),
        ("undef-2nd", "dsolve(D(y,x,2)+f(x)*y==0, y)"),
        ("undef-unknown-name", "dsolve(D(y,x)==unknownfn(x), y)"),
        ("undef-mixed", "dsolve(D(z,t)==h(t)*z, z)"),
    ]:
        expect_refuse(problems, label, exe, cmd)
    # Dependente DECLARADA funciona; coeficiente NÃO declarado continua recusando.
    expect_session(problems, "declared-dep", exe,
                   ["y=function(x)", "dsolve(D(y,x)==sin(x)*y, y)"],
                   ["<linear>", "exp(-cos(x)) * C1"])
    # Sessão interativa sai com rc=0 mesmo em erro de comando: o canal é o texto.
    _, out = run_session(exe, ["y=function(x)", "dsolve(D(y,x)==f(x)*y, y)"])
    if "[exato]" in out or "erro[" not in out:
        problems.append(f"declared-dep-undef-coeff: esperado erro nomeado, obtido out={out.strip()!r}")
    return problems


# ------------------------------------------------------------ formato de nonzero --
def check_nonzero_format(exe):
    """nonzero(símbolo ± constante) imprime como desigualdade: nonzero(-1 + y) -> y != 1.
    Só apresentação (o Assumption interno segue nonzero(...)); o pretty não degrada
    os irmãos da cadeia de condições."""
    problems = []
    expect(problems, "nz-dsolve", exe, "dsolve(D(y,x)==y*(1-y), y)",
           ["y != 1, y != 0"], ["nonzero(-1 + y)", "nonzero(-y^2 + y)", "nonzero(add("])
    expect(problems, "nz-dsolve-2", exe, "dsolve(D(y,x)==y^2+2*y, y)",
           ["y != -2, y != 0"], ["nonzero(2 + y)", "nonzero(y^2 + 2 * y)"])
    expect(problems, "nz-dsolve-3", exe, "dsolve(D(y,x)==(y^2-1)/y, y)",
           ["y != 1, y != -1, y != 0"], ["nonzero((y^2 - 1) * y^(-1))"])
    expect(problems, "nz-intg-4", exe, "intg(1/(y^2-1), y)",
           ["y != 1, y != -1"], ["nonzero(y^2 - 1)"])
    expect(problems, "nz-intg-1", exe, "intg(1/(y-1), y)", ["y != 1"], ["nonzero(-1 + y)"])
    expect(problems, "nz-intg-2", exe, "intg(1/(y+1), y)", ["y != -1"], ["nonzero(1 + y)"])
    expect(problems, "nz-intg-3", exe, "intg(1/(2+y), y)", ["y != -2"], ["nonzero(2 + y)"])
    # Símbolo puro segue nonzero(...) — a fatia não engole formas vizinhas.
    expect(problems, "nz-pure", exe, "dsolve(D(y,x)==x/y, y)", ["nonzero(y)"])
    return problems


# ------------------------------------------------------------ funções declaradas --
def check_declared_functions(exe):
    """Funções "anônimas" (aplicações f(x) estilo Wolfram) só existem declaradas:
    `f=function(x)` normaliza f(x) para o header f e o dsolve resolve como
    dependente. Sem declaração, recusa nomeada — nunca família fabricada.
    `lambda(...)` não é sintaxe do REPL (Lambda é nó de biblioteca, sem reader)."""
    problems = []
    # Dependente como símbolo declarado e como aplicação f(x): mesma família.
    expect_session(problems, "declared-dep-symbol", exe,
                   ["f=function(x)", "dsolve(D(f(x),x)==x*f(x), f, x)"],
                   ["<linear>", "exp(1/2 * x^2) * C1"])
    expect_session(problems, "declared-dep-application", exe,
                   ["f=function(x)", "dsolve(D(f(x),x)==x*f(x), f(x), x)"],
                   ["<linear>", "exp(1/2 * x^2) * C1"])
    expect_session(problems, "declared-dep-2nd", exe,
                   ["f=function(x)", "dsolve(D(f(x),x,2)+f(x)==0, f, x)"],
                   ["<constcoef>", "cos(x) * C1 + sin(x) * C2"])
    # Coeficiente declarado de x: o dsolve RESTAURA f(x) (header f seria constante
    # silenciosa) e devolve a familia em intg nao avaliado. Funcao de OUTRA
    # variavel segue constante em x: f(t) imprime como f(t) no coeficiente.
    expect_session(problems, "declared-coeff", exe,
                   ["f=function(x)", "dsolve(D(y,x)==f(x)*y, y, x)"],
                   ["<linear>", "exp(intg(f(x),x)) * C1"])
    expect_session(problems, "declared-coeff-other-var", exe,
                   ["f=function(t)", "dsolve(D(y,x)==f(t)*y, y, x)"],
                   ["<linear>", "exp(f(t) * x) * C1"])
    # Forma-expressão com dependente declarado: D(f(x),x) formal, diff compõe.
    expect_session(problems, "declared-expr-form", exe,
                   ["f=function(x)", "diff(dsolve(D(f(x),x)==x*f(x), f, x), x)"],
                   ["exp("])
    # Sem declaração: aplicação desconhecida recusa (erro nomeado, sem [exato]).
    rc, out = run(exe, "dsolve(D(f(x),x)==x*f(x), f(x), x)", 30.0)
    if rc == 0 or "[exato]" in out or "erro[nome-desconhecido]" not in out:
        problems.append(f"undeclared-application: esperado erro nomeado, obtido rc={rc} out={out.strip()!r}")
    # lambda(...) não é sintaxe do REPL.
    expect_refuse(problems, "lambda-no-syntax", exe, "eval(lambda(x, x^2))")
    expect_refuse(problems, "lambda-in-dsolve", exe, "dsolve(D(lambda(x,x^2),x)==0, lambda(x,x^2), x)")
    return problems


# ------------------------------------------- integral indefinida nao avaliada --
def check_unevaluated_integral(exe):
    """Funcao declarada desconhecida em coeficiente: a primitiva nao tem forma
    fechada, mas a familia e PROVAVEL por FTC — o dsolve devolve intg(f(x), x)
    nao avaliado em vez de demotar f para constante (exp(f*x)) ou recusar.
    O intg nasce no solver (porta de expressao continua barrada: intg(...) de
    entrada segue operacao nao suportada)."""
    problems = []
    # Linear: y' = f(x)*y -> C*exp(intg(f(x), x)); y' + f(x)*y = 0 -> C*exp(-intg(f(x), x)).
    expect_session(problems, "intg-linear", exe,
                   ["f=function(x)", "dsolve(D(y,x)==f(x)*y, y, x)"],
                   ["<linear>", "exp(intg(f(x),x)) * C1"], ["exp(f * x)"])
    expect_session(problems, "intg-linear-homog", exe,
                   ["f=function(x)", "dsolve(D(y,x)+f(x)*y==0, y, x)"],
                   ["<linear>", "exp(-intg(f(x),x)) * C1"])
    # Linear com forçante: J preservado nao avaliado (exp dentro do intg).
    expect_session(problems, "intg-linear-forcing", exe,
                   ["f=function(x)", "dsolve(D(y,x)==f(x)*y+f(x), y, x)"],
                   ["<linear>", "exp(intg(f(x),x))", "intg(exp(-intg(f(x),x))"])
    # Direct: y' = f(x) -> C + intg(f(x), x); ordem 2 itera o intg.
    expect_session(problems, "intg-direct", exe,
                   ["f=function(x)", "dsolve(D(y,x)==f(x), y, x)"],
                   ["<direct>", "intg(f(x),x)"])
    expect_session(problems, "intg-direct-2nd", exe,
                   ["f=function(x)", "dsolve(D(y,x,2)==f(x), y, x)"],
                   ["<direct>", "intg(intg(f(x),x),x)"])
    # Separavel: y' = f(x)/y -> 1/2*y^2 == C + intg(f(x), x).
    expect_session(problems, "intg-separable", exe,
                   ["f=function(x)", "dsolve(D(y,x)==f(x)/y, y, x)"],
                   ["<separable>", "intg(f(x),x)"])
    # Classe linear: p e q declarados.
    expect_session(problems, "intg-class-linear", exe,
                   ["f=function(x)", "dsolve(linear, f(x), 1)"],
                   ["exp(-intg(f(x),x))", "intg(exp(intg(f(x),x)),x)"])
    # Ordem 2 com coeficiente declarado: recusa honesta (sem cos(f^(1/2)*x) fabricado).
    rc, out = run_session(exe, ["f=function(x)", "dsolve(D(y,x,2)+f(x)*y==0, y, x)"])
    if "[exato]" in out or "coefficient_unsupported_form" not in out:
        problems.append(f"intg-2nd-refuse: esperado recusa nomeada, obtido rc={rc} out={out.strip()!r}")
    # Porta de expressao: intg(...) de ENTRADA segue barrado (o no so nasce no solver).
    expect_refuse(problems, "intg-input-barred", exe, "intg(f(x), x)")
    return problems


# ------------------------------------------------------------ recusas estranhas --
def check_strange_refusals(exe):
    """Formas sem família provável: recusa honesta, nunca palpite."""
    problems = []
    expect_refuse(problems, "strange-square-deriv", exe, "dsolve((D(y,x))^2+y==0, y)")
    expect_refuse(problems, "strange-other-dep", exe, "dsolve(D(y,x)==D(z,x), y)")
    expect_refuse(problems, "strange-solver-limit", exe, "dsolve(D(y,x)+y==x*y^3, y)")
    # Homogênea (y-x)/(y+x): integral fecha em arctan/log — família publicada
    # (expectativa corrigida: a rota homogênea já resolve; ver probe em
    # docs/nodes.md — recusa seria ausência espúria, não honestidade).
    expect(problems, "strange-homog-limit", exe, "dsolve(D(y,x)==(y-x)/(y+x), y)", ["[exato]"])
    # Linear com J=∫cos(x)*e^{cos(x)} sem rota no integrador: mesma recusa da classe declarada.
    expect_refuse(problems, "strange-linear-limit", exe, "dsolve(D(y,x)==sin(x)*y+cos(x), y)")
    expect_refuse(problems, "strange-sine-y", exe, "dsolve(D(y,x)==sin(y), y)")
    return problems


# ------------------------------------------------------------ mutação semeada --
def check_seeded(exe):
    """Mutação gerada por seed fixa: coeficientes 1/2/4 disfarçados e separáveis v/y."""
    problems = []
    rng = random.Random(20261225)
    vars_ = ["x", "t", "rho", "s", "u"]
    deps = ["y", "z", "F", "w"]
    disguises = [
        lambda v: "1",
        lambda v: f"cos(0*{v})",
        lambda v: f"(1+sin(0*{v}))",
        lambda v: f"exp(0*{v})",
        lambda v: f"(({v}+1)/({v}+cos(0*{v})))",
    ]
    coeff_for = {1: "cos({v}) * C1 + sin({v}) * C2",
                 2: "cos(2^(1/2) * {v}) * C1 + sin(2^(1/2) * {v}) * C2",
                 4: "cos(2 * {v}) * C1 + sin(2 * {v}) * C2"}
    n = 0
    for _ in range(24):
        v = rng.choice(vars_)
        dep = rng.choice(deps)
        c = rng.choice([1, 2, 4])
        d = rng.choice(disguises)(v)
        # c * disfarce(v) dobra para c: y'' + c*y = 0 (constcoef).
        term = f"{c}*{d}*{dep}" if c != 1 else f"{d}*{dep}"
        expect(problems, f"seeded-constcoef-{n}", exe,
               f"dsolve(D({dep},{v},2)+{term}==0, {dep})",
               ["<constcoef>", coeff_for[c].format(v=v)], [f"cos(x)"] if v != "x" else [])
        n += 1
    for _ in range(12):
        v = rng.choice(vars_)
        dep = rng.choice(deps)
        expect(problems, f"seeded-sep-{n}", exe, f"dsolve(D({dep},{v})=={v}/{dep}, {dep})",
               ["<separable>", f"1/2 * {dep}^2==1/2 * {v}^2 + C1"],
               [f"1/2 * x^2"] if v != "x" else [])
        n += 1
    return problems


# ------------------------------------------------------------ encadeamento --
def check_chaining(exe):
    """Saída de solve/dsolve como entrada de outras funções (forma-expressão).
    dsolve aninhado devolve a família como Expression: diff/intg/simplify/at
    e bindings a consomem. solve já tinha a forma (lista de regras reparseáveis)."""
    problems = []
    # dsolve por equação aninhado: eval devolve a família (dump canônico).
    expect(problems, "chain-eval-dsolve", exe, "eval(dsolve(D(y,x,2)+y==0, y, x))",
           ["cos(x)", "sin(x)", "C#1"])
    expect(problems, "chain-diff-dsolve", exe, "diff(dsolve(D(y,x,2)+y==0, y, x), x)",
           ["sin(x)", "cos(x)"])
    expect(problems, "chain-diff-dsolve-lin", exe, "diff(dsolve(D(y,x)==x*y, y, x), x)",
           ["exp("])
    expect(problems, "chain-simplify-dsolve", exe, "simplify(dsolve(D(y,x,2)+y==0, y, x))",
           ["cos(x)", "sin(x)"])
    # Forma implícita (separável) também devolve Expression (cond_equal).
    expect(problems, "chain-eval-implicit", exe, "eval(dsolve(D(y,x)==x/y, y, x))",
           ["pow(y,2)", "pow(x,2)"])
    # Formas por classe aninhadas.
    expect(problems, "chain-eval-class", exe, "eval(dsolve(direct, x^2, 1))",
           ["pow(x,3)", "C#1"])
    expect(problems, "chain-diff-class", exe, "diff(dsolve(direct, x^2, 1), x)",
           ["1/3 * 3 * x^2"])
    expect(problems, "chain-eval-linear-class", exe, "eval(dsolve(linear, 1/x, 1))",
           ["pow(x,-1)"])
    # Binding da família e reuso em outra função (sessão).
    expect_session(problems, "chain-binding", exe,
                   ["sol = dsolve(D(y,x,2)+y==0, y, x)", "diff(sol, x)"],
                   ["sin(x)", "cos(x)"])
    # solve: lista de regras como entrada de at/simplify e binding.
    expect(problems, "chain-eval-solve", exe, "eval(solve(x^2-1==0, x))",
           ["list((x==-1),(x==1))"])  # noqa: E501
    expect(problems, "chain-at-solve", exe, "eval(at(x^2, solve(x-2==0, x)))", ["list(4)"])
    expect_session(problems, "chain-binding-solve", exe,
                   ["sol = solve(x^2-1==0, x)", "simplify(sol)"],
                   ["list((x==-1),(x==1))"])  # noqa: E501
    # Recusas nomeadas da forma-expressão (sem [exato] fabricado).
    expect_refuse(problems, "chain-var-required", exe, "eval(dsolve(D(y,x)==y^2, y))")
    expect_refuse(problems, "chain-laplace", exe, "eval(dsolve(laplace, 1, 2))")
    expect_refuse(problems, "chain-class-unknown", exe, "eval(dsolve(foo, 1, 2))")
    expect_refuse(problems, "chain-not-relation", exe, "eval(dsolve(y+1, y, x))")
    # intg da família exp(x^2/2)*C1 é não-elementar: recusa honesta, não chute.
    expect_refuse(problems, "chain-intg-nonel", exe, "intg(dsolve(D(y,x)==x*y, y, x), x)")
    # Guarda: D avulso em eval continua recusando (modo formal não vaza do dsolve).
    expect_refuse(problems, "chain-d-alone", exe, "eval(D(y,x,2))")
    return problems


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--only", default="")
    args = ap.parse_args()

    def selected(prefix):
        return not args.only or prefix.startswith(args.only)

    failures = 0
    total = 0
    for name, fn in [("families", check_families),
                     ("declared_functions", check_declared_functions),
                     ("unevaluated_integral", check_unevaluated_integral),
                     ("chaining", check_chaining),
                     ("nonzero_format", check_nonzero_format),
                     ("disguises", check_disguises),
                     ("mixed", check_mixed),
                     ("undefined_functions", check_undefined_functions),
                     ("strange_refusals", check_strange_refusals),
                     ("seeded", check_seeded)]:
        if not selected(name):
            continue
        total += 1
        problems = fn(args.exe)
        if problems:
            failures += 1
            print(f"FALHOU {name}: " + "; ".join(problems))
        else:
            print(f"ok {name}")
    print(f"\n{total - failures}/{total} grupos de mutação de dsolve passaram")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
