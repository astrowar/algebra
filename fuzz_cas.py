#!/usr/bin/env python3
"""Gerador combinatório de testes para um CAS que lê comandos pela stdin.

  python3 fuzz_cas.py --cmd ./meucas            # roda e verifica
  python3 fuzz_cas.py --emitir > testes.txt     # só gera os comandos
Opções: --n (aleatórios por categoria), --seed, --timeout, --sair, --so diff,intg
Se o formato de saída do seu CAS for diferente, ajuste limpar().
"""
import argparse, ast, cmath, itertools, math, random, re, shlex, subprocess, sys
from collections import defaultdict

# ---------- expressões como tuplas ----------
ATOMOS = ["x", "2", "3", "(-1)", "(1/2)", "pi", "e"]
UNARIAS = ["sin", "cos", "exp", "log", "sqrt", "sinh", "cosh", "coth", "erf", "abs", "-"]
BINARIAS = ["+", "-", "*", "/", "^"]

def txt(t):
    if isinstance(t, str): return t
    if len(t) == 2: return f"(-{txt(t[1])})" if t[0] == "-" else f"{t[0]}({txt(t[1])})"
    return f"({txt(t[1])}{t[0]}{txt(t[2])})"

def exaustivas():
    yield from ATOMOS
    for f, a in itertools.product(UNARIAS, ATOMOS): yield (f, a)
    for op, a, b in itertools.product(BINARIAS, ATOMOS, ATOMOS):
        if "x" in (a, b): yield (op, a, b)
    for f, g in itertools.product(UNARIAS, UNARIAS): yield (f, (g, "x"))      # composições
    for op, f, g in itertools.product(BINARIAS, UNARIAS[:6], UNARIAS[:6]):
        yield (op, (f, "x"), (g, "x"))

def aleatoria(r, p=3):
    if p == 0 or r.random() < .2: return r.choice(ATOMOS + ["x"] * 4)
    if r.random() < .45: return (r.choice(UNARIAS), aleatoria(r, p - 1))
    return (r.choice(BINARIAS), aleatoria(r, p - 1), aleatoria(r, p - 1))

# ---------- avaliador independente (o oráculo) ----------
def serie(z, termo, n=80):
    if abs(z) > 12: raise ValueError("fora do alcance da série")
    return sum(termo(z, k) for k in range(n))

FUN = {
 "sin": cmath.sin, "cos": cmath.cos, "tan": cmath.tan, "exp": cmath.exp,
 "log": cmath.log, "ln": cmath.log, "sqrt": cmath.sqrt, "abs": abs,
 "sinh": cmath.sinh, "cosh": cmath.cosh, "tanh": cmath.tanh,
 "coth": lambda z: cmath.cosh(z) / cmath.sinh(z),
 "atan": cmath.atan, "asin": cmath.asin, "acos": cmath.acos,
 "erf": lambda z: complex(math.erf(z.real)) if z.imag == 0 else 1 / 0,
 "erfi": lambda z: 2 / math.sqrt(math.pi) * serie(z, lambda z, k: z**(2*k+1) / math.factorial(k) / (2*k+1)),
 "si": lambda z: serie(z, lambda z, k: (-1)**k * z**(2*k+1) / math.factorial(2*k+1) / (2*k+1)),
}
CONST = {"pi": math.pi, "e": math.e, "I": 1j}
OPS = {ast.Add: lambda a, b: a + b, ast.Sub: lambda a, b: a - b, ast.Mult: lambda a, b: a * b,
       ast.Div: lambda a, b: a / b, ast.Pow: lambda a, b: a ** b}

def norm(z):  # evita -0j, que trocaria o ramo de log/sqrt
    z = complex(z)
    return complex(z.real, z.imag + 0.0)

def arvore(s):
    return ast.parse(s.replace("^", "**").strip(), mode="eval").body

