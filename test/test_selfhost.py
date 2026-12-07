"""Programs compiled by the self-hosted compiler, the one that gets installed."""
import re
import subprocess

import pytest

from conftest import ROOT


@pytest.fixture
def stkt(seed):
    """Compile and run source text; returns stdout."""

    def _run(source, name="probe.stkt"):
        (seed.work / name).write_text(source)
        out = subprocess.run(
            [str(seed(name))], cwd=seed.work, capture_output=True, text=True, timeout=10
        )
        assert out.returncode == 0, out
        return out.stdout

    return _run


@pytest.fixture
def stkt_fails(seed):
    """Compile source text that must be refused; returns everything printed."""

    def _run(source):
        (seed.work / "bad.stkt").write_text(source)
        (seed.work / "bad_out").unlink(missing_ok=True)
        res = subprocess.run(
            ["./stkt", "build", "bad.stkt", "-o", "bad_out"],
            cwd=seed.work, capture_output=True, text=True, timeout=10,
        )
        assert res.returncode == 1, res
        assert not (seed.work / "bad_out").exists()
        assert "generated_output.c" not in res.stderr
        return res.stdout + res.stderr

    return _run


EXPRESSIONS = {
    "7 % 3": 1,
    "6 & 3": 2,
    "6 | 1": 7,
    "6 ^ 3": 5,
    "~5": -6,
    "1 << 4": 16,
    "32 >> 2": 8,
    # Precedence, loosest first: | ^ & (shifts) (+ -) (* / %)
    "1 | 2 ^ 3 & 2": 1 | 2 ^ 3 & 2,
    "1 + 2 << 3": (1 + 2) << 3,
    "10 - 7 % 4 * 2": 10 - 7 % 4 * 2,
    "(6 & 3) + (1 << 2)": 6,
    "-7 + 2": -5,
    "(5 & 4) == 4 ? 1 : 0": 1,
}


@pytest.mark.parametrize("expr", EXPRESSIONS)
def test_operators(stkt, expr):
    assert stkt(f'let y: i32 = {expr}\nonscreen y\nonscreen "end"\n') == f"{EXPRESSIONS[expr]}\nend\n"


def test_operators_in_conditions(stkt):
    assert stkt(
        "let a: i32 = 6\n"
        'if a % 2 == 0 && (a & 4) != 0 { onscreen "even" }\n'
        'onscreen "end"\n'
    ) == "even\nend\n"


def test_index_expressions(stkt):
    assert stkt(
        "let a: [i32] = [1, 2, 3, 4]\n"
        "let i: i32 = 1\n"
        "onscreen a[i * 2]\n"
        "a[i + 1] = 9\n"
        "a[a[0]] = 8\n"
        "onscreen a[2]\n"
        "onscreen a[len(a) - 3]\n"
        'let s: str = "abcdef"\n'
        "onscreen s[i * 2..len(s) - 1]\n"
    ) == "3\n9\n8\ncde\n"


def test_list_literals(stkt):
    assert stkt(
        "let a: [i32] = [1 + 2, 5]\n"
        "onscreen len(a)\n"
        "onscreen a[0]\n"
        'let b: [str] = ["hello world", "a, b", "{len(a)}"]\n'
        "onscreen len(b)\n"
        "onscreen b[0]\nonscreen b[1]\nonscreen b[2]\n"
        "let c[2]: i32 = [a[0] * 2, 7]\n"
        "onscreen c[0]\n"
    ) == "2\n3\n3\nhello world\na, b\n2\n6\n"


def test_fallback_is_an_expression(stkt):
    assert stkt(
        "fn f: i32(a: i32) {\n    __stkt_set_err()\n    return a\n}\n"
        "let v: i32 = f(1).or(2 + 3)\n"
        'onscreen v\nonscreen "end"\n'
    ) == "5\nend\n"


