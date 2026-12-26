#!/usr/bin/env python3
"""Mutação de ENTRADAS do REPL (não do código-fonte) — caça a bugs por
reação: variantes de comandos-seed alternando/misturando tokens, operadores,
variáveis, funções, aridade, declarações e bindings.

Oráculos:
  * crash / timeout / não-determinismo (2 execuções por variante)
  * metamórficos (flag explícito "falso"; recusa honesta/inconclusivo aceito):
      - intg:  eq(diff(intg(f,x),x), f)
      - poly:  eq(expand(f), simplify(f))
      - sum:   eq(sum(f,x,a,b), f(a)+...+f(b))   (a..b curtos)
      - prod:  eq(product(f,x,a,b), f(a)*...*f(b))
      - limpoly: eq(lim(p,x,a), p[a])            (polinômios)
      - diff2: eq(diff(f,x,2), diff(diff(f,x),x))

Seeds cobrem: diff/intg/lim/taylor/solve/eval/simplify/expand/factor/sum/
product/grad/jac/hess/div/curl/scalar_curl/classify/dsolve/find_root/
optimize/numv/power_expand, demotion f(x)->header em todas as faces,
bindings (incl. D(...)), roots com coeficientes complexos.

Uso:
  python3 tools/repl_input_mutate.py [--exe ui/build-adapter/smu_adapter]
      [--timeout 5] [--only solve] [--no-second-order]
      [--results tools/mutation/input_mutation_results.json]
Exit 0 iff nenhuma variante suspeita.
"""
import argparse
import itertools
import json
import re
import subprocess
import sys
from datetime import datetime, timezone


def S(sid, cmd, prelude=(), check=None):
    return {"id": sid, "prelude": list(prelude), "cmd": cmd, "check": check}


