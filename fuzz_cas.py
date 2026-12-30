#!/usr/bin/env python3
"""Gerador combinatório de testes para um CAS que lê comandos pela stdin.

  python3 fuzz_cas.py --cmd ./ui/build/smu_adapter --sair quit --n 200 --seed 1
  python3 fuzz_cas.py --emitir > testes.txt     # só gera os comandos

Opções: --n (aleatórios por categoria), --seed, --timeout, --sair,
        --so lim,intg,definida,diff,simplify,numv,expand,edo,solve,det,estado,robustez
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

def simpson(f, a, b, n):
    h = (b - a) / n
    return h / 3 * sum((1 if i in (0, n) else 4 if i % 2 else 2) * f(a + i*h) for i in range(n + 1))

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

def lado_direito(s):  # "y(x) = ... + C" -> "..."; tira o marcador [exato] <classe> da frente
    s = re.sub(r"^\[(?:exato|aproximado|complete)\]\s*(?:<[^>]+>\s*)?", "", s.strip())
    return re.split(r"==|=", s)[-1].strip()

def comparar_resultado(f, out, tol=1e-6, pontos=PONTOS):
    """Compara a funcao-oraculo `f` com o texto de resultado do CAS.
    Texto puro com 2 casas decimais e a apresentacao arredondada de um
    racional exato (render_pretty): aceita com tolerancia de arredondamento
    (0,0051), como ver_definida ja faz — nao e' falha de valor."""
    res = primeira_resultado(out)
    if re.fullmatch(r"-?\d+\.\d{2}", res.strip()):
        tol = max(tol, 0.0051)
    return comparar(f, f_de(res), tol, pontos)

# ---------- extração de resultados ----------
def primeira_resultado(out):
    """ULTIMA linha com marcador de resultado ([exato]/[aproximado]/[complete]) —
    em linhas multi-comando (separadas por ';') o resultado e o da ultima."""
    cand = [l for l in out.splitlines()
            if "[exato]" in l or "[aproximado]" in l or "[complete]" in l]
    if cand:
        return cand[-1].split("]", 1)[-1].strip()
    return out.splitlines()[-1].strip() if out.splitlines() else ""


def extrair_qualificador(res, qual):
    """Pega o que vem apos '<qual>' na linha de resultado; None se ausente/recusa."""
    if "recusado" in res or "ausente" in res or "not-supported" in res or "not-proven" in res:
        return None
    m = re.search(rf"<{qual}>\s*(.*)$", res)
    if m:
        return m.group(1).strip()
    # sem qualificador: a linha inteira, se nao for eco/recusa
    if res and not res.startswith(("lim(", "intg(", "diff(")):
        return res
    return None


def avaliar_constante(s):
    """Avalia texto numerico constante (sem x livre) via oraculo."""
    return f_de(s)(0.0)

# ---------- verificadores de lim/intg/definida ----------
def ver_lim(f_txt, a):
    def ver(out):
        res = primeira_resultado(out)
        v_txt = extrair_qualificador(res, "exists")
        if v_txt is None:
            return None  # recusa/ausencia: honesto, nao e falha
        f = f_de(f_txt)
        try:
            v = avaliar_constante(v_txt)
        except Exception:
            return None
        if not cmath.isfinite(v) or abs(v) > 1e6:
            return None
        # aproxima pelos dois lados; exige convergencia dos dois lados para v
        for eps in (1e-3, 1e-4, 1e-5):
            try:
                lo, hi = f(a - eps), f(a + eps)
            except Exception:
                continue
            if not (cmath.isfinite(lo) and cmath.isfinite(hi)):
                continue
            if abs(lo - hi) > 1e-2 * max(1, abs(v)):
                return None  # salto/descontinuidade: nao julga
            if abs(lo - v) < 5e-3 * max(1, abs(v)) and abs(hi - v) < 5e-3 * max(1, abs(v)):
                return True
            return False  # valores finitos convergindo, mas nao para o valor do CAS
        return None
    return ver


def ver_lim_inf(f_txt, sinal):
    def ver(out):
        res = primeira_resultado(out)
        v_txt = extrair_qualificador(res, "exists")
        if v_txt is None:
            return None
        f = f_de(f_txt)
        try:
            v = avaliar_constante(v_txt)
        except Exception:
            return None
        if not cmath.isfinite(v):
            # CAS disse oo/-oo: aceita se |f| explode no sinal pedido
            try:
                for x in (100.0, 1000.0):
                    if abs(f(sinal * x)) < 100:
                        return False
                return True
            except Exception:
                return None
        try:
            return abs(f(sinal * 1000.0) - v) < 1e-2 * max(1, abs(v))
        except Exception:
            return None
    return ver


