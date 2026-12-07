"""stkt check: what the self-hosted compiler reports, and what it must accept."""
import re
import subprocess
import time

import pytest

from conftest import ROOT

SAMPLES = sorted(
    str(p.relative_to(ROOT))
    for d in ("examples", "compiler/test", "src/stdlib")
    for p in (ROOT / d).glob("*.stkt")
) + ["compiler/main.stkt"]


@pytest.fixture
def check(seed):
    """Check source text; returns (exit code, output)."""

    def _check(source, **modules):
        for name, text in modules.items():
            (seed.work / f"{name}.stkt").write_text(text)
        (seed.work / "t.stkt").write_text(source)
        res = subprocess.run(["./stkt", "check", "t.stkt"], cwd=seed.work, capture_output=True, text=True, timeout=10)
        assert res.stderr == ""
        return res.returncode, res.stdout

    return _check


def mistakes(output):
    """["line:column message"] of every reported mistake"""
    return [f"{at} {msg}" for at, msg in re.findall(r"^t\.stkt:(\d+:\d+): (?:type|syntax) error: (.*)$", output, re.M)]


@pytest.mark.parametrize("path", SAMPLES)
def test_working_code_is_accepted(seed, path):
    res = subprocess.run(["./stkt", "check", path], cwd=seed.work, capture_output=True, text=True, timeout=10)
    assert (res.returncode, res.stdout) == (0, "")


def test_compiler_is_checked_in_under_a_second(seed):
    start = time.monotonic()
    subprocess.run(["./stkt", "check", "compiler/main.stkt"], cwd=seed.work, check=True)
    assert time.monotonic() - start < 1


def test_message_layout(check):
    assert check('let y: i32 = 1\n\tlet x: i32 = "hello"\nonscreen nope\n') == (1, (
        "t.stkt:2:15: type error: 'x' is i32 but this value is str\n"
        '    \tlet x: i32 = "hello"\n'
        "    \t             ^\n"
        "t.stkt:3:10: type error: 'nope' is not defined\n"
        "    onscreen nope\n"
        "             ^\n"
        "2 errors\n"
    ))


@pytest.mark.parametrize("source", ["", "\n\n", "// only a comment\n", "/* a\n b */", "let x: i32 = 1 // no newline"])
def test_almost_empty_files(check, source):
    assert check(source) == (0, "")


SYNTAX = [
    ("let x: i32 =\n", "1:13 expected a value, found the end of the file"),
    ("let x: i32 = (1 + 2\nonscreen x\n", "2:1 expected ')', found 'onscreen'"),
    ("if true {\n    onscreen 1\n", "2:15 expected '}', found the end of the file"),
    ("onscreen 1\n@\n", "2:1 unexpected '@'"),
    ('let s: str = "abc\n', "1:14 unexpected a string that is never closed"),
    ("onscreen 1 /* abc\n", "1:12 unexpected a comment that is never closed"),
    ("}\n", "1:1 expected a statement, found '}'"),
    ("fn f(a: i32) { }\n", "1:5 expected ':' and the result type, found '('"),
    ("let x i32 = 1\n", "1:7 expected ':' or '=', found 'i32'"),
    ("let a: [i32 = []\n", "1:13 expected ']', found '='"),
    ("match 1 { 2 { } }\n", "1:11 expected 'case' or '}', found '2'"),
    ("incl math\n", "1:6 expected a module name in quotes, found 'math'"),
    ('onscreen "{a b}"\n', "1:14 expected one expression between the braces"),
    ("let m: hmap[str: i32] = {1}\n", "1:26 expected '}' (a map starts empty), found '1'"),
    ("let x: i32 = 1 +\nlet y: i32 = 2\n", "2:1 expected a value, found 'let'"),
    ("for i in {\n", "1:10 expected a value, found '{'"),
    ("let x: i32 = 0x1F\n", "1:14 unexpected '0x1F', which is not a number"),
    ("enum E { A, 1 }\n", "1:13 expected a name or '}', found '1'"),
    ("type P { x i32 }\n", "1:12 expected ':', found 'i32'"),
    ("f(1, 2\n", "1:7 expected ',' or ')', found the end of the file"),
]


