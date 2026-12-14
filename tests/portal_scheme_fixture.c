#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uintptr_t U;
typedef struct R *Rec;
struct R {U table;unsigned row;struct R *refs[12];int ideal,base,extra,team,refs_held;};
typedef struct {const char *source;int member;unsigned checked_rid;} PortalRoomIssue;
static struct R team,cfg,off,def,players[22],franchise,season;
static int mode=1;
static uint64_t portal_callback_generation=1;
typedef int SRWLOCK;
#define SRWLOCK_INIT 0
#define AcquireSRWLockShared(p) ((void)(p))
#define ReleaseSRWLockShared(p) ((void)(p))
#define AcquireSRWLockExclusive(p) ((void)(p))
#define ReleaseSRWLockExclusive(p) ((void)(p))
static U q(U p){return ((Rec)(p-0x10))->table;}
static unsigned row(Rec p){return p->row;}
static unsigned scalar(Rec p,int f,int method){
 (void)method;
 if(p==&season)return f==2?2026:6;
 if(f==384)return 7;
 if(f==383)return p->team;
 if(f==2)return p->ideal;
 if(f==4)return p->base;
 return p->extra;
}
static Rec reference(Rec p,int f){
 Rec out=f==64?p->refs[11]:f==44?&season:p->refs[f];if(out)out->refs_held++;return out;
}
static void release(Rec p){if(p){assert(p->refs_held>0);p->refs_held--;}}
static Rec context_ref(U e,int f){(void)e;assert(f==6);franchise.refs_held++;return &franchise;}
#define portal_ownership_scope(f) (1)
#define log_line(...) do{if(0)printf(__VA_ARGS__);}while(0)
static int portal_room_issue(PortalRoomIssue *i,const char *s,int p){
 if(i && !i->source){i->source=s;i->member=p;}return 0;
}
#include "../source/r3/portal_scheme.inc"
#define POSITIONS 22
#include "projection_snapshot_types.inc"
typedef struct {int unused;} PortalDepartures;
static int faulted,arrival,broken_roster;
static int portal_departures(Rec f,PortalDepartures *d){(void)f;(void)d;return 1;}
static int hs15_team_players(Hs15Snapshot *s,Rec t,int ordinal,int returning,PortalDepartures *d){
 (void)t;(void)ordinal;(void)d;
 if(returning && broken_roster)return 0;
 if(returning)s->players[s->used++]=(Hs15Player){.pos=1,.ovr=81,.returning=1};
 return 1;
}
static int hs15_secured(Hs15Snapshot *s,Rec f,Rec t,U e,int ordinal,int portal){
 (void)f;(void)t;(void)e;(void)ordinal;
 if(portal && arrival)s->players[s->used++]=(Hs15Player){.pos=1,.ovr=92,.incoming=1};
 return 1;
}
static int class31_annual(int ideal[22],unsigned tid,unsigned year,int annual[22]){
 (void)ideal;(void)tid;(void)year;memset(annual,0,22*sizeof(*annual));return 20;
}
static int portal_projection_step(U e){(void)e;return 2;}
static int portal_projected_ovr(int o,int step){return o+step;}
#include "projection_snapshot_body.inc"
static const int ordinal[22]={5,2,1,9,8,4,3,0,6,7,3,6,1,4,5,7,0,2,8,1,6,4};
static struct R *group(int i){return i<10?&off:i<19?&def:&cfg;}
static int run(U context,int nsd,const char *error,int member){
 int ideal[22]={0},starters[22]={0};PortalRoomIssue issue={0};
 int result=portal_scheme_read(&team,context,nsd,ideal,starters,&issue);
 assert(!team.refs_held && !cfg.refs_held && !def.refs_held && !off.refs_held);
 for(int i=0;i<22;i++)assert(!players[i].refs_held);
 if(error){assert(!result && issue.source && !strcmp(error,issue.source) && member==issue.member);return 0;}
 assert(result && !issue.source && ideal[1]==6 && starters[1]==1);return 1;
}
int main(void){
 const int louisville[22]={4,6,0,10,6,3,3,3,3,3,4,4,6,2,4,4,8,4,4,2,2,0};
 team=(struct R){.team=42,.table=1};cfg.table=2;off.table=3;def.table=4;
 team.refs[11]=&cfg;cfg.refs[0]=&def;cfg.refs[5]=&off;
 for(int i=0;i<22;i++){players[i].ideal=louisville[i];players[i].base=1;group(i)->refs[ordinal[i]]=&players[i];}
 /* A partial read cannot seed the school. */
 off.refs[2]=0;run(1,1,"SCHEME_POSITION",1);off.refs[2]=&players[1];run(1,1,0,0);
 off.refs[2]=0;run(1,1,0,0);
 run(2,1,"SCHEME_POSITION",1);run(1,0,"SCHEME_POSITION",1);
 portal_callback_generation++;run(1,1,"SCHEME_POSITION",1);portal_callback_generation--;
 cfg.row++;run(1,1,"SCHEME_POSITION",1);cfg.row--;
 off.row++;run(1,1,"SCHEME_POSITION",1);off.row--;
 def.table++;run(1,1,"SCHEME_POSITION",1);def.table--;
 team.row++;run(1,1,"SCHEME_POSITION",1);team.row--;
 team.team=13;run(1,1,"SCHEME_POSITION",1);team.team=42;
 players[0].ideal++;run(1,1,"SCHEME_POSITION",1);players[0].ideal--;
 players[2].ideal=31;run(1,1,"SCHEME_LIMITS",2);players[2].ideal=0;
 cfg.refs[5]=0;run(1,1,"SCHEME_OFFENSE",-1);cfg.refs[5]=&off;
 cfg.refs[0]=0;run(1,1,"SCHEME_DEFENSE",-1);cfg.refs[0]=&def;
 cfg.refs[1]=0;run(1,1,"SCHEME_POSITION",19);cfg.refs[1]=&players[19];
 run(1,1,0,0);
 Hs15Snapshot snap;PortalRoomIssue issue={0};
 assert(hs15_collect_checked(&snap,&team,1,&issue) && snap.count[1]==1 && snap.ideal[1]==6);
 arrival=1;assert(hs15_collect_checked(&snap,&team,1,&issue) && snap.count[1]==2 && snap.returning[1]==1 && snap.total==2 && snap.ideal[1]==6);
 broken_roster=1;assert(!hs15_collect_checked(&snap,&team,1,&issue) && !strcmp(issue.source,"RETURNING_ROSTER"));
 assert(!franchise.refs_held && !season.refs_held);
 puts("PASS full projection rebuilds returners and new portal commitments after scheme recovery and reports the first failed data source");
 puts("PASS Louisville HB recovery, cold and partial reads, current comparison fields, school/config/asset/evaluator/generation isolation, specialists and balanced references");
}
