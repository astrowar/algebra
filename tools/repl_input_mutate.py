#!/usr/bin/env python3
"""Mutação de ENTRADAS do REPL (não do código-fonte).

Gera variantes de comandos-seed alternando/misturando tokens (constantes,
operadores, variáveis, funções, aridade, ordem de argumentos, declarações e
bindings) e observa as reações do smu_adapter. Oráculos:

  * crash: exit por sinal (segfault/abort) ou stderr com marcador de crash
  * timeout: processo não termina em --timeout segundos
  * não-determinismo: duas execuções da mesma variante divergem
  * metamórfico (subconjuntos):
      - intg/diff: eq(diff(intg(f,x),x), f) deve ser verdadeiro
      - poly:      eq(expand(f), simplify(f)) deve ser verdadeiro
    "falso" explícito é suspeito; recusa honesta/inconclusivo é aceito.

Seeds cobrem as faces corrigidas nas campanhas recentes: demotion f(x)->header
em solve/intg/lim/sum/product/grad/jac/hess/div/curl/scalar_curl/classify,
binding de D(...) avaliado, power_expand, roots com coeficientes complexos,
lim unilateral, dsolve e faces numéricas (find_root/optimize).

Uso:
  python3 tools/repl_input_mutate.py [--exe ui/build-adapter/smu_adapter]
      [--timeout 5] [--only solve] [--results tools/mutation/input_mutation_results.json]
Exit 0 iff nenhuma variante suspeita.
"""
import argparse
import json
import re
import subprocess
import sys
from datetime import datetime, timezone

# Seeds: {id, prelude, cmd, check} — check: "intg" | "poly" | None
def S(sid, cmd, prelude=(), check=None):
    return {"id": sid, "prelude": list(prelude), "cmd": cmd, "check": check}

SEEDS = [
    # --- diff / intg (metamórfico intg) ---
    S("diff_sin", "diff(sin(x),x)"),
    S("diff_x2", "diff(x^2,x)"),
    S("diff_prod", "diff(x*y,x)"),
    S("diff_order2", "diff(sin(x),x,2)"),
    S("intg_x2", "intg(x^2,x)", check="intg"),
    S("intg_sin", "intg(sin(x),x)", check="intg"),
    S("intg_1overx", "intg(1/x,x)", check="intg"),
    S("intg_exp", "intg(exp(x),x)", check="intg"),
    S("intg_def", "intg(x^2,x,0,1)", check="intg"),
    # --- lim (incl. unilateral e exp/ln) ---
    S("lim_x2_0", "lim(x^2,x,0)"),
    S("lim_sin_over_x", "lim(sin(x)/x,x,0)"),
    S("lim_exp", "lim(exp(x),x,0)"),
    S("lim_1overx_right", "lim(1/x,x,0,1)"),
    S("lim_1overx_left", "lim(1/x,x,0,-1)"),
    S("lim_exp_ln", "lim(exp(cos(0)+ln(x)),x,1)"),
    S("lim_exp_ln_0plus", "lim(exp(cos(0)+ln(x)),x,0,1)"),
    # --- taylor ---
    S("taylor_sin", "taylor(sin(x),x,0,3)"),
    S("taylor_exp", "taylor(exp(x),x,0,2)"),
    # --- solve ---
    S("solve_quad", "solve(x^2-1==0,x)"),
    S("solve_lin", "solve(a*x-b==0,x)"),
    S("solve_cubic", "solve(x^3-2==0,x)"),
    S("solve_exp", "solve(exp(x)==2,x)"),
    S("solve_sin", "solve(sin(x)==0,x)"),
    S("solve_complex", "solve(x^2+x+9*I==0,x)"),
    # --- eval / simplify / expand / factor (metamórfico poly) ---
    S("eval_sin", "eval(sin(pi/2))"),
    S("simplify_sq", "simplify((x+1)^2)", check="poly"),
    S("expand_sq", "expand((x+1)^2)", check="poly"),
    S("expand_prod", "expand((x+1)*(x+2))", check="poly"),
    S("simplify_frac", "simplify((x^2-1)/(x-1))", check="poly"),
    S("factor_quad", "factor(x^2-5*x+6)"),
    S("factor_cube", "factor(x^3-1)"),
    # --- sum / product ---
    S("sum_1to3", "sum(x,x,1,3)"),
    S("sum_sq", "sum(x^2,x,1,3)"),
    S("product_1to3", "product(x,x,1,3)"),
    # --- derivadas multivariadas ---
    S("grad_xy", "grad(x*y,[x,y])"),
    S("grad_sq", "grad(x^2+y^2,[x,y])"),
    S("jac_sq", "jac([x^2,y^2],[x,y])"),
    S("hess_sq", "hess(x^2+y^2,[x,y])"),
    S("div_xy", "divergence([x,y],[x,y])"),
    S("curl_xyz", "curl([x,y,z],[x,y,z])"),
    S("classify_min", "classify_critical_point(x^2+y^2,[0,0],[x,y])"),
    # --- dsolve ---
    S("dsolve_harm", "dsolve(D(y,x,2)+y==0,y)"),
    S("dsolve_direct", "dsolve(D(y,x)==2*x,y)"),
    S("dsolve_linear", "dsolve(D(y,x)==y,y)"),
    # --- numéricas ---
    S("find_root", "find_root(x^2-2,x,1,2)"),
    S("optimize", "optimize(x^2,x)"),
    S("roots_real", "roots(x^2-1,x)"),
    S("roots_quad_real", "roots(x^2+x,x)"),
    S("roots_complex_coeff", "roots(x^2+x+9*I,x)"),
    S("numv_pi", "numv(pi)"),
    S("numv_sin", "numv(sin(1))"),
    # --- power_expand (forma-expressão; CMD com @spec é aridade quebrada) ---
    S("power_expand_sq", "eval(power_expand((x*y)^2))"),
    S("power_expand_half", "eval(power_expand((x*y)^(1/2)))"),
    S("power_expand_cube", "eval(power_expand((x*y)^3))"),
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
    # --- bindings ---
    S("bind_a_intg", "intg(a*x-b,x)", ["a=3"], check="intg"),
    S("bind_a_solve", "solve(a*x-4==0,x)", ["a=2"]),
    S("bind_a_eval", "eval(a*x)", ["a=2"]),
    S("bind_D_intg", "intg(a*x-b,x)", ["a=D(D(u*x^3,x),u)"], check="intg"),
    S("bind_D_lim", "lim(a,x,0)", ["a=D(D(u*x^3,x),u)"]),
    S("bind_D_solve", "solve(a*x-b==0,x)", ["a=D(D(u*x^3,x),u)"]),
]