@pytest.mark.parametrize("source,expected", SYNTAX, ids=[s[0].strip() for s in SYNTAX])
def test_syntax_errors(check, source, expected):
    code, out = check(source + 'let later: i32 = "not reported"\n' if not expected.endswith(("file", "closed")) else source)
    assert code == 1 and mistakes(out) == [expected]


# (bad program, mistakes, the same program done right)
P = "type P { x: i32, s: str }\nenum C { Red, Green }\nfn add: i32(a: i32, b: i32) { return a + b }\nlet p: P = P(1, \"a\")\n"
NAMES = [
    ("onscreen a\n", ["1:10 'a' is not defined"], "let a: i32 = 1\nonscreen a\n"),
    ("a = 1\n", ["1:1 'a' is not defined"], "let a: i32 = 0\na = 1\n"),
    ("f(a)\n", ["1:1 there is no function 'f'", "1:3 'a' is not defined"], "fn f: void(a: i32) { }\nf(1)\n"),
    ("let a: Q = 1\n", ["1:8 there is no type 'Q'"], "type Q { v: i32 }\nlet a: Q = Q(1)\n"),
    ("fn f: Q(a: R) { }\n", ["1:7 there is no type 'Q'", "1:12 there is no type 'R'"], None),
    (P + "onscreen p.y\n", ["5:12 type 'P' has no field 'y'"], P + "onscreen p.x\n"),
    (P + "let c: C = C.Blue\n", ["5:14 enum 'C' has no 'Blue'"], P + "let c: C = C.Red\n"),
    (P + "onscreen p.x.y\n", ["5:14 a value of type i32 has no field 'y'"], None),
    ("let a: i32 = 1\nlet a: i32 = 2\n", ["2:5 'a' is already defined in this block"],
     "let a: i32 = 1\nif true {\n    let a: str = \"x\"\n    onscreen a\n}\na = 2\n"),
    ("fn f: void(a: i32) {\n    let a: i32 = 2\n}\n", ["2:9 'a' is already defined in this block"],
     "fn f: void(a: i32) {\n    while a > 1 {\n        let a: i32 = 2\n    }\n}\n"),
    ("if true { let b: i32 = 1 }\nonscreen b\n", ["2:10 'b' is not defined"], None),
    ("for let i: i32 = 0; i < 2; i = i + 1 { }\nonscreen i\n", ["2:10 'i' is not defined"],
     "for let i: i32 = 0; i < 2; i = i + 1 { onscreen i }\nfor let i: i32 = 0; i < 2; i = i + 1 { }\n"),
    ("let g: i32 = 1\nfn f: i32(a: i32) { return a + g }\n", ["2:32 'g' is outside this function, pass it as a parameter"],
     "let g: i32 = 1\nfn f: i32(a: i32) { let g: i32 = a\n return g }\nonscreen f(g)\n"),
    ("const K: i32 = 1\nlet f = L :i32(a: i32) { return a + K }\n", ["2:37 'K' is outside this function, pass it as a parameter"],
     "const K: i32 = 1\nlet f = L :i32(a: i32, k: i32) { return a + k }\nonscreen f(1, K)\n"),
    (P + "onscreen add(1)\n", ["5:10 add() needs 2 arguments, got 1"], P + "onscreen add(1, 2)\n"),
    ("fn f: void(a: i32) { }\nf()\n", ["2:1 f() needs 1 argument, got 0"], None),
    (P + 'let q: P = P(1, "a", 3)\n', ["5:12 P() needs 2 arguments, got 3"], None),
    ("const A: i32 = 1\nA = 2\n", ["2:1 'A' is const and cannot change"], "let A: i32 = 1\nA = 2\n"),
    ("break\n", ["1:1 'break' only works in a loop"], "while true { break }\n"),
    ("while true {\n    let f = L :i32(a: i32) { continue\n return a }\n}\n", ["2:30 'continue' only works in a loop"], None),
    ("return\n", ["1:1 'return' only works in a function"], "fn f: void() { return }\n"),
    ("fn f: void() { }\nfn f: void() { }\n", ["2:4 'f' is already defined"], "fn f: void() { g() }\nfn g: void() { }\n"),
    ("type T { a: i32, a: i32 }\n", ["1:18 'T' already has 'a'"], "type T { a: i32, b: i32 }\n"),
    ("let double: i32 = 1\n", ["1:5 'double' is reserved, use another name"], "let doubled: i32 = 1\n"),
    ("5 = 6\n", ["1:1 only a variable, a field or an element can be assigned to"], None),
    ("let x: i32 = 1\nx(2)\n", ["2:1 'x' is i32, not a function"], "fn d: i32(a: i32) { return a }\nlet x = d\nonscreen x(2)\n"),
    ('incl "nothing" as n\nonscreen n.f(1)\n', ['1:6 there is no module "nothing"'], None),
    ('incl "nothing"\n', ['1:6 there is no module "nothing"'], 'incl "math"\nonscreen abs(1)\n'),
    ('incl "math" as m\nonscreen m.nope(1)\n', ["2:12 module 'm' has no function 'nope'"], 'incl "math" as m\nonscreen m.abs(1)\n'),
    ('incl "math" as m\nonscreen abs(1)\n', ["2:10 there is no function 'abs'"], None),
    ("onscreen m.abs(1)\n", ["1:10 'm' is not defined"], "onscreen math.sqrt(2.0)\n"),
]