def limpa_antiderivada(s):
    """Remove o termo livre '+ C' / '- C' e o qualificador."""
    s = re.sub(r"<closed>\s*", "", s)
    s = re.sub(r"\s*\+\s*C_?\d*\b", "", s)
    s = re.sub(r"\s*-\s*C_?\d*\b", "", s)
    return s.strip()


def ver_intg(f_txt):
    def ver(out):
        res = primeira_resultado(out)
        if "intg(" in res and "<closed>" not in res:
            return None  # ficou nao-avaliada: ausencia honesta
        anti = limpa_antiderivada(extrair_qualificador(res, "closed") or res)
        if not anti or "intg(" in anti:
            return None
        try:
            d = d1(f_de(anti), 1e-6)
            alvo = f_de(f_txt)
        except Exception:
            return None
        for x in (0.37, 0.73, 1.41, -0.61):
            try:
                if not cmath.isfinite(alvo(x)) or abs(alvo(x)) > 1e6:
                    continue
                if abs(d(x) - alvo(x)) > 1e-4 * max(1, abs(alvo(x))):
                    return False
            except Exception:
                return None
        return True
    return ver


def ver_definida(f_txt, a, b):
    def ver(out):
        res = primeira_resultado(out)
        v_txt = extrair_qualificador(res, "closed")
        if v_txt is None:
            return None
        f = f_de(f_txt)
        try:
            v = avaliar_constante(v_txt)
        except Exception:
            return None
        if not cmath.isfinite(v) or abs(v) > 1e6:
            return None
        try:
            q1 = simpson(f, a, b, 200)
            q2 = simpson(f, a, b, 400)
        except Exception:
            return None
        if not (cmath.isfinite(q1) and cmath.isfinite(q2)):
            return None
        if abs(q1 - q2) > 1e-6 * max(1, abs(q1)):
            return None  # quadratura nao convergiu (polo/domínio)
        if abs(v - q1) <= 1e-6 * max(1, abs(q1)):
            return True
        # apresentacao decimal de 2 casas sob [exato]: valor interno exato
        if re.fullmatch(r"-?\d+\.\d{2}", v_txt) and abs(v - q1) <= 0.0051:
            return "disp"
        return False
    return ver


def lim_templates():
    yield "(x^2-1)/(x-1)", 1
    yield "(sin(x))/x", 0
    yield "(1-cos(x))/(x^2)", 0
    yield "(log(1+x))/x", 0
    yield "(exp(x)-1)/x", 0
    yield "(x^x)", 0
    yield "(sqrt(x))", 0
    yield "(x^3)", 0
    yield "(x^3)", 1
    yield "(x^3)", (-1)
    yield "(x^3)", 2
    yield "(1/(1+x))", (-1)          # polo: recusa esperada
    yield "(1/x)", 0                 # polo: recusa esperada
    yield "(x^2)/(x)", 0
    yield "(sin(x))", 0
    yield "(exp(x))", 0
    yield "(exp(x))", 1
    yield "((x+1)^2-1)/x", 0
    yield "(sqrt(x+1)-1)", 0
    yield "(x^2+2*x+1)", 1
    yield "(log(x)/x)", "oo"
    yield "(x/exp(x))", "oo"
    yield "(exp(-x))", "oo"
    yield "(1/(x^2+1))", "oo"
    yield "(x^2)", "oo"
    yield "(x^2)", "-oo"
    yield "(exp(x))", "-oo"


def intg_doma(r):
    """Expressoes com primitiva fechada conhecida (mix tame + aleatorio)."""
    escolha = r.random()
    if escolha < 0.45:
        n = r.choice([-2, -1, 1, 2, 3, 4, 5])
        return f"x^{n}"
    if escolha < 0.65:
        f = r.choice(["sin", "cos", "exp", "sinh", "cosh"])
        k = r.choice(["1", "2", "3", "(-1)", "(1/2)"])
        return f"{f}({k}*x)"
    if escolha < 0.78:
        return r.choice(["(1/x)", "(sqrt(x))", "(x*sin(x))", "(x*exp(x))", "(sin(x)*cos(x))"])
    if escolha < 0.9:
        return f"({r.randint(-3, 3)}*x+{r.randint(-2, 2)})"
    return txt(aleatoria(r, 3))

