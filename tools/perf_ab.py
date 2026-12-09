#!/usr/bin/env python3
"""Interleaved A/B performance harness for the algebra test binaries.

Why interleaved: this machine drifts -- the SAME binary measured 6.0 s then
8.5 s inside one session. Alternating runs cancel slow-window effects; the
median plus a spread report shows which differences are real.

Behavior gate: every run's combined stdout+stderr is hashed. One single hash
across all variants proves an optimization changed nothing observable; any
mismatch exits 2 -- an optimization that alters behavior is a bug, not a win.

Usage:
  python tools/perf_ab.py A.exe B.exe [--pairs N] [--timeout SEC]
                          [--warm N] [--appargs "a b"] [--env NAME=VALUE]

Exit codes: 0 = measured, 2 = behavior mismatch between variants,
3 = no valid runs (all crashed/timed out).
Output is plain ASCII so it survives OEM codepages.
"""
import argparse
import hashlib
import os
import statistics
import subprocess
import sys
import time


def log(msg):
    print(msg, flush=True)


def run_once(exe, appargs, env, timeout):
    """One timed run. Returns (seconds_or_None, digest_or_None, status)."""
    t0 = time.perf_counter()
    try:
        proc = subprocess.run([exe] + appargs, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, timeout=timeout, env=env)
    except subprocess.TimeoutExpired:
        return None, None, "TIMEOUT"
    except OSError as exc:
        return None, None, "SPAWN-FAIL(%s)" % exc.__class__.__name__
    dt = time.perf_counter() - t0
    digest = hashlib.sha256(proc.stdout).hexdigest()[:16]
    if proc.returncode != 0:
        return dt, digest, "rc=%d" % proc.returncode
    return dt, digest, "ok"


def summarize(samples):
    med = statistics.median(samples)
    spread = (max(samples) - min(samples)) / med if med > 0 else 0.0
    return med, min(samples), max(samples), spread


def main():
    parser = argparse.ArgumentParser(description="Interleaved A/B timing harness")
    parser.add_argument("exe_a")
    parser.add_argument("exe_b")
    parser.add_argument("--pairs", type=int, default=4)
    parser.add_argument("--timeout", type=float, default=180.0)
    parser.add_argument("--warm", type=int, default=1,
                        help="unmeasured warm-up runs per variant (default 1)")
    parser.add_argument("--appargs", default="")
    parser.add_argument("--env", action="append", default=[],
                        help="extra env var NAME=VALUE, repeatable")
    args = parser.parse_args()

    appargs = args.appargs.split() if args.appargs else []
    env = dict(os.environ)
    for item in args.env:
        key, _, value = item.partition("=")
        env[key] = value

    for path in (args.exe_a, args.exe_b):
        if not os.path.isfile(path):
            log("ERROR: missing executable: %s" % path)
            return 3

    times = {"A": [], "B": []}
    digests = {"A": set(), "B": set()}

    log("== warm-up (%d per variant, unmeasured) ==" % args.warm)
    for variant, exe in (("A", args.exe_a), ("B", args.exe_b)):
        for index in range(args.warm):
            dt, _digest, status = run_once(exe, appargs, env, args.timeout)
            shown = "%.0f ms" % (dt * 1000) if dt is not None else "--"
            log("[warm %s#%d] %s %s" % (variant, index, shown, status))

    log("== measured pairs (interleaved A,B) ==")
    for pair in range(1, args.pairs + 1):
        for variant, exe in (("A", args.exe_a), ("B", args.exe_b)):
            stamp = time.strftime("%H:%M:%S")
            dt, digest, status = run_once(exe, appargs, env, args.timeout)
            if dt is None:
                log("[pair %d/%d][%s][%s] %s" % (pair, args.pairs, stamp, variant, status))
                continue
            mark = "" if status == "ok" else "   <<< %s" % status
            log("[pair %d/%d][%s][%s] %7.0f ms  sha=%s%s"
                % (pair, args.pairs, stamp, variant, dt * 1000, digest, mark))
            if status == "ok":
                times[variant].append(dt)
                digests[variant].add(digest)

    if not times["A"] or not times["B"]:
        log("VERDICT: not enough valid runs to compare (A=%d B=%d)"
            % (len(times["A"]), len(times["B"])))
        return 3

    log("== summary ==")
    medians = {}
    for variant, label in (("A", args.exe_a), ("B", args.exe_b)):
        med, lo, hi, spread = summarize(times[variant])
        medians[variant] = med
        log("%s  n=%d  median=%.0f ms  range=[%.0f, %.0f]  spread=%.1f%%%s"
            % (variant, len(times[variant]), med * 1000, lo * 1000, hi * 1000,
               spread * 100, "   <- NOISY WINDOW" if spread > 0.15 else ""))
    delta = (medians["B"] - medians["A"]) / medians["A"] * 100.0
    log("delta B vs A: %+0.1f%% (negative = B faster)" % delta)

    all_digests = digests["A"] | digests["B"]
    if len(all_digests) == 1:
        log("behavior gate: PASS (identical output hash %s)" % next(iter(all_digests)))
    else:
        log("behavior gate: FAIL -- output differs between variants: %s"
            % sorted(all_digests))
        return 2

    noisy = any(summarize(times[v])[3] > 0.15 for v in ("A", "B"))
    if noisy:
        log("NOTE: high within-variant spread; rerun in a quieter window "
            "or raise --pairs before trusting small deltas.")
    return 0


if __name__ == "__main__":
    sys.exit(main())