SEEDS = [
    # --- diff (diff2) / intg (intg) ---
    S("diff_sin", "diff(sin(x),x)", check="diff2"),
    S("diff_x2", "diff(x^2,x)", check="diff2"),
    S("diff_prod", "diff(x*y,x)", check="diff2"),
    S("diff_order2", "diff(sin(x),x,2)", check="diff2"),
    S("diff_exp", "diff(exp(x),x)", check="diff2"),
    S("diff_x3", "diff(x^3,x)", check="diff2"),
    S("intg_x2", "intg(x^2,x)", check="intg"),
    S("intg_sin", "intg(sin(x),x)", check="intg"),
    S("intg_1overx", "intg(1/x,x)", check="intg"),
    S("intg_exp", "intg(exp(x),x)", check="intg"),
    S("intg_def", "intg(x^2,x,0,1)", check="intg"),
    S("intg_xy", "intg(x*y,x)", check="intg"),
    S("intg_cos", "intg(cos(x),x)", check="intg"),
    S("intg_def_sin", "intg(sin(x),x,0,1)", check="intg"),
    # --- lim (limpoly para polinômios; demais crash/det) ---
    S("lim_x2_0", "lim(x^2,x,0)", check="limpoly"),
    S("lim_x3_1", "lim(x^3,x,1)", check="limpoly"),
    S("lim_poly_2", "lim(x^2+3*x+1,x,2)", check="limpoly"),
    S("lim_sin_over_x", "lim(sin(x)/x,x,0)"),
    S("lim_exp", "lim(exp(x),x,0)"),
    S("lim_1overx_right", "lim(1/x,x,0,1)"),
    S("lim_1overx_left", "lim(1/x,x,0,-1)"),
    S("lim_exp_ln", "lim(exp(cos(0)+ln(x)),x,1)"),
    S("lim_exp_ln_0plus", "lim(exp(cos(0)+ln(x)),x,0,1)"),
    S("lim_inf", "lim(1/x,x,0)"),
    # --- taylor ---
    S("taylor_sin", "taylor(sin(x),x,0,3)"),
    S("taylor_exp", "taylor(exp(x),x,0,2)"),
    S("taylor_x2", "taylor(x^2,x,1,2)"),
    # --- solve ---
    S("solve_quad", "solve(x^2-1==0,x)"),
    S("solve_lin", "solve(a*x-b==0,x)"),
    S("solve_cubic", "solve(x^3-2==0,x)"),
    S("solve_exp", "solve(exp(x)==2,x)"),
    S("solve_sin", "solve(sin(x)==0,x)"),
    # Trig aninhado: sin(cos(A*x)) fecha (peeling k=0 sob Real / dois parametros sob
    # Complex); as somas heterogeneas recusam honestamente (periodos incongruentes) —
    # o oraculo crash/det aceita as duas respostas; o que se caça é crash/nondet.
    S("solve_nested_sin_cos", "solve(sin(cos(A*x))==0,x)"),
    S("solve_nested_hetero", "solve(sin(cos(A*x)+tan(x/3))==0,x)"),
    S("solve_hetero_flat", "solve(cos(A*x)+tan(x/30)==0,x)"),
    S("solve_complex", "solve(x^2+x+9*I==0,x)"),
    S("solve_ineq", "solve(x^2-4>0,x)"),
    S("solve_sys", "solve([x+y==3,x-y==1],[x,y])"),
    S("solve_double", "solve(x^2==0,x)"),
    S("solve_empty", "solve(x+1==x+2,x)"),
    # --- eval / simplify / expand / factor (poly) ---
    S("eval_sin", "eval(sin(pi/2))"),
    S("eval_arith", "eval(2*x+3)"),
    S("simplify_sq", "simplify((x+1)^2)", check="poly"),
    S("expand_sq", "expand((x+1)^2)", check="poly"),
    S("expand_prod", "expand((x+1)*(x+2))", check="poly"),
    S("simplify_frac", "simplify((x^2-1)/(x-1))", check="poly"),
    S("expand_trig", "expand(sin(x+y))", check="poly"),
    S("factor_quad", "factor(x^2-5*x+6)"),
    S("factor_cube", "factor(x^3-1)"),
    S("factor_squares", "factor(x^2-1)"),
    # --- sum / product (expansão metamórfica) ---
    S("sum_1to3", "sum(x,x,1,3)", check="sum"),
    S("sum_sq", "sum(x^2,x,1,3)", check="sum"),
    S("sum_const", "sum(2,x,1,4)", check="sum"),
    S("product_1to3", "product(x,x,1,3)", check="prod"),
    S("product_sq", "product(x^2,x,1,3)", check="prod"),
    # --- derivadas multivariadas ---
    S("grad_xy", "grad(x*y,[x,y])"),
    S("grad_sq", "grad(x^2+y^2,[x,y])"),
    S("grad_cube", "grad(x^3+y,x,y)"),
    S("jac_sq", "jac([x^2,y^2],[x,y])"),
    S("jac_lin", "jac([x+y,x-y],[x,y])"),
    S("hess_sq", "hess(x^2+y^2,[x,y])"),
    S("hess_xy", "hess(x*y,[x,y])"),
    S("div_xy", "divergence([x,y],[x,y])"),
    S("div_x2", "divergence([x^2,y],[x,y])"),
    S("curl_xyz", "curl([x,y,z],[x,y,z])"),
    S("curl_xy", "curl([x,y,z],[x,y])"),
    S("classify_min", "classify_critical_point(x^2+y^2,[0,0],[x,y])"),
    S("classify_saddle", "classify_critical_point(x*y,[0,0],[x,y])"),
    # --- dsolve ---
    S("dsolve_harm", "dsolve(D(y,x,2)+y==0,y)"),
    S("dsolve_direct", "dsolve(D(y,x)==2*x,y)"),
    S("dsolve_linear", "dsolve(D(y,x)==y,y)"),
    S("dsolve_constcoef", "dsolve(D(y,x,2)+4*y==0,y)"),
    # --- numéricas ---
    S("find_root", "find_root(x^2-2,x,1,2)"),
    S("find_root_cos", "find_root(cos(x),x,1,2)"),
    S("optimize", "optimize(x^2,x)"),
    S("optimize_cubic", "optimize(x^3-3*x,x)"),
    S("roots_real", "roots(x^2-1,x)"),
    S("roots_quad_real", "roots(x^2+x,x)"),
    S("roots_cubic", "roots(x^3-1,x)"),
    S("roots_complex_coeff", "roots(x^2+x+9*I,x)"),
    S("numv_pi", "numv(pi)"),
    S("numv_sin", "numv(sin(1))"),
    S("numv_exp", "numv(exp(1))"),
    # --- power_expand ---
    S("power_expand_sq", "eval(power_expand((x*y)^2))"),
    S("power_expand_half", "eval(power_expand((x*y)^(1/2)))"),
    S("power_expand_cube", "eval(power_expand((x*y)^3))"),
    S("power_expand_neg", "eval(power_expand((-1*y)^2))"),
    # --- funções declaradas (demotion) ---
    S("decl_f_intg", "intg(a*x-f(x),x)", ["f=function(x)"], check="intg"),
    S("decl_f_lim", "lim(f(x),x,0)", ["f=function(x)"]),
    S("decl_f_solve", "solve(a*x-f(x)==0,x)", ["f=function(x)"]),
    S("decl_f_sum", "sum(f(x),x,1,3)", ["f=function(x)"]),
    S("decl_f_product", "product(f(x),x,1,3)", ["f=function(x)"]),
    S("decl_f_grad", "grad(f(x),[x,y])", ["f=function(x)"]),
    S("decl_f_jac", "jac([f(x),x^2],[x,y])", ["f=function(x)"]),
    S("decl_f_hess", "hess(f(x),[x,y])", ["f=function(x)"]),
    S("decl_f_div", "divergence([f(x),y],[x,y])", ["f=function(x)"]),
    S("decl_f_curl", "curl([x,y,f(x)],[x,y,z])", ["f=function(x)"]),
    S("decl_f_classify", "classify_critical_point(f(x),[0],[x])", ["f=function(x)"]),
    S("decl_f_taylor", "taylor(f(x),x,0,2)", ["f=function(x)"]),
    S("decl_f_diff", "diff(f(x),x)", ["f=function(x)"]),
    S("decl_g_intg", "intg(a*x-g(y),x)", ["g=function(y)"], check="intg"),
    S("decl_g_lim", "lim(g(y),x,0)", ["g=function(y)"]),
    S("decl_g_sum", "sum(g(y),x,1,3)", ["g=function(y)"]),
    S("decl_g_scalar_curl", "scalar_curl(g(y),x^2,x,y)", ["g=function(y)"]),
    S("decl_h_diff", "diff(h(t),t)", ["h=function(t)"]),
    # --- bindings ---
    S("bind_a_intg", "intg(a*x-b,x)", ["a=3"], check="intg"),
    S("bind_a_solve", "solve(a*x-4==0,x)", ["a=2"]),
    S("bind_a_eval", "eval(a*x)", ["a=2"]),
    S("bind_D_intg", "intg(a*x-b,x)", ["a=D(D(u*x^3,x),u)"], check="intg"),
    S("bind_D_lim", "lim(a,x,0)", ["a=D(D(u*x^3,x),u)"]),
    S("bind_D_solve", "solve(a*x-b==0,x)", ["a=D(D(u*x^3,x),u)"]),
    S("bind_sqrt_intg", "intg(w*x,x)", ["w=sqrt(3)"], check="intg"),
    S("bind_frac_solve", "solve(a*x==1,x)", ["a=1/2"]),
]