def test_strings_are_recognised_by_type(stkt):
    """Not by the name of a variable, which can mean something else in another function."""
    assert stkt(
        "fn show: void(v: str) { onscreen v }\n"
        "fn show_num: void(v: i32) { onscreen v }\n"
        "fn same: bool(v: str, w: str) { return v == w }\n"
        "fn same_num: bool(v: i32, w: i32) { return v == w }\n"
        "fn join: str(v: str, w: str) { return v + w }\n"
        "fn add: i32(v: i32, w: i32) { return v + w }\n"
        'show("x")\nshow_num(5)\n'
        'onscreen join("a", "b") == join("a", "b")\n'
        'onscreen join("a", "b") != join("a", "c")\n'
        'onscreen join("a", "b") + join("c", "d") + "e"\n'
        'onscreen same("k", "k")\nonscreen same_num(1, 2)\nonscreen add(1, 2) + add(3, 4)\n'
        "let N[1 + 2]: i32 = [1, 2, 3]\nonscreen N[2]\n"
        'let d: f64 = 1.5\nonscreen d + 1\n'
    ) == "x\n5\ntrue\ntrue\nabcde\ntrue\nfalse\n10\n3\n2.500000\n"


def test_lists_and_maps_are_found_by_scope(stkt):
    assert stkt(
        "fn f: i32(v: [i32], m: hmap[str: i32]) { return v[0] + m.get(\"k\") }\n"
        "fn g: char(v: str) { return v[0] }\n"
        "fn h: str(m: hmap[str: str]) { return m.get(\"k\") }\n"
        "type T { a: i32, v: str, w: str }\n"
        "fn u: i32(n: i32) {\n    let v[2]: i32 = [n, 2]\n    v[1] = v[0] + 1\n    return v[1]\n}\n"
        "fn w: char(n: i32) {\n    let v = \"pq\"\n    return v[n]\n}\n"
        "let v: [i32] = [1]\n"
        "type Late { x: i32, v: str }\n"
        "let m: hmap[str: i32] = {}\n"
        'm.set("k", 4)\n'
        "let s: hmap[str:str] = {}\n"
        's.set("k", "z")\n'
        'onscreen f(v, m)\nonscreen g("xy")\nonscreen h(s)\nonscreen u(5)\nonscreen w(1)\nonscreen v[0]\n'
        "for k in m { onscreen k }\n"
    ) == "5\nx\nz\n6\nq\n1\nk\n"


def test_comments_and_struct_keyword(stkt):
    assert stkt(
        "/* one\n   two */\n"
        "struct P { x: i32, name: str }\n"
        'let p: P = P(4, "n") /* after */\n'
        "onscreen p.x // line\n"
        "onscreen p.name\n"
    ) == "4\nn\n"


def test_calls_in_interpolation(stkt):
    assert stkt(
        'incl "math" as m\n'
        "let a: [i32] = [1, 2]\n"
        'onscreen "{len(a)} items, max {m.max(3, 4)}"\n'
        'onscreen "{m.abs(0 - 5)} 100% { }"\n'
    ) == "2 items, max {m.max(3, 4)}\n5 100% { }\n"


def test_loops_over_lists_and_maps(stkt):
    assert stkt(
        "let a: [i32] = [1, 2]\n"
        "for x in a { onscreen x }\n"
        'let names: [str] = ["p", "q"]\n'
        "for n in names { onscreen n }\n"
        "let i: i32 = 5\n"
        "for i = 0; i < len(a); i = i + 1 { onscreen a[i] * 10 }\n"
        "let m: hmap[str: i32] = {}\n"
        'm.set("k", 3)\n'
        "for key in m { onscreen key }\n"
        "for k2 in m.keys() { onscreen m.get(k2) }\n"
    ) == "1\n2\np\nq\n10\n20\nk\n3\n"


def test_nested_fields(stkt):
    assert stkt(
        "type P { x: i32 }\ntype Q { p: P, n: i32 }\n"
        "let q: Q = Q(P(4), 1)\n"
        "onscreen q.p.x\n"
        "q.p.x = 6\n"
        "onscreen q.p.x + q.n\n"
    ) == "4\n7\n"


@pytest.mark.parametrize("elem,value,shown", [
    ("i8", "5", "5"), ("i16", "5", "5"), ("i32", "5", "5"), ("i64", "5000000000", "5000000000"),
    ("u8", "200", "200"), ("u16", "5", "5"), ("u32", "5", "5"), ("u64", "5", "5"),
    ("f32", "1.5", "1.500000"), ("f64", "1.5", "1.500000"),
    ("bool", "true", "true"), ("char", "'c'", "c"), ("str", '"s"', "s"),
])
def test_list_element_types(stkt, elem, value, shown):
    assert stkt(
        f"fn first: {elem}(xs: [{elem}]) {{\n    return xs[0]\n}}\n"
        f"let a: [{elem}] = [{value}]\n"
        f"append(a, {value})\n"
        "let v = first(a)\n"
        'onscreen "{v}"\n'
        "onscreen len(a)\n"
    ) == f"{shown}\n2\n"


