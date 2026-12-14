import argparse,gzip,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--sanitize',action='store_true');a=p.parse_args()
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as t:
 exe=Path(t)/'starter_nil'
 flags=['-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer'] if a.sanitize else ['-O2']
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',*flags,str(root/'test_starter_nil.c'),'-o',str(exe)],check=True)
 with gzip.open(root/'fixtures/starter_nil_5seasons.txt.gz','rb') as f: subprocess.run([str(exe)],input=f.read(),check=True)