# Mutadores de COMANDO
def _negate_first_int(t):
    m = re.search(r'(?<![\w.])(\d+)(?![\w.])', t)
    return None if not m else t[:m.start()] + "-" + m.group(1) + t[m.end():]

def _bump_first_int(t):
    m = re.search(r'(?<![\w.])(\d+)(?![\w.])', t)
    return None if not m else t[:m.start()] + str(int(m.group(1)) + 1) + t[m.end():]

def _swap_plus_minus(t):
    return t.replace('+', '-', 1) if '+' in t else None

def _swap_star_slash(t):
    if '*' in t: return t.replace('*', '/', 1)
    if '/' in t: return t.replace('/', '*', 1)
    return None

def _swap_pow_mul(t):
    return t.replace('^', '*', 1) if '^' in t else None

def _swap_x_y(t):
    return re.sub(r'\bx\b', 'y', t, count=1) if re.search(r'\bx\b', t) else None

def _swap_sin_cos(t):
    if 'sin(' in t: return t.replace('sin(', 'cos(', 1)
    if 'cos(' in t: return t.replace('cos(', 'sin(', 1)
    return None

def _swap_exp_log(t):
    if 'exp(' in t: return t.replace('exp(', 'log(', 1)
    if 'log(' in t: return t.replace('log(', 'exp(', 1)
    return None

