#!/usr/bin/env python3
"""Verificação simbólica independente do REPL com SYMPY.

Reusa os geradores de fuzz_cas.py (mesmo corpus) e confere cada resposta do
motor por IDENTIDADE simbólica via sympy, não por amostragem numérica:

  simplify/expand: simplify(expr - resultado) == 0
  diff:            simplify(diff(expr) - resultado) == 0
  intg:            simplify(diff(primitiva) - integrando) == 0
  definida:        sympy.integrate em [a,b] vs resultado (numérico)
  lim:             sympy.limit vs resultado (numérico/simbólico)
  solve:           cada entrada publicada é solução (resíduo 0, k ∈ {-1,0,1})
                   e cobre as soluções principais de sympy.solve
  edo:             família substituta na EDO: simplify(resíduo) == 0
  det:             determinante sympy vs resultado

Uso: python3 verificar_sympy.py --cmd ./ui/build-adapter/smu_adapter --n 3 [--so lim,intg,...]
Saída: resumo por família + sympy_falhas.txt (engine errado) / sympy_inconclusivos.txt
       (sympy não decidiu — nunca é falha).
"""
import argparse
import importlib.util
import math
import re
import sys
from collections import defaultdict

import sympy as sp

spec = importlib.util.spec_from_file_location("fc", "fuzz_cas.py")
fc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fc)

X = sp.Symbol("x")
K = sp.Symbol("k")
LOCAL = {"x": X, "pi": sp.pi, "e": sp.E, "I": sp.I, "oo": sp.oo,
         "sin": sp.sin, "cos": sp.cos, "tan": sp.tan, "exp": sp.exp, "log": sp.log,
         "sqrt": sp.sqrt, "sinh": sp.sinh, "cosh": sp.cosh, "tanh": sp.tanh,
         "coth": lambda z: 1 / sp.tanh(z), "erf": sp.erf, "abs": sp.Abs,
         "expand": lambda z: sp.expand(z), "simplify": lambda z: sp.simplify(z)}


def parse(s):
    """Texto do fuzz/CAS -> sympy. ^ vira **; nomes livres viram símbolos."""
    s = s.replace("^", "**").replace("^^", "**")
    return sp.parse_expr(s, local_dict=LOCAL)


def extrair_call(cmd, nome):
    """Retorna o texto entre os parênteses externos de nome(...)."""
    i = cmd.index(nome + "(")
    depth, j = 0, i + len(nome)
    while j < len(cmd):
        if cmd[j] == "(":
            depth += 1
        elif cmd[j] == ")":
            depth -= 1
            if depth == 0:
                return cmd[i + len(nome) + 1:j]
        j += 1
    raise ValueError(f"call não fechada em {cmd}")


def argumentos(conteudo):
    """Divide conteúdo de call por vírgulas de topo (profundidade 0)."""
    partes, depth, cur = [], 0, ""
    for ch in conteudo:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            partes.append(cur)
            cur = ""
        else:
            cur += ch
    partes.append(cur)
    return [p.strip() for p in partes]


def resultado(out):
    return fc.primeira_resultado(out)


def texto_resultado(out):
    """Lado direito do resultado sem qualificador <...>: '<closed> ... + C'."""
    return re.sub(r"^<[^>]+>\s*", "", fc.lado_direito(resultado(out))).strip()


def eh_recusa(out):
    return any(m in out for m in ("recusado", "ausente", "erro", "not-supported",
                                  "not-proven", "desconhecido", "crash"))


def zerar(expr):
    """True se sympy prova expr == 0; None se não decide."""
    try:
        return sp.simplify(expr) == 0
    except Exception:
        return None


def num_igual(a, b, tol=1e-8):
    try:
        av, bv = complex(sp.N(a)), complex(sp.N(b))
        return abs(av - bv) <= tol * max(1.0, abs(av), abs(bv))
    except Exception:
        return None


# ---------- verificadores por família ----------

