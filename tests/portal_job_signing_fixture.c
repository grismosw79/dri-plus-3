/* Native storage and school services are local fixtures. The selector and
   the price/role comparison bodies are compiled from the release source. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../source/r3/portal_jobs.h"
typedef uintptr_t U;
typedef struct Record *Rec;
struct Record {unsigned tid,points,status,paid,ask;int gate,priority,role,eligible,miss,seen,pair_miss,cap_miss,bad_roster,cover,human;unsigned rid;};
typedef struct {int role,rank,actual,stars,late,playing_time,projected_roster,coverage_starter,human;} PortalOfferRole;
typedef struct {int unused;} Hs15Snapshot;
typedef struct {const char *source;int member;unsigned checked_rid;} PortalRoomIssue;
static struct Record teams[138],recruit_rec,top,entries[138];
static U game_base;
static int mode=1,faulted,hs,n,log30_deep;
static int transfer_recruit(Rec r){return r && !hs;}
static int hs15_is_recruit(Rec r){return r && hs;}
static unsigned row(Rec r){return r->rid?r->rid:123;}
static unsigned scalar(Rec r,int f,int type){(void)type;
 if(f==9)return 1;
 if(f==1)return r->points;
 if(f==2)return r->paid;
 if(f==4)return r->ask;
 return r->tid;
}
static int portal_published_owner(Rec r,U e,int *owner){(void)r;(void)e;*owner=-1;return 0;}
static void portal_fault(const char *s){fprintf(stderr,"%s\n",s);faulted=1;}
static void release(Rec r){(void)r;}
static Rec array_field(Rec r,int f){(void)r;(void)f;return &top;}
static U array_count(Rec r){(void)r;return (U)n;}
static Rec array_at(Rec r,U i){(void)r;return entries+i;}
static Rec portal_team_by_id(U e,unsigned t){(void)e;return teams+t;}
static Rec t36_target(Rec t,Rec r){(void)r;return t;}
static int portal_offer_total(Rec r,Rec t,unsigned *v){(void)r;*v=t->points;return t->status;}
static int portal_job_decision(Rec r,Rec t,U e,const char *s,PortalRoomIssue *issue,PortalOfferRole *o){
 (void)r;(void)e;(void)s;t->seen++;
 if(t->bad_roster){t->bad_roster--;issue->source="RETURNING_ROSTER";issue->member=-1;return 7;}
 if(t->miss){t->miss--;issue->source="SCHEME_POSITION";issue->member=1;return 7;}
 *o=(PortalOfferRole){t->role,t->role,t->role,4,1,1,91,t->cover,t->human};return t->gate;
}
static int native_recruit_eligible(U e,Rec t,Rec r){(void)e;(void)r;return t->eligible;}
static int portal_commitment_block_checked(Rec r,Rec t,U e,const char *s,PortalRoomIssue *i){
 (void)r;(void)e;(void)s;if(t->pair_miss){t->pair_miss--;i->source="SCHEME_DEFENSE";}return t->priority;
}
static int test29r1_capacity_block_checked(Rec r,Rec t,U e,const char *s,PortalRoomIssue *i){
 (void)r;(void)e;(void)s;if(t->cap_miss){t->cap_miss--;i->source="SCHEME_OFFENSE";}return 0;
}
static int portal_room_unavailable(PortalRoomIssue *i,int o,const char *why,const char *s,unsigned t,unsigned r,int p){
 (void)i;(void)o;(void)s;(void)t;(void)r;(void)p;portal_fault(why);return 0;
}
static Rec hs28_nsd_destination(Rec r,U e){(void)r;(void)e;return teams+2;}
#define test29r1_capacity_block(r,t,e,s) 0
#define cpu_recruit_decision(r,t,e,s,a) 0
#define portal_active_offer(r,t) ((int)(t)->status)
#define position(r) 4
#define rc4_restore_if_cold(e) ((void)0)
#define reference(t,f) (t)
#define hs15_collect(a,t,e) (1)
#define hs28_recruit_opening_block(a,r,p) (0)
#define q(p) ((uintptr_t)0)
#define log_line(...) do {if(0)printf(__VA_ARGS__);}while(0)
static uint64_t portal_callback_generation=1,portal_scope_generation=1;
static int ownership_lock;
#define AcquireSRWLockShared(p) ((void)(p))
#define ReleaseSRWLockShared(p) ((void)(p))
#define AcquireSRWLockExclusive(p) ((void)(p))
#define ReleaseSRWLockExclusive(p) ((void)(p))
/* INSERT_TRANSIENT */
#include "../source/r3/portal_nsd_projection.inc"
/* INSERT_NSD */
static void add(unsigned i,unsigned points,int role,unsigned pay){
 teams[i]=(struct Record){.tid=i,.status=1,.points=points,.role=role,.paid=pay,.ask=pay,.eligible=1};
 entries[n++]=teams[i];
}
int main(void){
 for(unsigned t=0;t<138;t++)teams[t].tid=t;
 add(1,1000,3,25);add(2,980,1,125);
 assert(portal_nsd_winner(&recruit_rec,1,0)==teams+2);
 teams[2].priority=9;assert(portal_nsd_winner(&recruit_rec,1,1)==teams+1 && teams[2].status==1);
 teams[2].priority=0;teams[1].gate=21;assert(portal_nsd_winner(&recruit_rec,1,1)==teams+2 && teams[1].status==1);
 teams[2].gate=21;assert(!portal_nsd_winner(&recruit_rec,1,1) && teams[1].status==1 && teams[2].status==1);
 teams[1].gate=0;teams[2].status=0;entries[0].points=0;
 assert(portal_nsd_winner(&recruit_rec,1,1)==teams+1);
 teams[2].status=1;teams[2].gate=0;hs=1;
 assert(portal_nsd_winner(&recruit_rec,1,0)==teams+2);
 assert(!faulted);
 hs=0;n=0;memset(teams,0,sizeof(teams));recruit_rec.rid=4141;
 add(13,107,3,0);add(42,145,2,0);
 teams[42].miss=1;
 assert(portal_nsd_winner(&recruit_rec,1,1)==teams+42 && teams[42].seen==2);
 teams[42].pair_miss=1;assert(portal_nsd_winner(&recruit_rec,1,0)==teams+42);
 teams[42].cap_miss=1;assert(portal_nsd_winner(&recruit_rec,1,0)==teams+42);
 /* An earlier ineligible bid is eligible for native withdrawal, but cannot
    be pruned while the full set is indeterminate. */
 teams[13].gate=11;teams[42].miss=10;
 assert(!portal_nsd_winner(&recruit_rec,1,1) && !faulted);
 PortalProjectionHold held;
 assert(portal_nsd_outstanding(&held)==1 && held.rid==4141 && held.team==42 && held.member==1);
 assert(teams[13].status && teams[42].status);
 teams[13].gate=0;
 assert(!portal_nsd_winner(&recruit_rec,1,1) && portal_nsd_outstanding(0)==1);
 /* A second player can finish during this hold. */
 struct Record next={.rid=4142};teams[42].miss=0;
 assert(portal_nsd_winner(&next,1,1)==teams+42 && portal_nsd_outstanding(0)==1);
 teams[42].eligible=0;teams[42].miss=3;
 assert(portal_nsd_winner(&recruit_rec,1,1)==teams+13 && teams[42].status && !portal_nsd_outstanding(0));
 teams[13].status=0;teams[42].eligible=1;teams[42].miss=2;
 assert(!portal_nsd_winner(&recruit_rec,1,1) && teams[42].status && portal_nsd_outstanding(0)==1);
 assert(portal_nsd_winner(&recruit_rec,1,1)==teams+42 && !portal_nsd_outstanding(0));
 assert(!faulted);
 teams[42].cover=1;teams[13].status=1;teams[13].eligible=1;teams[13].gate=0;
 assert(portal_nsd_winner(&recruit_rec,1,0)==teams+13);
 teams[13].human=1;assert(portal_nsd_winner(&recruit_rec,1,0)==teams+42);
 entries[0].points=1000;assert(portal_nsd_winner(&recruit_rec,1,0)==teams+13);
 teams[13].status=0;teams[42].priority=9;assert(!portal_nsd_winner(&recruit_rec,1,0));
 teams[42].priority=0;assert(portal_nsd_winner(&recruit_rec,1,0)==teams+42);
 puts("PASS real CPU job takes precedence, separately funded starter competes with a human on earned merit, rival claim still holds");
 teams[42].cover=0;teams[42].bad_roster=1;
 assert(portal_nsd_winner(&recruit_rec,1,1)==teams+42 && !faulted);
 teams[42].bad_roster=2;
 assert(!portal_nsd_winner(&recruit_rec,1,1) && faulted && !portal_nsd_outstanding(0));
 puts("PASS Spriggs deadline repro, fresh retries, independent eligibility, hold-all with no withdrawals, other recruit proceeds, sole offer recovery and priority/capacity reads");
 puts("PASS deadline offer choice, earned interest, NIL, held fallback, sole zero-interest offer, contested job, no eligible school and HS selection");
}