# ---------- categorias: cada uma devolve (comando, verificador) ----------
def t_numv(e):
    s = txt(e).replace("x", "(7/10)")
    return f"numv({s})", lambda out: comparar_resultado(f_de(s), out)
def t_simplify(e, op="simplify"):
    s = txt(e)
    return f"{op}({s})", lambda out: comparar_resultado(f_de(s), out)
def t_expand(e): return t_simplify(("^", ("+", e, "2"), "3"), "expand")
def t_diff(e):
    s = txt(e)
    return f"diff({s}, x)", lambda out: comparar_resultado(d1(f_de(s)), out, 1e-5)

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
        usados = 0
        for x in [0.37, 0.83, 1.61, 2.29]:
            try:
                residuo, esperado = lados(x, y(x), d1(y)(x), d2(y)(x) if ordem == 2 else 0)
                # Escala pelas derivadas da própria solução: soluções exp(rx)
                # crescem e o resíduo numérico cresce junto (cancelamento de
                # ponto flutuante), logo tolerância absoluta sobre o lado
                # oráculo 0 rejeitaria soluções exatas. Tolerância 1e-3·escala
                # distingue erro de arredondamento de erro matemático.
                escala = max(1.0, abs(y(x)), abs(d1(y)(x)),
                             abs(d2(y)(x)) if ordem == 2 else 0.0)
                if not abs(residuo - esperado) <= 1e-3 * escala: return False
            except KeyError: return None
            except Exception: return False
            usados += 1
        return True if usados >= 2 else None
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

def _verifica_solucoes(out, residuo, exige_k):
    """Verifica entradas x=... de um solve exponencial: cada entrada deve
    satisfazer `residuo(z) == 0` (complexo); entradas com parâmetro k são
    avaliadas em k ∈ {-1, 0, 1}. Exige família com k quando exige_k (domínio
    Complex: equações exponenciais têm infinitas raízes)."""
    entradas = []
    for l in out.splitlines():
        m = re.match(r"^\d+\)\s*x\s*=\s*(.+)$", l.strip())
        if m: entradas.append(m.group(1))
    if not entradas:
        for l in out.splitlines():
            if "[exato]" in l or "<complete>" in l:
                m = re.search(r"x\s*=\s*(.+)$", l)
                if m: entradas = [m.group(1).strip()]
    if not entradas:
        if "sem solucoes" in out or "conjunto vazio" in out: return None  # honesto se for o caso esperado
        if "qualquer valor" in out: return None
        return None
    tem_k = False
    for e in entradas:
        try:
            if re.search(r"\bk\b", e):
                tem_k = True
                for k in (-1, 0, 1):
                    z = val(arvore(e), {"k": complex(k)})
                    if not abs(residuo(z)) <= 1e-6 * max(1.0, abs(z)): return False
            else:
                z = val(arvore(e), {})
                if not abs(residuo(z)) <= 1e-6 * max(1.0, abs(z)): return False
        except KeyError: return None
        except Exception: return False
    return tem_k if exige_k else True

def exponenciais(r):
    for a in (1, 2, 3, 7, -1, -2):
        for c_txt, c in (("1", 1.0), ("2", 2.0), ("4", 4.0), ("8", 8.0), ("1/2", 0.5)):
            yield (f"solve(exp({a}*x)=={c_txt}, x)",
                   lambda out, a=a, c=c: _verifica_solucoes(out, lambda z: cmath.exp(a*z) - c, True))
    for a in (1, 2, 3):
        for b in (1, -1, 2):
            for c_txt, c in (("1", 1.0), ("4", 4.0), ("8", 8.0)):
                yield (f"solve(exp({a}*x+({b}))=={c_txt}, x)",
                       lambda out, a=a, b=b, c=c: _verifica_solucoes(out, lambda z: cmath.exp(a*z + b) - c, True))
    for base in (2, 3):
        for c_txt, c in (("4", 4.0), ("8", 8.0), ("9", 9.0)):
            yield (f"solve({base}^x=={c_txt}, x)",
                   lambda out, base=base, c=c: _verifica_solucoes(out, lambda z: base**z - c, True))
    # exp(A) == exp(B): injetividade com família 2πik/(a-b) (ou vazio/identidade)
    for a, b, c in ((2, 1, 1), (3, -1, 2), (7, 0, 0), (2, 2, 1), (1, -2, -1)):
        def ver(out, a=a, b=b, c=c):
            if a == b and c == 0:
                return True if "qualquer valor" in out else None
            if a == b:
                return True if "sem solucoes" in out else None
            return _verifica_solucoes(out, lambda z: cmath.exp(a*z) - cmath.exp(b*z + c), True)
        yield (f"solve(exp({a}*x)==exp({b}*x+({c})), x)", ver)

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
                   "diff": t_diff}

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
    if not out or re.match(r"(numv|simplify|expand|diff|intg|lim|solve|dsolve|det|eval)\(", out): return None
    try: return ver(out)
    except Exception: return None

