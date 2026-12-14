/* Reproduce the week-six Louisiana CB pitch and funded FS competitor. The game
   record API is a host fixture. Source, scheme reader, room construction,
   priority check, commitment viability and execution observation are production. */
#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "portal_allocation.h"
typedef uintptr_t U;
typedef struct Record *Rec;
typedef struct Record {
 unsigned id,tid,position,ovr,offer,bid;
 int ideal,starts,refs;
 Rec field[12];
} Record;
typedef struct {const char *source;int member;unsigned checked_rid;} PortalRoomIssue;
#define POSITIONS 22
#include "snapshot_types.inc"
#include "offer_types.inc"
enum {PORTAL_PROJECTION_PENDING=23};
#define MAX_BOARD 50
#define DRI_EMULATION_TEST 1
typedef int SRWLOCK;
#define SRWLOCK_INIT 0
#define AcquireSRWLockShared(x) ((void)(x))
#define ReleaseSRWLockShared(x) ((void)(x))
#define AcquireSRWLockExclusive(x) ((void)(x))
#define ReleaseSRWLockExclusive(x) ((void)(x))
static Record school,cfg,off,def,row_scheme[22],franchise,season,budget,board,top,interest,cb,fs,cb_target,fs_target;
static int mode=1,faulted,scheme_reads,fail_from,fail_until,bad,arrived,unknown;
static int rival_checks,stage_for_recovery;
static char failure_line[192],pending_line[192];
static const char *failed_source;
static uint64_t portal_callback_generation=1;
static SRWLOCK commitment_lock;
static unsigned portal29_execution_test[8];
static void log_line(const char *fmt,...){
 char line[512];va_list ap;va_start(ap,fmt);vsnprintf(line,sizeof(line),fmt,ap);va_end(ap);
 if(!strncmp(line,"PORTAL_WEEKLY_PROJECTION_PENDING,",32)){
  assert(strlen(line)<sizeof(pending_line));strcpy(pending_line,line);unknown++;
 }
 if(!strncmp(line,"RM18R22_PORTAL_ROOM_FAILURE,",27)){
  assert(strlen(line)<sizeof(failure_line));strcpy(failure_line,line);
 }
}
static int portal_room_issue(PortalRoomIssue *i,const char *s,int member){
 if(i && !i->source){i->source=s;i->member=member;}return 0;
}
static void portal_fault(const char *reason){(void)reason;mode=-1;faulted++;}
static unsigned row(Rec r){return r->id;}
static U q(U p){return p-0x10;}
static Rec take(Rec r){if(r)r->refs++;return r;}
static void release(Rec r){if(r){assert(r->refs>0);r->refs--;}}
static Rec reference(Rec r,int f){
 if(r==&school){
  if(f==64){scheme_reads++;return take(&cfg);}
  if(f==224)return take(&budget);
  if(f==407)return 0;
 }
 if(r==&franchise && f==44)return take(&season);
 if(r==&cfg && f==5 && fail_from && scheme_reads>=fail_from && scheme_reads<=fail_until){failed_source="SCHEME_OFFENSE";return 0;}
 if((r==&cb || r==&fs) && f==5)return take(r);
 if(r==&cb_target && f==10)return take(&cb);
 if(r==&fs_target && f==10)return take(&fs);
 assert(f>=0 && f<12);return take(r->field[f]);
}
static unsigned scalar(Rec r,int f,int method){
 (void)method;
 if(r==&school)return f==383?r->tid:2;
 if(r==&season)return f==2?2026:6;
 if(r==&budget)return f==1?250:1000;
 if(r==&cb || r==&fs){
  if(f==9)return (unsigned)stage_for_recovery;
  if(f==14)return 1;
  if(f==3)return r->position;
  if(f==191)return r->ovr;
  if(f==231)return 1;
  return 0;
 }
 if(r==&interest)return f==0?school.tid:95;
 if(r==&cb_target || r==&fs_target)return f==12?r->offer:f==8?95:r->bid;
 return f==2?(unsigned)r->ideal:f==4?(unsigned)r->starts:0;
}
static Rec context_ref(U eval,int f){assert(eval==1 && f==6);return take(&franchise);}
static int portal_ownership_scope(Rec f){return f==&franchise;}
static Rec array_field(Rec r,int f){assert((r==&fs || r==&cb) && f==13);return take(&top);}
static Rec board_array(Rec t){assert(t==&school);return take(&board);}
static U array_count(Rec a){return a==&board?2:1;}
static Rec array_at(Rec a,U i){return take(a==&board?(i?&fs_target:&cb_target):&interest);}
static int transfer_recruit(Rec r){return r==&cb || r==&fs;}
static int hs15_is_recruit(Rec r){(void)r;return 0;}
static int portal_academy_allowed(Rec r,unsigned t){return transfer_recruit(r) && t==school.tid;}
static int portal_academy(unsigned t){(void)t;return 0;}
static int portal_hard_owner(Rec r,U e,int *owner){(void)r;(void)e;(void)owner;assert(0);return 0;}
static int portal_existing_placement(Rec r,Rec t,U e,int stars){(void)r;(void)t;(void)e;(void)stars;return 0;}
static int native_recruit_eligible(U e,Rec t,Rec r){(void)t;(void)e;if(r==&fs)rival_checks++;return 1;}
static int hs28_pair_window(U e){return e==1;}
static int test29_hs_reserved(Rec t,U e,int reserved[22]){(void)t;(void)e;memset(reserved,0,22*sizeof(*reserved));return 1;}
static int portal_projected_ovr(int o,int step){return o+step>99?99:o+step;}
static int portal_projection_step(U e){assert(e==1);return 2;}
#include "portal_scheme.inc"
typedef struct {int unused;} PortalDepartures;
static int portal_departures(Rec f,PortalDepartures *d){(void)f;(void)d;return 1;}
static int hs15_team_players(Hs15Snapshot *s,Rec t,int ordinal,int returning,PortalDepartures *d){
 (void)t;(void)d;
 if(bad && returning)return 0;
 if(ordinal!=239)return 1;
 /* Recorded position counts from the last Louisiana plan. Individual
    returner ratings, bid amounts and the later CB arrival are fixture inputs. */
 const int count[22]={4,6,0,11,6,4,3,4,4,3,3,3,7,2,5,2,7,3,4,1,1,0};
 for(int p=0;p<22;p++){
  int n=count[p];
  for(int k=0;k<n;k++)s->players[s->used++]=(Hs15Player){.pos=p,.ovr=p==17?70-k:p==16?71-k:62,.returning=1};
 }
 return 1;
}
static int hs15_secured(Hs15Snapshot *s,Rec f,Rec t,U e,int o,int is_portal){
 (void)f;(void)t;(void)e;(void)o;
 if(is_portal && arrived)s->players[s->used++]=(Hs15Player){.pos=16,.ovr=95,.incoming=1};
 return 1;
}
#include "class31_policy.h"
#include "rooms.inc"
#include "job.inc"
static int portal_choice_race(PortalChoice *p,Rec target,Rec t,U e){
 (void)t;(void)e;p->offered=target->offer==2;p->race_ok=1;p->leader=p->influence=95;p->stage=1;return 1;
}
#include "viable.inc"
static int portal_own_primary(Rec own,Rec other,Rec t,U e){(void)own;(void)other;(void)t;(void)e;return 0;}
static int portal_same_record(Rec a,Rec b){return a==b;}
static unsigned hs28_productive_allocated(Rec t,U e,unsigned *mask){(void)t;(void)e;*mask=32;return 50;}
static int portal_commitment_block_checked(Rec r,Rec t,U e,const char *site,PortalRoomIssue *issue){
 (void)r;(void)t;(void)e;(void)site;(void)issue;return 0; /* Bidders in separate position rooms. */
}
#include "priority.inc"
typedef struct {int slot,round;} Entry;
typedef struct {Entry entries[2];} PortalCommitPlan;
static PortalCommitPlan commitment_plans[138];
static int portal_commit_scope(PortalCommitPlan *p,Rec t,U e){(void)p;(void)t;(void)e;return 1;}
static int portal_commit_plan_matches(const PortalCommitPlan *a,const PortalCommitPlan *b){(void)a;(void)b;return 1;}
static int portal_commit_index(const PortalCommitPlan *p,Rec r){(void)p;return r==&cb?0:1;}
static int portal29_budget_matches(unsigned tid,U e,PortalCommitPlan *p,unsigned a,unsigned total,unsigned paid){
 (void)tid;(void)e;(void)p;return a==250 && total==1000 && paid==50;
}
#include "execution.inc"
static void start(void){
 mode=1;faulted=unknown=scheme_reads=rival_checks=0;failed_source=0;fail_from=fail_until=bad=arrived=0;
 failure_line[0]=pending_line[0]=0;stage_for_recovery=0;
 const int counts[22]={4,6,0,10,6,3,3,3,3,3,4,4,6,2,4,4,8,4,4,2,2,0};
 const int fields[22]={5,2,1,9,8,4,3,0,6,7,3,6,1,4,5,7,0,2,8,1,6,4};
 school.tid=84;cfg.field[5]=&off;cfg.field[0]=&def;
 for(int p=0;p<22;p++){
  row_scheme[p].ideal=counts[p];row_scheme[p].starts=p==16 || p==14?2:p==3?3:1;
  (p<10?&off:p<19?&def:&cfg)->field[fields[p]]=row_scheme+p;
 }
 cb=(Record){.id=3775,.position=16,.ovr=74};fs=(Record){.id=4657,.position=17,.ovr=70};
 cb_target.offer=fs_target.offer=2;cb_target.bid=fs_target.bid=30;
 for(int t=83;t<=84;t++)commitment_plans[t]=(PortalCommitPlan){.entries={{3,1},{2,1}}};
}
static void observe(void){
 portal29_execution_observe(1,&school,&cb_target,2,0,1,"PITCH_SUCCESS");
 Rec used[]={&school,&franchise,&season,&budget,&board,&top,&interest,&cb,&fs,&cb_target,&fs_target,&cfg,&off,&def};
 for(unsigned i=0;i<sizeof(used)/sizeof(*used);i++)assert(!used[i]->refs);
 for(int p=0;p<22;p++)assert(!row_scheme[p].refs);
 assert(cb_target.offer==2 && fs_target.offer==2 && cb_target.bid==30 && fs_target.bid==30);
}
#if !LEGACY
#include "recovery_types.inc"
static const char *recovery_issue;
static int recovered,sole;
static int portal_published_owner(Rec r,U e,int *owner){(void)r;(void)e;(void)owner;return 0;}
static Rec portal_team_by_id(U e,unsigned t){assert(e==1 && t==school.tid);return take(&school);}
static int portal_active_offer(Rec r,Rec t){(void)r;(void)t;return 1;}
static int portal_recovery_room_ok(Rec r,Rec t,U e,PortalRecoveryRoom *c){(void)r;(void)t;(void)e;(void)c;return 1;}
static int locked_out(Rec r,Rec t,U e){(void)r;(void)t;(void)e;return 0;}
static int recovery_result(PortalRoomIssue *i){
 if(recovery_issue){i->checked_rid=4657;return portal_room_issue(i,recovery_issue,-1);}
 return recovered;
}
static int test29r2_portal_committable_checked(Rec r,Rec t,U e,const char *site,PortalRoomIssue *i){
 (void)r;(void)t;(void)e;(void)site;return sole?1:recovery_result(i);
}
static int r2_portal_live_checked(Rec r,Rec t,U e,PortalRoomIssue *i){(void)r;(void)t;(void)e;return recovery_result(i);}
static void retain_record(Rec r){take(r);}
static U vfunc(Rec r,int n){(void)r;assert(!n);return (U)retain_record;}
static void portal_forget_owner(Rec r){(void)r;}
#include "recovery_plan.inc"
static void recovery(void){
 PortalRecoveryPlan p={0};stage_for_recovery=2;recovered=0;sole=0;
 for(sole=0;sole<=1;sole++){
  recovery_issue="SCHEME_DEFENSE";
  assert(!portal_recovery_plan(&cb,1,0,NULL,&p) && !p.recruit && !faulted);
  assert(!strcmp(pending_line,"PORTAL_WEEKLY_PROJECTION_PENDING,RECOVERY_CHECK,84,3775,4657,SCHEME_DEFENSE,-1"));
  portal_recovery_release(&p);
 }
 sole=1;recovery_issue=NULL;recovered=1;
 assert(!portal_recovery_plan(&cb,1,0,NULL,&p) && !p.recruit && !faulted);
 portal_recovery_release(&p);recovered=0;
 assert(portal_recovery_plan(&cb,1,0,NULL,&p)==1 && p.recruit==&cb);
 portal_recovery_release(&p);recovery_issue="RETURNING_ROSTER";
 assert(portal_recovery_plan(&cb,1,0,NULL,&p)==-1 && faulted && !p.recruit);
 portal_recovery_release(&p);
 assert(!interest.refs && !top.refs && !cb.refs && !school.refs && cb_target.offer==2 && fs_target.offer==2);
 puts("PASS uncertain funded and sole-offer recovery preserves the finalist list; proven viability and proven closure take the original paths, corrupt data aborts the sweep");
}
#endif
int main(void){
 start();observe();assert(!faulted && rival_checks && portal29_execution_test[5] && portal29_execution_test[7]);
 int baseline_reads=scheme_reads;
 start();fail_from=3;fail_until=100;observe();
 if(LEGACY){
  assert(baseline_reads==3 && faulted && failed_source && !strcmp(failed_source,"SCHEME_OFFENSE"));
  assert(!strcmp(failure_line,"RM18R22_PORTAL_ROOM_FAILURE,PRIORITY_CHECK,84,4657,17,SCHEME_OFFENSE,-1"));
  puts("PASS .15 control reproduces the Louisiana PITCH_SUCCESS -> PRIORITY_CHECK -> SCHEME_OFFENSE stop on the third school projection");
  return 0;
 }
 assert(baseline_reads==2 && scheme_reads==2 && !failed_source && !faulted && rival_checks && portal29_execution_test[5]);
 puts("PASS Louisiana 3775 CB / 4657 FS uses two complete school projections per pitch, both paid targets retained, healthy firm result identical to .15");
 start();fail_from=fail_until=1;observe();assert(!faulted && !unknown && portal29_execution_test[5] && scheme_reads==3);
 start();fail_from=1;fail_until=100;observe();assert(!faulted && unknown==1 && scheme_reads==2 && !portal29_execution_test[5] && !portal29_execution_test[6]);
 assert(!strcmp(pending_line,"PORTAL_WEEKLY_PROJECTION_PENDING,EXECUTED_CHECK,84,3775,3775,SCHEME_OFFENSE,-1"));
 school.tid=83;fail_from=0;observe();assert(!faulted && portal29_execution_test[5]);
 school.tid=84;observe();assert(!faulted && portal29_execution_test[5]);
 puts("PASS missing whole offense on the initial read recovers on one fresh read or leaves only the affected witness unconfirmed; another school proceeds and the original recovers");
 start();bad=1;observe();assert(faulted==1 && !unknown);
 start();observe();assert(portal29_execution_test[5]);arrived=1;observe();assert(!faulted && !portal29_execution_test[5]);
 puts("PASS invalid returning roster still stops the runtime; a later secured CB changes the next live decision");
#if !LEGACY
 start();recovery();
#endif
 return 0;
}
