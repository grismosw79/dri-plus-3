"""Run the 3.0.22.10 roster differentials against frozen 3.0.22.9 outputs."""
from hashlib import sha256
from pathlib import Path
import gzip
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
tests = root / "tests"
flags = [os.environ.get("CC", "cc"), "-std=c17", "-O2", "-Wall", "-Wextra", "-Werror",
         "-Wno-unused-function", "-Wno-misleading-indentation", "-I", str(root / "source/roster")]
fixtures = ["year5-config", "year5-roster", "year6-quotes"]
checks = [
    ("test_saved_roles", [], fixtures, "6fa4056f42a3c01ba187f26a217a777f4603f3ce2decf8e4452c89b95b07e4f0"),
    ("test_match_retries", ["-DCHECK_CYCLE"], [], "9e1dab06407cac8458ae7863bee6461733f48fb8edbc7590352277982965d3f5"),
    ("test_quote_graph", [], ["year6-quotes"], "a4fcc070be07fc1dfe56d2a664c23ee85816986e92ca2ff6c3cec54428e3c469"),
    ("test_progress", ["-pthread"], [], None),
]
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    for name in fixtures:
        (work / name).write_bytes(gzip.decompress((tests / "fixtures" / (name + ".csv.gz")).read_bytes()))
    for name, options, inputs, expected in checks:
        exe = work / name
        subprocess.run([*flags, *options, str(tests / (name + ".c")), "-o", str(exe)], check=True)
        run = subprocess.run([str(exe), *[str(work / item) for item in inputs]], check=True, stdout=subprocess.PIPE)
        if expected and sha256(run.stdout.replace(b"\r\n", b"\n")).hexdigest() != expected:
            raise SystemExit(f"{name} differed from the frozen 3.0.22.9 result")
        print(f"PASS {name}")