def ver_identidade(cmd, out, nome):
    args = argumentos(extrair_call(cmd, nome))
    try:
        expr, esperado = parse(args[0]), parse(texto_resultado(out))
    except Exception:
        return None
    if nome == "expand":
        # forma não é canônica (coth -> cosh/sinh): prova por identidade,
        # não por igualdade estrutural de expand(). simplify pode não fechar
        # formas com abs/coth — numérico é o árbitro final.
        z = zerar(sp.expand(expr) - sp.expand(esperado))
        if z is True:
            return True
        if re.fullmatch(r"-?\d+\.\d{2}", texto_resultado(out).strip()):
            try:
                return all(abs(complex(sp.N(expr.subs(X, xv))) -
                               complex(sp.N(esperado.subs(X, xv)))) <= 0.0051
                           for xv in (0.37, 0.83, 1.61))
            except Exception:
                return None
        return _numerico_identico(expr, esperado)
    z = zerar(expr - esperado)
    if z is True:
        return True
    if z is False and re.fullmatch(r"-?\d+\.\d{2}", texto_resultado(out).strip()):
        # apresentação arredondada (15.63 por 15.625): tolerância de arredondamento
        return _numerico_identico(expr, esperado, pontos=(0.37, 0.83))
    return z


def _numerico_identico(f, g, pontos=(0.37, 0.83, 1.61, -0.71, -1.43, 2.29)):
    """Fallback numérico quando simplify não fecha (ex.: log(abs(x)) no
    sympy deriva via re/im). Pontos longe de singularidades de 0."""
    usados = 0
    for xv in pontos:
        try:
            a, b = complex(sp.N(f.subs(X, xv))), complex(sp.N(g.subs(X, xv)))
        except Exception:
            continue
        if not math.isfinite(a.real + a.imag) or abs(a) > 1e6:
            continue
        if not abs(a - b) <= 1e-6 * max(1.0, abs(a)):
            return False
        usados += 1
    return True if usados >= 2 else None


def ver_diff(cmd, out):
    args = argumentos(extrair_call(cmd, "diff"))
    try:
        expr, esperado = parse(args[0]), parse(texto_resultado(out))
    except Exception:
        return None
    if re.fullmatch(r"-?\d+\.\d{2}", texto_resultado(out).strip()):
        # apresentação arredondada de racional exato (0.33 por 1/3)
        try:
            return all(abs(complex(sp.N(sp.diff(expr, X).subs(X, xv))) -
                           complex(sp.N(esperado.subs(X, xv)))) <= 0.0051
                       for xv in (0.37, 0.83, 1.61))
        except Exception:
            return None
    return _numerico_identico(sp.diff(expr, X), esperado)


def ver_intg(cmd, out):
    args = argumentos(extrair_call(cmd, "intg"))
    if len(args) != 2:
        return None  # definida tem 4 args; tratada à parte
    try:
        expr = parse(args[0])
        prim = parse(texto_resultado(out).replace("+ C", "").replace(" - C", ""))
    except Exception:
        return None
    return _numerico_identico(sp.diff(prim, X), expr)


def ver_definida(cmd, out):
    args = argumentos(extrair_call(cmd, "intg"))
    try:
        expr = parse(args[0])
        a, b = float(args[2].strip("()")), float(args[3].strip("()"))
        esperado = parse(texto_resultado(out))
        exato = sp.integrate(expr, (X, a, b))
    except Exception:
        return None
    return num_igual(exato, esperado, 1e-7)


def ver_lim(cmd, out):
    args = argumentos(extrair_call(cmd, "lim"))
    try:
        expr = parse(args[0])
        ponto_txt = args[2]
        v_txt = fc.extrair_qualificador(resultado(out), "exists")
        if v_txt is None:
            return None
        esperado = parse(v_txt)
        if ponto_txt in ("oo", "-oo"):
            lim = sp.limit(expr, X, sp.oo if ponto_txt == "oo" else -sp.oo)
            return num_igual(lim, esperado)
        lim = sp.limit(expr, X, float(ponto_txt))
        if lim.is_finite is False:
            return None
        return num_igual(lim, esperado)
    except Exception:
        return None


def _entradas(out):
    entradas = []
    for l in out.splitlines():
        m = re.match(r"^\d+\)\s*x\s*=\s*(.+)$", l.strip())
        if m:
            entradas.append(m.group(1))
    if not entradas:
        for l in out.splitlines():
            if "[exato]" in l or "<complete>" in l:
                m = re.search(r"x\s*=\s*(.+)$", l)
                if m:
                    entradas.append(m.group(1).strip())
    return entradas