def test_list_as_struct_field(stkt):
    assert stkt(
        "type Bag { items: [i32], tag: str }\n"
        "fn put: void(xs: [i32], v: i32) {\n    append(xs, v)\n}\n"
        "fn count: i32(xs: [i32]) {\n    return len(xs)\n}\n"
        "let xs: [i32] = []\n"
        'let b: Bag = Bag(xs, "t")\n'
        "put(b.items, 7)\n"
        "onscreen count(b.items)\n"
    ) == "1\n"


def test_map_parameters_and_results(stkt):
    assert stkt(
        "fn make: hmap[str: str](k: str) {\n"
        "    let m: hmap[str: str] = {}\n"
        '    m.set(k, "v")\n'
        "    return m\n}\n"
        "fn size: i32(m: hmap[str: str]) {\n"
        "    let ks: [str] = m.keys()\n"
        "    return len(ks)\n}\n"
        'let r: hmap[str: str] = make("a")\n'
        "onscreen size(r)\n"
        'onscreen r.get("a")\n'
    ) == "1\nv\n"


STDLIB = sorted(p.stem for p in (ROOT / "src/stdlib").glob("*.stkt"))


@pytest.mark.parametrize("module", STDLIB)
def test_whole_module_is_compiled(seed, module):
    (seed.work / "probe.stkt").write_text(f'incl "{module}" as q\nonscreen "ok"\n')
    seed("probe.stkt")
    c_code = (seed.work / "compiler/generated_output.c").read_text()
    wanted = re.findall(r"^export fn (\w+)", (ROOT / f"src/stdlib/{module}.stkt").read_text(), re.M)
    missing = [fn for fn in wanted if not re.search(rf"\bq_{fn}\(.*\) \{{", c_code)]
    assert wanted and not missing


def test_math(stkt):
    assert stkt(
        'incl "math" as m\n'
        "onscreen m.gcd(12, 8)\nonscreen m.lcm(4, 6)\nonscreen m.is_prime(97)\nonscreen m.is_prime(91)\n"
        "onscreen m.next_prime(13)\nonscreen m.sqrt_int(50)\nonscreen m.count_ones(255)\n"
        "onscreen m.is_even(4)\nonscreen m.rotate_left(1, 3)\nonscreen m.factorial(5)\n"
    ) == "4\n12\ntrue\nfalse\n17\n7\n8\ntrue\n8\n120\n"


def test_string(stkt):
    assert stkt(
        'incl "string" as s\n'
        "onscreen s.int_to_str(1230)\nonscreen s.int_to_str(0 - 45)\nonscreen s.int_to_str(0)\n"
        'onscreen s.parse_int("42") + 1\nonscreen s.parse_int("x").or(7)\n'
    ) == "1230\n-45\n0\n43\n7\n"


def test_algo(stkt):
    assert stkt(
        'incl "algo"\n'
        "let a: [i32] = [5, 1, 4, 2]\n"
        "sort_i32(a)\n"
        'onscreen "{a}"\n'.replace('"{a}"', "a[0] * 1000 + a[1] * 100 + a[2] * 10 + a[3]")
        + "onscreen binary_search(a, 4)\nonscreen binary_search(a, 9)\n"
        "reverse_i32(a)\nonscreen a[0]\n"
    ) == "1245\n2\n-1\n5\n"


def test_json(stkt):
    assert stkt(
        'incl "json" as j\n'
        'let text: str = "{\\"name\\": \\"Ann\\", \\"age\\": 31, \\"ok\\": true}"\n'
        'onscreen j.get_str(text, "name")\nonscreen j.get_int(text, "age")\nonscreen j.get_bool(text, "ok")\n'
        'onscreen j.has_key(text, "none")\n'
        "let m: hmap[str: str] = j.parse_object(text)\n"
        'onscreen m.get("age")\n'
        "let one: hmap[str: str] = {}\n"
        'one.set("a", "b")\n'
        "onscreen j.dump_object(one)\n"
    ) == 'Ann\n31\ntrue\nfalse\n31\n{"a": "b"}\n'


