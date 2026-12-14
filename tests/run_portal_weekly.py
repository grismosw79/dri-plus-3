"""Replay Louisiana's cross-position weekly priority check against a selected source build."""
import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def body(source, name):
    import re
    match = re.search(r"^static (?:int|void) " + name + r"\([^;{}]*\)\s*\{", source, re.M)
    if not match:
        raise ValueError(name)
    return source[match.start():source.index("\n}", match.end()) + 2]


def main():
    tests = Path(__file__).resolve().parent
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=tests.parent / "source/r3")
    cli.add_argument("--expect-legacy", action="store_true")
    args = cli.parse_args()
    source = args.source
    with TemporaryDirectory() as directory:
        work = Path(directory)
        def extract(filename, output, *names):
            text = (source / filename).read_text()
            (work / output).write_text("\n".join(body(text, n) for n in names))
        portal = (source / "portal.inc").read_text()
        head = portal[portal.index("typedef struct {int role,rank,actual,stars,late"):].split("\n")[0]
        if not args.expect_legacy:
            head += "\n" + next(l for l in portal.splitlines() if l.endswith("} PortalRoleProjection;"))
        (work / "offer_types.inc").write_text(head)
        engine = (source / "retention.c").read_text()
        types = engine[engine.index("#define HS15_MAX_PLAYERS"):engine.index("} Hs15Snapshot;") + len("} Hs15Snapshot;")]
        (work / "snapshot_types.inc").write_text(types)
        extract("hs15.inc", "rooms.inc", "hs15_collect_checked", "hs15_portal_rooms")
        funcs = ["portal_room_unavailable"]
        if not args.expect_legacy:
            funcs += ["portal_weekly_projection_issue", "portal_projected_job_decision"]
        extract("portal.inc", "job.inc", *funcs, "portal_job_decision", "portal_decision_checked", "portal_decision")
        extract("portal_commitment.inc", "viable.inc", "portal_commit_viable")
        extract("test29r1_capacity.inc", "priority.inc", "test29r1_capacity_block_checked",
                "test29r2_portal_priority_checked", *(["test29r2_portal_priority_clear"] if args.expect_legacy else []))
        extract("portal29_execution.inc", "execution.inc", "portal29_execution_observe")
        if not args.expect_legacy:
            recovery = (source / "portal_recovery.inc").read_text()
            (work / "recovery_types.inc").write_text(recovery[recovery.index("#define PORTAL_RECOVERY_TOP"):recovery.index("/* Native setters")])
            (work / "recovery_plan.inc").write_text(body(recovery, "portal_recovery_release") + "\n" + body(recovery, "portal_recovery_plan"))
        exe = work / "weekly"
        subprocess.run([os.environ.get("CC","cc"), "-std=c17","-O2","-Wall","-Wextra","-Werror",
                        "-Wno-unused-function","-I"+str(source.resolve()), "-I"+str(work),
                        "-DLEGACY="+str(int(args.expect_legacy)), str(tests/"portal_weekly_fixture.c"), "-o", str(exe)],check=True)
        subprocess.run([str(exe)],check=True)


if __name__ == "__main__":
    main()
