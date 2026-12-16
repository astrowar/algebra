# CLI-complete extensions (mission log, English by repo policy)

This document registers every user-visible extension introduced by the
"terminal-grade CLI" mission on top of the existing REPL (`smu_adapter`).
House rules apply unchanged: the C99 core stays malloc-free and stdio-free;
session state lives in `sm_session`; the engine remains the sole decider of
numeric values through the adapter.

Design decision recorded up front: **bindings and `_` store the SOURCE
expression text, never the engine output.** The canonical result string
returned by the library uses prefix dumps (`add(x,mul(2,y))`) that are NOT
infix grammar, so re-parsing engine output is impossible by contract. Every
reference to a binding (or `_`) is expanded to `(source)` — parenthesized,
precedence-safe — BEFORE the expression reaches the engine, so the engine still
decides all values at each use. This keeps the core free of any float handling
and honest about what was computed when.

## 1. Multiline continuation (REPL layer only)

- When an input line ends with unclosed `(` or `[`, the REPL enters continuation
  mode: subsequent lines are joined with a single space and executed ONCE the
  delimiters balance. Prompt while pending: `SYM_UI_CONT_PROMPT` (default
  `"... "`, overridable with -D).
- Empty lines during continuation neither add separators nor count as lines.
- A stray closer (`x)`) is NOT a continuation candidate: the strict parser error
  fires immediately.
- Limits preserved and named: accumulated source is capped at
  `SYM_UI_CONT_MAX_LEN` (default 1024 bytes); exceeding it emits
  `erro[tamanho] ... maximum accumulated length`, never silent truncation.
  Parser depth/token/node limits still apply to the joined text.
- EOF with open delimiters calls `sm_session_eof()`, which reports an honest
  `erro[delimitador]` naming the character, the input line and column where it
  opened, then discards the pending accumulation.
- `sm_session_run_line()` stays STRICT (single-line contract): scripts and direct
  API callers still get immediate errors for unbalanced input. Only the REPL
  loop (`sm_session_repl`) applies the continuation policy via `handle_input_line`.

Tests: `tests/test_session.c::test_multiline_continuation`.

## 8. Unknown-name suggestions (presentation layer)

- On `nome-desconhecido` errors the session appends `; did you mean 'X'?` only
  when a closed-catalog name (functions + constants, via the new additive
  read-only accessors `sm_catalog_fn_count/name`, `sm_catalog_const_count/name`
  in `sym/parser.h`) or a session command is within short Levenshtein distance:
  distance <= 2 for names of length >= 4, distance <= 1 for length == 3
  (protects short inputs from noise like `foo` -> `log`). Ties resolve by table
  order (deterministic). No candidate within the bound means NO suggestion.
- The parser message text is untouched so pinned goldens (`test_regressions_c31`)
  remain valid; the suffix is composed in `session.c::emit_parser_err`.
- Honest note on the mission example: `sqrt` has no catalog name within distance
  2 (`sign` is distance 3), so `sqrt(...)` correctly receives NO suggestion; the
  base message already states that only the confirmed catalog exists.

Tests: `tests/test_session.c::test_unknown_name_suggestions`.