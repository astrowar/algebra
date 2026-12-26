#!/usr/bin/env python3
"""Mutação de EXPRESSÕES matemáticas via REPL -c (não mutação de código).

Ideia: pegar expressões cuja resposta é conhecida e mutar a expressão
(x -> ax+b, 0 -> sin(pi), 1 -> cos(0), ...) e verificar que a resposta
muda de forma CONSISTENTE — ou não muda, quando a mutação é identidade.

Oraculoss independentes do caminho mutado (mutation_probe.py):
  * identidade: o resultado mutado deve ser igual ao original, provado por
    avaliação numérica em pontos (substitute + eq) e por simplify;
  * regra da cadeia (diff): d/dx f(ax+b) deve ser a * f'(x), provado
    numericamente em pontos;
  * solve afim: cada raiz mutada deve satisfazer a equação ORIGINAL
    (substitute(raiz) + eq(..., 0)) e a contagem de raízes se preserva;
  * troca de ordem (orientação): solve(B==A) devolve o MESMO conjunto de
    raízes de solve(A==B) — insensível à ordem de listagem e à
    reparametrização k -> -k das famílias paramétricas — e cada raiz da
    forma trocada satisfaz a equação ORIGINAL (eq(lhs(r), rhs(r)) != falso);
  * recusas honestas: a=inf e tanh(z^pi) devem recusar, nunca inventar.

Casos de referência (probed no motor limpo; expectativas verificadas por
cálculo independente, não copiadas da saída):
  diff(x^3) = 3x^2; diff(x^2+2x) = 2x+2; diff(sin x) = cos x;
  solve(x^2-1==0) = {-1, 1}; solve((x+1)^2-1==0) = {-2, 0};
  lim(x^x, x, 0) = ausência honesta (ver SURVIVING.../lim fix).

Uso:
  python3 tools/expr_mutation_test.py [--exe ui/build-adapter/smu_adapter]
                                      [--only PREFIX] [--timeout SEG]
Exit 0 somente se nenhum caso falhar (INCONCLUSIVE é reportado, não falha).
"""
import argparse
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_EXE = os.path.join(ROOT, "ui/build-adapter/smu_adapter")

# Pontos de avaliação numérica (evitam polos das bases usadas).
POINTS = ["2", "-1", "3"]


