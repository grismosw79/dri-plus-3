"""Exercise the shipped C callback with offline game records. Windows SEH is
compiled separately in the release build. The host exercises ordinary control
flow and the native finance API's explicit failure return."""
import re,subprocess,tempfile
from pathlib import Path
base=Path(__file__).resolve().parents[1]; src=base/'source/r3'
def portable_seh(s):
    tokens=list(re.finditer(r'/\*[\s\S]*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\b(?:__try|__leave|__finally|__except)\b|[{}]',s))
    output=[];starts=[];tries=[];labels=[];end=0
    for t in tokens:
        if t.start()<end:continue
        k=t.group();output.append(s[end:t.start()]);end=t.end()
        if k=='__try':
            label='try_end_'+str(len(labels));labels.append(label);tries.append((len(starts)+1,label));output.append('')
        elif k=='{':starts.append(1);output.append(k)
        elif k=='}':
            if tries and tries[-1][0]==len(starts):
                _,label=tries.pop();output.append(label+': ; ')
            starts.pop();output.append(k)
        elif k=='__leave':output.append('goto '+tries[-1][1])
        elif k=='__finally':output.append('')
        elif k=='__except':
            output.append('if(0)');n=t.end();depth=0
            for i in range(n,len(s)):
                if s[i]=='(':depth+=1
                elif s[i]==')':
                    depth-=1
                    if depth==0:end=i+1;break
        else:output.append(k)
    output.append(s[end:]);return ''.join(output)
with tempfile.TemporaryDirectory() as t:
    td=Path(t);s=(src/'test36_eos.inc').read_text().split('static unsigned char t36_attempted')[0]
    s=s.replace('#include "starter_nil_runtime.inc"',(src/'starter_nil_runtime.inc').read_text())
    needle='((U(*)(U,Rec *))(game_base+0x082bd310))(module,team)'
    assert s.count(needle)==1;s=s.replace(needle,'fake_original(module,team)')
    (td/'eos_adapter.inc').write_text(portable_seh(s))
    exe=td/'check';subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-label','-O1','-I'+str(td),'-I'+str(src),str(base/'tests/test_starter_nil_adapter.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
