"""Replay the eight unplaced Test 2E four-stars with actual saved offers and final-week permissions."""
import gzip
import json
import os
import subprocess
from collections import defaultdict
from pathlib import Path
from tempfile import TemporaryDirectory

from run_portal_roster_stage import build
from run_portal_weekly import body

tests=Path(__file__).resolve().parent
src=tests.parent/'source/r3'
fixtures=tests/'fixtures'
evidence=json.loads((fixtures/'portal-coverage-e-evidence.json').read_text())
players={p['rid']:p for p in evidence['players']}
teams={int(k):v for k,v in evidence['schools'].items()}
def output(args,inputs):
    return subprocess.run(args,input=inputs,text=True,capture_output=True,check=True).stdout.splitlines()
def match(exe,edges):
    rows=[str(len(edges))]
    for rid,opts in edges.items():
        p=players[rid];rows.append(f"{rid} {p['stars']-1} {p['ovr']} {len(opts)}")
        rows.extend(f"{team} {kind} {value}" for team,(kind,value) in opts.items())
    return {r:t for r,t in (map(int,x.split()) for x in output([exe,'match'],'\n'.join(rows)+'\n')) if t>=0}
with TemporaryDirectory() as tmp:
    wd=Path(tmp)
    flags=[os.environ.get('CC','cc'),'-std=c17','-O2','-Wall','-Wextra','-Werror','-I'+str(wd)]
    exe=wd/'coverage'
    subprocess.run([*flags,str(tests/'test_portal_coverage.c'),'-o',exe],check=True)
    subprocess.run([exe],check=True)
    (wd/'repair_one.inc').write_text(body((src/'test36r2_pursuit.inc').read_text(),'r2_repair_one'))
    subprocess.run([*flags,str(tests/'portal_coverage_repair_fixture.c'),'-o',wd/'decision'],check=True)
    subprocess.run([wd/'decision'],check=True)
    subprocess.run([*flags,'-Wno-unused-function',str(tests/'portal_coverage_forecast_fixture.c'),'-o',wd/'forecast'],check=True)
    subprocess.run([wd/'forecast'],check=True)
    pursuit=(src/'test36r2_pursuit.inc').read_text()
    (wd/'access.inc').write_text(body(pursuit,'portal_target_paid')+'\n'+body(pursuit,'portal_existing_placement'))
    subprocess.run([*flags,str(tests/'portal_coverage_access_fixture.c'),'-o',wd/'access'],check=True)
    subprocess.run([wd/'access'],check=True)
    replay=wd/'rooms';build(src,replay,wd)
    rooms=gzip.decompress((fixtures/'portal-coverage-e-rooms.txt.gz').read_bytes()).decode()
    paths=defaultdict(list)
    for line in output([replay,'--coverage'],rooms):
        _,rid,tid,kind,requested,rank,proactive=map(int,line.split())
        paths[rid,tid].append((kind,requested,rank,proactive))
    assert len(paths)==134*8
    pairs=[(rid,int(t),bid) for rid,p in players.items() for t,bid in p['offers'].items()]
    assert len(pairs)==15
    actual=output([exe,'bids'],'\n'.join(' '.join(str(b[k]) for k in ('status','earned','paid','ask','previous')) for _,_,b in pairs)+'\n')
    def usable(r,t):
        variants=paths[r,t]
        return max(v[0] for v in variants) if variants and all(v[0] for v in variants) else 0
    paid={r:{} for r in players}
    for (r,t,b),proven in zip(pairs,actual,strict=True):
        kind=usable(r,t)
        if int(proven) and kind:paid[r][t]=(kind,b['earned'])
    settled=match(exe,paid);assert set(settled)=={3917,4028,4168,4402,4464}
    # Establish existence using the stronger evidence first. Native callbacks
    # can choose a different winner or spend the school budget on another job.
    possible={r:{int(t):(usable(r,int(t)),score) for t,score in p['permissions'].items()
                 if score>0 and usable(r,int(t)) and all(v[3] for v in paths[r,int(t)]) and int(t) not in settled.values()}
              for r,p in players.items() if r not in settled}
    funding=match(exe,possible); assert set(funding)=={3175,3829,4210}
    assert len(set(settled.values())|set(funding.values()))==8
    assert not usable(3175,61) and not usable(3829,61)  # NC State signed a different safety
    for r,p in players.items():
        t=settled[r] if r in settled else funding[r]
        evidence_type='existing bid' if r in settled else 'week 6 permission'
        values=p['offers'][str(t)] if r in settled else {}
        terms=f"{values['paid']}/{values['ask']} NIL" if values else f"native score {p['permissions'][str(t)]}"
        print(f"{p['name']} | {teams[t]} | projected {p['position']}{paths[r,t][0][2]} | {evidence_type} | {terms}",flush=True)
    stack_rooms=gzip.decompress((fixtures/'portal-coverage-e-stack.txt.gz').read_bytes()).decode()
    checks=[list(map(int,line.split())) for line in output([replay,'--coverage'],stack_rooms)]
    assert len(checks)==30 and all(not proactive for _,_,_,_,_,_,proactive in checks)
    assert all(not kind for _,_,tid,kind,_,_,_ in checks if tid in (68,43))
    assert all(kind==1 and pitch==6 and rank==1 for _,_,tid,kind,pitch,rank,_ in checks if tid==92)
    print("PASS 90 through 99 OVR probes in Ohio State HB and LSU QB rooms find no opening. Texas Tech's existing TE6 depth job does not attract supplementary recruiting for a projected TE1.")
    print("PASS 8 distinct CPU paths across 134 saved school rooms: 5 existing earned bids, 3 require live funding and acceptance")
