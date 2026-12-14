/* Host fixtures for the shipped commitment and CPU acceptance routines.
   These provide only the game record, board and lock interface. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../source/r3/portal_jobs.h"
typedef uintptr_t U;
typedef struct Mock *Rec;
struct Mock {unsigned id,stage,team,rating;int viable;Rec linked;};
typedef struct {U table;unsigned row;int portal;} FixturePlayer;
typedef struct {int ideal,count;FixturePlayer players[192];} PortalRoster;
typedef struct {const char *source;int member;unsigned checked_rid;} PortalRoomIssue;
typedef struct {const PortalQuality *rooms;int prestige,step;} PortalRoleProjection;
enum {PORTAL_PROJECTION_PENDING=23};
typedef struct {int role,rank,actual,stars,late,playing_time,projected_roster,coverage_starter,human;} PortalOfferRole;
#define MAX_BOARD 50
#define POSITIONS 22
static int faulted,mode=1,hold,pos=4,n,cap_count=5,missing_rival,visible_arrival;
static struct Mock teamrec={.team=68},boardrec,players[5],targets[5];
static PortalQuality room;
static U q(U offset){return offset?7:0;}
static unsigned row(Rec r){return r->id;}
static Rec reference(Rec r,int f){return f==407?NULL:f==10?r->linked:r;}
static void release(Rec r){(void)r;}
static unsigned scalar(Rec r,int f,int type){(void)type;return f==383?r->team:f==191?r->rating:r->stage;}
static int position(Rec r){(void)r;return pos;}
static int transfer_recruit(Rec r){return r!=NULL;}
static int portal_academy_allowed(Rec r,unsigned t){return r && t==68;}
static int rc4_pair_gate(Rec r,Rec t,U e,const char *s,PortalRoomIssue *i){(void)r;(void)t;(void)e;(void)s;(void)i;return 0;}
static Rec board_array(Rec t){return t?&boardrec:NULL;}
static U array_count(Rec a){return a?(U)n:0;}
static Rec array_at(Rec a,U i){(void)a;return &targets[i];}
static int portal_hard_owner(Rec r,U e,int *owner){(void)e;*owner=(int)r->team;return 1;}
static int portal_signed_destination(Rec r,Rec p,int *owner){(void)p;return portal_hard_owner(r,1,owner);}
static int portal_published_owner(Rec r,U e,int *owner){return portal_hard_owner(r,e,owner);}
static int portal_same_record(Rec a,Rec b){return a==b;}
static int portal_commit_viable(Rec r,Rec a,Rec t,U e,int d,unsigned *rank,PortalRoomIssue *opt,const PortalRoleProjection *view){
 (void)a;(void)t;(void)e;(void)d;(void)view;
 if(missing_rival && r->id==(unsigned)missing_rival && opt){opt->source="SCHEME_OFFENSE";opt->member=-1;opt->checked_rid=r->id;return 0;}
 *rank=1;return r->viable;
}
static int portal_commit_room(PortalRoster *v,Rec t,Rec r,U e,int p,const char *s,const char *why,PortalRoomIssue *i){
 (void)t;(void)r;(void)e;(void)p;(void)s;(void)why;(void)i;*v=(PortalRoster){.ideal=room.ideal,.count=cap_count};
 if(visible_arrival)v->players[0]=(FixturePlayer){7,players[0].id,1};
 return 1;
}
static void test29_hs_reserved(Rec t,U e,int h[22]){(void)t;(void)e;h[pos]=hold;}
#define AcquireSRWLockExclusive(x) ((void)0)
#define ReleaseSRWLockExclusive(x) ((void)0)
#define log_line(...) do{if(0)printf(__VA_ARGS__);}while(0)
static int portal_scheme_transient(const char *s){return s && !strcmp(s,"SCHEME_OFFENSE");}
static void portal_fault(const char *s){fprintf(stderr,"%s\n",s);faulted=1;}
/* INSERT_ISSUE */
/* INSERT_PLAN_TYPES */
static PortalCommitPlan commitment_plans[138];
static int portal_commit_scope(PortalCommitPlan *p,Rec t,U e){
 (void)t;*p=(PortalCommitPlan){.valid=1,.franchise_table=1,.franchise_handle=e,.team_table=2,.type=6,.week=3,.year=2026};return 1;
}
/* INSERT_COMMIT */
static int portal_existing_admission(Rec r,Rec t,U e,const char *s,int *known){
 (void)r;(void)t;(void)e;(void)s;*known=0;return 0;
}
static int portal_job_decision(Rec r,Rec t,U e,const char *s,PortalRoomIssue *opt,PortalOfferRole *o){
 (void)t;(void)e;(void)s;(void)opt;DriPortalJob job;int projected=(int)r->rating+2;
 int open=dri_next_job(&room,10,&job) && dri_job_fits(&job,projected);
 if(!open && r->viable)open=dri_placement_job(&room,10,projected,(int)r->rating,&job);
 if(o && open)o->role=job.role;
 return open?0:21;
}
#define hs15_is_recruit(r) 0
#define hs15_decision(r,t,e,s,a) 0
#define hs28_commit_block(r,t,e,s) 0
#define test29r1_capacity_block_checked(r,t,e,s,i) 0
#define portal_better_weekly_offer(r,t,e,o) 0
/* INSERT_CPU */
static void reset(void){
 memset(players,0,sizeof(players));memset(targets,0,sizeof(targets));hold=faulted=missing_rival=visible_arrival=0;n=2;cap_count=5;
 room=(PortalQuality){.pos=4,.count=5,.base_count=5,.ideal=6,.starters=1,.job_team_count=81,.job_team_base=80,.incoming_best=-1,
  .rating={82,78,76,76,73}};
 PortalCommitPlan *p=&commitment_plans[68];portal_commit_scope(p,&teamrec,1);
 for(int i=0;i<3;i++){
  players[i]=(struct Mock){.id=(unsigned)(101+i),.team=68,.rating=i?89:75,.viable=1};
  targets[i].linked=players+i;p->entries[i]=(PortalCommitEntry){7,players[i].id,4,i==2?2:1,i==1?2:1,i+1};
 }
 p->count=2;p->known_rooms=1u<<pos;p->initial_effective[pos]=5;p->initial_empty[pos]=1;
}
static int decide(int i,const char *s){return cpu_recruit_decision(players+i,&teamrec,1,s,1);}
int main(void){
 reset();assert(!decide(0,"WEEKLY") && decide(1,"WEEKLY")==9 && decide(1,"SIGN_PORTAL")==9);
 players[0].stage=5;players[0].team=40;assert(!decide(1,"WEEKLY"));
 reset();players[0].stage=5;assert(decide(1,"SIGN_PORTAL")==10);
 cap_count=4;assert(!decide(1,"WEEKLY"));
 hold=1;assert(decide(1,"SIGN_PORTAL")==10);
 hold=0;cap_count=5;room.ideal=7;commitment_plans[68].initial_empty[pos]=2;n=3;commitment_plans[68].count=3;
 hold=1;assert(decide(1,"SIGN_PORTAL")==10);
 hold=0;players[2].viable=0;assert(!decide(1,"SIGN_PORTAL"));
 reset();room.count=6;room.incoming[1]=1;room.incoming_best=78;room.job_team_count++;
 players[0].stage=5;players[0].team=68;
 assert(decide(1,"WEEKLY")==21);
 commitment_plans[68].valid=0;assert(decide(1,"SIGN_PORTAL")==21);
 reset();players[0].stage=5;
 assert(portal_commitment_block(players+1,&teamrec,1,"SELECT_COVER_STARTER")==10);
 visible_arrival=1;assert(!portal_commitment_block(players+1,&teamrec,1,"SELECT_COVER_STARTER"));
 hold=1;assert(portal_commitment_block(players+1,&teamrec,1,"SELECT_COVER_STARTER")==10);
 hold=0;n=3;commitment_plans[68].count=3;
 assert(portal_commitment_block(players+1,&teamrec,1,"SELECT_COVER_STARTER")==10);
 puts("PASS separate paid starting job waits for the real acquisition to appear and protects funded HS and rival claims");
 reset();players[0].viable=0;assert(!decide(1,"WEEKLY"));
 reset();commitment_plans[68].franchise_handle=2;assert(!decide(1,"WEEKLY"));
 reset();missing_rival=101;
 assert(decide(1,"WEEKLY")==PORTAL_PROJECTION_PENDING && !faulted);
 assert(decide(1,"INSTANT")==PORTAL_PROJECTION_PENDING && !faulted);
 assert(players[0].stage==0 && players[1].stage==0 && n==2 && targets[0].linked==players && targets[1].linked==players+1);
 missing_rival=0;assert(decide(1,"WEEKLY")==9);
 players[0].stage=5;players[0].team=40;assert(!decide(1,"WEEKLY"));
 puts("PASS an unreadable rival protects both weekly and instant opportunities; the next live check honors a returning or departed primary");
 assert(!faulted);puts("PASS weekly and deadline slot arbitration, released primary, other job, HS reservation, stronger fallback, cold reload, franchise identity");
}