def val(n, env):
    if isinstance(n, ast.Constant): return norm(n.value)
    if isinstance(n, ast.Name): return norm(env[n.id] if n.id in env else CONST[n.id])
    if isinstance(n, ast.UnaryOp):
        v = val(n.operand, env); return norm(-v) if isinstance(n.op, ast.USub) else v
    if isinstance(n, ast.BinOp): return norm(OPS[type(n.op)](val(n.left, env), val(n.right, env)))
    if isinstance(n, ast.Call): return norm(FUN[n.func.id.lower()](*[val(a, env) for a in n.args]))
    raise KeyError(type(n).__name__)

def f_de(s, extra={}):
    a = arvore(s)
    return lambda x: val(a, {**extra, "x": x})

PONTOS = [0.37, 0.83, 1.61, 2.29, -0.71, -1.43]

def comparar(f, g, tol=1e-6, pontos=PONTOS):
    """True = iguais, False = diferentes, None = não deu para avaliar."""
    usados = 0
    for x in pontos:
        try: a = f(x)          # oráculo: se falhar, o ponto é descartado
        except Exception: continue
        if not cmath.isfinite(a) or abs(a) > 1e6: continue
        try: b = g(x)
        except KeyError: return None                        # função desconhecida
        except Exception: return False                      # CAS indefinido onde não devia
        if not abs(a - b) <= tol * max(1, abs(a)): return False
        usados += 1
    return True if usados >= 2 else None

def d1(f, h=1e-5): return lambda x: (f(x + h) - f(x - h)) / (2 * h)
def d2(f, h=1e-4): return lambda x: (f(x + h) - 2 * f(x) + f(x - h)) / (h * h)

# ---------- execução do CAS ----------
def limpar(saida, comando):
    linhas = []
    for l in saida.splitlines():
        l = re.sub(r"^\s*>+\s*", "", l).strip()
        if not l or l.startswith("sm-ui"): continue
        if l in (comando, "q", "quit", "exit", "bye", "Bye"): continue
        if l.startswith(comando):  # eco do comando colado ao resultado
            l = l[len(comando):].strip()
        if l: linhas.append(l)
    return "\n".join(linhas)

def rodar(cmd, a):
    try:
        p = subprocess.run(shlex.split(a.cmd), input=f"{cmd}\n{a.sair}\n", capture_output=True,
                           text=True, errors="replace", timeout=a.timeout)
    except subprocess.TimeoutExpired: return None, "TIMEOUT"
    if p.returncode < 0 or "Traceback" in p.stderr or "panic" in p.stderr:
        return None, f"CRASH (código {p.returncode})"
    return limpar(p.stdout, cmd), None

def lado_direito(s):  # "y(x) = ... + C" -> "..."
    return re.split(r"==|=", s)[-1].strip()

# ---------- categorias: cada uma devolve (comando, verificador) ----------
def primeira_resultado(out):
    """ULTIMA linha com marcador de resultado ([exato]/[aproximado]/[complete]) —
    em linhas multi-comando (separadas por ';') o resultado e o da ultima."""
    cand = [l for l in out.splitlines()
            if "[exato]" in l or "[aproximado]" in l or "[complete]" in l]
    if cand:
        return cand[-1].split("]", 1)[-1].strip()
    return out.splitlines()[-1].strip() if out.splitlines() else ""


def t_numv(e):
    s = txt(e).replace("x", "(7/10)")
    return f"numv({s})", lambda out: comparar(f_de(s), f_de(primeira_resultado(out)))
def t_simplify(e, op="simplify"):
    s = txt(e)
    return f"{op}({s})", lambda out: comparar(f_de(s), f_de(primeira_resultado(out)))
def t_expand(e): return t_simplify(("^", ("+", e, "2"), "3"), "expand")
def t_diff(e):
    s = txt(e)
    return f"diff({s}, x)", lambda out: comparar(d1(f_de(s)), f_de(primeira_resultado(out)), 1e-5)
