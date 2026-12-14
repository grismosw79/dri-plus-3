"""Run self-contained DRI+ tests on Linux. No game files or saved fixtures needed."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cc', default=os.environ.get('CC', 'gcc'))
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    tests = root / 'tests'
    out = root / 'build' / 'portable-checks'
    out.mkdir(parents=True, exist_ok=True)

    def run(name, command):
        log = out / (name + '.txt')
        result = subprocess.run(command, cwd=root, capture_output=True,
                                env=dict(os.environ, CC=args.cc))
        log.write_bytes(result.stdout + result.stderr)
        if result.returncode:
            print(f'{name} failed. See {log}', file=sys.stderr)
            print(log.read_text(errors='replace')[-1500:], file=sys.stderr)
            result.check_returncode()
        return result.stdout

    cases = {
        'test_game_identity': [],
        'test_release_monitor': [],
        'test_policy_regression': [],
        'test_specialist_room': [],
        'test_user_hire': [],
        'test_match_retries': ['-DCHECK_CYCLE'],
        'test_progress': ['-pthread'],
    }
    for name, flags in cases.items():
        executable = out / name
        run('cc_' + name, [args.cc, '-std=c17', '-O2', '-Wall', '-Wextra',
                           '-Wno-unused-function', '-I', str(root / 'source' / 'roster'),
                           *flags, str(tests / (name + '.c')), '-o', str(executable)])
        output = run(name, [str(executable)])
        if name == 'test_match_retries':
            # Same frozen synthetic workload as the extended roster test.
            expected = '9e1dab06407cac8458ae7863bee6461733f48fb8edbc7590352277982965d3f5'
            if sha256(output.replace(b'\r\n', b'\n')).hexdigest() != expected:
                raise SystemExit('Roster retry sequence differed from the recorded result')
        print(f'PASS {name}', flush=True)

    runners = ('test_fbmm_session', 'run_portal_weekly', 'run_starter_nil_adapter')
    for name in runners:
        run(name, [sys.executable, str(tests / (name + '.py'))])
        print(f'PASS {name}', flush=True)
    print(f'{len(cases) + len(runners)} portable checks passed.')


if __name__ == '__main__':
    main()