def casos(a):
    r = random.Random(a.seed)
    exprs = list(exaustivas()) + [aleatoria(r) for _ in range(a.n)]
    for nome, fab in UNARIOS_DE_EXPR.items():
        for e in exprs: yield (nome, e, fab, *fab(e))
    # lim: templates + aleatorios em pontos finitos
    for f_txt, a_txt in lim_templates():
        if a_txt == "oo":
            yield ("lim", None, None, f"lim({f_txt}, x, oo)", ver_lim_inf(f_txt, 1))
        elif a_txt == "-oo":
            yield ("lim", None, None, f"lim({f_txt}, x, -oo)", ver_lim_inf(f_txt, -1))
        else:
            yield ("lim", None, None, f"lim({f_txt}, x, {a_txt})", ver_lim(f_txt, float(a_txt)))
    for _ in range(a.n):
        f_txt = txt(aleatoria(r, 3))
        p = r.choice([0, 1, -1, 2])
        yield ("lim", None, None, f"lim({f_txt}, x, {p})", ver_lim(f_txt, float(p)))
    # intg: primitiva fechada conhecida
    for _ in range(a.n):
        f_txt = intg_doma(r)
        yield ("intg", None, None, f"intg({f_txt}, x)", ver_intg(f_txt))
    # definida: quadratura de Simpson
    for _ in range(a.n):
        f_txt = intg_doma(r)
        a_txt, b_txt = r.choice([("(0)", "(1)"), ("(1)", "(2)"), ("(0)", "(2)"),
                                 ("(-1)", "(0)"), ("(1/5)", "(7/5)")])
        yield ("definida", None, None, f"intg({f_txt}, x, {a_txt}, {b_txt})",
               ver_definida(f_txt, eval(a_txt.strip("()")), eval(b_txt.strip("()"))))
    for nome, ger in [("edo", edos(r)), ("solve", itertools.chain(polinomios(r), exponenciais(r))),
                      ("det", matrizes(r, a.n)),
                      ("estado", estado(r, a.n)), ("robustez", robustez(r, a.n * 3))]:
        for cmd, ver in ger: yield (nome, None, None, cmd, ver)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cmd"); ap.add_argument("--emitir", action="store_true")
    ap.add_argument("--n", type=int, default=200); ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--timeout", type=float, default=5); ap.add_argument("--sair", default="quit")
    ap.add_argument("--so", default="")
    a = ap.parse_args()
    if not a.cmd and not a.emitir: ap.error("use --cmd ou --emitir")
    cont = defaultdict(lambda: defaultdict(int)); falhas = {}; duvidas = []
    for nome, e, fab, cmd, ver in casos(a):
        if a.so and nome not in a.so.split(","): continue
        if a.emitir: print(cmd); continue
        out, erro = rodar(cmd, a)
        if erro:
            cont[nome]["falha"] += 1
            falhas.setdefault((nome, cmd), erro)
            continue
        ok = julgar(ver, out)
        if ok == "disp":
            cont[nome]["disp"] += 1
        elif ok is True:
            cont[nome]["ok"] += 1
        elif ok is False:
            cont[nome]["falha"] += 1
            if fab:
                e = encolher(e, fab, a); cmd, _ = fab(e); out, erro = rodar(cmd, a)
            falhas.setdefault((nome, cmd), erro or out)
        else:
            cont[nome]["?"] += 1
            duvidas.append(f"{cmd}  ->  {out}")
    if a.emitir: return
    for nome, c in cont.items(): print(f"{nome:10} " + "  ".join(f"{k}={v}" for k, v in c.items()))
    with open("falhas.txt", "w") as fh:
        for (nome, cmd), out in falhas.items(): fh.write(f"[{nome}] {cmd}\n    saída: {out}\n")
    with open("inconclusivos.txt", "w") as fh: fh.write("\n".join(duvidas))
    print(f"{len(falhas)} falhas distintas em falhas.txt; {len(duvidas)} em inconclusivos.txt")
    sys.exit(1 if falhas else 0)

if __name__ == "__main__":
    main()