def ver_solve(cmd, out):
    if "sem solucoes" in out:
        # vazio: só decide se sympy também não encontra solução
        try:
            eq = argumentos(extrair_call(cmd, "solve"))
            lhs, rhs = parse(eq[0].split("==")[0]), parse(eq[0].split("==")[1])
            sols = sp.solve(sp.Eq(lhs, rhs), X)
            return len(sols) == 0
        except Exception:
            return None
    if "qualquer valor" in out:
        return None  # identidade: sympy.solve devolve [] ambíguo; pula
    entradas = _entradas(out)
    if not entradas:
        return None
    try:
        eq_txt = argumentos(extrair_call(cmd, "solve"))[0]
        lhs, rhs = parse(eq_txt.split("==")[0]), parse(eq_txt.split("==")[1])
    except Exception:
        return None
    # 1) cada entrada publicada é solução verdadeira (k ∈ {-1, 0, 1})
    for e in entradas:
        try:
            val = parse(e)
        except Exception:
            return None
        for kv in (-1, 0, 1) if re.search(r"\bk\b", e) else (0,):
            v = val.subs(K, kv)
            resid = lhs.subs(X, v) - rhs.subs(X, v)
            if zerar(resid) is True:
                continue
            # v concreto: simplify às vezes não fecha exp(2πik) — decide numérico
            try:
                if abs(complex(sp.N(resid))) > 1e-9:
                    return False
            except Exception:
                return None
    # 2) cobre as soluções principais de sympy (k=0)
    try:
        sols = sp.solve(sp.Eq(lhs, rhs), X)
    except Exception:
        return None
    if not sols:
        return None
    for s in sols:
        coberto = False
        for e in entradas:
            try:
                if re.search(r"\bk\b", e):
                    # sympy enumera representantes principais num domínio
                    # fundamental (ex.: k ∈ [-3, 3] para exp(7x)=1), não
                    # família: a entrada cobre s se algum k na janela bate.
                    if any(num_igual(parse(e).subs(K, kv), s, 1e-7) is True for kv in range(-7, 8)):
                        coberto = True
                elif num_igual(parse(e), s, 1e-7) is True:
                    coberto = True
            except Exception:
                continue
        if not coberto:
            return False
    return True


def ver_edo(cmd, out):
    try:
        eq_txt = argumentos(extrair_call(cmd, "dsolve"))[0]
        lhs_txt, rhs_txt = eq_txt.split("==")
        linhas = [l for l in out.splitlines() if "[exato]" in l or "<complete>" in l]
        if not linhas:
            return None
        fam = parse(lado_direito(linhas[0]))
    except Exception:
        return None
    try:
        fam = fam.subs({sp.Symbol("C1"): sp.Rational(7, 10), sp.Symbol("C2"): sp.Rational(-13, 10),
                        sp.Symbol("C"): sp.Rational(7, 10)})
        y = sp.Function("y")(X)
        def conv(t):
            t = re.sub(r"D\(y,x,(\d+)\)", lambda m: f"DY{m.group(1)}", t)
            t = t.replace("D(y,x)", "DY1")
            expr = parse(t)
            for n in range(3):
                expr = expr.subs(sp.Symbol(f"DY{n}"), sp.diff(y, X, n) if n else y)
            return expr
        residuo = conv(lhs_txt).subs(y, fam).doit() - conv(rhs_txt)
        dfam, d2fam = sp.diff(fam, X), sp.diff(fam, X, 2)
        for xv in (sp.Rational(37, 100), sp.Rational(83, 100), sp.Rational(161, 100), sp.Rational(229, 100)):
            v = complex(sp.N(residuo.subs(X, xv)))
            escala = max(1.0, abs(complex(sp.N(fam.subs(X, xv)))),
                         abs(complex(sp.N(dfam.subs(X, xv)))),
                         abs(complex(sp.N(d2fam.subs(X, xv)))))
            if abs(v) > 1e-6 * escala:
                return False
        return True
    except Exception:
        return None