TYPES = [
    ('let x: i32 = "a"\n', ["1:14 'x' is i32 but this value is str"], 'let x: str = "a"\n'),
    ('let x: i32 = 1\nx = "a"\n', ["2:5 'x' is i32 but this value is str"], "let x: i32 = 1\nx = 2\n"),
    (P + 'p.x = "a"\n', ["5:7 'x' is i32 but this value is str"], P + "p.x = 2\n"),
    (P + 'onscreen add(1, "a")\n', ["5:17 'b' is i32 but this value is str"], None),
    ('fn f: i32() { return "a" }\n', ["1:22 the result is i32 but this value is str"], 'fn f: str() { return "a" }\n'),
    ("fn f: i32() { return }\n", ["1:15 this function returns i32, add a value"], None),
    ("fn f: void() { return 1 }\n", ["1:23 this function returns nothing, so 'return' takes no value"], None),
    ("fn f: void() { }\nlet x: i32 = f()\n", ["2:14 'x' is i32 but this gives no value"], "fn f: void() { }\nf()\n"),
    ('let a: [i32] = [1, "b"]\n', ["1:20 an element is i32 but this value is str"], "let a: [i32] = [1, 2]\n"),
    ('let a: [i32] = []\nappend(a, "b")\n', ["2:11 an element is i32 but this value is str"], "let a: [i32] = []\nappend(a, 1)\n"),
    ('let a: [i32] = [1]\na[0] = "b"\n', ["2:8 an element is i32 but this value is str"], "let a: [i32] = [1]\na[0] = 2\n"),
    ('let a: [i32] = [1]\nonscreen a["0"]\n', ["2:12 an index must be a whole number but this value is str"], None),
    ("let x: i32 = 1\nonscreen x[0]\n", ["2:10 only lists, arrays and strings have elements but this value is i32"], None),
    ("let m: hmap[str: i32] = {}\nm.set(1, 2)\n", ["2:7 the key is str but this value is i32"], 'let m: hmap[str: i32] = {}\nm.set("a", 2)\n'),
    ('let m: hmap[str: i32] = {}\nm.set("a", "b")\n', ["2:12 the value is i32 but this value is str"], None),
    ("let m: hmap[str: i32] = {}\nm.drop()\n", ["2:3 a map has no 'drop', only get, set, has and keys"], None),
    ("if 1 { }\n", ["1:4 a condition must be bool but this value is i32"], "if 1 == 1 { }\n"),
    ("while 1 { }\n", ["1:7 a condition must be bool but this value is i32"], None),
    ("for let i: i32 = 0; i; i = i + 1 { }\n", ["1:21 a condition must be bool but this value is i32"], None),
    ("onscreen 1 ? 2 : 3\n", ["1:10 a condition must be bool but this value is i32"], "onscreen true ? 2 : 3\n"),
    ('onscreen true ? 2 : "a"\n', ["1:21 both results must have the same type but these are i32 and str"], None),
    ("onscreen !1\n", ["1:11 '!' needs bool but this value is i32"], "onscreen !true\n"),
    ("onscreen true && 1\n", ["1:18 '&&' needs bool but this value is i32"], "onscreen true && false\n"),
    ('onscreen "a" + 1\n', ["1:14 '+' does not work on str and i32"], 'onscreen "a" + "b"\n'),
    ('onscreen "a" == 1\n', ["1:14 cannot compare str with i32"], 'onscreen "a" == "b"\n'),
    ('onscreen "a" < "b"\n', ["1:14 cannot compare str with str"], "onscreen 1 < 2\n"),
    ("onscreen 1.5 % 2.0\n", ["1:14 '%' needs whole numbers, not f32 and f32"], "onscreen 5 % 2\n"),
    ("let a: i32 = 1\nlet b: f32 = 1.5\nonscreen a + b\n", ["3:12 '+' does not work on i32 and f32"],
     "let a: i32 = 1\nlet b: f32 = 1.5\nonscreen (f32)a + b\n"),
    ('let x: i32 = (i32)"5"\n', ["1:19 cannot convert str to i32"], "let x: i32 = (i32)5.5\n"),
    ("onscreen len(5)\n", ["1:14 len() needs a list or a string but this value is i32"], 'onscreen len("abc")\n'),
    ("let x: i32 = pop(5)\n", ["1:18 pop() needs a list but this value is i32"], "let a: [i32] = [1]\nlet x: i32 = pop(a)\n"),
    ("append(5, 1)\n", ["1:8 append() needs a list but this value is i32"], None),
    ("fn f: i32() { return 1 }\nlet x: i32 = f().or(\"a\")\n", ["2:21 the fallback is i32 but this value is str"],
     "fn f: i32() { return 1 }\nlet x: i32 = f().or(2)\n"),
    ("fn f: i32() { return 1 }\nlet x: i32 = f().isok?(2)\n", ["2:24 the message is str but this value is i32"],
     "fn f: i32() { return 1 }\nlet x: i32 = f().isok?(\"bad\")\n"),
    (P + "onscreen p\n", ["5:10 a value of type P cannot be shown"], P + "onscreen p.x\n"),
    (P + 'onscreen "{p}"\n', ["5:12 a value of type P cannot be shown"], P + 'onscreen "{p.s} {C.Red}"\n'),
    ("for x in 5 { }\n", ["1:10 only lists and maps can be looped over but this value is i32"], "let a: [str] = []\nfor x in a { onscreen x }\n"),
    ("loop 1.5 { }\n", ["1:6 the number of rounds must be a whole number but this value is f32"], "loop 4 step 2 { }\n"),
    ('match 1 { case "a" { } }\n', ["1:16 the matched value is i32 but this value is str"], "match 1 { case 2 { } case _ { } }\n"),
    ("match 1 { case 2 { } case 2 { } }\n", ["1:27 this case is already there"], None),
    ("let v: i32 = 2\nmatch 1 { case v { } }\n", ["2:16 a case must be a fixed value, not a variable or a calculation"], None),
    (P + "let c: C = 1\n", ["5:12 'c' is C but this value is i32"], P + "let c: i32 = C.Red\n"),
    ("let a[2]: i32 = [1, 2, 3]\n", ["1:17 'a' has room for 2 but this list has 3"], "let a[3]: i32 = [1, 2, 3]\n"),
    ("let a[2 - 5]: i32\n", ["1:7 an array cannot have size -3"], "let a[5 - 2]: i32\nlet b[~(-4)]: i32 = [1, 2, 3]\n"),
    ("onscreen 5 / 0\n", ["1:14 division by zero"], "onscreen 5 / 2\nonscreen 5.0 / 0.0\n"),
    ("let a: i32 = 5\nonscreen a % 00\n", ["2:14 division by zero"], None),
    ("let n: i32 = 2\nlet a[n]: i32 = [1, 2]\n", ["2:7 an array that is filled with a list needs a number as its size"],
     "let n: i32 = 2\nlet a[n]: i32\nlet b[1 + 1]: i32 = [1, 2]\nmatch n { case 1 + 1 { } }\n"),
    ('let s: str[3] = "abcd"\n', ["1:17 this text has 4 characters but 's' is str[3]"], 'let s: str[3] = "ab\\n"\n'),
    # Numbers: nothing is lost without a cast
    ("let a: i64 = 1\nlet b: i32 = a\n", ["2:14 'b' is i32 but this value is i64, write (i32) in front to convert it"],
     "let a: i32 = 1\nlet b: i64 = a\nlet c: i32 = (i32)b\n"),
    ("let a: i32 = 2.9\n", ["1:14 'a' is i32 but this value is f32, write (i32) in front to convert it"], "let a: f64 = 2.9\nlet b: f32 = 2.9\n"),
    ("let a: f64 = 1.5\nlet b: f32 = a\n", ["2:14 'b' is f32 but this value is f64, write (f32) in front to convert it"],
     "let a: f32 = 1.5\nlet b: f64 = a\n"),
    ("let a: u8 = 1\nlet b: i8 = a\n", ["2:13 'b' is i8 but this value is u8, write (i8) in front to convert it"],
     "let a: u8 = 1\nlet b: i16 = a\nlet c: u64 = a\n"),
    ("let a: i32 = 1\nlet b: u64 = a\n", ["2:14 'b' is u64 but this value is i32, write (u64) in front to convert it"], None),
    ("let a: i32 = 3000000000\n", ["1:14 3000000000 does not fit in i32"], "let a: i64 = 3000000000\nlet b: u32 = 3000000000\n"),
    ("let a = 3000000000\n", ["1:9 3000000000 does not fit in i32"], "let a = 2147483647\n"),
    ("let a: i8 = -129\n", ["1:13 -129 does not fit in i8"], "let a: i8 = -128\n"),
    ("let a: u8 = -1\n", ["1:13 -1 does not fit in u8"], "let a: u8 = 255\n"),
    # Understood, but the code generator cannot do it
    ("let a: [[i32]] = []\n", ["1:8 lists of [i32] are not supported yet"], P + "let a: [P] = [p, P(2, \"b\")]\nlet c: [C] = [C.Red]\n"),
    ("let m: hmap[i32: i32] = {}\n", ["1:8 hmap[i32: i32] is not supported yet, only hmap[str: i32] and hmap[str: str]"], None),
    ('match "a" { case "a" { } }\n', ["1:7 match on str is not supported yet, use if and else"], None),
    ("fn f: void(a: [i32]) { }\nf([1, 2])\n", ["2:3 a list can only be written in a 'let' with its type yet, store it in a variable first"],
     "fn f: void(a: [i32]) { }\nlet a: [i32] = [1, 2]\nf(a)\n"),
    (P + "let a: [P] = [1]\n", ["5:15 an element is P but this value is i32"], None),
    (P + "let a: [P] = []\na[0].z = 1\n", ["6:6 type 'P' has no field 'z'"], P + "let a: [P] = [p]\na[0].x = 1\n"),
    (P + "let a: [P] = []\na[0].x = \"t\"\n", ["6:10 'x' is i32 but this value is str"], None),
    (P + "let a: [P] = []\nappend(a, 1)\n", ["6:11 an element is P but this value is i32"], None),
    (P + "let a: [P] = []\nonscreen a[0]\n", ["6:10 a value of type P cannot be shown"], None),
    (P + "let a: [P] = []\nfor q in a { onscreen q.z }\n", ["6:25 type 'P' has no field 'z'"], None),
    ("type T { t: T }\n", ["1:13 'T' cannot contain itself, use a list: [T]"], "type T { t: [T] }\n"),
    ("type A { b: B }\ntype B { x: i32 }\n", ["1:13 'B' must be defined above 'A' to be a field of it"], "type B { x: i32 }\ntype A { b: B }\n"),
    ("if true { type T { x: i32 } }\nlet t: T\n", ["2:8 there is no type 'T'"], "if true {\n    type T { x: i32 }\n    let t: T\n    onscreen t.x\n}\n"),
]


