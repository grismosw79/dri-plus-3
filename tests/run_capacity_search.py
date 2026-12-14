"""Check the P5 Test 2A rollover planner against frozen 3.0.22.10 results."""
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

def check(work, name, options=(), args=(), expected=None):
    exe = work / name
    subprocess.run([*flags, *options, str(tests / (name + ".c")), "-o", str(exe)], check=True)
    run = subprocess.run([str(exe), *args], check=True, stdout=subprocess.PIPE)
    if expected and sha256(run.stdout.replace(b"\r\n", b"\n")).hexdigest() != expected:
        raise SystemExit(f"{name} differed from the frozen 3.0.22.10 result")
    if expected is None:
        print(run.stdout.decode().strip())
    print(f"PASS {name}")

with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    check(work, "test_capacity_backtracking",
          expected="7be7757174813e5ca5ca7a2b378d3cc5c619322183945fae3091b6652dc96b40")
    check(work, "test_starter_equivalence")
    inputs = []
    for name in ["year5-config", "year6-roster", "year7-quotes"]:
        data = gzip.decompress((tests / "fixtures" / (name + ".csv.gz")).read_bytes())
        path = work / name
        path.write_bytes(data)
        inputs.append(str(path))
    check(work, "test_saved_roles", options=["-DRM_SAVED_QUOTE_ROWS=3789"], args=inputs,
          expected="9742b4eaf03fdcc56e6193d823a797fb0e429191c60a4136017cc230bcd0988c")