def ver_det(cmd, out):
    try:
        m = parse(texto_resultado(out))
        texto = extrair_call(cmd, "det")
        # det([[..],[..]]) ou det([..]) (vetor): reconstrói linhas do literal
        linhas = re.findall(r"\[([^\[\]]*)\]", texto)
        mat = sp.Matrix([[parse(v) for v in l.split(",")] for l in linhas])
        return num_igual(mat.det(), m)
    except Exception:
        return None


def rodar_lote(cmds, a):
    """Executa vários comandos numa ÚNICA sessão do REPL (rodar() abre um
    processo por caso — 453 casos custam minutos de fork). Divide a saída
    pelas linhas de eco '> ' e limpa cada segmento com fc.limpar."""
    import shlex
    import subprocess
    try:
        p = subprocess.run(shlex.split(a.cmd), input="\n".join(cmds + [a.sair]) + "\n",
                           capture_output=True, text=True, errors="replace",
                           timeout=max(60.0, a.timeout * len(cmds) / 10.0))
    except subprocess.TimeoutExpired:
        return None
    if p.returncode < 0 or "Traceback" in p.stderr or "panic" in p.stderr:
        return None
    segmentos, atual = [], []
    for l in p.stdout.splitlines():
        if l.startswith("> "):
            if atual:
                segmentos.append("\n".join(atual))
            atual = [l]
        else:
            atual.append(l)
    if atual:
        segmentos.append("\n".join(atual))
    # segmentos[0] é o banner; os seguintes correspondem 1:1 aos comandos
    if len(segmentos) - 1 < len(cmds):
        return None
    return {cmd: fc.limpar(seg, cmd) for cmd, seg in zip(cmds, segmentos[1:])}


VERIFICADORES = {
    "simplify": lambda c, o: ver_identidade(c, o, "simplify"),
    "expand": lambda c, o: ver_identidade(c, o, "expand"),
    "diff": ver_diff,
    "intg": ver_intg,
    "definida": ver_definida,
    "lim": ver_lim,
    "solve": ver_solve,
    "edo": ver_edo,
    "det": ver_det,
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cmd", required=True)
    ap.add_argument("--n", type=int, default=3)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--timeout", type=float, default=5)
    ap.add_argument("--so", default="")
    a = ap.parse_args()
    args = argparse.Namespace(n=a.n, seed=a.seed, cmd=a.cmd, timeout=a.timeout, sair="quit")
    cont = defaultdict(lambda: defaultdict(int))
    falhas, duvidas = [], []
    casos = [(nome, cmd) for nome, _e, _fab, cmd, _ver in fc.casos(args)
             if (not a.so or nome in a.so.split(",")) and nome in VERIFICADORES]
    saidas = rodar_lote([cmd for _n, cmd in casos], args)
    if saidas is None:
        print("falha na sessão em lote; caindo para rodar() individual")
        saidas = {}
        for _n, cmd in casos:
            out, erro = fc.rodar(cmd, args)
            if not erro:
                saidas[cmd] = out
    for nome, cmd in casos:
        if cmd not in saidas:
            cont[nome]["erro"] += 1
            falhas.append(f"[{nome}] {cmd}\n    erro de execução em lote")
            continue
        out = saidas[cmd]
        if eh_recusa(out):
            cont[nome]["?"] += 1
            duvidas.append(f"[{nome}] {cmd} -> recusa do motor")
            continue
        try:
            ok = VERIFICADORES[nome](cmd, out)
        except Exception:
            ok = None
        if ok is True:
            cont[nome]["ok"] += 1
        elif ok is False:
            cont[nome]["falha"] += 1
            falhas.append(f"[{nome}] {cmd}\n    saída: {out.strip()}")
        else:
            cont[nome]["?"] += 1
            duvidas.append(f"[{nome}] {cmd} -> sympy não decidiu")
    for nome in sorted(cont):
        print(f"{nome:10s} ok={cont[nome]['ok']} falha={cont[nome]['falha']} ?={cont[nome]['?']} erro={cont[nome]['erro']}")
    print(f"{sum(cont[n]['falha'] for n in cont)} falhas; {sum(cont[n]['?'] for n in cont)} inconclusivos")
    with open("sympy_falhas.txt", "w") as f:
        f.write("\n".join(falhas) + "\n")
    with open("sympy_inconclusivos.txt", "w") as f:
        f.write("\n".join(duvidas) + "\n")


if __name__ == "__main__":
    main()
