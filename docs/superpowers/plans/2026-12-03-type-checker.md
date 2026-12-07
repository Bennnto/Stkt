# Type Checker Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `stkt run`, `build` and `check` report mistakes in Stkt code with file, line and caret, and never silently drop code.

**Architecture:** First the existing parser is made complete and strict. Then a second, tree-building parser and a checker run in front of it; code generation is unchanged and only runs when the checker finds nothing.

**Tech Stack:** Stkt (compiler), C99 runtime text, Python 3 + pytest (tests, stage 1).

**Spec:** `docs/superpowers/specs/2026-12-03-type-checker-design.md`

**Execution:** written by Claude in one session, as Ben asked. Nothing is committed until Ben says so, so the tasks have no commit steps.

## Global Constraints

- New compiler code must pass the Python compiler (stage 1) and then compile itself.
- In new code: no `for i = 0; ...`, no `x.field = value`, unique local names per function, one type per variable name per file, no list held in a second local variable (the Python compiler frees it twice).
- New functions are prefixed `tree_`, `build_`, `check_` or `diag_`.
- Errors look like `path:line:col: type error: message`, then the line indented by four spaces, then a caret. At most 20 type errors. One syntax error. Exit code 1 and no binary.
- `bootstrap/stkt.c` is generated: change `compiler/*.stkt`, then `make bootstrap`.
- When a rule is unclear, accept the program.

## Review Focus

1. A file that ends early (missing `}` or `)`, unclosed string): an error, never a hang. Task 1 and 2.
2. A mistake inside an included file: the message shows that file and its line. Task 3.
3. Correct use of the same name in two functions with different types: accepted by the checker. Task 3.
4. An empty file, or one with only comments: builds and does nothing. Task 2.
5. Literal braces and percent signs in strings (`"100% { }"`): never reported. Task 2.

---

### Task 1: Complete and strict code generator

**Files:**
- Modify: `compiler/token.stkt`, `compiler/lexer.stkt`, `compiler/parse.stkt`, `compiler/codegen.stkt`, `compiler/runtime.stkt`
- Create: `compiler/diag.stkt`
- Test: `test/test_selfhost.py`

**Interfaces:**
- Produces: `Token.pos: i32` (start of the token; replaces the unused `line`), `TokenKind.TokUnknown`, and kinds for `%  &  |  ^  ~  <<  >>`.
- Produces: `diag_format: str(path: str, src: str, pos: i32, kind: str, msg: str)`.
- Produces: `expect_tok: i32(src: str, start: i32, kind: TokenKind, what: str)`: the position after the token, or an error and exit 1.
- Produces: `parse_type: ParseResult(src: str, start: i32)`: the C type for any Stkt type.

- [x] Write `test/test_selfhost.py`, which runs programs with the self-hosted compiler and compares output: every new operator and its precedence; `a[i * 2]`; `a[i + 1] = x`; `[1 + 2, 5]` has length 2; `["hello world", "x"]` has length 2; `.or(2 + 3)`; block comments; `struct`; `"{len(a)} items"`; `for x in a`; `for i = 0; i < len(a); ...`; `q.p.x`; slices of every primitive type; a slice as a struct field; `hmap` parameters and results; every exported function of every standard library module; `gcd`, `is_prime`, `int_to_str`, `sort_i32`, `binary_search`, `parse_object`, `dump_object` give correct results. Programs with `@`, a missing `}` or a missing `)` exit 1 within 10 seconds.
- [x] Run it: the tests fail.
- [x] Implement. Every closing token goes through `expect_tok`; every statement loop that stops early is an error.
- [x] `make bootstrap` converges; the new and existing tests pass.

### Task 2: Syntax tree and `stkt check`

**Files:**
- Create: `compiler/tree.stkt`, `compiler/build_tree.stkt`, `compiler/check.stkt`
- Modify: `compiler/main.stkt`
- Test: `test/test_check.py`

**Interfaces:**
- Produces: `tree_new: i32(nodes: [i32], texts: [str], kind: str, pos: i32, text: str)`, `tree_kind`, `tree_text`, `tree_pos`, `tree_a`, `tree_b`, `tree_c`, `tree_next` and setters. Node 0 means "none".
- Produces: `build_tree: i32(cx: CheckCtx, src: str, path: str)`: the program node, with a syntax error in `cx.errs`.
- Produces: `stkt check <file>`: prints nothing and exits 0, or prints errors and exits 1.

- [x] Tests: every file in `examples/`, `compiler/test/` and `src/stdlib/`, and `compiler/main.stkt`, passes; an empty file passes; each kind of syntax error gives its exact `line:col`.
- [x] Implement, then `make bootstrap` and run all tests.

### Task 3: Names

**Files:** Modify `compiler/check.stkt`; test in `test/test_check.py`.

**Interfaces:**
- Produces: `check_program: i32(path: str)`: prints the errors and returns how many there are.

- [x] Tests, each with a correct twin: unknown variable, function, type, field, enum variant, module and module function; duplicate in the same block; reuse in an inner block; use after the block ends; outer variable used in a function or lambda; wrong argument count; assignment to `const`; `break` outside a loop; `return` outside a function; private function; missing module; an error inside an included module shows that module's path.
- [x] Implement, then run all tests.

### Task 4: Types

**Files:** Modify `compiler/check.stkt`; test in `test/test_check.py`.

- [x] Tests, each with a correct twin: every rule under "Types" and "Rules that are new" in the spec, "not supported yet" cases, several errors in one run, the limit of 20, and one mistake giving one message.
- [x] Implement, then run all tests.

### Task 5: Turn it on

**Files:** Modify `compiler/main.stkt`, `DOCUMENTATION.md`; regenerate `bootstrap/stkt.c`.

- [x] Tests: `run` and `build` refuse a bad program with exit 1 and no binary, and no C compiler output.
- [x] Every sample, the standard library and the compiler itself pass with zero errors.
- [x] Checking `compiler/main.stkt` takes under one second.
- [x] `make bootstrap` converges and the whole suite passes.