def _drop_last_arg(t):
    m = re.search(r'\(([^()]*)\)\s*$', t)
    if not m or ',' not in m.group(1): return None
    return t[:m.start()] + '(' + m.group(1).rsplit(',', 1)[0] + ')' + t[m.end():]

def _dup_last_arg(t):
    m = re.search(r'\(([^()]*)\)\s*$', t)
    if not m or ',' not in m.group(1): return None
    return t[:m.start()] + '(' + m.group(1) + ',' + m.group(1).rsplit(',', 1)[1] + ')' + t[m.end():]

def _negate_whole(t):
    m = re.search(r'\w+\(', t)
    return None if not m else t[:m.end()] + '-' + t[m.end():]

def _swap_args_2(t):
    m = re.match(r'^(\w+)\(([^,()]+),([^,()]+)\)$', t)
    return None if not m else f"{m.group(1)}({m.group(3)},{m.group(2)})"

def _eq_to_gt(t):
    return t.replace('==', '>', 1) if '==' in t else None

def _x_to_number(t):
    return re.sub(r'\bx\b', '2', t, count=1) if re.search(r'\bx\b', t) else None

def _bump_exponent(t):
    m = re.search(r'\^(\d+)', t)
    return None if not m else t[:m.start()] + '^' + str(int(m.group(1)) + 1) + t[m.end():]

def _d_order_bump(t):
    m = re.search(r'D\(([^,()]+),([^,()]+),(\d+)\)', t)
    if m: return t[:m.start()] + f"D({m.group(1)},{m.group(2)},{int(m.group(3))+1})" + t[m.end():]
    m = re.search(r'D\(([^,()]+),([^,()]+)\)', t)
    return None if not m else t[:m.start()] + f"D({m.group(1)},{m.group(2)},1)" + t[m.end():]

def _I_to_number(t):
    return re.sub(r'\bI\b', '1', t, count=1) if re.search(r'\bI\b', t) else None

def _I_negate(t):
    return re.sub(r'\bI\b', '-I', t, count=1) if re.search(r'\bI\b', t) else None

def _drop_I(t):
    return re.sub(r'(\d+)\*I\b', r'\1', t, count=1) if re.search(r'\d+\*I\b', t) else None

def _half_to_third(t):
    return t.replace('^(1/2)', '^(1/3)', 1) if '^(1/2)' in t else None

def _pi_to_e(t):
    return re.sub(r'\bpi\b', 'e', t, count=1) if re.search(r'\bpi\b', t) else None

def _call_wrong_var(t):
    return re.sub(r'\bf\(x\)', 'f(y)', t, count=1) if 'f(x)' in t else None

def _call_number_arg(t):
    return re.sub(r'\bf\(x\)', 'f(3)', t, count=1) if 'f(x)' in t else None

