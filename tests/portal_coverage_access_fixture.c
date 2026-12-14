/* Use production offer access with a fresh or stale market and a saved target. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../source/r3/portal_coverage.h"
typedef uintptr_t U;
typedef struct {unsigned f[400];} Obj;
typedef Obj *Rec;
typedef struct {int cover_team;struct {unsigned firm,hard_authorized,primary,active;}pressure;} Market29PortalRecruit;
static struct {int ready;} market29_portal;
static Obj recruit,team,franchise,season,target,budget;
static Rec r2_late_recruit,r2_late_team;
static Market29PortalRecruit market;
static int matching,board,hours;
static Rec context_ref(U eval,int field){assert(eval==1 && field==6);return &franchise;}
static Rec reference(Rec o,int field){return o==&franchise && field==44?&season:o==&team && field==224?&budget:0;}
static Rec t36_target(Rec t,Rec r){assert(t==&team && r==&recruit);return board?&target:0;}
static unsigned scalar(Rec o,int k,int type){(void)type;return o->f[k];}
static void release(Rec r){(void)r;}
static unsigned row(Rec r){assert(r==&recruit);return 7;}
static U q(U v){return v;}
static unsigned test31_productive_allocated(Rec t,Rec school,U e,unsigned *mask){(void)t;(void)school;(void)e;(void)mask;return (unsigned)hours;}
static int market29_portal_scope(Rec t,U e){(void)t;(void)e;return matching;}
static int market29_has(unsigned field,unsigned tid){return !!(field&(1u<<tid));}
static int market29_portal_sum(unsigned field,unsigned tid){return (field&~(1u<<tid))!=0;}
static Market29PortalRecruit *market29_portal_find(U v,unsigned rid){(void)v;assert(rid==7);return &market;}
#include "access.inc"
static int resolve(int stars){return portal_existing_placement(&recruit,&team,1,stars);}
int main(void){
 season.f[5]=6;season.f[4]=6;team.f[383]=3;board=1;
 target.f[12]=2;target.f[8]=29;target.f[9]=29;target.f[2]=80;target.f[4]=80;
 assert(resolve(3)==2 && resolve(2)==0); /* Cold LSU 80/80, after action hours cleared. */
 target.f[2]=0;assert(!resolve(3));target.f[4]=0;assert(resolve(3)==2);
 target.f[9]=0;assert(!resolve(3));target.f[12]=1;assert(!resolve(3));
 target.f[12]=2;target.f[4]=100;target.f[2]=10;market29_portal.ready=1;matching=1;market.pressure.firm=1u<<4;
 season.f[50]=1;assert(resolve(3)==1);season.f[50]=0;assert(resolve(3)==2);
 board=0;market.cover_team=4;market.pressure.primary=market.pressure.hard_authorized=1u<<3;assert(!resolve(3));
 season.f[50]=1;assert(resolve(3)==2);matching=0;assert(!resolve(3));matching=1;market.pressure.primary=0;assert(!resolve(3));
 season.f[4]=4;assert(!resolve(3));board=1;target.f[12]=2;hours=5;budget.f[1]=5;budget.f[3]=10;
 assert(resolve(3)==1);hours=20;assert(!resolve(3));
 puts("PASS actual saved 80/80 target survives a cold deadline, unpaid quotes and stale nominations fail, live nomination requires both authorization and primary, a firm alternative precedes supplemental access");
}
