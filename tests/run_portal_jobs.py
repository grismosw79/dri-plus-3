"""Replay the packaged policy on read-only B/C room fixtures and exercise callback arbitration."""
import gzip
from collections import Counter
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

root=Path(__file__).resolve().parents[1]
tests=root/'tests'
source=root/'source/r3'
cc=os.environ.get('CC','cc')
def function(s,name):
    start=s.index('static int '+name+'(')
    while s.find(';',start)<s.find('{',start):
        start=s.index('static int '+name+'(',s.index(';',start)+1)
    end=s.index('\n}',s.index('{',start))+2
    return s[start:end]

with TemporaryDirectory() as wd:
    temp=Path(wd)
    flags=[cc,'-std=c17','-O2','-Wall','-Wextra','-Werror','-Wno-unused-function','-I'+str(tests)]
    exe=temp/'policy'
    subprocess.run([*flags,str(tests/'test_portal_jobs.c'),'-o',str(exe)],check=True)
    for v in 'BC':
        path=tests/'fixtures'/f'portal-jobs-{v}.txt.gz'
        result=subprocess.run([str(exe),v],input=gzip.decompress(path.read_bytes()),capture_output=True,check=True)
        lines=result.stdout.decode().splitlines()
        jobs=[l for l in lines if l.startswith('JOB ')]
        for line in jobs: print(v,line)
        print(v,next(l for l in lines if l.startswith('LEAGUE ')))
        opportunities=Counter()
        for line in lines:
            if line.startswith('PLAYER '):
                _,pid,stars,normal,wider=line.split()
                opportunities[int(stars),int(normal)>0,int(normal)+int(wider)>0]+=1
        print(v,'unsigned at TP1 by stars, regular positional opportunity, any positional opportunity:',sorted(opportunities.items()))
    mock=(tests/'portal_job_callbacks_fixture.c').read_text()
    code=(source/'portal_commitment.inc').read_text()
    mock=mock.replace('/* INSERT_PLAN_TYPES */',code[code.index('typedef struct'):code.index('static PortalCommitPlan commitment_plans')])
    mock=mock.replace('/* INSERT_COMMIT */','\n'.join(function(code,name) for name in
        ('portal_commit_plan_matches','portal_commit_index','portal_commitment_block_checked','portal_commitment_block')))
    mock=mock.replace('/* INSERT_ISSUE */',function((source/'portal.inc').read_text(),'portal_weekly_projection_issue'))
    mock=mock.replace('/* INSERT_CPU */',function((source/'portal.inc').read_text(),'cpu_recruit_decision'))
    tmp=temp/'callbacks.c';tmp.write_text(mock)
    subprocess.run([*flags,'-Wno-unused-but-set-variable',str(tmp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)

    mock=(tests/'portal_job_signing_fixture.c').read_text()
    nsd=(source/'portal_nsd.inc').read_text()
    begin=nsd.index('static Rec portal_nsd_winner('); selector=nsd[begin:nsd.index('\n}',begin)+2]
    pref=(source/'portal_player_choices.inc').read_text()
    begin=pref.index('static unsigned portal_role_offer_merit(');merit=pref[begin:pref.index('\n}',begin)+2]
    tmp.write_text(mock.replace('/* INSERT_NSD */',merit+'\n'+selector).replace('/* INSERT_TRANSIENT */',function((source/'portal_scheme.inc').read_text(),'portal_scheme_transient')))
    subprocess.run([*flags,'-Wno-unused-variable',str(tmp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)


    engine=(source/'retention.c').read_text()
    start=engine.index('#define HS15_MAX_PLAYERS')
    end=engine.index('} Hs15Snapshot;',start)+len('} Hs15Snapshot;')
    (temp/'projection_snapshot_types.inc').write_text(engine[start:end])
    (temp/'projection_snapshot_body.inc').write_text(function((source/'hs15.inc').read_text(),'hs15_collect_checked'))
    subprocess.run([*flags,'-I'+str(temp),str(tests/'portal_scheme_fixture.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)

    retry=function((source/'test29r2_portal_retry.inc').read_text(),'test29r2_portal_retry')
    native='((void(*)(U,U,U))(game_base+0x081baf00))(r->r13,r->rbp-0x78,r->rbp-0x18);'
    assert retry.count(native)==1
    (temp/'projection_retry_body.inc').write_text(retry.replace(native,'native_pass();'))
    subprocess.run([*flags,'-I'+str(temp),str(tests/'portal_projection_retry_fixture.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
