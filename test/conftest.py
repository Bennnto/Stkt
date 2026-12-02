import shutil
import tempfile
import pytest
import subprocess
from pathlib import Path

from parse import parser
from lexicals import lexer
from semantics import SemanticAnalyze
from codegen import CodeGenerator
from stkt import find_c_compiler

ROOT = Path(__file__).resolve().parent.parent

@pytest.fixture
def run_stkt():
    """Fixture that compile and executes stkt source code string and return stdout."""
    def _runner(source_code:str, user_input:str="")->str:
        ast = parser.parse(source_code, lexer=lexer)
        sem = SemanticAnalyze()
        sem.analyse(ast)

        gen = CodeGenerator()
        c_code = gen.generate(ast)

        compiler = find_c_compiler()
        with tempfile.NamedTemporaryFile(suffix=".c", mode="w", delete=False) as tmp_c:
            tmp_c.write(c_code)
            c_path = Path(tmp_c.name)

        bin_path = c_path.with_suffix(".out")

        try:
            subprocess.run([compiler, "-O2", str(c_path), "-o", str(bin_path)], check=True)
            res = subprocess.run([str(bin_path)], input=user_input, capture_output=True, text=True, check=True)
            return res.stdout
        finally:
            if c_path.exists() : c_path.unlink()
            if bin_path.exists() : bin_path.unlink()

    return _runner


@pytest.fixture(scope="session")
def seed(tmp_path_factory):
    """Build the seed in a copy of the tree: the compiler writes into compiler/."""
    work = tmp_path_factory.mktemp("seed")
    for name in ("compiler", "src", "examples"):
        shutil.copytree(ROOT / name, work / name)
    subprocess.run(
        [find_c_compiler(), "-O2", "-w", str(ROOT / "bootstrap/stkt.c"), "-o", str(work / "stkt")],
        check=True,
    )

    def _build(source):
        out = work / "out"
        out.unlink(missing_ok=True)
        subprocess.run(["./stkt", "build", source, "-o", "out"], cwd=work, capture_output=True, timeout=120)
        assert out.exists(), f"{source} did not compile"
        return out

    _build.work = work
    return _build
