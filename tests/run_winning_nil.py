"""Replay the actual settlement code using Test F placements and a native-wallet fixture."""
import gzip
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

tests = Path(__file__).resolve().parent
source = tests.parent / "source" / "r3"


def function(file, name):
    text = (source / file).read_text()
    start = re.search(r"^static [^;\n]*?\b" + name + r"\([^;\n]+?\)\s*\{", text, re.M)
    if not start:
        raise ValueError(name)
    end = text.index("\n}", start.end()) + 2
    return text[start.start():end]


with TemporaryDirectory() as work:
    temp = Path(work)
    helpers = [(f, n) for f, names in (
        ("portal.inc", ["portal_sign_hash"]),
        ("test36_opening.inc", ["t36_target_bounded"]),
        ("portal_cleanup.inc", ["portal_cleanup_key", "portal_cleanup_slot"]),
        ("signed_offer_settlement.inc", ["signed_offer_field", "signed_offer_leader", "signed_offer_owners"])
    ) for n in names]
    (temp / "winning_dependencies.inc").write_text("\n".join(function(f, n) for f, n in helpers))
    exe = temp / "replay"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c17", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-I" + str(temp), "-I" + str(source), str(tests / "test_winning_nil.c"),
                    "-o", str(exe)], check=True)
    with gzip.open(tests / "fixtures" / "portal-winning-nil-F.txt.gz") as fixture:
        subprocess.run([str(exe)], input=fixture.read(), check=True)
