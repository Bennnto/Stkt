"""Tests for the self-hosted compiler built from the C seed (bootstrap/stkt.c)."""
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

EXAMPLES = {
    "fib": "=== Fibonacci Numbers ===\n0\n1\n1\n2\n3\n5\n8\n13\n21\n=== Factorial of 5 ===\n120\n",
    "lambda_demo": "Square of 8:\n64\nSum of 100 + 42:\n142\n",
    "match_demo": (
        "Evaluating HTTP status code:\nHTTP 404: Not Found\n"
        "Caught by default wildcard case!\n"
    ),
    "interpolation_demo": (
        "Welcome, Alice!\nYou are 25 years old.\nAccount rating: 4.950000 stars.\n"
        "Summary: User=Alice, Age=25, Verified=true\n"
    ),
}


def _run(binary):
    return subprocess.run([str(binary)], capture_output=True, text=True, check=True, timeout=30).stdout


def test_seed_matches_compiler_sources(seed):
    """The seed is generated. If this fails, change compiler/*.stkt and run `make bootstrap`."""
    seed("compiler/main.stkt")
    generated = (seed.work / "compiler/generated_output.c").read_text()
    # Not a bare ==: pytest would spend minutes diffing two 3000-line strings
    is_current = generated == (ROOT / "bootstrap/stkt.c").read_text()
    assert is_current, "bootstrap/stkt.c is out of date with compiler/*.stkt; run `make bootstrap`"


@pytest.mark.parametrize("name", EXAMPLES)
def test_seed_runs_example(seed, name):
    assert _run(seed(f"examples/{name}.stkt")) == EXAMPLES[name]


def test_seed_interpolation_types_and_for_let(seed):
    (seed.work / "probe.stkt").write_text(
        'let big: i64 = 5000000000\n'
        'let ok: bool = true\n'
        'let r: f64 = 2.5\n'
        'let n: i32 = 7\n'
        'onscreen "{big} {ok} {r * 2} {(n + 1) * 2} 100% { }"\n'
        'for let i: i32 = 0; i < 2; i = i + 1 {\n'
        '    onscreen "i={i}"\n'
        '}\n'
        'let u: i32\n'
        'u = 4\n'
        'onscreen u\n'
    )
    assert _run(seed("probe.stkt")) == "5000000000 true 5.000000 16 100% { }\ni=0\ni=1\n4\n"


SAMPLES = sorted(
    str(p.relative_to(ROOT)) for d in ("examples", "compiler/test") for p in (ROOT / d).glob("*.stkt")
)


@pytest.mark.parametrize("source", SAMPLES)
def test_seed_builds_every_sample(seed, source):
    seed(source)


def test_seed_shell_example(seed):
    binary = seed("examples/shell.stkt")
    commands = "info\nnonsense\ntouch\nnote.txt\nhi there\ncat\nnote.txt\nexit\n"
    out = subprocess.run(
        [str(binary)], input=commands, cwd=seed.work, capture_output=True, text=True, check=True, timeout=30
    ).stdout
    assert "Stkt Language v1.0.0" in out
    assert "command not found: nonsense" in out
    assert "\nhi there\n" in out
    assert out.endswith("Goodbye!\n")


def test_seed_input_forms(seed):
    (seed.work / "probe.stkt").write_text(
        'let a: str = scan("name? ", str)\n'
        'let b: i32 = scan(i32)\n'
        'let c: i32 = onkey: i32\n'
        'onscreen "{a} {b + c}"\n'
    )
    out = subprocess.run(
        [str(seed("probe.stkt"))], input="bob\n3\n4\n", capture_output=True, text=True, check=True, timeout=30
    ).stdout
    assert out == "name? bob 7\n"