@pytest.mark.parametrize("bad,expected,good", NAMES + TYPES, ids=[b.splitlines()[-1] for b, _, _ in NAMES + TYPES])
def test_mistake_and_its_correct_twin(check, bad, expected, good):
    code, out = check(bad)
    assert mistakes(out) == expected
    assert code == 1
    if good is not None:
        assert check(good) == (0, "")


@pytest.mark.parametrize("good", [g for _, _, g in NAMES + TYPES if g], ids=lambda g: g.splitlines()[-1])
def test_accepted_programs_compile(seed, good):
    """What the checker accepts, the code generator must be able to compile."""
    (seed.work / "twin.stkt").write_text(good)
    seed("twin.stkt")


def test_same_name_with_different_types(check):
    assert check("fn f: void(v: str) { onscreen v }\nfn g: void(v: i32) { onscreen v }\nf(\"x\")\ng(5)\n") == (0, "")


def test_braces_and_percent_in_text(check):
    assert check('onscreen "100% { } {} {;} {"\nonscreen "}"\n') == (0, "")


def test_methods_of_values(check):
    source = P + "fn plus: i32(v: P, n: i32) { return v.x + n }\nonscreen p.plus(2)\n"
    assert check(source) == (0, "")
    assert mistakes(check(source + "onscreen p.plus()\n")[1]) == ["7:12 plus() needs 2 arguments, got 1"]
    assert mistakes(check(source + "onscreen 5.5.trim()\n".replace("5.5", "p"))[1]) == [
        "7:12 trim() is for strings but this value is P"
    ]