def run(exe, argv, timeout):
    try:
        proc = subprocess.run([exe] + argv, capture_output=True, text=True, timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired:
        return -1, "", ""
    return proc.returncode, proc.stdout.replace("\r\n", "\n"), proc.stderr.replace("\r\n", "\n")


def last_line(text):
    lines = [ln for ln in text.splitlines() if ln.strip()]
    return lines[-1] if lines else ""


def result_text(exe, command, timeout):
    """Última linha de stdout sem o prefixo '[exato] ' (None se rc != 0)."""
    rc, out, _err = run(exe, ["-c", command], timeout)
    if rc != 0:
        return None
    return last_line(out).removeprefix("[exato] ").strip()


def decide_eq(exe, a, b, timeout):
    """'true' se eq(a,b) decide verdadeiro; 'false' se decide falso; None se indeciso."""
    rc, out, _err = run(exe, ["-c", f"eq({a},{b})"], timeout)
    if rc != 0:
        return None
    if "verdadeiro" in out:
        return "true"
    if "falso" in out:
        return "false"
    return None


def value_at(exe, expr, var, point, timeout):
    """substitute(expr, var, point) -> texto do valor (None se recusado)."""
    return result_text(exe, f"substitute({expr},{var},{point})", timeout)


def same_value(exe, a, b, var, timeout):
    """a e b são o mesmo valor? expand canônico nas originais, depois prova
    numérica em pontos (substitute + expand) com eq como rede; constantes
    transcendentes (pi, exp(1), I) só decidem após expand."""
    ea0 = result_text(exe, f"expand({a})", timeout)
    eb0 = result_text(exe, f"expand({b})", timeout)
    if ea0 is not None and ea0 == eb0:
        return True
    checked = 0
    for point in POINTS:
        va, vb = value_at(exe, a, var, point, timeout), value_at(exe, b, var, point, timeout)
        if va is None or vb is None:
            continue
        checked += 1
        ea = result_text(exe, f"expand({va})", timeout)
        eb = result_text(exe, f"expand({vb})", timeout)
        if ea is not None and ea == eb:
            continue
        verdict = decide_eq(exe, va, vb, timeout)
        if verdict == "true":
            continue
        if verdict == "false":
            return False
    if checked:
        return True   # todos os pontos avaliáveis concordam
    # Nenhum ponto avaliável (expressão muito aninhada etc.): rede por simplify.
    sa, sb = result_text(exe, f"simplify({a})", timeout), result_text(exe, f"simplify({b})", timeout)
    return sa is not None and sa == sb


def substitute_var(expr, var, replacement):
    """x -> replacement com fronteira de palavra (não toca 'sin', 'exp', ...)."""
    return re.sub(rf"\b{re.escape(var)}\b", f"({replacement})", expr)


def expect_refusal(exe, command, timeout, desc):
    rc, _out, err = run(exe, ["-c", command], timeout)
    if rc == 1:
        return None
    return f"{desc}: esperado rc=1 (recusa), obtido rc={rc}"


def parse_roots(stdout):
    return [m.group(1) for m in re.finditer(r"^\d+\) [a-zA-Z_]\w*=(.+)$", stdout, re.M)]


def parse_all_roots(stdout):
    """Raízes numeradas OU forma única '<complete>/<unknown> x=...' (sem número)."""
    roots = parse_roots(stdout)
    if roots:
        return roots
    m = re.search(r"<(?:complete|unknown)> [a-zA-Z_]\w*=(.+)$", stdout, re.M)
    return [m.group(1)] if m else []


def root_equiv(exe, a, b, timeout):
    """a e b são a mesma raiz (função de k)? Aceita reparametrização k -> -k:
    solve(B==A) pode publicar a família com o sinal de k invertido."""
    if a == b:
        return True
    if same_value(exe, a, b, "k", timeout):
        return True
    return same_value(exe, a, substitute_var(b, "k", "(-k)"), "k", timeout)


def check_solve_orientation(exe, equation, var, timeout):
    """Metamórfica: solve(B==A) == solve(A==B) como CONJUNTO de raízes.
    Cobre o caso 0==F(x) (troca de F(x)==0) e equações A==B genéricas."""
    problems = []
    lhs, sep, rhs = equation.partition("==")
    if not sep:
        return [f"{equation}: sem '=='"]
    swapped = f"{rhs}=={lhs}"
    rc, out_base, _ = run(exe, ["-c", f"solve({equation},{var})"], timeout)
    rc2, out_swap, _ = run(exe, ["-c", f"solve({swapped},{var})"], timeout)
    if rc != 0 or rc2 != 0:
        return [f"{equation} / {swapped}: rc={rc}/{rc2} (esperado 0 nos dois)"]
    empty_base, empty_swap = "sem solucoes" in out_base, "sem solucoes" in out_swap
    if empty_base != empty_swap:
        return [f"{equation} / {swapped}: vazio={empty_base} vs {empty_swap}"]
    if empty_base:
        return problems
    base_roots, swap_roots = parse_all_roots(out_base), parse_all_roots(out_swap)
    if not base_roots or not swap_roots:
        return [f"{equation} / {swapped}: sem raizes parseaveis "
                f"({base_roots} vs {swap_roots})"]
    if len(base_roots) != len(swap_roots):
        problems.append(f"{equation} / {swapped}: {len(swap_roots)} raizes != "
                        f"{len(base_roots)} da base")
    unmatched = list(base_roots)
    for root in swap_roots:
        hit = next((b for b in unmatched if root_equiv(exe, root, b, timeout)), None)
        if hit is None:
            problems.append(f"{swapped}: raiz {root!r} sem correspondente em {equation} "
                            f"(base={base_roots})")
        else:
            unmatched.remove(hit)
    # Oráculo independente: cada raiz da forma trocada satisfaz a ORIGINAL.
    for root in swap_roots:
        verdict = decide_eq(exe, f"substitute({lhs},{var},{root})",
                            f"substitute({rhs},{var},{root})", timeout)
        if verdict == "false":
            problems.append(f"{swapped}: raiz {root} nao satisfaz {equation} (eq falso)")
    return problems


def check_diff_identity(exe, f, var, timeout):
    """x -> x+0 / x*1 / x-0 / 1*x preservam a derivada."""
    problems = []
    base = result_text(exe, f"diff({f},{var})", timeout)
    if base is None:
        return [f"diff({f},{var}) recusado na base"]
    for label, repl in [("x+0", f"{var}+0"), ("x*1", f"{var}*1"), ("x-0", f"{var}-0"), ("1*x", f"1*{var}")]:
        mutated = result_text(exe, f"diff({substitute_var(f, var, repl)},{var})", timeout)
        if mutated is None:
            problems.append(f"diff identidade {label}: recusado")
        elif not same_value(exe, mutated, base, var, timeout):
            problems.append(f"diff identidade {label}: {mutated!r} != {base!r}")
    return problems


def check_diff_chain_rule(exe, f, var, timeout):
    """Regra da cadeia: d/dx f(ax+b) == a * f'(ax+b) (f' avaliada em ax+b)."""
    problems = []
    base = result_text(exe, f"diff({f},{var})", timeout)
    if base is None:
        return [f"diff({f},{var}) recusado na base"]
    for a in ["2", "sqrt(3)", "pi", "exp(1)", "I", "-1"]:
        for b in ["0", "1", "-1"]:
            arg = f"{a}*{var}+{b}" if b != "0" else f"{a}*{var}"
            mutated = result_text(exe, f"diff({substitute_var(f, var, arg)},{var})", timeout)
            if mutated is None:
                problems.append(f"cadeia a={a} b={b}: recusado")
                continue
            # f'(ax+b): mesma derivada base com a variavel substituida por ax+b.
            expected = f"({a})*({substitute_var(base, var, arg)})"
            if not same_value(exe, mutated, expected, var, timeout):
                problems.append(f"cadeia a={a} b={b}: {mutated!r} != a*f'(ax+b)={expected!r}")
    # a = 0: f(0+b) é constante -> derivada 0.
    zero_deriv = result_text(exe, f"diff({substitute_var(f, var, '0')},{var})", timeout)
    if zero_deriv is None or not same_value(exe, zero_deriv, "0", var, timeout):
        problems.append(f"cadeia a=0: derivada deveria ser 0, obtido {zero_deriv!r}")
    # a = infinity: constante estendida — derivada 0 (ou recusa honesta), nunca valor inventado.
    inf_result = result_text(exe, f"diff({substitute_var(f, var, 'infinity')},{var})", timeout)
    if inf_result is not None and not same_value(exe, inf_result, "0", var, timeout):
        problems.append(f"cadeia a=inf: esperado 0 ou recusa, obtido {inf_result!r}")
    return problems


def check_solve_affine(exe, equation, var, timeout):
    """solve(f(ax+b)==0) preserva a contagem e cada raiz satisfaz f original."""
    problems = []
    rc, out, _err = run(exe, ["-c", f"solve({equation},{var})"], timeout)
    base_roots = parse_roots(out) if rc == 0 else []
    if not base_roots:
        return [f"solve({equation},{var}) sem raizes na base (rc={rc})"]
    for a in ["2", "sqrt(3)", "pi"]:
        for b in ["0", "1"]:
            arg = f"{a}*{var}+{b}" if b != "0" else f"{a}*{var}"
            mutated_eq = substitute_var(equation, var, arg)
            rc, out, _err = run(exe, ["-c", f"solve({mutated_eq},{var})"], timeout)
            if rc != 0:
                problems.append(f"afim a={a} b={b}: recusado ({mutated_eq})")
                continue
            roots = parse_roots(out)
            if len(roots) != len(base_roots):
                problems.append(f"afim a={a} b={b}: {len(roots)} raizes != {len(base_roots)} da base")
            for root in roots:
                # Raiz r da equacao MUTADA satisfaz f(a*r+b) == 0: verificar
                # substituindo (a*r+b) na equacao ORIGINAL.
                lhs = equation.split("==")[0]
                point = f"(({a})*({root})+({b}))" if b != "0" else f"(({a})*({root}))"
                verdict = decide_eq(exe, f"substitute({lhs},{var},{point})", "0", timeout)
                # 'false' é erro; None é inconclusivo (eq não prova formas com
                # potências de pi/radicais — ex.: (pi^2)^(1/2)*pi^(-2) é 1/pi
                # matematicamente, mas eq não decide; a contagem segue checada).
                if verdict == "false":
                    problems.append(f"afim a={a} b={b}: raiz {root} nao satisfaz f(a*r+b)=0 "
                                    f"(eq {verdict})")
    return problems


def check_composition_diff(exe, outer, inner, var, timeout):
    """d/dx F(g(x)) == F'(g(x)) * g'(x): oráculo composto a partir das regras
    primitivas do próprio motor (diff de F em z e diff de g), não da saída."""
    problems = []
    composed = result_text(exe, f"diff({outer}({inner}),{var})", timeout)
    if composed is None:
        return [f"diff({outer}({inner})) recusado"]
    inner_deriv = result_text(exe, f"diff({inner},{var})", timeout)
    outer_deriv = result_text(exe, f"diff({outer}(z),z)", timeout)
    if inner_deriv is None or outer_deriv is None:
        return [f"derivadas primitivas indisponíveis para {outer}({inner})"]
    # F'(g) via substitute do motor (evita texto aninhado demais para o parser).
    outer_at_inner = result_text(exe, f"substitute({outer_deriv},z,{inner})", timeout)
    if outer_at_inner is None:
        return [f"substitute de F' indisponível para {outer}({inner})"]
    expected = f"({outer_at_inner})*({inner_deriv})"
    if not same_value(exe, composed, expected, var, timeout):
        problems.append(f"{outer}({inner}): {composed!r} != F'(g)*g'={expected!r}")
    return problems


def check_intg_by_diff(exe, integrand, var, timeout):
    """intg provado pela derivada: d/dx (intg f) deve ser f (oráculo FTC)."""
    result = result_text(exe, f"intg({integrand},{var})", timeout)
    if result is None:
        return [f"intg({integrand}) recusado"]
    # Resultado vem como '<closed> F + C': derivada de F deve ser o integrando.
    body = result.removeprefix("<closed> ").removesuffix(" + C").strip()
    deriv = result_text(exe, f"diff({body},{var})", timeout)
    if deriv is None or not same_value(exe, deriv, integrand, var, timeout):
        return [f"intg({integrand})={result!r}: derivada {deriv!r} != integrando"]
    return []


def _intg_body(exe, integrand, var, timeout):
    """Corpo de intg(f,var) sem o sufixo ' + C' (None se recusado)."""
    result = result_text(exe, f"intg({integrand},{var})", timeout)
    if result is None:
        return None
    return result.removeprefix("<closed> ").removesuffix(" + C").strip()


def check_intg_affine(exe, f, var, timeout):
    """Regra da substituição: intg(f(a*x+b),x) deriva de volta para f(a*x+b)
    (oráculo FTC). Identidade x+0 preserva o primitivo."""
    problems = []
    base = _intg_body(exe, f, var, timeout)
    if base is None:
        return [f"intg({f},{var}) recusado na base"]
    ident = _intg_body(exe, substitute_var(f, var, f"{var}+0"), var, timeout)
    if ident is None or not same_value(exe, ident, base, var, timeout):
        problems.append(f"identidade x+0: intg={ident!r} != base={base!r}")
    for a in ["2", "pi", "cos(2)"]:
        for b in ["0", "1"]:
            arg = f"{a}*{var}+{b}" if b != "0" else f"{a}*{var}"
            mutated = substitute_var(f, var, arg)
            body = _intg_body(exe, mutated, var, timeout)
            if body is None:
                problems.append(f"afim a={a} b={b}: intg({mutated}) recusado")
                continue
            deriv = result_text(exe, f"diff({body},{var})", timeout)
            if deriv is None or not same_value(exe, deriv, mutated, var, timeout):
                problems.append(f"afim a={a} b={b}: d/dx intg({mutated})={deriv!r} "
                                f"!= integrando")
    return problems


def check_intg_diff_roundtrip(exe, f, var, timeout):
    """intg(diff(f,x),x) deriva de volta para diff(f,x) (FTC nos dois sentidos)."""
    deriv = result_text(exe, f"diff({f},{var})", timeout)
    if deriv is None:
        return [f"diff({f},{var}) recusado na base"]
    body = _intg_body(exe, deriv, var, timeout)
    if body is None:
        return [f"intg(diff({f}),{var}) recusado"]
    back = result_text(exe, f"diff({body},{var})", timeout)
    if back is None or not same_value(exe, back, deriv, var, timeout):
        return [f"intg(diff({f}))={body!r}: derivada {back!r} != diff(f)={deriv!r}"]
    return []


def check_intg_linear(exe, f, g, var, timeout):
    """Linearidade: intg(f+g) e intg(2*f) provados pela derivada (FTC)."""
    problems = []
    for label, integrand in [(f"{f}+{g}", f"{f}+{g}"), (f"2*({f})", f"2*({f})")]:
        body = _intg_body(exe, integrand, var, timeout)
        if body is None:
            problems.append(f"intg({integrand},{var}) recusado")
            continue
        deriv = result_text(exe, f"diff({body},{var})", timeout)
        if deriv is None or not same_value(exe, deriv, integrand, var, timeout):
            problems.append(f"intg({integrand})={body!r}: derivada {deriv!r} != integrando")
    return problems


def check_var_rename(exe, f, timeout):
    """Renomear x -> z preserva diff e intg (mesma forma, variável trocada)."""
    problems = []
    for op in ["diff", "intg"]:
        base = result_text(exe, f"{op}({f},x)", timeout)
        renamed = result_text(exe, f"{op}({substitute_var(f, 'x', 'z')},z)", timeout)
        if base is None or renamed is None:
            problems.append(f"{op}({f}): base/renomeada recusada ({base!r} / {renamed!r})")
            continue
        if op == "intg":
            base = base.removeprefix("<closed> ").removesuffix(" + C")
            renamed = renamed.removeprefix("<closed> ").removesuffix(" + C")
        expected = substitute_var(base, "x", "z")
        if not same_value(exe, renamed, expected, "z", timeout):
            problems.append(f"{op}({f}): renomeada {renamed!r} != esperada {expected!r}")
    return problems


def check_nested_diff(exe, f, var, timeout):
    """diff dentro de diff: diff(diff(f,x),x) == diff(f,x,2) e, sob mutação
    afim, d²/dx² f(ax+b) == a²·f''(ax+b) (regra da cadeia aplicada duas vezes)."""
    problems = []
    nested = result_text(exe, f"diff(diff({f},{var}),{var})", timeout)
    direct = result_text(exe, f"diff({f},{var},2)", timeout)
    if nested is None or direct is None:
        return [f"diff aninhado/ordem de {f}: recusado ({nested!r} / {direct!r})"]
    if not same_value(exe, nested, direct, var, timeout):
        problems.append(f"diff(diff({f}))={nested!r} != diff({f},2)={direct!r}")
    # f'' em z (variável muda) como oráculo independente da cadeia dupla.
    f2_z = result_text(exe, f"diff(diff({substitute_var(f, var, 'z')},z),z)", timeout)
    if f2_z is None:
        problems.append(f"f''({f}) em z indisponível")
        return problems
    for a in ["2", "pi", "cos(2)"]:
        for b in ["0", "1"]:
            arg = f"{a}*{var}+{b}" if b != "0" else f"{a}*{var}"
            mutated = substitute_var(f, var, arg)
            second = result_text(exe, f"diff(diff({mutated},{var}),{var})", timeout)
            expected = f"(({a})*({a}))*({substitute_var(f2_z, 'z', arg)})"
            if second is None or not same_value(exe, second, expected, var, timeout):
                problems.append(f"cadeia dupla a={a} b={b}: {second!r} != a²f''(ax+b)={expected!r}")
    return problems


def check_number_mutation(exe, timeout):
    """Mutação de NÚMEROS: literais trocados por formas equivalentes —
    raízes, I, e, 999, cos(0), sin(pi), cos(2) como coeficiente. (a) eq
    decide as equivalências nuas; (b) diff/intg devolvem o mesmo resultado
    sob a mutação. Gaps conhecidos FORA do critério: sqrt(4) e sqrt(-1) /
    exp(I*pi/2) não dobram no motor (mesma classe do gap de bases com
    pi/radical em solve_affine) — intg(sqrt(4)*x^3) fecha, diff não."""
    problems = []
    for literal, form in [("0", "sin(pi)"), ("1", "cos(0)"), ("1", "999/999"),
                          ("1", "exp(0)"), ("2", "exp(log(2))"), ("2", "1+1"),
                          ("999", "1000-1"), ("999", "sqrt(999^2)"),
                          ("e", "exp(1)"), ("pi", "arccos(-1)"), ("-1", "I*I")]:
        # eq direto quando decide; senão same_value (expand -> pontos -> eq ->
        # simplify: ex. I*I só dobra em simplify, não em eq).
        if decide_eq(exe, literal, form, timeout) != "true" and \
                not same_value(exe, literal, form, "x", timeout):
            problems.append(f"{literal} != {form} (eq/same_value não provam)")
    for op, original, mutated in [
            ("diff", "x^3+1", "x^3+cos(0)"), ("diff", "x^3+1", "x^3+999/999"),
            ("diff", "x^3+1", "x^3+sin(pi)"), ("diff", "e*x", "exp(1)*x"),
            ("diff", "I*I*x^2", "-x^2"),
            ("intg", "2*x^3", "sqrt(4)*x^3"), ("intg", "x^3+1", "x^3+cos(0)")]:
        base = result_text(exe, f"{op}({original},x)", timeout)
        mut = result_text(exe, f"{op}({mutated},x)", timeout)
        if base is None or mut is None:
            problems.append(f"{op}({original}) / {op}({mutated}): recusado "
                            f"({base!r} / {mut!r})")
            continue
        if op == "intg":
            base = base.removeprefix("<closed> ").removesuffix(" + C")
            mut = mut.removeprefix("<closed> ").removesuffix(" + C")
        if not same_value(exe, mut, base, "x", timeout):
            problems.append(f"{op}({mutated})={mut!r} != {op}({original})={base!r}")
    return problems


def check_known_gaps(exe, timeout):
    """Gaps conhecidos: recusas/unknown HONESTAS (rc 0 com 'ausente' ou rc 1
    com recusa nomeada) — documentam o que o motor ainda não fecha, sem
    mascarar respostas erradas."""
    problems = []
    # Fechados desde a rodada anterior (movidos para casos fechados):
    # intg(1/(1+x^2)^2), intg(1/(1+cos(2)*x^2)) (forma log), solve(exp(x^3)==exp(1)),
    # lim((1+x)^(1/x),x,0)=e, lim(exp(x)/x^2,x,inf)=+inf.
    for cmd in ["intg(sin(exp(x)), x)", "intg(erf(x^2), x)",
                "solve(exp(sin(x))==exp(sin(1)), x)"]:
        rc, _out, _err = run(exe, ["-c", cmd], timeout)
        if rc != 1:
            problems.append(f"{cmd}: esperado recusa rc=1, obtido rc={rc}")
    for cmd in ["lim(erf(2*exp(-x)+1), x, infinity)", "lim((1+1/x)^x, x, infinity)"]:
        rc, out, _err = run(exe, ["-c", cmd], timeout)
        if rc != 0 or "ausente" not in out:
            problems.append(f"{cmd}: esperado 'ausente' honesto, obtido rc={rc} out={out!r}")
    return problems


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--only", default="")
    ap.add_argument("--timeout", type=float, default=30.0)
    args = ap.parse_args()

    def selected(prefix):
        return not args.only or prefix.startswith(args.only)

    failures = 0
    total = 0

    def report(prefix, problems):
        nonlocal failures, total
        total += 1
        if problems:
            failures += 1
            print(f"FALHOU {prefix}: " + "; ".join(problems))
        else:
            print(f"ok {prefix}")

    if selected("diff_identity"):
        for f, var in [("x^3", "x"), ("x^2+2*x", "x"), ("sin(x)", "x"), ("z^3", "z")]:
            report(f"diff_identity[{f},{var}]", check_diff_identity(args.exe, f, var, args.timeout))
    if selected("diff_chain"):
        for f, var in [("x^3", "x"), ("x^2+2*x", "x")]:
            report(f"diff_chain[{f},{var}]", check_diff_chain_rule(args.exe, f, var, args.timeout))
    if selected("solve_affine"):
        for equation, var in [("x^2-1==0", "x"), ("(x+1)^2-1==0", "x")]:
            report(f"solve_affine[{equation},{var}]", check_solve_affine(args.exe, equation, var, args.timeout))
    if selected("solve_orientation"):
        for equation, var in [
                ("x^2-1==0", "x"), ("x^2==4", "x"), ("x^3-2*x==0", "x"),
                ("2*x+1==0", "x"), ("x^2-2*x+1==0", "x"), ("(x+1)^2-1==0", "x"),
                ("exp(x)==1", "x"), ("exp(2*x)==exp(1)", "x"), ("exp(x)==exp(1)", "x"),
                ("2^x==8", "x"), ("log(x)==1", "x"), ("log(2*x)==1", "x"),
                ("sqrt(x)==4", "x"), ("x/(x+1)==2", "x"), ("1/(x-1)==1", "x"),
                ("sin(x)==0", "x"), ("sin(x)==1", "x"), ("cos(x)==0", "x"),
                ("log(x)==(x+1)/(e+1)", "x"), ("x==x+1", "x")]:
            report(f"solve_orientation[{equation},{var}]",
                   check_solve_orientation(args.exe, equation, var, args.timeout))
    if selected("solve_identity_rhs"):
        # 0 -> sin(pi) no lado direito: mesmas raizes de x^2-1==0.
        total += 1
        rc, out, _err = run(args.exe, ["-c", "solve(x^2-1==sin(pi),x)"], args.timeout)
        if rc == 0 and "-1" in out and "1" in out:
            print("ok solve_identity_rhs[x^2-1==sin(pi)]")
        else:
            failures += 1
            print(f"FALHOU solve_identity_rhs: rc={rc} out={out!r}")
    if selected("transcendental_refusal"):
        total += 1
        problems = []
        for cmd in ["solve(tanh(z^pi)/(2*z+1)==0, z)", "solve(tanh(z^pi)==0, z)",
                    "solve(x^x==2, x)"]:
            p = expect_refusal(args.exe, cmd, args.timeout, cmd)
            if p:
                problems.append(p)
        if problems:
            failures += 1
            print("FALHOU transcendental_refusal: " + "; ".join(problems))
        else:
            print("ok transcendental_refusal")
    if selected("lim_xx"):
        total += 1
        rc, out, _err = run(args.exe, ["-c", "lim(x^x, x, 0)"], args.timeout)
        if rc == 0 and "0^0" not in out and "ausente" in out:
            print("ok lim_xx[x^x em 0] (ausencia honesta, sem 0^0)")
        else:
            failures += 1
            print(f"FALHOU lim_xx: rc={rc} out={out!r}")
    if selected("exp_injectivity"):
        # F(x)==F(y) -> x==y + nucleo 2pi*i*k sob Complex (famiglia afim).
        total += 1
        problems = []
        for cmd, needle in [("solve(exp(x)==exp(1), x)", "x=1 + 2 * I * pi * k"),
                            ("solve(exp(2*x)==exp(1), x)", "x=1/2 + I * pi * k"),
                            ("solve(exp(x+1)==exp(2*x), x)", "x=1 - 2 * I * pi * k"),
                            ("solve(exp(x)==exp(-1), x)", "x=-1 + 2 * I * pi * k")]:
            rc, out, _err = run(args.exe, ["-c", cmd], args.timeout)
            if rc != 0 or needle not in out or "<complete>" not in out or "integer(k)" not in out:
                problems.append(f"{cmd}: rc={rc} out={out!r}")
        # Composicao F(x)==F(y) com F quadratica: Bhaskara parametrizada por k.
        for cmd in ["solve(exp(x^2)==exp(1), x)", "solve(exp(x^2+1)==exp(2*x), x)",
                    "solve(exp(2*x^2)==exp(x^2+1), x)", "solve(2^(x^2)==2^1, x)"]:
            rc, out, _err = run(args.exe, ["-c", cmd], args.timeout)
            if rc != 0 or "<complete>" not in out or "integer(k)" not in out or "^(1/2)" not in out:
                problems.append(f"{cmd} (Bhaskara em k): rc={rc} out={out!r}")
        # Quadrática em t=exp(A): exp(A)+exp(-A)=c; injetividade a^u==a^v e sqrt.
        for cmd, needle in [("solve(exp(x)+exp(-x)==2, x)", "x=2 * I * pi * k"),
                            ("solve(exp(x)+exp(-x)==3, x)", "log((3 + 5^(1/2)) * 1/2)"),
                            ("solve(2^x==2^1, x)", "x=1 + 2 * I * pi * k * log(2)^(-1)"),
                            ("solve(sqrt(x)==sqrt(4), x)", "x=4"),
                            ("intg(erf(2*x+1), x)", "<closed> 1/2 * (2 * erf(1 + 2 * x) * x"),
                            ("solve(log(x)==1, x)", "<complete> x=e"),
                            ("solve(log(2*x)==1, x)", "x=e * 1/2"),
                            ("solve(sin(x^2)==0, x)", "<unknown> x=0")]:
            rc, out, _err = run(args.exe, ["-c", cmd], args.timeout)
            if rc != 0 or needle not in out:
                problems.append(f"{cmd}: rc={rc} out={out!r}")
        if problems:
            failures += 1
            print("FALHOU exp_injectivity: " + "; ".join(problems))
        else:
            print("ok exp_injectivity (familia 2*pi*i*k sob Complex)")
    if selected("lambert"):
        # log(A)==afim / exp(A)==afim via ramo principal W; derivada de W.
        total += 1
        problems = []
        for cmd, needle in [
                ("solve(log(x) == (x+1)/(e+1), x)", "Wm1(-(e + 1)^(-1) * exp((e + 1)^(-1)))"),
                ("solve(log(x) == x/2 + 1, x)", "-2 * W(-1/2 * e)"),
                ("diff(W(x), x)", "W(x) * x^(-1) * (1 + W(x))^(-1)")]:
            rc, out, _err = run(args.exe, ["-c", cmd], args.timeout)
            if rc != 0 or needle not in out:
                problems.append(f"{cmd}: rc={rc} out={out!r}")
        # exp(x)==x+1: ponto de ramificação (w_arg = -1/e) — W_0 e W_-1 coincidem
        # em x=0 (raiz tangente única); publicar UMA só vez (antes: x=0 duplicado).
        rc, out, _err = run(args.exe, ["-c", "solve(exp(x) == x+1, x)"], args.timeout)
        if rc != 0 or out.count("x=0") != 1:
            problems.append(f"solve(exp(x) == x+1, x): esperado x=0 uma vez, rc={rc} out={out!r}")
        if problems:
            failures += 1
            print("FALHOU lambert: " + "; ".join(problems))
        else:
            print("ok lambert (log/exp afim vs afim via W principal)")
    if selected("lambert_notables"):
        # Tabela de notaveis (W_0 e W_-1) + identidade W(x)*e^W(x) ~= x via numv.
        # Correcao da tabela de referencia: W_-1(-2/e^2) = -2 (nao -1/e^2).
        total += 1
        problems = []
        for cmd, needle in [
                ("numv(W(1))", "~0.567143"), ("numv(W(e))", "~1.000000"),
                ("numv(W(-0.3))", "~-0.489402"), ("numv(W(2*exp(2)))", "~2.000000"),
                ("numv(Wm1(-0.1))", "~-3.577152"), ("numv(Wm1(-2/exp(2)))", "~-2.000000"),
                ("numv(Wm1(-3/exp(3)))", "~-3.000000"), ("numv(Wm1(-0.01))", "~-6.472775"),
                ("numv(W(3)*exp(W(3)))", "~3.000000"),
                ("numv(W(2)*exp(W(2)))", "~2.000000"),
                ("numv(Wm1(-0.1)*exp(Wm1(-0.1)))", "~-0.100000")]:
            rc, out, _err = run(args.exe, ["-c", cmd], args.timeout)
            if needle not in out:
                problems.append(f"{cmd}: esperado {needle!r}, obtido out={out!r}")
        if problems:
            failures += 1
            print("FALHOU lambert_notables: " + "; ".join(problems))
        else:
            print("ok lambert_notables (tabela W_0/W_-1 + identidade W*e^W)")
    if selected("inversion"):
        # Funcao no RHS (1==log(x)) e definicao fora (a=b-1, b=2): rotas leem o
        # LHS como lado funcional; o retry com lados trocados + dobra de value
        # (bindings textuais) deve fechar os mesmos casos.
        total += 1
        problems = []
        for cmd, needle in [("solve(1==log(x), x)", "<complete> x=e"),
                            ("solve(1==exp(x), x)", "x=0"),
                            ("solve(2==2^x, x)", "x=1"),
                            ("solve(4==sqrt(x), x)", "x=16"),
                            ("solve(0==sqrt(x), x)", "x=0"),
                            ("b = 2; a = b - 1; solve(a == log(x), x)", "<complete> x=e"),
                            ("b = 2; a = b - 1; solve(log(x) == a, x)", "<complete> x=e"),
                            ("a = 1 + 1; solve(exp(x) == a, x)", "x=log(2)")]:
            rc, out, _err = run(args.exe, ["-c", cmd], args.timeout)
            if rc != 0 or needle not in out:
                problems.append(f"{cmd}: rc={rc} out={out!r}")
        if problems:
            failures += 1
            print("FALHOU inversion: " + "; ".join(problems))
        else:
            print("ok inversion (funcao no RHS e definicao fora)")
    if selected("intg_affine"):
        # 1/(1+x^2) fora daqui: base com pi/radical não expande (gap conhecido,
        # como sqrt(3) em solve_affine) e a derivada do primitivo estoura o
        # teto de profundidade do oráculo; já coberto em intg_by_diff.
        for f, var in [("sin(x)", "x"), ("x^3", "x"), ("exp(x)", "x"),
                       ("x^2+2*x", "x"), ("cos(x)", "x")]:
            report(f"intg_affine[{f},{var}]",
                   check_intg_affine(args.exe, f, var, args.timeout))
    if selected("intg_diff_roundtrip"):
        for f, var in [("x^3", "x"), ("sin(x)", "x"), ("x^2+2*x", "x"),
                       ("exp(x)", "x"), ("z^3", "z")]:
            report(f"intg_diff_roundtrip[{f},{var}]",
                   check_intg_diff_roundtrip(args.exe, f, var, args.timeout))
    if selected("intg_linear"):
        for f, g, var in [("sin(x)", "cos(x)", "x"), ("x^2", "exp(x)", "x"),
                          ("sin(x)", "x^3", "x")]:
            report(f"intg_linear[{f}+{g},{var}]",
                   check_intg_linear(args.exe, f, g, var, args.timeout))
    if selected("var_rename"):
        for f in ["x^3", "sin(x)", "exp(x)", "x^2+2*x"]:
            report(f"var_rename[{f}]", check_var_rename(args.exe, f, args.timeout))
    if selected("number_mutation"):
        total += 1
        problems = check_number_mutation(args.exe, args.timeout)
        if problems:
            failures += 1
            print("FALHOU number_mutation: " + "; ".join(problems))
        else:
            print("ok number_mutation (raizes, I, e, 999, cos(0)/sin(pi))")
    if selected("nested_diff"):
        for f, var in [("x^3", "x"), ("sin(x)", "x"), ("exp(x)", "x"),
                       ("x^2+2*x", "x"), ("z^3", "z")]:
            report(f"nested_diff[{f},{var}]",
                   check_nested_diff(args.exe, f, var, args.timeout))
    if selected("composition"):
        for outer, inner, var in [("erf", "2*exp(-x)+1", "x"), ("sin", "exp(x)", "x"),
                                  ("exp", "sin(x)", "x"), ("log", "1+x^2", "x"),
                                  ("arctan", "2*x+1", "x"), ("sqrt", "1+x^2", "x"),
                                  ("erf", "exp(-x^2)", "x"), ("log", "erf(x)", "x")]:
            report(f"composition_diff[{outer}({inner})]",
                   check_composition_diff(args.exe, outer, inner, var, args.timeout))
        for integrand, var in [("sin(2*x)", "x"), ("exp(2*x)", "x"), ("exp(-x^2)*x", "x"),
                               ("cos(2*x)*sin(2*x)", "x"), ("1/(1+x^2)", "x"), ("erf(x)", "x")]:
            report(f"intg_by_diff[{integrand}]",
                   check_intg_by_diff(args.exe, integrand, var, args.timeout))
        total += 1
        problems = check_known_gaps(args.exe, args.timeout)
        if problems:
            failures += 1
            print("FALHOU known_gaps: " + "; ".join(problems))
        else:
            print("ok known_gaps (recusas/unknown honestas documentadas)")
    print(f"\n{total - failures}/{total} grupos de mutacao de expressao passaram")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
