/* M85T1: reorder the invocation-local eligible-player vector immediately
   before the game's unchanged 85-player export. No save/table setters. */
#include "match85_policy.h"
U ResumeMatch85;

typedef struct { U store; uint32_t row; int pid; } Match85Identity;
static int match85_index(const Match85Identity *ids, unsigned n, Rec p) {
    U store=0; uint32_t row=0;
    if (!identity(p,&store,&row)) return -1;
    for (unsigned i=0;i<n;++i) if(ids[i].store==store && ids[i].row==row) return (int)i;
    return -1;
}

static int match85_collect(Rec team, const Rec *refs, unsigned n,
                           Match85Identity *ids, Match85Player *players, int *tid) {
    int ok=0, result=0; Rec chart=0, a=0, p=0;
    if (!scalar(team,383,2,tid) || *tid<0 || *tid>255) return 0;
    __try {
        for(unsigned i=0;i<n;++i) {
            int ovr=0,owner=-1,pid=-1;
            if(!refs[i] || !identity(refs[i],&ids[i].store,&ids[i].row) ||
               !scalar(refs[i],191,2,&ovr) || ovr<0 || ovr>99 ||
               !scalar(refs[i],228,2,&pid) || pid<0 ||
               !scalar(refs[i],261,2,&owner) || owner!=*tid) __leave;
            for(unsigned j=0;j<i;++j)
                if((ids[j].store==ids[i].store && ids[j].row==ids[i].row) || ids[j].pid==pid) __leave;
            ids[i].pid=pid; players[i]=(Match85Player){0,(unsigned)ovr};
        }
        chart=reference(team,63,&ok);
        if(!ok || !chart) __leave;
        for(unsigned pos=0;pos<MATCH85_CHARTS;++pos) {
            a=array_field(chart,pos,&ok);
            if(!ok) __leave;
            U count=array_count(a);
            if(count>30) __leave;
            for(U j=0;j<count;++j) {
                p=array_at(a,j,&ok);
                if(!ok) __leave;
                if(p) {
                    int index=match85_index(ids,n,p);
                    if(index>=0 && (!players[index].depth || j+1<players[index].depth))
                        players[index].depth=(unsigned)j+1;
                }
                release(p); p=0;
            }
            release(a); a=0;
        }
        result=1;
    } __finally { release(p); release(a); release(chart); }
    return result;
}

__declspec(noinline) void Rm18Match85Prepare(U *saved) {
    /* SAVE_STATE: r15..r8,rdi,rsi,rbp,rbx,rdx,rcx,rax,flags. */
    if(!enabled) return;
    U bp=0,begin=0,end=0,capacity=0,team_arg=0; Rec team=0;
    Rec refs[MATCH85_MAX],ordered[MATCH85_MAX],verify[MATCH85_MAX];
    Match85Identity ids[MATCH85_MAX]; Match85Player players[MATCH85_MAX];
    unsigned order[MATCH85_MAX],n=0,omitted=0,promoted=0; int tid=-1;
    int write_started=0,committed=0; const char *reason="context";
    __try {
        if(!local_read((U)saved+10*sizeof(U),&bp,sizeof(bp)) ||
           !local_read(bp-0x48,&begin,8) || !local_read(bp-0x40,&end,8) ||
           !local_read(bp-0x38,&capacity,8) || !begin || end<begin ||
           capacity<end || (end-begin)%8 || (end-begin)/8>MATCH85_MAX) __leave;
        n=(unsigned)((end-begin)/8);
        if(n<=MATCH85_ACTIVE) return;
        if(!local_read(bp+0x280,&team_arg,8) || !local_read(team_arg,&team,8) || !team ||
           !local_read(begin,refs,n*sizeof(Rec))) __leave;
        reason="identity_or_depth_chart";
        if(!match85_collect(team,refs,n,ids,players,&tid)) __leave;
        reason="selection";
        if(!match85_plan(players,n,order,&omitted)) __leave;
        for(unsigned i=0;i<n;++i) {
            ordered[i]=refs[order[i]];
            if(i<MATCH85_ACTIVE && order[i]>=MATCH85_ACTIVE) ++promoted;
        }
        reason="vector_changed";
        if(!local_read(begin,verify,n*sizeof(Rec)) || memcmp(refs,verify,n*sizeof(Rec))) __leave;
        if(memcmp(refs,ordered,n*sizeof(Rec))) {
            SIZE_T wrote=0;
            reason="vector_write"; write_started=1;
            if(!WriteProcessMemory(GetCurrentProcess(),(void*)begin,ordered,n*sizeof(Rec),&wrote) ||
               wrote!=n*sizeof(Rec) || !local_read(begin,verify,n*sizeof(Rec)) ||
               memcmp(ordered,verify,n*sizeof(Rec))) __leave;
        }
        committed=1;
        log_line("MATCH85_SELECTED build=M85T1 team=%d candidates=%u active=85 promoted=%u assigned_omitted=%u save_writes=0",tid,n,promoted,omitted);
        for(unsigned i=MATCH85_ACTIVE;i<n;++i) {
            unsigned k=order[i];
            log_line("MATCH85_RESERVE team=%d pid=%d row=%u original_slot=%u overall=%u chart_depth=%u",tid,ids[k].pid,ids[k].row,k+1,players[k].overall,players[k].depth);
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { reason="exception"; }
    if(!committed) {
        int rolled_back=1;
        if(write_started) {
            SIZE_T wrote=0;
            rolled_back=WriteProcessMemory(GetCurrentProcess(),(void*)begin,refs,n*sizeof(Rec),&wrote) &&
                wrote==n*sizeof(Rec) && local_read(begin,verify,n*sizeof(Rec)) && !memcmp(refs,verify,n*sizeof(Rec));
        }
        log_line("MATCH85_SKIPPED build=M85T1 team=%d candidates=%u reason=%s rollback=%d native_cap=85",tid,n,reason,rolled_back);
        /* The native vector is a private pointer permutation. A partial OS
           write that also cannot roll back must not be consumed by the game. */
        if(!rolled_back) TerminateProcess(GetCurrentProcess(),0x4d383535);
    }
}

/* Enables offline execution of the exact shipped callback and hook. */
__declspec(dllexport) const struct { char tag[24]; U p[9]; } dri_match85_diag = {
    "M85T1-TEMP-VECTOR", {(U)&Rm18Match85Prepare,(U)&HookMatch85,
    (U)&ResumeMatch85,(U)&match85_collect,(U)&match85_plan,(U)&log_line,
    (U)&game_base,(U)&enabled,(U)&capture_fault}
};