def test_private_functions(check):
    lib = "fn hidden: i32(a: i32) { return a }\nexport fn shown: i32(a: i32) { return hidden(a) }\n"
    for head, call in (('incl "lib"\n', "hidden(1)"), ('incl "lib" as l\n', "l.hidden(1)")):
        code, out = check(f"{head}onscreen {call}\n", lib=lib)
        assert code == 1
        assert "hidden() is private to lib.stkt, write 'export fn' there to use it here" in out
        assert check(f"{head}onscreen {call.replace('hidden', 'shown')}\n", lib=lib) == (0, "")


def test_mistake_in_a_module_names_that_module(check):
    code, out = check('incl "lib" as l\nonscreen l.f(1)\n', lib="\nexport fn f: i32(a: i32) {\n    return b\n}\n")
    assert code == 1
    assert out.startswith("lib.stkt:3:12: type error: 'b' is not defined\n        return b\n               ^\n")


def test_syntax_error_in_a_module(check):
    code, out = check('incl "lib"\nonscreen nope\n', lib="fn f: i32( {\n}\n")
    assert code == 1
    assert out.startswith("lib.stkt:1:12: syntax error: expected a parameter name, found '{'")
    assert "nope" not in out


def test_modules_that_include_each_other(check):
    assert check('incl "one"\nonscreen a(1)\n',
                 one='incl "two"\nexport fn a: i32(n: i32) { return b(n) }\n',
                 two='incl "one"\nexport fn b: i32(n: i32) { return n }\n') == (0, "")