def _num_to_pi(t):
    m = re.search(r'(?<![\w.])(\d+)(?![\w.])', t)
    return None if not m else t[:m.start()] + 'pi' + t[m.end():]

def _num_to_inf(t):
    m = re.search(r'(?<![\w.])(\d+)(?![\w.])', t)
    return None if not m else t[:m.start()] + 'oo' + t[m.end():]

def _num_to_zero(t):
    m = re.search(r'(?<![\w.])(\d+)(?![\w.])', t)
    return None if not m else t[:m.start()] + '0' + t[m.end():]

def _wrap_simplify(t):
    return f"simplify({t})" if not t.startswith('simplify(') else None

def _frac_to_int(t):
    return t.replace('/2', '/1', 1) if '/2' in t else None

# Reescritas EQUIVALENTES (mesma semântica): o resultado deve coincidir
# com o do seed (via eq). Divergência aqui é bug, não recusa esperada.
def _swap_mul_factors(t):
    m = re.search(r'(\b\w+)\*(\b\w+)', t)
    return None if not m else t[:m.start()] + f"{m.group(2)}*{m.group(1)}" + t[m.end():]

def _swap_add_terms(t):
    m = re.search(r'(\b\w+)\+(\b\w+)', t)
    return None if not m else t[:m.start()] + f"{m.group(2)}+{m.group(1)}" + t[m.end():]

def _pow_to_mul(t):
    m = re.search(r'(\b\w+)\^(\d+)', t)
    if not m or int(m.group(2)) not in (2, 3): return None
    return t[:m.start()] + '*'.join([m.group(1)] * int(m.group(2))) + t[m.end():]

def _double_parens(t):
    # envolve o primeiro argumento de um comando em parenteses duplos
    m = re.search(r'\w+\(([^,()]+),', t)
    return None if not m else t[:m.start(1)] + '((' + m.group(1) + '))' + t[m.end(1):]

EQUIV_MUTATORS = [
    ("equiv_mul_swap", "troca fatores do produto", _swap_mul_factors),
    ("equiv_add_swap", "troca parcelas da soma", _swap_add_terms),
    ("equiv_pow_mul", "x^2 -> x*x (ou x^3 -> x*x*x)", _pow_to_mul),
    ("equiv_double_parens", "argumento em parenteses duplos", _double_parens),
]

# Valores conhecidos: seed -> expressao esperada (eq(seed, esperado) == verdadeiro)
KNOWN_VALUES = {
    "diff_sin": "cos(x)",
    "diff_x2": "2 * x",
    "diff_x3": "3 * x^2",
    "intg_x2": "1/3 * x^3 + C",
    "intg_sin": "-cos(x) + C",
    "lim_sin_over_x": "1",
    "lim_x2_0": "0",
    "simplify_sq": "x^2 + 2 * x + 1",
    "expand_sq": "x^2 + 2 * x + 1",
    "grad_sq": "list(2 * x, 2 * y)",
    "sum_1to3": "6",
    "sum_sq": "14",
    "product_1to3": "6",
    "factor_quad": "(x - 2) * (x - 3)",
}