@pytest.mark.parametrize("source", [
    'onscreen "a"\n@\nonscreen "end"\n',
    'let x: i32 = 1\nif x == 1 {\n    onscreen "a"\n',
    "let x: i32 = (1 + 2\nonscreen x\n",
    "fn f: i32(a: i32\n",
    "fn f: i32(a: i32) {\n    return a\n",
    "let a: [i32] = [1, 2\n",
    'onscreen "never closed\n',
    "/* never closed\n",
    "type P { x: i32\n",
    "enum E { A, B\n",
    "let x: i32 = 1\nmatch x {\n    case 1 { onscreen x }\n",
    "let x: i32 =\n",
    "}\nonscreen 1\n",
    "let f = L :i32(a: i32) { return a\n",
    "for i = 0; i < 3\n",
])
def test_broken_source_is_refused(stkt_fails, source):
    assert "bad.stkt:" in stkt_fails(source)


@pytest.fixture
def stops(seed):
    """Run a program that must stop itself; returns (stdout, stderr)."""

    def _run(source, **modules):
        for name, text in modules.items():
            (seed.work / f"{name}.stkt").write_text(text)
        (seed.work / "stop.stkt").write_text(source)
        out = subprocess.run([str(seed("stop.stkt"))], cwd=seed.work, capture_output=True, text=True, timeout=10)
        assert out.returncode == 1, out
        return out.stdout, out.stderr

    return _run


LIST = "let a: [i32] = [1, 2, 3]\nlet e: [i32] = []\nlet i: i32 = 10\nlet z: i32 = 0\nonscreen \"before\"\n"


@pytest.mark.parametrize("line,message", [
    ("onscreen a[i]", "index 10 is out of range, the size is 3"),
    ("onscreen a[3]", "index 3 is out of range, the size is 3"),
    ("onscreen a[z - 1]", "index -1 is out of range, the size is 3"),
    ("a[i] = 5", "index 10 is out of range, the size is 3"),
    ("onscreen e[0]", "index 0 is out of range, the size is 0"),
    ('onscreen "{a[0]}{e.first()}"', "index 0 is out of range, the size is 0"),
    ("let b[4]: i32\nonscreen b[i]", "index 10 is out of range, the size is 4"),
    ("let n: i32 = 4\nlet b[n]: i32\nb[n] = 1", "index 4 is out of range, the size is 4"),
    ('let s: str = "abc"\nonscreen s[z - 1]', "index -1 is out of range"),
    ('let s: str[3] = "abc"\ns[i] = \'x\'', "index 10 is out of range, the size is 4"),
    ("let b[z - 3]: i32", "an array cannot have size -3"),
    ("onscreen pop(e)", "pop() on an empty list"),
    ("onscreen 5 / z", "division by zero"),
    ("onscreen 5 % z", "division by zero"),
    ("let q: i64 = 7\nonscreen q / (z * 2)", "division by zero"),
    ("let q: u8 = 7\nlet r: u8 = 0\nonscreen q % r", "division by zero"),
])
def test_runtime_mistakes_stop_the_program(stops, line, message):
    source = LIST + line + '\nonscreen "after"\n'
    if "first()" in line:
        source = "fn first: i32(xs: [i32]) {\n" + "    return xs[0]\n}\n" + source
        number = 2
    else:
        number = len((LIST + line).splitlines())
    assert stops(source) == ("before\n", f"stop.stkt:{number}: runtime error: {message}\n")


def test_runtime_mistake_in_a_module(stops):
    lib = "\nexport fn at: i32(xs: [i32], n: i32) {\n    return xs[n]\n}\n"
    for head, call in (('incl "lib"\n', "at(a, 7)"), ('incl "lib" as l\n', "l.at(a, 7)")):
        assert stops(f"{head}let a: [i32] = [1]\nonscreen {call}\n", lib=lib)[1].startswith("lib.stkt:3: runtime error: index 7")
        own = f"fn mine: i32(xs: [i32]) {{\n    return xs[7]\n}}\n{head}let a: [i32] = [1]\nonscreen {call.replace('7', '0')}\n"
        assert stops(own + "onscreen mine(a)\n", lib=lib)[1].startswith("stop.stkt:2: runtime error: index 7")
        assert stops(own + "onscreen a[7]\n", lib=lib)[1].startswith("stop.stkt:7: runtime error: index 7")


