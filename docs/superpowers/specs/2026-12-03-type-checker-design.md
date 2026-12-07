# Type checker for the self-hosted Stkt compiler

Status: approved and built 2026-12-03.

## Why

The compiler people install has no type checker. `compiler/parse.stkt` turns source text
straight into C text, so mistakes surface as `clang` errors about generated C, with no
Stkt line number. Some mistakes never surface:

| Program | What happens today |
| :--- | :--- |
| `let a: i32 = 3000000000` | prints `-1294967296` (a C warning only) |
| `let c: i32 = some_i64` | silently narrowed |
| `let y: i32 = 7 % 3` | this line breaks and **every later line is dropped**, exit code 0 |
| a function using a top-level `let` | C error: `undeclared identifier` |

The same gaps break the standard library in the shipped compiler today. Only 7 of the 25
`math` functions are emitted, `string.int_to_str` is cut off halfway, `incl "algo"` fails to
compile, and `incl "json"` makes the compiler hang.

The documentation already promises a "Semantic Analyzer" stage. This builds it.

## Goals

1. Every mistake in a Stkt program is reported as `file:line:column`, a plain message,
   the source line and a caret. No C compiler output for mistakes in Stkt code.
2. One run reports several mistakes, not just the first.
3. The compiler never silently drops code.
4. Every program that builds correctly today still builds. The exceptions are the
   stricter rules listed under "Rules that are new".
5. The compiler stays self-hosted, and `make bootstrap` still converges.

## Non-goals

- New language features: generics, methods, struct literals, closures, `[MyStruct]`.
- Runtime bounds checks.
- "Missing return" and "unused variable" analysis.
- **Generating C from the new tree.** The existing code generator stays. See
  "What this does not fix".
- Changing the Python compiler, beyond what it needs to build stage 1.

## What would make this a failure

- Rejecting correct programs. A false error blocks the user completely, so when a rule is
  unclear the checker accepts.
- Two grammars that drift apart. The shared sample tests below guard against it.

## Approaches considered

1. **In C, on top of `src_c/`.** Real structs and pointers, and the arena and string buffer
   already exist. It moves the project away from being self-hosted.
2. **In Stkt, inside `compiler/` (chosen by Ben).** Stays self-hosted. Stkt has no recursive
   structs or slices of structs, so the tree needs a flat layout (below).
3. **Adding checks to the current parser.** Rejected: it has no types to check. It finds a
   variable's type by searching the file for the first matching `name:`, ignoring scope.

Within option 2, the choice was to add slices of structs to the language first, or to store
the tree in a flat list. The flat list wins because it needs no language change. A prototype
gave identical output on both compilers and added a million nodes in about 0.07 s.

## How it works

```
source ──► lexer ──► tree builder ──► checker ──► (no errors) ──► existing parser + codegen ──► cc
                          │               │
                          └── errors ─────┴──► printed, exit 1, no C written
```

### Files

| File | Job |
| :--- | :--- |
| `compiler/lexer.stkt` (change) | Missing tokens, and an explicit "unknown character" token |
| `compiler/parse.stkt` (change) | Missing operators, and an error when it stops early |
| `compiler/tree.stkt` (new) | Node storage and accessors |
| `compiler/build_tree.stkt` (new) | Source text to tree, and syntax errors |
| `compiler/check.stkt` (new) | Scopes, names and types |
| `compiler/diag.stkt` (new) | Turns a position and message into the printed error |
| `compiler/main.stkt` (change) | Runs the check, and adds `stkt check <file>` |

### The tree

A node is a fixed number of integers in one `nodes: [i32]` list: kind, three child slots,
next sibling, source position, and an index into `texts: [str]` for names and literals. A
node is identified by its index. Lists, such as the statements in a block, are sibling
chains. Line and column are computed from the position only when an error is printed.

Types are canonical strings, such as `i32`, `[str]` and `hmap[str: i32]`. An expression that
already has an error gets the type `error`, which is compatible with everything, so one
mistake does not cause a chain of messages.

### Constraints on the new code

It must compile with both the Python compiler (stage 1) and the current self-hosted one:

- No `for i = 0; ...` and no `x.field = value`. The Python compiler rejects both.
- No index or method directly after a field (`tok.text[0]`), and no `+` between two calls that
  return strings. The Python compiler gets both wrong. Use a `let` first.
- Within one file, a variable or parameter name always has the same type. Reusing a name
  with another type makes the current code generator emit wrong C.
- No top-level variables used from functions, so the lists are passed as parameters.
- All modules share one set of C function names, so new functions get a prefix:
  `tree_`, `build_`, `check_`, `diag_`.

## What the checker enforces

The accepted language is **what the shipped compiler builds**, not what the Python one
accepts. Six files in `compiler/test/` already build only with the shipped compiler.
`src/semantics.py` is the source for the rules, corrected as below.

**Names and scope**
- Functions, types and enums can be used before they are declared.
- Variables are visible from their declaration to the end of their block. An inner block may
  reuse a name; declaring it twice in the same block is an error.
