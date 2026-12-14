"""Run the signing-stage regression or build a replay driver for a specified policy tree."""
import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def build(source, output, temporary):
    engine = (source / "retention.c").read_text()
    types = engine[engine.index("#define HS15_MAX_PLAYERS"):engine.index("} Hs15Snapshot;") + len("} Hs15Snapshot;")]
    portal = (source / "portal.inc").read_text()
    project = next(line for line in portal.splitlines() if line.startswith("static int portal_projected_ovr(") and "return" in line)
    rooms = (source / "hs15.inc").read_text()
    begin = rooms.index("static int hs15_portal_rooms(const Hs15Snapshot *s,PortalQuality rooms[22],int prestige,int step) {")
    body = rooms[begin:rooms.index("\n}", begin) + 2]
    (temporary / "projection.inc").write_text("\n".join((types, project, body)))
    subprocess.run([os.environ.get("CC","cc"), "-std=c17", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-function", "-I"+str(source), "-I"+str(temporary),
                    str(Path(__file__).with_name("portal_roster_stage_fixture.c")), "-o", str(output)], check=True)


if __name__ == "__main__":
    tests = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=tests.parent/"source/r3")
    parser.add_argument("--build-replay", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory() as wd:
        temporary = Path(wd)
        executable = args.build_replay or temporary/"replay"
        build(args.source, executable, temporary)
        if not args.build_replay:
            with (tests/"fixtures/portal-roster-nd89.txt").open() as fixture:
                subprocess.run([str(executable), "--test"], stdin=fixture, check=True)