def test_division_still_works(stkt):
    assert stkt(
        "let a: i32 = 17\nlet b: i32 = 5\nlet w: i64 = 9000000000\nlet f: f64 = 1.0\nlet g: f32 = 4.0\n"
        "onscreen a / b\nonscreen a % b\nonscreen a * 2 / b % 4\nonscreen a / b * b\nonscreen w / b\n"
        "onscreen f / 8\nonscreen g / 8.0\nonscreen f / 0.0 > 1000.0\nonscreen -a / b\nonscreen a / 2\n"
        "let N[10 / 2]: i32 = [1, 2, 3, 4, 5]\nonscreen N[4]\n"
    ) == "3\n2\n2\n15\n1800000000\n0.125000\n0.500000\ntrue\n-3\n8\n5\n"


def test_variables_start_empty(stkt):
    assert stkt(
        "type P { x: i32, s: str, ok: bool }\n"
        "fn dirt: i32(n: i32) {\n    let d[16]: i32\n    d[n] = 7\n    return d[n]\n}\n"
        "fn f: i32(n: i32) {\n    let x: i32\n    let y[16]: i32\n    return x + y[n]\n}\n"
        "onscreen dirt(3)\nonscreen f(3)\n"
        "let s: str\nonscreen len(s)\nonscreen s == \"\"\nonscreen s + \"a\"\n"
        "let p: P\nonscreen p.x\nonscreen p.ok\nonscreen len(p.s)\nonscreen p.s == \"\"\nonscreen p.s + \"b\"\n"
        "let w: f64\nonscreen w\nlet xs: [i32]\nonscreen len(xs)\n"
        "let b: str[8]\nonscreen len(b)\nb[0] = 'q'\nonscreen b\n"
    ) == "7\n0\n0\ntrue\na\n0\nfalse\n0\ntrue\nb\n0.000000\n0\n0\nq\n"


def test_struct_list_demo(seed):
    out = subprocess.run([str(seed("examples/struct_list_demo.stkt"))], capture_output=True, text=True, timeout=10)
    assert (out.returncode, out.stdout) == (0, (
        "Ann: 2 tasks, 5 hours left\nBob: 1 tasks, 9 hours left\n1\nBob\nBob left, 1 remains\n"
    ))


P = "type P { x: i32, s: str }\n"


def test_struct_list_elements(stkt):
    assert stkt(
        P + 'let ps: [P] = [P(1, "a"), P(2, "b")]\n'
        "ps[0].x = 10\nps[1] = P(20, \"c\")\nps[0].s = ps[0].s + ps[1].s\n"
        'onscreen "{len(ps)}"\nonscreen ps[0].x + ps[1].x\nonscreen ps[0].s\nonscreen ps[0].s[1]\n'
        "onscreen pop(ps).x\nonscreen len(ps)\n"
        "for p in ps {\n    p.x = 0\n}\n"
        "onscreen ps[0].x\n"
        "let same: [P] = ps\nappend(same, P(7, \"z\"))\nonscreen len(ps)\n"
    ) == "2\n30\nac\nc\n20\n1\n10\n2\n"


def test_list_that_grows_while_an_element_is_set(stkt):
    """The element must be found after the value is ready: growing moves the list."""
    assert stkt(
        P + "fn grow: P(ps: [P], n: i32) {\n    loop 5000 { append(ps, P(n, \"g\")) }\n    return P(n, \"r\")\n}\n"
        "fn more: i32(xs: [i32]) {\n    loop 5000 { append(xs, 1) }\n    return 5\n}\n"
        'let ps: [P] = [P(1, "a")]\nps[0] = grow(ps, 3)\nonscreen ps[0].s\nps[0].x = grow(ps, 4).x\nonscreen ps[0].x\n'
        "let xs: [i32] = [0]\nxs[0] = more(xs)\nonscreen xs[0]\nappend(xs, more(xs))\nonscreen len(xs)\nonscreen xs[len(xs) - 1]\n"
    ) == "r\n4\n5\n10002\n5\n"


