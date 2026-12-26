#!/usr/bin/env python3
"""Mutation testing do REPL (ui/adapter + ui/src) — oráculo: REPL real.

Extende tools/mutation/mutate.py (lib) para a camada de texto: mutantes
semânticos hand-authored (catálogo R*) + mutantes convencionais gerados por
linha única (§B de MUTATION_OPERATOR_CATALOG.md, adaptado a C/C++).

Classificação: KILLED (oráculo falha), SURVIVED (oráculo passa), INVALID
(anchor não-único ou build quebrado — nunca conta como killed). O mutante
nunca fica na árvore: snapshot em memória + restore em `finally` + rebuild
limpo ao final.

Oráculos:
  * Tier 1 (todo mutante): build incremental `ninja smu_adapter` +
    tools/repl_c_test.py + `ctest -E repl_corpus` (suítes C do UI).
  * Tier 2 (só sobreviventes): `ctest` completo (corpus, determinismo
    byte-a-byte) + tools/repl_coverage_test.py.

Uso:
  python3 tools/mutation/repl_mutate.py [--build-dir ui/build-adapter-mut]
      [--only R01] [--generated ui/adapter/adapter_expr_ops.cpp --max 30]
      [--tier1-only] [--results tools/mutation/repl_results.json]
Exit 0 iff nenhum mutante válido sobreviveu.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
AD = os.path.join(ROOT, "ui", "adapter")
SRC = os.path.join(ROOT, "ui", "src")


def F(*parts):
    return os.path.join(ROOT, *parts)


# (file, id, description, anchor, mutant) — anchors exactos, unicidade provada
# em runtime (anchor != 1 ocorrência => INVALID, nunca silêncio).
CATALOG = [
    (F("ui/adapter/adapter_expr_ops.cpp"), "R01_zero_nao_filtrado",
     "is_zero_rat devolve !is_zero: termos zero não são filtrados no Add",
     "f.try_rational()->is_zero();",
     "!f.try_rational()->is_zero();  // MUTANTE"),
    (F("ui/adapter/adapter_expr_ops.cpp"), "R02_zero_inseguro_seguro",
     "has_unsafe_zero_factor ignora Extended: 0*inf colapsa",
     "if (f.type() == identity_of(NumericNodeType::Extended)) return true;",
     "if (f.type() == identity_of(NumericNodeType::Extended)) return false;  // MUTANTE"),
    (F("ui/adapter/adapter_expr_ops.cpp"), "R03_inverso_nao_bloqueado",
     "Pow com expoente -1 dobra (u^(-1) vira 1/u)",
     "*e.args()[1].try_rational() == Rational{-1})",
     "*e.args()[1].try_rational() == Rational{1})  // MUTANTE"),
    (F("ui/adapter/adapter_expr_ops.cpp"), "R04_pow_negativo_seguro",
     "has_unsafe_zero_factor ignora expoente negativo: 0*x^(-1) colapsa",
     "f.args()[1].try_rational()->is_negative())",
     "f.args()[1].try_rational()->is_negative() && false)  // MUTANTE"),
    (F("ui/adapter/adapter_convert.cpp"), "R05_D_unario_aceito",
     "D(f) unário não recusa (inventa variável)",
     'if (nd.n_kids < 2u) return conv_refuse("derivative_missing_variable");',
     'if (nd.n_kids < 1u) return conv_refuse("derivative_missing_variable");  // MUTANTE'),
    (F("ui/adapter/adapter_convert.cpp"), "R06_D_ordem_negativa",
     "ordem negativa de D aceita (ordem < 0 vira <= -1)",
     "if (order < 0) return conv_refuse(\"derivative_order_invalid\");",
     "if (order < -1) return conv_refuse(\"derivative_order_invalid\");  // MUTANTE"),
    (F("ui/adapter/adapter_convert.cpp"), "R07_variavel_constante",
     "unbound_variable_refusal aceita Constant como variável",
     '  } else if (is_kind(candidate.type(), AtomicNodeType::Constant)) {\n  return "variable_expected_got_constant";',
     '  } else if (is_kind(candidate.type(), AtomicNodeType::Constant)) {\n  return std::nullopt;  // MUTANTE'),
    (F("ui/adapter/adapter_ops.cpp"), "R08_plot_add_identidade",
     "plot_eval: identidade de Add é 1.0 (soma começa em 1)",
     "double acc = (e.type() == identity_of(AlgebraicNodeType::Add)) ? 0.0 : 1.0;",
     "double acc = (e.type() == identity_of(AlgebraicNodeType::Add)) ? 1.0 : 1.0;  // MUTANTE"),
    (F("ui/adapter/adapter_ops.cpp"), "R09_plot_pow_trocado",
     "plot_eval: pow(base, expo) vira pow(expo, base)",
     "return std::pow(*base, *expo);",
     "return std::pow(*expo, *base);  // MUTANTE"),
    (F("ui/adapter/adapter_ops.cpp"), "R10_has_free_inverte",
     "has_free_symbol_other_than inverte o teste de símbolo",
     "return e.symbol_identity() != var;",
     "return e.symbol_identity() == var;  // MUTANTE"),
    (F("ui/adapter/adapter_patterns.cpp"), "R11_custom_perde_identidade",
     "instantiate_template ignora custom_function (vira make_fn(None))",
     "if (is_custom_function(templ)) return custom_function(custom_function_name(templ), rebuilt);",
     "if (false) return custom_function(custom_function_name(templ), rebuilt);  // MUTANTE"),
    (F("ui/adapter/adapter_dsolve.cpp"), "R12_restore_ordem_frac",
     "deq_restore_declared aceita ordem fracionária",
     "if (!rat || !rat->is_integer() || !rat->numerator().fits_long_long()) return e;",
     "if (!rat || !rat->numerator().fits_long_long()) return e;  // MUTANTE"),
    (F("ui/adapter/adapter_dsolve.cpp"), "R13_drop_zero_Mul",
     "deq_restore_declared ignora Mul (restauração de declarados desativada)",
     "  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {\n  return make_mul(rebuilt);",
     "  } else if (false) {\n  return make_mul(rebuilt);  // MUTANTE"),
    (F("ui/src/session.c"), "R14_copy_arg_offbyone",
     "copy_arg aceita span 1 acima do teto",
     "if (end - start + 1u > SYM_UI_MAX_LINE) {",
     "if (end - start + 2u > SYM_UI_MAX_LINE) {  // MUTANTE"),
    (F("ui/src/parser.c"), "R15_token_cap_offbyone",
     "parser: teto de tokens aceita 1 acima (off-by-one)",
     "if (ctx->n_toks >= SYM_UI_MAX_TOKENS) {",
     "if (ctx->n_toks > SYM_UI_MAX_TOKENS) {  // MUTANTE"),
]

# Operadores convencionais por linha única (primeiro match por linha).
GENERATED_OPS = [
    ("eq0", "== 0", "!= 0"), ("ne0", "!= 0", "== 0"),
    ("eq1", "== 1", "!= 1"), ("ne1", "!= 1", "== 1"),
    ("lt0", "< 0", "<= 0"), ("gt0", "> 0", ">= 0"),
    ("le0", "<= 0", "< 0"), ("ge0", ">= 0", "> 0"),
    ("and_or", "&&", "||"), ("or_and", "||", "&&"),
    ("ret_true", "return true;", "return false;"),
    ("ret_false", "return false;", "return true;"),
    ("plus1", "+ 1", "+ 2"), ("minus1", "- 1", "- 2"),
]


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def build(build_dir, target="smu_adapter"):
    r = run(["ninja", target], cwd=build_dir, timeout=600)
    return r.returncode == 0, r.stdout + r.stderr


def oracle_tier1(build_dir, exe, timeout=120):
    r = run([sys.executable, os.path.join(ROOT, "tools", "repl_c_test.py"),
             "--exe", exe], cwd=ROOT, timeout=timeout)
    if r.returncode != 0:
        return False, "repl_c_test falhou"
    r = run(["ctest", "-E", "repl_corpus", "--output-on-failure"], cwd=build_dir,
            timeout=timeout)
    if r.returncode != 0:
        return False, "ctest (sem corpus) falhou"
    return True, ""


def oracle_tier2(build_dir, exe, timeout=600):
    r = run(["ctest", "--output-on-failure"], cwd=build_dir, timeout=timeout)
    if r.returncode != 0:
        return False, "ctest completo falhou"
    r = run([sys.executable, os.path.join(ROOT, "tools", "repl_coverage_test.py"),
             "--exe", exe], cwd=ROOT, timeout=timeout)
    if r.returncode != 0:
        return False, "repl_coverage_test falhou"
    return True, ""


def generated_mutants(path, max_n):
    lines = open(path).read().splitlines(keepends=True)
    full = "".join(lines)
    out = []
    for idx, line in enumerate(lines):
        s = line.strip()
        if not s or s.startswith("//") or s.startswith("*") or s.startswith("/*"):
            continue
        for op_id, old, new in GENERATED_OPS:
            if old in line and full.count(line) == 1:
                out.append((path, f"G_{os.path.basename(path)}_{op_id}_L{idx+1}",
                            f"{op_id}: {line.strip()[:70]}",
                            line, line.replace(old, new, 1)))
                break
        if len(out) >= max_n:
            break
    return out


def apply_mutant(path, anchor, mutant):
    text = open(path).read()
    if text.count(anchor) != 1:
        return False
    open(path, "w").write(text.replace(anchor, mutant, 1))
    return True


def setup_worker_tree(worker_id, base):
    """Cópia isolada de ui/ (sem builds) + build próprio. Retorna (ui_src, build_dir, exe)."""
    wdir = os.path.join(base, f"w{worker_id}")
    ui_src = os.path.join(wdir, "ui")
    build_dir = os.path.join(wdir, "build")
    if os.path.isdir(wdir):
        shutil.rmtree(wdir)
    os.makedirs(wdir)
    shutil.copytree(os.path.join(ROOT, "ui"), ui_src,
                    ignore=shutil.ignore_patterns("build*", "__pycache__"))
    # test_regressions_c45 inclui calculus/integ_radical.hpp via ../src
    os.symlink(os.path.join(ROOT, "src"), os.path.join(wdir, "src"))
    r = run(["cmake", "-S", ui_src, "-B", build_dir, "-G", "Ninja",
             "-DSMU_BUILD_ADAPTER=ON", f"-DSYMMATH_INCLUDE={os.path.join(ROOT, 'include')}",
             f"-DSYMMATH_LIB={os.path.join(ROOT, 'build-passo2', 'libsymmath.a')}",
             "-DCMAKE_C_COMPILER=gcc-13", "-DCMAKE_CXX_COMPILER=g++-13"], timeout=300)
    if r.returncode != 0:
        raise RuntimeError(f"configure worker {worker_id}: {r.stdout[-1500:]}{r.stderr[-1500:]}")
    _r = run(["ninja"], cwd=build_dir, timeout=900)
    if _r.returncode != 0:
        raise RuntimeError(f"build baseline worker {worker_id}: {_r.stdout[-1500:]}{_r.stderr[-1500:]}")
    exe = os.path.join(build_dir, "smu_adapter")
    passed, detail = oracle_tier1(build_dir, exe)
    if not passed:
        raise RuntimeError(f"baseline tier1 worker {worker_id}: {detail}")
    return ui_src, build_dir, exe


def run_worker(worker_id, mutants, base, tier1_only):
    ui_src, build_dir, exe = setup_worker_tree(worker_id, base)
    results = []
    snapshots = {}
    try:
        for path, mid, desc, anchor, mutant in mutants:
            wpath = os.path.join(ui_src, os.path.relpath(path, os.path.join(ROOT, "ui")))
            snapshots.setdefault(wpath, open(wpath).read())
            if not apply_mutant(wpath, anchor, mutant):
                print(f"[w{worker_id}] {mid}: INVALID (anchor != 1)", flush=True)
                results.append({"id": mid, "file": path, "desc": desc,
                                "status": "INVALID", "oracle": "anchor", "worker": worker_id})
                open(wpath, "w").write(snapshots[wpath])
                continue
            built, _ = build(build_dir)
            if not built:
                print(f"[w{worker_id}] {mid}: INVALID (build)", flush=True)
                results.append({"id": mid, "file": path, "desc": desc,
                                "status": "INVALID", "oracle": "build", "worker": worker_id})
                open(wpath, "w").write(snapshots[wpath])
                continue
            passed, detail = oracle_tier1(build_dir, exe)
            if not passed:
                print(f"[w{worker_id}] {mid}: KILLED (tier1)", flush=True)
                results.append({"id": mid, "file": path, "desc": desc,
                                "status": "KILLED", "oracle": "tier1", "worker": worker_id})
            elif tier1_only:
                print(f"[w{worker_id}] {mid}: SURVIVED (tier1-only)", flush=True)
                results.append({"id": mid, "file": path, "desc": desc,
                                "status": "SURVIVED", "oracle": "tier1", "worker": worker_id})
            else:
                passed2, _ = oracle_tier2(build_dir, exe)
                status = "SURVIVED" if passed2 else "KILLED"
                print(f"[w{worker_id}] {mid}: {status} (tier2)", flush=True)
                results.append({"id": mid, "file": path, "desc": desc,
                                "status": status, "oracle": "tier2", "worker": worker_id})
            open(wpath, "w").write(snapshots[wpath])
    finally:
        for wpath, original in snapshots.items():
            open(wpath, "w").write(original)
        build(build_dir)
    return results


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", default=os.path.join(ROOT, "ui", "build-adapter-mut"))
    ap.add_argument("--only", default=None)
    ap.add_argument("--generated", default=None, help="arquivo C/C++ para gerar mutantes")
    ap.add_argument("--max", type=int, default=30)
    ap.add_argument("--tier1-only", action="store_true")
    ap.add_argument("--parallel", type=int, default=1,
                   help="workers paralelos (cada um com árvore ui/ e build isolados)")
    ap.add_argument("--results", default=os.path.join(ROOT, "tools", "mutation", "repl_results.json"))
    args = ap.parse_args()

    mutants = list(CATALOG)
    if args.generated:
        mutants.extend(generated_mutants(args.generated, args.max))
    if args.only:
        mutants = [m for m in mutants if args.only in m[1]]
    print(f"{len(mutants)} mutantes na campanha")

    if args.parallel > 1:
        base = os.path.join("/tmp", f"repl-mut-{os.getpid()}")
        shards = [mutants[i::args.parallel] for i in range(args.parallel)]
        shards = [s for s in shards if s]
        print(f"modo paralelo: {len(shards)} workers em {base} (repo não é mutado)", flush=True)
        all_results = []
        with ThreadPoolExecutor(max_workers=len(shards)) as pool:
            futures = [pool.submit(run_worker, i, shard, base, args.tier1_only)
                       for i, shard in enumerate(shards)]
            for fut in as_completed(futures):
                all_results.extend(fut.result())
        results = all_results
    else:
        results = _run_sequential(args, mutants)
        _report(args, results)
        return 0 if not any(r["status"] == "SURVIVED" for r in results) else 1

    _report(args, results)
    return 0 if not any(r["status"] == "SURVIVED" for r in results) else 1


def _report(args, results):
    counts = {"KILLED": 0, "SURVIVED": 0, "INVALID": 0}
    for r in results:
        counts[r["status"]] += 1
    valid = counts["KILLED"] + counts["SURVIVED"]
    score = (100.0 * counts["KILLED"] / valid) if valid else 0.0
    payload = {"generated_at": datetime.now(timezone.utc).isoformat(),
               "build_dir": args.build_dir, "mutants": results, "counts": counts,
               "mutation_score": score}
    with open(args.results, "w") as fh:
        json.dump(payload, fh, indent=2)
    print(f"\n== RESULTADO: {counts['KILLED']} mortos, {counts['SURVIVED']} sobreviventes, "
          f"{counts['INVALID']} inválidos — score {score:.1f}% ({args.results})")
    for r in results:
        if r["status"] == "SURVIVED":
            print(f"  SOBREVIVENTE: {r['id']} — {r['desc']}")


def _run_sequential(args, mutants):
    exe = os.path.join(args.build_dir, "smu_adapter")
    ok, log = build(args.build_dir)
    if not ok:
        print("FATAL: build de baseline quebrou:\n" + log[-2000:])
        sys.exit(2)
    passed, detail = oracle_tier1(args.build_dir, exe)
    if not passed:
        print(f"FATAL: baseline tier1 falhou ({detail}) — mutação não confiável")
        sys.exit(2)
    print(f"baseline tier1 OK (exe={exe})")
    results = []
    snapshots = {}
    try:
        for path, mid, desc, anchor, mutant in mutants:
            snapshots.setdefault(path, open(path).read())
            if not apply_mutant(path, anchor, mutant):
                print(f"  {mid}: INVALID (anchor != 1 ocorrência)")
                results.append({"id": mid, "file": path, "desc": desc,
                                "status": "INVALID", "oracle": "anchor"})
                open(path, "w").write(snapshots[path])
                continue
            built, _ = build(args.build_dir)
            if not built:
                print(f"  {mid}: INVALID (build quebrou)")
                results.append({"id": mid, "file": path, "desc": desc,
                                "status": "INVALID", "oracle": "build"})
                open(path, "w").write(snapshots[path])
                continue
            passed, detail = oracle_tier1(args.build_dir, exe)
            if not passed:
                print(f"  {mid}: KILLED (tier1: {detail})")
                results.append({"id": mid, "file": path, "desc": desc,
                                "status": "KILLED", "oracle": "tier1"})
            else:
                print(f"  {mid}: tier1 sobreviveu — tier2...")
                if args.tier1_only:
                    print(f"  {mid}: SURVIVED (tier1-only)")
                    results.append({"id": mid, "file": path, "desc": desc,
                                    "status": "SURVIVED", "oracle": "tier1"})
                else:
                    passed2, detail2 = oracle_tier2(args.build_dir, exe)
                    if passed2:
                        print(f"  {mid}: SURVIVED")
                        results.append({"id": mid, "file": path, "desc": desc,
                                        "status": "SURVIVED", "oracle": "tier2"})
                    else:
                        print(f"  {mid}: KILLED (tier2: {detail2})")
                        results.append({"id": mid, "file": path, "desc": desc,
                                        "status": "KILLED", "oracle": "tier2"})
            open(path, "w").write(snapshots[path])
    finally:
        for path, original in snapshots.items():
            open(path, "w").write(original)
        build(args.build_dir)  # rebuild limpo
    return results


if __name__ == "__main__":
    sys.exit(main())
