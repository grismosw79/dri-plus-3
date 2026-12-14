"""Build the native FBMM distribution without compiling any manager launcher."""
from pathlib import Path
import argparse,hashlib,subprocess
p=argparse.ArgumentParser()
p.add_argument('--zig',required=True)
args=p.parse_args()
root=Path(__file__).resolve().parents[1]
out=root/'Output';out.mkdir(exist_ok=True)
zig=Path(args.zig).resolve()
assert subprocess.check_output([str(zig),'version'],text=True).strip()=='0.13.0'
sources=['combined.c','fbmm_host.c','r3_unit.c','positions_unit.c','capacity_unit.c','roster_unit.c','reserve_unit.c']
sources+=['r3/'+n for n in ('eps_core.c','eps_collect.c','eps_snapshot.c','pt28_core.c','pp28_core.c','staff28_core.c','hooks.S')]
options=['cc','-target','x86_64-windows-gnu','-O2','-s','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-const-variable','-fms-extensions','-mno-avx','-DDRI_FBMM=1','-Wl,--dynamicbase','-Wl,--nxcompat','-shared']
dll=out/'DRIPlus3-FBMM.dll'
subprocess.run([str(zig),*options,*sources,'fbmm_version.rc','-lbcrypt','-luser32','-o',str(dll)],cwd=root/'source',check=True)
print(dll.name,dll.stat().st_size,hashlib.sha256(dll.read_bytes()).hexdigest())
