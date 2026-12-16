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

## 2. Session variables (`name = expr`)

- Grammar addition at the session layer (parser untouched): a line shaped as
  `IDENT [spaces] '=' EXPR` (single `=`; `==` remains equivalence) binds the
  literal left-hand name to the right-hand SOURCE text.
- Collision policy: binding over any closed-catalog function/constant,
  calculation command or session command is a NAMED refusal
  (`reserved name 'X': cannot bind ...`); `_ = ...` is refused too because the
  underscore slot is assigned automatically.
- Persistence and semantics: the binding stores the raw source (max
  `SYM_UI_MAX_TEXT`, overflow is a named size error). On every later use the
  reference expands to `(source)` before parsing — dynamic scope: bindings are
  resolved at USE time, so the engine still evaluates everything fresh each
  line. Table capacity `SYM_UI_MAX_VARS` (default 8); full table is a named
  size error suggesting `clear`. `clear` now also wipes bindings and `_`.
- Evaluation of the assignment itself: the RHS is evaluated once by the engine
  and its result displayed; a non-OK engine status binds nothing.
- A right-hand side using command-call syntax (`q = treduce(sin(x))`) is an
  honest parser refusal: commands are whole-line forms, not expressions.
- Listing: session command `vars` prints one `name = source` per line plus the
  implicit `_` slot when set.

## 3. Underscore `_` (last evaluable result)

- `_` denotes the source text of the last SUCCESSFUL plain evaluation: bare
  expression lines and `eval(e)` with OK status. Comparison shortcuts (`==`)
  and other commands do not touch it.
- What is stored is the post-expansion effective text (what was actually fed
  to the engine), wrapped in parentheses on each reference; chains therefore
  nest predictably and exceeding the storage limit keeps the previous value
  with a NAMED size error (never truncation).
- Referencing `_` before any successful evaluation is a named
  `nome-desconhecido` error (`'_' has no value yet ...`), never a guess.
- Expansion covers whole lines, so bindings work inside command arguments too
  (e.g. `diff(a,x)` after `a = x^2`).

Tests: `tests/test_session.c::test_session_variables`.

## 4. Rich history (line editor)

- Arrow-key navigation (ESC [ A/B/C/D) already existed in the byte-stream
  editor; what was missing and is now added:
  - **Ctrl+C** (`SYM_KEY_CTRL_C = 3`, new additive enum in `sym/lineedit.h`)
    clears the current line WITHOUT quitting the session: buffer, cursor and
    navigation state reset, history preserved, screen repainted with the old
    length so the stale text disappears on dumb terminals too.
  - **`hist`** session command lists the ring numerically
    (`1) ...`, oldest stored first). Numbering is a snapshot of the CURRENT
    ring position because the fixed-size ring shifts when full
    (`SYM_UI_HISTORY_LINES`, default 8); an empty ring says so honestly.

Tests: `tests/test_lineedit.c::test_ctrl_c_clears_line`,
`tests/test_session.c::test_hist_command`.
## 5. Session commands: colon forms and family help

- Every session command accepts an optional `:` prefix (Python style):
  `:help`, `:vars`, `:hist`, `:clear`, `:quit`, `:exit`, ... behave exactly as
  their bare forms; the plain forms keep working unchanged (compatibility).
- An unknown colon command (`:foo`) is a NAMED refusal
  (`unknown session command 'foo' (try :help)`) instead of falling through to
  the expression grammar where `:` does not lex. A lone `:` says what it
  expects.
- `help` was rewritten around families built ONLY from the confirmed catalog
  and actually-dispatched commands (nothing beyond `engine.h`): algebraic
  (simplify expand factor together apart cancel texp treduce numv), calculus
  (diff intg lim series), equations (eq solve), evaluation (eval + shortcuts),
  the closed function list, constants pi/e/i, session commands, examples such
  as `diff(sin(x),x)` and `solve(x^2-1==0,x)`, plus the honest unsupported
  list (`:=`, abstract functions, matrices; use `x^(1/2)` for sqrt).

Tests: `tests/test_session.c::test_colon_command_forms`.

## 6. Startup banner (interactive REPL only)

- `sm_banner(buf,cap)` (declared in `sym/session.h`, additive) builds the
  header line: product version, optional compile-time revision `SMU_REV`, the
  closed-catalog counts read through the parser accessors (currently 16
  functions, 3 constants — never hardcoded twice), and the `:help` hint.
  Overflow yields an empty presentation, never truncation or garbage.
- The adapter build resolves `SMU_REV` from `git rev-parse --short HEAD` at
  configure time when Git exists (`ui/CMakeLists.txt`, PUBLIC definition on
  `sym_ui_core`). Without Git the macro is absent and the banner omits the
  revision — absence instead of a fabricated value.
- Printed once at interactive REPL start (host prints it; `--script` and
  `--selftest` stay banner-free) plus the visible `> ` prompt before each
  blocking read; the core still prints the `... ` continuation prompt itself.
  The session command `banner` (and `:banner`) reprints it on demand.

Tests: `tests/test_session.c::test_banner`.