def test_types_of_a_module(check, seed):
    lib = "export enum Mode { On, Off }\nexport type Box { w: i32 }\nexport fn size: i32(b: Box) { return b.w }\n"
    source = 'incl "lib"\nlet m: Mode = Mode.Off\nlet b: Box = Box(3)\nif m == Mode.Off { onscreen size(b) }\n'
    assert check(source, lib=lib) == (0, "")
    assert subprocess.run([str(seed("t.stkt"))], capture_output=True, text=True, timeout=10).stdout == "3\n"


def test_at_most_twenty_are_shown(check):
    code, out = check("".join(f"onscreen a{i}\n" for i in range(25)))
    assert code == 1
    assert len(mistakes(out)) == 20
    assert out.endswith("... and 5 more\n25 errors\n")


def test_one_mistake_gives_one_message(check):
    source = "let a: Q = 1\nlet b: i32 = a + 1\nonscreen a.x.y\na.go(1)\nfor c in a { onscreen c }\nonscreen a[0] == 1\n"
    assert mistakes(check(source)[1]) == ["1:8 there is no type 'Q'"]


def test_missing_file(seed):
    res = subprocess.run(["./stkt", "check", "no.stkt"], cwd=seed.work, capture_output=True, text=True)
    assert (res.returncode, res.stdout) == (1, "Stkt error: no.stkt not found\n")