MUTATORS = [
    ("neg_int", "constante -> -constante", _negate_first_int),
    ("bump_int", "constante -> constante+1", _bump_first_int),
    ("plus_minus", "+ -> -", _swap_plus_minus),
    ("star_slash", "* -> / (ou / -> *)", _swap_star_slash),
    ("pow_mul", "^ -> *", _swap_pow_mul),
    ("x_y", "x -> y (primeira ocorrencia)", _swap_x_y),
    ("sin_cos", "sin <-> cos", _swap_sin_cos),
    ("exp_log", "exp <-> log", _swap_exp_log),
    ("drop_arg", "remove ultimo argumento", _drop_last_arg),
    ("dup_arg", "duplica ultimo argumento", _dup_last_arg),
    ("neg_whole", "nega primeiro argumento", _negate_whole),
    ("swap_args", "troca os dois primeiros argumentos", _swap_args_2),
    ("eq_gt", "== -> >", _eq_to_gt),
    ("x_number", "x -> 2 (primeira ocorrencia)", _x_to_number),
    ("bump_exp", "expoente -> expoente+1", _bump_exponent),
    ("d_order", "ordem de D: +1 ou adiciona ,1", _d_order_bump),
    ("I_number", "I -> 1", _I_to_number),
    ("I_negate", "I -> -I", _I_negate),
    ("drop_I", "9*I -> 9", _drop_I),
    ("half_third", "^(1/2) -> ^(1/3)", _half_to_third),
    ("pi_e", "pi -> e", _pi_to_e),
    ("call_wrong_var", "f(x) -> f(y) (fora da declaracao)", _call_wrong_var),
    ("call_number_arg", "f(x) -> f(3) (fora da declaracao)", _call_number_arg),
    ("num_pi", "constante -> pi", _num_to_pi),
    ("num_inf", "constante -> oo", _num_to_inf),
    ("num_zero", "constante -> 0", _num_to_zero),
    ("wrap_simplify", "envolve em simplify(...)", _wrap_simplify),
    ("frac_halve", "/2 -> /1", _frac_to_int),
]

# Mutadores de PRÉ-LINHA (declarações/bindings)
def _decl_var_y(line):
    return line.replace('=function(x)', '=function(y)', 1) if '=function(x)' in line else None

def _decl_var_x(line):
    return line.replace('=function(y)', '=function(x)', 1) if '=function(y)' in line else None

def _bind_negate(line):
    m = re.match(r'^(\w+)=(-?)(\d+)$', line)
    return None if not m else f"{m.group(1)}={'' if m.group(2) else '-'}{m.group(3)}"

def _bind_zero(line):
    m = re.match(r'^(\w+)=.+$', line)
    return None if not m else f"{m.group(1)}=0"

PRELUDE_MUTATORS = [
    ("decl_var_y", "declaracao function(x) -> function(y)", _decl_var_y),
    ("decl_var_x", "declaracao function(y) -> function(x)", _decl_var_x),
    ("bind_negate", "valor do binding negado", _bind_negate),
    ("bind_zero", "valor do binding -> 0", _bind_zero),
]

# Faces "quentes": recebem mutações de segunda ordem (pares de mutadores)
HOT = ("intg", "solve", "lim", "decl", "bind", "grad", "jac", "hess",
       "div", "curl", "dsolve", "power_expand", "roots", "classify")


def run_case(exe, lines, timeout):
    script = "\n".join(lines + ["q"]) + "\n"
    try:
        r = subprocess.run([exe], input=script, capture_output=True, text=True,
                           timeout=timeout)
        return r.returncode, r.stdout, r.stderr
    except subprocess.TimeoutExpired:
        return None, "", "TIMEOUT"


def classify(exe, prelude, cmd, timeout):
    rc1, out1, err1 = run_case(exe, prelude + [cmd], timeout)
    if rc1 is None:
        return "TIMEOUT", "processo excedeu %ss" % timeout
    if rc1 < 0 or "Segmentation fault" in err1 or "Abort" in err1:
        return "CRASH", "exit=%s stderr=%s" % (rc1, err1[:200])
    rc2, out2, err2 = run_case(exe, prelude + [cmd], timeout)
    if rc2 != rc1 or out2 != out1:
        return "NONDET", "duas execucoes divergiram (rc %s/%s)" % (rc1, rc2)
    return "OK", out1


def _substitute_var(expr, var, value):
    return re.sub(r'\b%s\b' % re.escape(var), str(value), expr)