def test_tree_of_structs(stkt):
    assert stkt(
        "type Node { v: i32, kids: [Node] }\n"
        "fn leaf: Node(v: i32) {\n    let n: Node\n    n.v = v\n    return n\n}\n"
        "fn total: i32(n: Node) {\n    let t: i32 = n.v\n    for k in n.kids { t = t + total(k) }\n    return t\n}\n"
        "let root: Node = leaf(1)\nappend(root.kids, leaf(2))\nappend(root.kids, leaf(3))\n"
        "append(root.kids[0].kids, leaf(40))\nonscreen total(root)\nonscreen root.kids[0].kids[0].v\n"
    ) == "46\n40\n"


def test_lists_of_types_that_come_later(stkt):
    assert stkt(
        "fn first: i32(b: B) { return b.many[0].v }\n"
        "type B { many: [A], mode: M, modes: [M] }\ntype A { v: i32 }\nenum M { X, Y }\n"
        "let b: B\nappend(b.many, A(6))\nappend(b.modes, M.Y)\nonscreen first(b)\nonscreen b.mode == M.X\nonscreen b.modes[0] == M.Y\n"
        "let ms: [M] = [M.Y, M.X]\nfor m in ms { onscreen m }\n"
    ) == "6\ntrue\ntrue\n1\n0\n"


def test_struct_list_from_a_module(stkt, seed):
    (seed.work / "shop.stkt").write_text(
        "export type Item { name: str, tags: [str], stock: hmap[str: i32] }\n"
        "export fn stock_of: [Item](n: i32) {\n    let out: [Item] = []\n"
        "    for let i: i32 = 0; i < n; i = i + 1 {\n        let it: Item\n        it.name = \"i{i}\"\n"
        "        append(it.tags, \"t{i}\")\n        it.stock.set(\"k\", i * 10)\n        append(out, it)\n    }\n    return out\n}\n"
    )
    for head, call in (('incl "shop"\n', "stock_of"), ('incl "shop" as s\n', "s.stock_of")):
        assert stkt(
            f"{head}let items: [Item] = {call}(3)\nonscreen items[2].name\nonscreen items[1].tags[0]\n"
            f"onscreen items[2].stock.get(\"k\")\nonscreen {call}(2)[1].name\n"
            "let guess = items\nonscreen guess[0].tags[0]\nfor k in items[1].stock { onscreen k }\n"
        ) == "i2\nt1\n20\ni1\nt0\nk\n"


def test_list_call_is_made_once(stkt):
    assert stkt(
        "fn get: [i32](log: [i32]) {\n    append(log, 1)\n    return log\n}\n"
        "let log: [i32] = []\nonscreen get(log)[0]\nonscreen len(log)\n"
    ) == "1\n1\n"


def test_arrays_of_structs(stkt):
    assert stkt(
        P + "type Q { ps: [P], p: P }\nlet a[3]: Q\nappend(a[1].ps, P(5, \"v\"))\nonscreen a[1].ps[0].x\n"
        "onscreen len(a[2].ps)\nonscreen a[0].p.s + \"!\"\n"
    ) == "5\n0\n!\n"


def test_types_inside_functions(stkt):
    assert stkt(
        "fn f: i32(n: i32) {\n    type T { a: i32 }\n    let ts: [T] = [T(n)]\n    return ts[0].a\n}\n"
        "fn g: str(n: i32) {\n    type T { b: str }\n    let t: T\n    let ts: [T] = [t]\n    ts[0].b = \"g{n}\"\n    return ts[0].b\n}\n"
        "onscreen f(3)\nonscreen g(4)\n"
    ) == "3\ng4\n"


def test_name_reused_in_an_inner_block(stkt):
    assert stkt(
        "let v: [i32] = [1, 2]\nif true {\n    let v: str = \"xy\"\n    onscreen v[0]\n}\nonscreen v[1]\n"
        "let m: hmap[str: i32] = {}\nm.set(\"a\", 1)\nif true {\n    let m: hmap[str: str] = {}\n    m.set(\"a\", \"b\")\n    onscreen m.get(\"a\")\n}\n"
        "onscreen m.get(\"a\")\n"
    ) == "x\n2\nb\n1\n"


def test_index_outside_a_struct_list(stops):
    assert stops(P + "let ps: [P] = []\nonscreen ps[2].x\n")[1] == "stop.stkt:3: runtime error: index 2 is out of range, the size is 0\n"