@pytest.mark.parametrize("command", [["run", "bad.stkt"], ["bad.stkt"], ["build", "bad.stkt", "-o", "bad_out"]])
def test_run_and_build_refuse_mistakes(seed, command):
    (seed.work / "bad.stkt").write_text('onscreen "started"\nlet x: i32 = "a"\n')
    (seed.work / "compiler/generated_output.c").unlink(missing_ok=True)
    res = subprocess.run(["./stkt", *command], cwd=seed.work, capture_output=True, text=True, timeout=20)
    assert res.returncode == 1
    assert "bad.stkt:2:14: type error: 'x' is i32 but this value is str" in res.stdout
    assert "started" not in res.stdout and res.stderr == ""
    assert not (seed.work / "bad_out").exists()
    assert not (seed.work / "compiler/generated_output.c").exists()


ENDS = {
    "plain": "return 1",
    "if else": "if n > 1 { return 1 } else { return 2 }",
    "else if": "if n > 1 { return 1 } else if n > 0 { return 2 } else { return 3 }",
    "match": "match n { case 1 { return 1 } case _ { return 2 } }",
    "endless loop": "while true { if n > 1 { return 1 } }",
    "inner break": "while true { while n > 1 { break } }",
    "exit": 'onscreen "bad"\nstkt_exit(1)',
    "dead code": "return 1\nlet x: i32 = 2",
    "all variants": "let e: E = E.A\nmatch e { case E.A { return 1 } case E.B { return 2 } }",
}
FALLS_OUT = {
    "empty": "",
    "only if": "if n > 1 { return 1 }",
    "else falls out": "if n > 1 { return 1 } else { onscreen n }",
    "no default": "match n { case 1 { return 1 } }",
    "case falls out": "match n { case 1 { return 1 } case _ { onscreen n } }",
    "left match": "match n { case 1 { break } case _ { return 1 } }",
    "while": "while n > 1 { return 1 }",
    "loop with break": "while true { if n > 1 { break } }",
    "for": "for let i: i32 = 0; i < n; i = i + 1 { return i }",
    "missing variant": "let e: E = E.A\nmatch e { case E.A { return 1 } }",
}


@pytest.mark.parametrize("body", ENDS.values(), ids=ENDS)
def test_function_that_always_returns(check, body):
    assert check(f"enum E {{ A, B }}\nfn f: i32(n: i32) {{\n{body}\n}}\n") == (0, "")


@pytest.mark.parametrize("body", FALLS_OUT.values(), ids=FALLS_OUT)
def test_function_that_can_end_without_a_value(check, body):
    source = f"enum E {{ A, B }}\nwhile true {{ break }}\nfn f: i32(n: i32) {{\n{body}\n}}\n"
    wanted = ["3:4 f() can end without returning a value, it must always return i32"]
    got = mistakes(check(source)[1])
    # break also needs a loop around it
    assert [m for m in got if "only works in a loop" not in m] == wanted
    assert check(source.replace("f: i32(", "f: void(").replace("return i ", "return ").replace("return 1", "return").replace("return 2", "return"))[0] == (
        1 if "left match" == [k for k, v in FALLS_OUT.items() if v == body][0] else 0)


def test_lambda_that_can_end_without_a_value(check):
    assert mistakes(check("let f = L :i32(a: i32) { if a > 1 { return 1 } }\n")[1]) == [
        "1:9 this lambda can end without returning a value, it must always return i32"
    ]


def test_types_of_unwritten_variables(check, seed):
    source = 'let a = "x y".split(" ")\nonscreen a[1]\nonscreen "p q".split(" ")[0]\n'
    assert check(source) == (0, "")
    assert subprocess.run([str(seed("t.stkt"))], capture_output=True, text=True, timeout=10).stdout == "y\np\n"