def metamorphic(exe, seed, timeout):
    """Retorna (status, detalhe) se a checagem metamórfica acusar falso."""
    check = seed.get("check")
    if check == "intg":
        m = re.match(r'intg\((.+),([^,()]+)\)$', seed["cmd"])
        if not m: return None
        f, var = m.group(1), m.group(2)
        probe = f"eq(diff(intg({f},{var}),{var}),{f})"
    elif check == "poly":
        inner = re.match(r'(?:expand|simplify)\((.+)\)$', seed["cmd"])
        probe = f"eq(expand({inner.group(1)}),simplify({inner.group(1)}))" if inner else None
    elif check in ("sum", "prod"):
        m = re.match(r'(sum|product)\((.+),([^,()]+),(-?\d+),(-?\d+)\)$', seed["cmd"])
        if not m: return None
        kind, f, var, a, b = m.group(1), m.group(2), m.group(3), int(m.group(4)), int(m.group(5))
        if abs(b - a) > 6: return None
        terms = [_substitute_var(f, var, i) for i in range(a, b + 1)]
        probe = f"eq({kind}({f},{var},{a},{b}),{'+'.join(terms) if kind == 'sum' else '*'.join(terms)})"
    elif check == "limpoly":
        m = re.match(r'lim\((.+),([^,()]+),(-?\d+)\)$', seed["cmd"])
        if not m: return None
        probe = f"eq(lim({m.group(1)},{m.group(2)},{m.group(3)}),{_substitute_var(m.group(1), m.group(2), int(m.group(3)))})"
    elif check == "diff2":
        m = re.match(r'diff\((.+),([^,()]+)\)$', seed["cmd"])
        if not m: return None
        probe = f"eq(diff({m.group(1)},{m.group(2)},2),diff(diff({m.group(1)},{m.group(2)}),{m.group(2)}))"
    else:
        return None
    rc, out, _ = run_case(exe, seed["prelude"] + [probe], timeout)
    if rc not in (0, 1):
        return "METAMORPHIC", "probe %s: exit=%s" % (probe, rc)
    if "falso" in out or "<falso>" in out or "false" in out.lower():
        return "METAMORPHIC", "%s => falso: %s" % (probe, out.strip()[:160])
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default="ui/build-adapter/smu_adapter")
    ap.add_argument("--timeout", type=int, default=5)
    ap.add_argument("--only", default=None, help="sub-string do id do seed")
    ap.add_argument("--no-second-order", action="store_true")
    ap.add_argument("--results", default="tools/mutation/input_mutation_results.json")
    args = ap.parse_args()

    seeds = [s for s in SEEDS if not args.only or args.only in s["id"]]
    findings, total = [], 0

    def record(seed, variant_prelude, variant_cmd, mid, desc):
        nonlocal total
        total += 1
        status, detail = classify(args.exe, variant_prelude, variant_cmd, args.timeout)
        if status == "OK":
            meta = metamorphic(args.exe, {"prelude": variant_prelude,
                                          "cmd": variant_cmd,
                                          "check": seed.get("check")}, args.timeout)
            if meta:
                status, detail = meta
        if status != "OK":
            findings.append({"seed": seed["id"], "mutator": mid, "desc": desc,
                             "prelude": variant_prelude, "variant": variant_cmd,
                             "status": status, "detail": detail})
            print(f"SUSPEITO {status}: {seed['id']} via {mid}: {variant_cmd}  [{detail[:140]}]")

    for seed in seeds:
        # Valor conhecido: eq(seed, esperado) deve ser verdadeiro
        if seed["id"] in KNOWN_VALUES:
            total += 1
            rc, out, _ = run_case(args.exe, seed["prelude"] + [f"eq({seed['cmd']},{KNOWN_VALUES[seed['id']]})"], args.timeout)
            if rc not in (0, 1) or "verdadeiro" not in out:
                findings.append({"seed": seed["id"], "mutator": "known_value",
                                 "desc": "eq(seed, valor conhecido) != verdadeiro",
                                 "prelude": seed["prelude"], "variant": seed["cmd"],
                                 "status": "WRONG_VALUE", "detail": out.strip()[:160]})
                print(f"SUSPEITO WRONG_VALUE: {seed['id']}: eq({seed['cmd']}, {KNOWN_VALUES[seed['id']]}) -> {out.strip()[:120]}")
        # Formas equivalentes: eq(variante, seed) deve ser verdadeiro
        for mid, desc, fn in EQUIV_MUTATORS:
            variant = fn(seed["cmd"])
            if variant is None or variant == seed["cmd"]:
                continue
            # Ambas recusam com SAIDA IDENTICA (ex.: solve heterogeneo, que nao
            # fecha em familia): eq(recusa, recusa) sai como 'recusado', nao
            # 'verdadeiro' — nao e divergencia, e' o oraculo sem sinal. Pular:
            # recusa identica em ambos os lados nao esconde divergencia.
            rc_v, out_v, _ = run_case(args.exe, seed["prelude"] + [variant], args.timeout)
            rc_s, out_s, _ = run_case(args.exe, seed["prelude"] + [seed["cmd"]], args.timeout)
            # O prompt ecoa o comando (x*A != A*x no eco), entao compara-se o
            # texto SEM o eco: recusa identica apos remover a linha do comando.
            if out_v.replace(variant, "", 1) == out_s.replace(seed["cmd"], "", 1) and "recusado" in out_v:
                continue
            total += 1
            rc, out, _ = run_case(args.exe, seed["prelude"] + [f"eq({variant},{seed['cmd']})"], args.timeout)
            if rc not in (0, 1) or "verdadeiro" not in out:
                findings.append({"seed": seed["id"], "mutator": mid, "desc": desc,
                                 "prelude": seed["prelude"], "variant": variant,
                                 "status": "EQUIV_DIVERGENCE",
                                 "detail": f"eq({variant}, {seed['cmd']}) -> {out.strip()[:140]}"})
                print(f"SUSPEITO EQUIV_DIVERGENCE: {seed['id']} via {mid}: eq({variant}, {seed['cmd']}) -> {out.strip()[:120]}")
        # Primeira ordem: comando
        for mid, desc, fn in MUTATORS:
            variant = fn(seed["cmd"])
            if variant is None or variant == seed["cmd"]:
                continue
            record(seed, seed["prelude"], variant, mid, desc)
        # Primeira ordem: pré-linha
        for pi, line in enumerate(seed["prelude"]):
            for mid, desc, fn in PRELUDE_MUTATORS:
                vline = fn(line)
                if vline is None or vline == line:
                    continue
                pre = list(seed["prelude"])
                pre[pi] = vline
                record(seed, pre, seed["cmd"], mid, desc)
        # Segunda ordem (faces quentes): pares de mutadores de comando
        if not args.no_second_order and any(h in seed["id"] for h in HOT):
            # Subconjunto de 8 mutadores seguros (56 pares, não 756)
            second_order = [m for m in MUTATORS if m[0] in
                            ("neg_int", "bump_int", "x_y", "sin_cos", "exp_log",
                             "plus_minus", "star_slash", "bump_exp")]
            for (m1, d1, f1), (m2, d2, f2) in itertools.permutations(second_order, 2):
                v1 = f1(seed["cmd"])
                if v1 is None or v1 == seed["cmd"]:
                    continue
                v2 = f2(v1)
                if v2 is None or v2 == seed["cmd"]:
                    continue
                record(seed, seed["prelude"], v2, f"{m1}+{m2}", f"{d1} depois {d2}")

    payload = {"generated_at": datetime.now(timezone.utc).isoformat(),
               "exe": args.exe, "seeds": len(seeds), "mutators": len(MUTATORS),
               "prelude_mutators": len(PRELUDE_MUTATORS),
               "second_order": not args.no_second_order,
               "variants_tested": total, "findings": findings}
    with open(args.results, "w") as fh:
        json.dump(payload, fh, indent=2)
    print(f"\n== {total} variantes testadas, {len(findings)} suspeitas ({args.results})")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