- Functions and lambdas cannot see variables or constants outside them. The message says so
  and suggests passing a parameter.
- `const` cannot be reassigned. `break` and `continue` need a loop. `return` needs a function.

**Types**
- Assignments, arguments, return values, struct fields, slice elements and `.or()` fallbacks
  must match the expected type.
- `if`, `while`, `for` and ternary conditions, `!`, `&&` and `||` need `bool`.
- Calls need the right number of arguments. Field, enum and module names must exist.
- A whole-number literal fits any integer type it is in range for, and any float type. A
  decimal literal fits `f32` and `f64`. The Python compiler wrongly rejects
  `let x: i64 = 5` and `let x: f64 = 1.5`.
- Both sides of an arithmetic or comparison operator must have the same type, after widening
  and fitting literals. `+` also joins two strings, `char - char` is `i32`, a `char` mixed
  with an integer is `i32`, and `%` and the bitwise operators need integers.
- An enum value can be used as `i32`. An `i32` cannot be used as an enum.
- `str` and `str[N]` are compatible, and a literal longer than `N` is an error.

**Modules**
- Plain `incl` modules share one program-wide set of names, and a module can use what its
  includer included earlier. The compiler's own source relies on this.
- `incl ... as m` puts the module's functions under `m.` only.
- The built-in `stkt_*` functions come from the table in `src/semantics.py`.
- Errors inside a module show that module's path.

**Strings.** `{...}` counts as interpolation by exactly the rule the current parser uses
(`is_valid_interp_var`), so literal braces keep working.

**Not supported yet.** Code the checker understands but the code generator cannot compile,
such as `match` on a string, `[MyStruct]` or `hmap[i32: i32]`, gets a "not supported yet"
error with a line number.

### Rules that are new

These reject programs that compile today:

1. **Narrowing needs a cast.** `i64` to `i32`, and float to integer, must be written as
   `(i32)x`. Widening that loses nothing, such as `i32` to `i64` or `f32` to `f64`, is allowed.
2. **Literals must fit.** `let a: i32 = 3000000000` is an error.
3. **`export` is enforced**, as the documentation says. Today a private function can be
   called from another file.

Nothing in `examples/`, `compiler/` or `compiler/test/` breaks rules 1 and 2 (checked with
C conversion warnings on the generated code), and no included file there or in the standard
library has a private function.

### What an error looks like

```
main.stkt:4:14: type error: 'x' is i32 but this value is str
    let x: i32 = "hello"
                 ^
main.stkt:9:10: type error: add() needs 2 arguments, got 1
    onscreen add(1)
             ^
2 errors
```

Type errors are collected, up to 20. A syntax error stops at the first one, because
everything after it would be a guess. Any error exits with code 1.

## Order of work

Each step leaves the compiler working and can ship alone.

1. **Stop the silent dropping and repair the standard library.**
   - Add `%`, `&`, `|`, `^`, `~`, `<<`, `>>`, block comments and the `struct` keyword.
   - Allow any integer expression as an index, when reading (`a[i * 2]`) and when assigning
     (`a[i + 1] = x`, which is what breaks `algo`).
   - Accept `hmap[K: V]` as a parameter and return type, which is what hangs on `json`.
   - Make an unknown character an error instead of "end of file", make the parser fail if it
     stops before the end, and make every parsing loop stop at the end of the file.
   - Done when every function of every standard library module is emitted and compiles.
2. **Build the tree.** `stkt check <file>` reports syntax errors only.
3. **Check names**: scope, calls, argument counts, modules.
4. **Check types**: the remaining rules, still only through `stkt check`.
5. **Turn it on** for `stkt run` and `stkt build`, once every sample, every standard library
   module and the compiler itself pass with zero errors. Update `DOCUMENTATION.md`.

## Testing

- `test/test_check.py`: one small program per rule, asserting the line, column, message and
  exit code 1. Each also has a correct twin that must pass.
- Accepted-language test: `stkt check` on every file in `examples/`, `compiler/test/` and
  `src/stdlib/`, plus `compiler/main.stkt`, reports nothing.
- Step 1 tests run programs and compare their output, including each new operator and the
  standard library functions that are broken today.
- `make bootstrap` converges, and the existing 137 tests pass.
- Checking the compiler's own source (about 135 KB) takes under one second. Compiling it
  takes about 6.5 s today.

## What this does not fix

The code generator still finds lists and maps by reading the source text: it takes the nearest
declaration of the name before the place where it is used. That is right unless an inner block
reuses the name of a list for something else, and the list is used again after that block.

While building this, printing, `len`, `==` and `+` were changed to let the C compiler pick by
the real type, so those no longer depend on names.

The fix is to generate C from the checked tree, which knows every type. That is the natural
next project, and the tree is designed so it can be reused for it.

## Left to the builder

Exact node kinds and field order, how the scope list is stored, and the message wording
beyond the examples.