# Mutadores de COMANDO: (id, descrição, função)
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
    if re.search(r'\bI\b', t): return re.sub(r'\bI\b', '1', t, count=1)
    return None

def _I_negate(t):
    if re.search(r'\bI\b', t): return re.sub(r'\bI\b', '-I', t, count=1)
    return None

def _drop_I(t):
    # 9*I -> 9 (produto com I vira coeficiente real)
    return re.sub(r'(\d+)\*I\b', r'\1', t, count=1) if re.search(r'\d+\*I\b', t) else None

def _half_to_third(t):
    return t.replace('^(1/2)', '^(1/3)', 1) if '^(1/2)' in t else None

def _pi_to_e(t):
    if re.search(r'\bpi\b', t): return re.sub(r'\bpi\b', 'e', t, count=1)
    return None

def _call_wrong_var(t):
    # f(x) -> f(y) (argumento fora da declaração)
    return re.sub(r'\bf\(x\)', 'f(y)', t, count=1) if 'f(x)' in t else None

def _call_number_arg(t):
    return re.sub(r'\bf\(x\)', 'f(3)', t, count=1) if 'f(x)' in t else None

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
]

# Mutadores de PRÉ-LINHA (declarações/bindings): (id, descrição, função linha->linha)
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

def metamorphic(exe, seed, timeout):
    """Retorna (status, detalhe) se a checagem metamorfica acusar falso."""
    check = seed.get("check")
    if check == "intg":
        m = re.match(r'intg\((.+),([^,()]+)\)$', seed["cmd"])
        if not m: return None
        f, var = m.group(1), m.group(2)
        probe = f"eq(diff(intg({f},{var}),{var}),{f})"
    elif check == "poly":
        probe = f"eq(expand({seed['cmd']}),simplify({seed['cmd']}))" \
            if not seed["cmd"].startswith(("expand(", "simplify(")) else None
        if probe is None:
            inner = re.match(r'(?:expand|simplify)\((.+)\)$', seed["cmd"]).group(1)
            probe = f"eq(expand({inner}),simplify({inner}))"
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
            print(f"SUSPEITO {status}: {seed['id']} via {mid}: {variant_cmd}  [{detail[:120]}]")

    for seed in seeds:
        # Mutadores de comando
        for mid, desc, fn in MUTATORS:
            variant = fn(seed["cmd"])
            if variant is None or variant == seed["cmd"]:
                continue
            record(seed, seed["prelude"], variant, mid, desc)
        # Mutadores de pré-linha (cada linha mutada separadamente)
        for pi, line in enumerate(seed["prelude"]):
            for mid, desc, fn in PRELUDE_MUTATORS:
                vline = fn(line)
                if vline is None or vline == line:
                    continue
                pre = list(seed["prelude"])
                pre[pi] = vline
                record(seed, pre, seed["cmd"], mid, desc)

    payload = {"generated_at": datetime.now(timezone.utc).isoformat(),
               "exe": args.exe, "seeds": len(seeds), "mutators": len(MUTATORS),
               "prelude_mutators": len(PRELUDE_MUTATORS),
               "variants_tested": total, "findings": findings}
    with open(args.results, "w") as fh:
        json.dump(payload, fh, indent=2)
    print(f"\n== {total} variantes testadas, {len(findings)} suspeitas ({args.results})")
    return 1 if findings else 0

if __name__ == "__main__":
    sys.exit(main())