def t_intg(e):
    s = txt(e)
    return f"intg({s}, x)", lambda out: comparar(f_de(s), d1(f_de(primeira_resultado(out))), 1e-5)

def simpson(f, a, b, n):
    h = (b - a) / n
    return h / 3 * sum((1 if i in (0, n) else 4 if i % 2 else 2) * f(a + i*h) for i in range(n + 1))

def t_definida(e):
    s = txt(e)
    def ver(out):
        try:
            v = simpson(f_de(s), .2, 1.4, 200)
            if abs(v - simpson(f_de(s), .2, 1.4, 400)) > 1e-7 * max(1, abs(v)): return None
        except Exception: return None
        return comparar(lambda _: v, f_de(primeira_resultado(out)), 1e-5)
    return f"intg({s}, x, 1/5, 7/5)", ver

def edos(r):
    coef = [-3, -2, -1, 0, 1, 2, 4]
    forc = ["0", "1", "x", "x^2", "exp(x)", "exp(-x)", "sin(x)", "cos(2*x)"]
    for a, b, g in itertools.product(coef, coef, forc):
        eq = f"D(y,x,2)+({a})*D(y,x)+({b})*y==({g})"
        yield f"dsolve({eq},y)", ver_edo(2, lambda x, y, p, q, a=a, b=b, g=g: (q + a*p + b*y, f_de(g)(x)))
    for p_, g in itertools.product(["1", "2", "(-1)", "x", "1/x", "cos(x)"], forc):
        eq = f"D(y,x)+({p_})*y==({g})"
        yield f"dsolve({eq},y)", ver_edo(1, lambda x, y, p, q, p_=p_, g=g: (p + f_de(p_)(x)*y, f_de(g)(x)))

def ver_edo(ordem, lados):
    def ver(out):
        linhas = [l for l in out.splitlines() if "[exato]" in l or "<complete>" in l]
        s = lado_direito(linhas[0]) if linhas else lado_direito(out)
        cs = sorted(set(re.findall(r"\bC_?\d*\b", s)))
        if "dsolve" in s or not s: return None
        if len(cs) != ordem: return False                 # solução geral incompleta
        y = f_de(s, {c: v for c, v in zip(cs, [0.7, -1.3])})
        esq = lambda x: lados(x, y(x), d1(y)(x), d2(y)(x) if ordem == 2 else 0)
        return comparar(lambda x: esq(x)[1], lambda x: esq(x)[0], 1e-4, [0.37, 0.83, 1.61, 2.29])
    return ver

def polinomios(r):
    for raizes in itertools.combinations_with_replacement([-3, -1, 0, 1, 2, 5], 3):
        p = "*".join(f"(x-({k}))" for k in raizes)
        def ver(out, esperado=set(raizes)):
            itens = []
            for l in out.splitlines():
                m = re.match(r"^\d+\)\s*(.*)$", l.strip())
                if m: itens.append(lado_direito(m.group(1)))
            if not itens:
                itens = [lado_direito(i) for i in out.strip("[]{} ").split(",")]
            try: achadas = [f_de(i)(0) for i in itens]
            except Exception: return None
            return all(any(abs(z - k) < 1e-6 for z in achadas) for k in esperado) and \
                   all(any(abs(z - k) < 1e-6 for k in esperado) for z in achadas)
        yield f"solve(expand({p})==0, x)", ver

def det_exato(m):
    if len(m) == 1: return m[0][0]
    return sum((-1)**j * m[0][j] * det_exato([l[:j] + l[j+1:] for l in m[1:]]) for j in range(len(m)))

def matrizes(r, n):
    for _ in range(n):
        k = r.randint(2, 4)
        m = [[r.choice([-3, -1, 0, 0, 1, 2, 7]) for _ in range(k)] for _ in range(k)]
        yield f"det({m})", lambda out, d=det_exato(m): comparar(lambda _: d, f_de(primeira_resultado(out)))

