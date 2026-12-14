#include "starter_nil.h"
static int t36_config(Rec,int *,int *,int *,int);
static int t36_pay_quote(U,Rec *,Rec *);
extern int Rm18PayRosterNIL(U,Rec,Rec,int,unsigned char);

typedef struct {
    U finance,franchise,team_table;
    Rec team,refs[NIL_PEOPLE_MAX];
    unsigned year,tid;
    int count,roster,replayed,raw[NIL_POSITIONS],entry[6],baseline[6];
    NilPlayer p[NIL_PEOPLE_MAX];
} NilSchool;
typedef struct {
    U franchise,team_table;
    unsigned year;
    uint64_t profile;
    int count,ceiling,ledger[6],target[NIL_ROSTER_MAX],prior[NIL_ROSTER_MAX];
} NilLast;
static NilLast nil_last[138];
static SRWLOCK nil_gate[138];
static volatile LONG nil_owner[138],nil_collision[138];

static void nil_money(Rec team,int m[6]){
    static const int fields[]={170,217,225,227,238,286};
    for(int i=0;i<6;i++)m[i]=(int)scalar(team,fields[i],0x100);
}
static void nil_free_school(NilSchool *s){
    for(int i=0;i<s->count;i++)release(s->refs[i]);
    HeapFree(GetProcessHeap(),0,s);
}
static int nil_collect_entries(NilSchool *s,int incoming){
    Rec a=array_field(s->team,incoming?33:239);
    if(!a)return incoming;
    int ok=1;
    __try {
        U n=array_count(a);
        if(n>NIL_ROSTER_MAX||(!incoming&&!n)){ok=0;__leave;}
        for(U j=0;j<n;j++){
            Rec p=array_at(a,j);
            if(!p){ok=0;break;}
            int i=s->count++;
            s->refs[i]=p;
            NilPlayer *v=s->p+i;
            v->id=(int)row(p);v->pos=(int)scalar(p,3,0x108);
            v->ovr=(int)scalar(p,191,0x100);v->slot=i;v->incoming=incoming;v->chart=999;
            if(v->id<0||v->id>=T36_MAX_PLAYERS||v->pos<0||v->pos>=22||v->ovr<0||v->ovr>99){ok=0;break;}
            for(int k=0;k<i;k++)if(s->p[k].id==v->id){ok=0;break;}
            if(!ok)break;
            if(!incoming){
                if(scalar(p,261,0x100)!=s->tid){ok=0;break;}
                v->year=t36_year(p);v->prior=(int)scalar(p,139,0x100);
            }
        }
    } __finally {release(a);}
    if(!incoming)s->roster=s->count;
    return ok;
}
static int nil_depth(NilSchool *s){
    int ideal[22],useful[22];
    if(!t36_config(s->team,ideal,s->raw,useful,0))return 0;
    Rec chart=reference(s->team,63),a=0,x=0;
    if(!chart)return 0;
    int ok=0;
    __try {
        for(int pos=0;pos<35;pos++){
            a=array_field(chart,pos);
            U count=a?array_count(a):0;
            if(count>192)__leave;
            int starting=pos<22?s->raw[pos]:1;
            for(U j=0;j<count;j++){
                x=array_at(a,j);
                if(x){
                    int id=(int)row(x);
                    for(int i=0;i<s->count;i++)if(s->p[i].id==id&&portal_same_record(x,s->refs[i])){
                        NilPlayer *v=s->p+i;
                        if((int)j<starting)v->covered=1;
                        if(pos<22&&nil_room(v->pos)==nil_room(pos)&&v->chart>(int)j+1)v->chart=(int)j+1;
                        break;
                    }
                }
                release(x);x=0;
            }
            release(a);a=0;
        }
        ok=1;
    } __finally {release(x);release(a);release(chart);}
    return ok;
}
static int nil_begin(NilSchool *s,U finance,Rec team,unsigned tid){
    s->finance=finance;s->team=team;s->team_table=q((U)team+0x10);s->tid=tid;
    /* TeamRevenueEval.Franchise and SeasonInfo use the game's existing record API. */
    Rec f=0,season=0,fs=0;
    int clock=0;
    __try {
        f=context_ref(finance,1);season=context_ref(finance,9);fs=f?reference(f,44):0;
        if(f&&season&&fs&&portal_same_record(season,fs)){
            s->franchise=q((U)f+0x10);s->year=scalar(season,2,0x100);
            clock=s->year>1900&&s->year<10000;
        }
    } __finally {release(fs);release(season);release(f);}
    if(!clock)return 1;
    nil_money(team,s->entry);
    if(!nil_collect_entries(s,0)||!nil_collect_entries(s,1))return 2;
    int total=0;
    for(int i=0;i<s->roster;i++)total+=s->p[i].prior;
    if(total!=s->entry[0])return 3;
    return nil_depth(s)?0:4;
}
static uint64_t nil_hash_field(uint64_t h,int x){
    return (h^(uint32_t)x)*UINT64_C(1099511628211);
}
static uint64_t nil_profile(NilSchool *s){
    uint64_t h=UINT64_C(14695981039346656037);
    for(int i=0;i<22;i++)h=nil_hash_field(h,s->raw[i]);
    for(int i=0;i<s->count;i++){
        NilPlayer *p=s->p+i;
        const int fields[]={p->id,p->pos,p->year,p->ovr,p->incoming,p->chart,p->covered,p->quote};
        for(unsigned j=0;j<sizeof(fields)/sizeof(fields[0]);j++)h=nil_hash_field(h,fields[j]);
    }
    return h;
}
static int nil_collect_prices(NilSchool *s){
    Rec a=array_field(s->team,239),p=0;
    int ok=0;
    __try {
        if(!a||array_count(a)!=(U)s->roster)__leave;
        for(int i=0;i<s->roster;i++){
            p=array_at(a,i);
            if(!p||!portal_same_record(s->refs[i],p)||scalar(p,261,0x100)!=s->tid)__leave;
            NilPlayer *v=s->p+i;
            v->native=(int)scalar(p,139,0x100);
            if(v->year<5){
                /* A positive native renewal already equals the full valuation.
                   Only unfunded players need another native price calculation. */
                v->quote=v->native>0?v->native:t36_pay_quote(s->finance,&p,&s->team);
                if(v->quote<0||v->quote>NIL_PAY_MAX){
                    log_line("STN_PRICE_MISMATCH,%u,%u,%d,%d,%d",s->year,s->tid,v->id,v->native,v->quote);
                    __leave;
                }
            }
            release(p);p=0;
        }
        ok=1;
    } __finally {release(p);release(a);}
    return ok;
}
static int nil_live_get(void *ctx,int i){
    NilSchool *s=ctx;
    return (int)scalar(s->refs[i],139,0x100);
}
static int nil_live_pay(void *ctx,int i,int target){
    NilSchool *s=ctx;
    return Rm18PayRosterNIL(s->finance,s->refs[i],s->team,target,0);
}
static int nil_audit(void *ctx,const NilPlayer *players,int n,int restore){
    NilSchool *s=ctx;
    int sum=0,m[6];
    for(int i=0;i<n;i++){
        int want=restore?players[i].native:players[i].target;
        if(nil_live_get(ctx,i)!=want||scalar(s->refs[i],261,0x100)!=s->tid)return 0;
        sum+=want;
    }
    nil_money(s->team,m);
    if(m[0]!=sum||m[3]!=s->baseline[3]+s->baseline[0]-sum)return 0;
    for(int i=0;i<6;i++)if(i!=0&&i!=3&&m[i]!=s->baseline[i])return 0;
    return 1;
}
static int nil_safe_settle(NilSchool *s,int restore){
    NilAccount bank={s,nil_live_get,nil_live_pay,nil_audit};
    __try {return nil_settle(bank,s->p,s->roster,restore);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static int nil_repeat(NilSchool *s,NilLast *last,uint64_t profile){
    if(last->year!=s->year||last->franchise!=s->franchise||last->team_table!=s->team_table||
       last->count!=s->roster||last->profile!=profile||memcmp(last->ledger,s->entry,sizeof(s->entry)))return 0;
    for(int i=0;i<s->roster;i++)if(s->p[i].prior!=last->target[i])return 0;
    return 1;
}
static void nil_finish(NilSchool *s){
    if(nil_collision[s->tid]||!nil_collect_prices(s)){
        log_line("STN_SKIPPED,%u,%u,price_or_roster_changed",s->year,s->tid);return;
    }
    nil_money(s->team,s->baseline);
    int native=s->baseline[0],planned=nil_plan(s->p,s->count,s->roster,s->raw,native);
    if(planned<0||!nil_audit(s,s->p,s->roster,1)){
        log_line("STN_SKIPPED,%u,%u,invalid_baseline",s->year,s->tid);return;
    }
    NilLast *last=&nil_last[s->tid];
    uint64_t profile=nil_profile(s);
    int repeated=nil_repeat(s,last,profile);
    int ceiling=repeated?last->ceiling:native;
    if(repeated){
        planned=0;
        for(int i=0;i<s->roster;i++){s->p[i].prior=last->prior[i];s->p[i].target=last->target[i];planned+=s->p[i].target;}
    }
    if(planned>ceiling||planned>native+s->baseline[3]||nil_collision[s->tid]){
        log_line("STN_SKIPPED,%u,%u,changed_funds_or_scope",s->year,s->tid);return;
    }
    if(!nil_safe_settle(s,0)||nil_collision[s->tid]){
        int restored=nil_safe_settle(s,1);
        log_line("STN_ROLLBACK,%u,%u,native_total=%d,verified=%d",s->year,s->tid,native,restored);
        if(!restored)portal_fault("STN_PAYROLL_ROLLBACK");
        return;
    }
    s->replayed=repeated;
    last->count=s->roster;last->profile=profile;last->ceiling=ceiling;
    last->year=s->year;last->franchise=s->franchise;last->team_table=s->team_table;
    nil_money(s->team,last->ledger);
    int funded=0,kept=0,changes=0;
    for(int i=0;i<s->roster;i++){
        NilPlayer *v=s->p+i;
        last->target[i]=v->target;last->prior[i]=v->prior;
        if(v->starter&&v->native==0&&v->target>0)funded++;
        if(v->starter&&v->native>v->target&&v->prior>0&&v->target==v->prior)kept++;
        changes+=v->target!=v->native;
        if(v->year<5&&(v->ovr>=90||v->target!=v->native||(v->review>0&&v->review<=3)))
            log_line("STN_PLAYER,%u,%u,%d,pos=%d,ovr=%d,year=%d,slot=%d,review=%d,starter=%d,gap=%d,old=%d,native=%d,ask=%d,paid=%d",
                s->year,s->tid,v->id,v->pos,v->ovr,v->year,i+1,v->review,v->starter,v->gap,v->prior,v->native,v->quote,v->target);
    }
    log_line("STN_TEAM,%u,%u,ceiling=%d,native=%d,paid=%d,changes=%d,new_starters=%d,prior_protected=%d,repeat=%d,errors=0",
        s->year,s->tid,ceiling,native,planned,changes,funded,kept,repeated);
}
