#pragma once
// ── Trig rewrite: TrigExpand / TrigReduce ────────────────────────────────────
// Two public manipulation entry points over a FIXED table of pre-defined
// trig relations (mirroring Wolfram's TrigExpand / TrigReduce). Each is a
// pure one-pass bottom-up rewrite: no domain machinery, no budgets, no
// trailing simplify — a node not in the table is left untouched (a lone
// tan(x) stays tan(x); sin(3x) is not expanded). Every relation is an
// identity on the original tree's domain (e.g. tan u · cos u = sin u where
// tan is defined); the operations are one-sided rewrites and carry no
// domain obligations (contrast the equality engine's elementary tier).
//
//   Relation                        trig_reduce                 trig_expand
//   ─ sin u² + cos u² = 1           → 1                         —
//   ─ 2·sin u·cos u = sin 2u        → sin(2u)                   sin(2u) → 2·sin u·cos u
//   ─ sin u·cos u = sin 2u / 2      → sin(2u)/2                  —
//   ─ cos u² − sin u² = cos 2u      cos²−sin² → cos(2u)         cos(2u) → cos u² − sin u²
//     sin u² − cos u² = −cos 2u     sin²−cos² → −cos(2u)
//   ─ 1 + tan u² = 1/cos u²        1/(1+tan u²) → cos u²       —
//   ─ 2·tan u/(1+tan u²) = sin 2u  → sin(2u)                    —
//   ─ tan u·cos u = sin u          → sin(u)                     —
//   ─ tan 2u = 2·tan u/(1−tan u²)  —                            tan(2u) → 2·tan u/(1−tan u²)
//
// Include this umbrella for both, or a specific header for one.

#include <algebra/trig/trig_expand.hpp>
#include <algebra/trig/trig_reduce.hpp>
