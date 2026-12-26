#!/usr/bin/env python3
"""Testes do REPL via a flag -c (modo one-shot estilo Python).

Espelha os padrões já usados no repo:
  * tools/mutation_probe.py — subprocess [exe, "-c", comando], retorno
    (rc, stdout, stderr); oráculo sobre a última linha, prefixo "[exato] "
    removido, igualdade matemática via eq() quando preciso;
  * ui/tools/corpus_runner.c — determinismo: cada caso roda DUAS vezes e
    stdout/stderr/rc normalizados devem ser byte-idênticos;
  * ui/docs/cli_extensions.md — contrato de saída: resultados de fragmentos
    bem-sucedidos em stdout; fragmento falho em stderr no formato
    `erro[categoria] coluna N: ...`; exit 0 em sucesso (resultado ausente
    conta como desfecho honesto), 1 em falha de avaliação, 2 em
    uso/capacidade. `-c` e `--script` são mutuamente exclusivos (exit 2).

Diferença para o corpus (ui/tests/repl_corpus, via stdin): este script
testa o canal -c em si — splitter de instruções, persistência de bindings
entre fragmentos, roteamento stdout/stderr por fragmento e códigos de
saída — não apenas a matemática. Nenhuma expectativa é editada para fazer
o teste passar: se um caso falhar, o comportamento (ou a expectativa)
está errado, nunca o contrário.

Uso:
  python3 tools/repl_c_test.py [--exe ui/build-adapter/smu_adapter]
                               [--only PREFIX] [--timeout SEG] [--list]

Build do executável (uma vez):
  cmake -S ui -B ui/build-adapter -G Ninja -DSMU_BUILD_ADAPTER=ON \
        -DSYMMATH_INCLUDE=$PWD/include -DSYMMATH_LIB=$PWD/build/libsymmath.a
  cmake --build ui/build-adapter -j12

Exit 0 somente se todos os casos passarem (determinismo incluído).
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_EXE = os.path.join(ROOT, "ui/build-adapter/smu_adapter")

# (id, argv-extra, esperado_rc, substrings obrigatórias em stdout,
#  substrings obrigatórias em stderr, descrição)
# argv-extra é passado APÓS o executável (normalmente ["-c", código]).
CASES = [
    # --- matemática básica (forma-expressão / comando) ---
    ("arith_expand", ["-c", "expand(2+3)"], 0, ["[exato] 5"], [], "expand(2+3) == 5"),
    ("arith_bare_mul", ["-c", "7 * 6"], 0, ["[exato] 42"], [], "7 * 6 == 42"),
    ("arith_eval", ["-c", "eval(2+3)"], 0, ["[exato] 5"], [], "eval(2+3) == 5"),
    ("expand_binomio", ["-c", "expand((x+1)^2)"], 0, ["x^2 + 2 * x + 1"], [], "expand((x+1)^2)"),
    ("simplify_quadrado", ["-c", "simplify(x^2+2x+1)"], 0, ["(x + 1)^2"], [], "simplify(x^2+2x+1)"),
    ("simplify_racional", ["-c", "simplify((x^2+2x+1)/(x+1))"], 0,
     ["(x + 1)^2 * (x + 1)^(-1)"], [], "simplify de quociente"),
    ("diff_cubo", ["-c", "diff(x^3, x)"], 0, ["3 * x^2"], [], "d/dx x^3"),
    ("diff_soma", ["-c", "diff(x^3+2x, x)"], 0, ["3 * x^2 + 2"], [], "d/dx (x^3+2x)"),
    ("intg_potencia", ["-c", "intg(x^2, x)"], 0, ["<closed> 1/3 * x^3 + C"], [], "int x^2 dx"),
    ("intg_seno", ["-c", "intg(sin(x), x)"], 0, ["<closed> -cos(x) + C"], [], "int sin(x) dx"),
    ("intg_definida", ["-c", "intg(x^2, x, 0, 1)"], 0, ["<closed> 0.33"], [], "int_0^1 x^2 dx"),
    ("solve_quadratica", ["-c", "solve(x^2-1==0, x)"], 0,
     ["<complete>", "x=-1", "x=1"], [], "solve(x^2-1==0)"),
    ("lim_sin_x", ["-c", "lim(sin(x)/x, x, 0)"], 0, ["<exists> 1"], [], "lim sin(x)/x"),
    ("taylor_exp", ["-c", "taylor(exp(x), x, 0, 4)"], 0,
     ["1 + x + 1/2 * x^2 + 1/6 * x^3 + O(x^4)"], [], "taylor(exp(x), 0, 4)"),
    ("factor_diff_quadrados", ["-c", "factor(x^2-1)"], 0,
     ["(x - 1) * (x + 1)"], [], "factor(x^2-1)"),
    ("cancel_racional", ["-c", "cancel((x^2-1)/(x-1))"], 0, ["x + 1"], [], "cancel((x^2-1)/(x-1))"),
    # --- sessao: bindings persistem entre fragmentos de um -c ---
    ("binding_simples", ["-c", "a = 2x"], 0, ["[exato] 2 * x"], [], "a = 2x"),
    ("binding_uso", ["-c", "a = 2x; a + 1"], 0, ["[exato] 2 * x", "[exato] 2 * x + 1"], [],
     "binding usado no fragmento seguinte"),
    ("binding_vars", ["-c", "a = 2x; vars"], 0, ["bindings de sessao", "a = 2x"], [],
     "vars lista o binding"),
    # --- recusas nomeadas: rc 1, mensagem no canal certo ---
    ("simbolo_nu", ["-c", "unknown_name"], 0, ["[exato] unknown_name"], [],
     "simbolo nu e expressao valida (devolve a si mesmo)"),
    ("recusa_funcao_desconhecida2", ["-c", "foo(1)"], 1, [], ["erro[nome-desconhecido]"],
     "funcao fora do catalogo"),
    ("numv_aproximado", ["-c", "numv(1/3)"], 0, ["~0.333333"], [], "numv(1/3) ≈ 0.333333"),
    ("zero_por_infinito_preservado", ["-c", "eval(0*infinity)"], 0,
     ["mul(0,+infinity)"], [], "0*inf nao colapsa (indeterminado)"),
    ("zero_por_infinito_em_soma", ["-c", "eval(0*infinity+x)"], 0,
     ["mul(0,+infinity)"], [], "0*inf em soma nao colapsa para x"),
    ("zero_por_potencia_segura", ["-c", "eval(0*x^2)"], 0, ["[exato] 0"], [],
     "0*x^2 colapsa (expoente positivo nao e inseguro)", ["0 * x^2"]),
    ("zero_por_inverso_aninhado", ["-c", "eval(0*(x^(-1)+1))"], 0,
     ["0 * (x^(-1) + 1)"], [], "0*(x^(-1)+1) preservado (inverso aninhado inseguro)"),
    ("eval_exp_infinito", ["-c", "eval(exp(infinity))"], 0, ["+infinity"], [],
     "eval(exp(infinity)) dobra via extended_value_rule"),
    ("plot_simbolo_livre", ["-c", "plot(x+y, -1..1)"], 1, [], ["symbol_not_bound"],
     "plot com simbolo livre alem da variavel: recusa nomeada"),
    ("plot_forma_nao_suportada", ["-c", "plot(x!, -1..1)"], 1, [], ["plot_form_unsupported"],
     "plot de forma fora da rota (so a variavel): recusa distinta de symbol_not_bound"),
    ("recusa_aridade", ["-c", "intg(x^2)"], 1, [], ["erro[aridade]"], "intg sem variavel"),
    ("recusa_sintaxe", ["-c", "2 +"], 1, [], ["erro[sintaxe]"], "expressao incompleta"),
    ("recusa_igual_simples", ["-c", "solve(x^2-1=0, x)"], 1, [], ["'=' alone"], "'=' nao e equacao"),
    ("recusa_funcao_desconhecida", ["-c", "series(exp(x), x, 0, 4)"], 1, [], ["erro[nome-desconhecido]"],
     "series nao esta no catalogo (use taylor)"),
    ("recusa_underscore_sem_valor", ["-c", "_ + 1"], 1, [], ["'_' has no value yet"], "_ sem valor anterior"),
    # --- contrato do host: -c e --script sao mutuamente exclusivos ---
    ("teto_de_tokens", ["-c", "1+" * 96 + "1"], 1, [], ["too many tokens"],
     "linha com 193 tokens excede SYM_UI_MAX_TOKENS"),
    ("exclusao_c_script", ["-c", "1+1", "--script", "/dev/null"], 2, [], ["erro[sintaxe]"],
     "-c e --script juntos -> exit 2"),
]


def run(exe, argv, timeout):
    """Uma execução; devolve (rc, stdout, stderr) normalizados (LF)."""
    try:
        proc = subprocess.run([exe] + argv, capture_output=True, text=True, timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        print("Build: cmake -S ui -B ui/build-adapter -G Ninja -DSMU_BUILD_ADAPTER=ON "
              "-DSYMMATH_INCLUDE=$PWD/include -DSYMMATH_LIB=$PWD/build/libsymmath.a "
              "&& cmake --build ui/build-adapter -j12", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired:
        return -1, "", ""
    return proc.returncode, proc.stdout.replace("\r\n", "\n"), proc.stderr.replace("\r\n", "\n")


def check_case(exe, case, timeout):
    cid, argv, want_rc, want_out, want_err, desc = case[:6]
    want_absent = case[6] if len(case) > 6 else []
    rc, out, err = run(exe, argv, timeout)
    problems = []
    if rc == -1:
        problems.append("timeout")
    elif rc != want_rc:
        problems.append(f"rc {rc} != esperado {want_rc}")
    for needle in want_out:
        if needle not in out:
            problems.append(f"stdout sem {needle!r}")
    for needle in want_err:
        if needle not in err:
            problems.append(f"stderr sem {needle!r}")
    for needle in want_absent:
        if needle in out:
            problems.append(f"stdout contem proibido {needle!r}")
    # Determinismo: segunda execucao identica (rc + stdout + stderr).
    rc2, out2, err2 = run(exe, argv, timeout)
    if (rc2, out2, err2) != (rc, out, err):
        problems.append("nao-determinista: segunda execucao difere da primeira")
    return problems


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--only", default="", help="subconjunto por prefixo do id")
    ap.add_argument("--timeout", type=float, default=30.0)
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args()
    selected = [c for c in CASES if not args.only or c[0].startswith(args.only)]
    if args.list:
        for cid, argv, *_ in selected:
            print(f"{cid}: {argv}")
        return 0
    failures = 0
    for case in selected:
        problems = check_case(args.exe, case, args.timeout)
        if problems:
            failures += 1
            print(f"FALHOU {case[0]} ({case[5]}): " + "; ".join(problems))
        else:
            print(f"ok {case[0]}")
    print(f"\n{len(selected) - failures}/{len(selected)} casos -c passaram (determinismo incluido)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