def estado(r, n):
    """Atribuições irrelevantes ou sobrescritas não podem mudar o resultado."""
    for _ in range(n):
        s = txt(("*", "a", aleatoria(r, 2)))
        lixo = "; ".join(f"{r.choice(['b','z','k'])} = {r.randint(-5, 9)}" for _ in range(r.randint(1, 30)))
        cmd = f"{lixo}; a = 9; a = 2; eval({s})"
        yield cmd, lambda out, s=s: comparar(f_de(s, {"a": 2}), f_de(primeira_resultado(out), {"a": 2}))

def robustez(r, n):
    """Entradas estranhas: só exige que não trave nem quebre."""
    pecas = ["x", "y", "1", "0", "oo", "I", "+", "-", "*", "/", "^", "(", ")", "[", "]", ",", "==", "<", "=", ";", "!",
             "sin(", "D(", "intg(", "solve(", "dsolve(", "lim(", "det(", "diff("]
    for _ in range(n):
        yield "".join(r.choice(pecas) for _ in range(r.randint(1, 14))), None

UNARIOS_DE_EXPR = {"numv": t_numv, "simplify": t_simplify, "expand": t_expand,
                   "diff": t_diff, "intg": t_intg, "definida": t_definida}

def encolher(e, fab, a):
    """Procura a menor subexpressão que ainda falha."""
    while isinstance(e, tuple):
        for filho in e[1:]:
            cmd, ver = fab(filho)
            out, erro = rodar(cmd, a)
            if erro or julgar(ver, out) is False:
                e = filho; break
        else: break
    return e

def julgar(ver, out):
    if ver is None: return True
    if not out or re.match(r"(numv|simplify|expand|diff|intg|solve|dsolve|det|eval)\(", out): return None
    try: return ver(out)
    except Exception: return None

def casos(a):
    r = random.Random(a.seed)
    exprs = list(exaustivas()) + [aleatoria(r) for _ in range(a.n)]
    for nome, fab in UNARIOS_DE_EXPR.items():
        for e in exprs: yield (nome, e, fab, *fab(e))
    for nome, ger in [("edo", edos(r)), ("solve", polinomios(r)), ("det", matrizes(r, a.n)),
                      ("estado", estado(r, a.n)), ("robustez", robustez(r, a.n * 3))]:
        for cmd, ver in ger: yield (nome, None, None, cmd, ver)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cmd"); ap.add_argument("--emitir", action="store_true")
    ap.add_argument("--n", type=int, default=200); ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--timeout", type=float, default=5); ap.add_argument("--sair", default="q")
    ap.add_argument("--so", default="")
    a = ap.parse_args()
    if not a.cmd and not a.emitir: ap.error("use --cmd ou --emitir")
    cont = defaultdict(lambda: defaultdict(int)); falhas = {}; duvidas = []
    for nome, e, fab, cmd, ver in casos(a):
        if a.so and nome not in a.so.split(","): continue
        if a.emitir: print(cmd); continue
        out, erro = rodar(cmd, a)
        ok = False if erro else julgar(ver, out)
        cont[nome]["ok" if ok else "falha" if ok is False else "?"] += 1
        if ok is None: duvidas.append(f"{cmd}  ->  {out}")
        if ok is False:
            if fab:
                e = encolher(e, fab, a); cmd, _ = fab(e); out, erro = rodar(cmd, a)
            falhas.setdefault((nome, cmd), erro or out)
    if a.emitir: return
    for nome, c in cont.items(): print(f"{nome:10} " + "  ".join(f"{k}={v}" for k, v in c.items()))
    with open("falhas.txt", "w") as fh:
        for (nome, cmd), out in falhas.items(): fh.write(f"[{nome}] {cmd}\n    saída: {out}\n")
    with open("inconclusivos.txt", "w") as fh: fh.write("\n".join(duvidas))
    print(f"{len(falhas)} falhas distintas em falhas.txt; {len(duvidas)} em inconclusivos.txt")
    sys.exit(1 if falhas else 0)

if __name__ == "__main__":
    main()
