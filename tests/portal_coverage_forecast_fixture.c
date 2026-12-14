#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include "../source/r3/portal_allocation.h"
#include "../source/r3/market29_core.h"
typedef uintptr_t U;
enum { MAX_BOARD=50 };
typedef struct {
 Market29Pressure pressure;int cover_index,cover_team,pos,stars,raw_ovr;unsigned rid;
 uint64_t recovery_primary[3];
} Market29PortalRecruit;
typedef struct {int team,n,capacity,board_count,cover_hours,prestige;PortalChoice *pool;PortalQuality rooms[22];} Market29PortalSchool;
static struct {int count,cover_count,cover_order[24];Market29PortalRecruit recruits[24];} market29_portal;
static struct {int window;} rc4;
static Market29PortalSchool schools[138];static PortalChoice boards[138][4];
static int fail_alloc;
#define HeapAlloc(h,z,s) (fail_alloc?NULL:calloc(1,(s)))
#define HeapFree(h,z,p) free(p)
#define log_line(...) do{if(0)printf(__VA_ARGS__);}while(0)
static int hs28_recovery_cost(U e,int offered){(void)e;return offered?5:10;}
static int portal_academy(unsigned t){return t==0 || t==7 || t==55;}
static U q(U v){return v;}
static Market29PortalRecruit *market29_portal_find(U table,unsigned rid){(void)table;return market29_portal.recruits+rid;}
static void market29_portal_propose(Market29PortalSchool *s,U eval){(void)eval;
 for(int j=0;j<s->n;j++)if(s->pool[j].selected && s->pool[j].round==1)market29_bit(market29_portal.recruits[s->pool[j].rid].pressure.primary,(unsigned)s->team,1);
}
#include "../source/r3/portal_coverage_market.inc"
static void choice(unsigned t,unsigned rid,int existing){
 Market29PortalSchool *s=schools+t;s->team=(int)t;s->pool=boards[t];s->prestige=7;s->capacity=3;s->cover_hours=20;
 s->rooms[17]=(PortalQuality){.ideal=2,.pos=17,.starters=1,.incoming_best=-1};
 Market29PortalRecruit *m=market29_portal.recruits+rid;
 m->rid=rid;m->stars=3;m->pos=17;m->raw_ovr=82;
 s->pool[s->n++]=(PortalChoice){.pos=17,.rid=rid,.score=600,.ovr=84,.raw_ovr=82,
                                  .role=1,.native_base=600,.race_ok=1,.existing=existing};
}
static void reset(void){
 memset(&market29_portal,0,sizeof(market29_portal));memset(schools,0,sizeof(schools));
 memset(boards,0,sizeof(boards));market29_portal.count=3;rc4.window=1;fail_alloc=0;
}
int main(void){
 reset();choice(1,0,0);choice(2,0,0);choice(1,1,0);choice(3,2,0);market29_bit(market29_portal.recruits[2].pressure.firm,3,1);
 portal_cover_forecast(schools,1,5);
 assert(market29_portal.recruits[0].cover_team==3 && market29_portal.recruits[1].cover_team==2);
 assert(!market29_portal.recruits[2].cover_team && market29_portal.cover_count==3);
 assert(schools[1].cover_hours==20 && schools[2].cover_hours==20 && !boards[1][0].offered);
 reset();choice(1,0,0);choice(1,1,1);boards[1][1].offered=boards[1][1].selected=boards[1][1].round=1;
 boards[1][1].leader=boards[1][1].influence=boards[1][1].commit_score=25;
 market29_bit(market29_portal.recruits[1].pressure.firm,1,1);portal_cover_forecast(schools,1,6);
 assert(!market29_portal.recruits[0].cover_team);
 reset();choice(1,0,0);schools[1].cover_hours=9;choice(2,0,0);schools[2].board_count=50;
 choice(7,0,0);choice(3,0,0);boards[3][0].native_base=0;
 portal_cover_forecast(schools,1,6);assert(!market29_portal.recruits[0].cover_team);
 reset();choice(4,0,0);for(unsigned i=8;i<14;i++)market29_bit(market29_portal.recruits[0].pressure.protected_offer,i,1);
 portal_cover_forecast(schools,1,6);assert(!market29_portal.recruits[0].cover_team);
 reset();choice(4,0,0);rc4.window=0;portal_cover_forecast(schools,1,6);assert(!market29_portal.cover_count);
 rc4.window=1;fail_alloc=1;portal_cover_forecast(schools,1,6);assert(!market29_portal.cover_count);
 PortalChoice order[5]={{.priority=1,.round=1,.role=1},{.priority=2,.round=1,.role=2,.offered=1},
  {.priority=3,.round=2,.role=3},{.priority=4,.round=1,.role=3},
  {.priority=5,.round=1,.role=2,.cover_nominee=1,.plan_score=400}};
 dri_portal_fund_nominee(order,5,4);assert(order[4].priority==5);
 dri_portal_fund_nominee(order,5,5);assert(order[4].priority==3 && order[0].priority==1 && order[1].priority==2 && order[2].priority==4 && order[3].priority==5);
 puts("PASS production pre-funding forecast reassigns two scarce jobs, preserves an earned rival, handles hours, board and offer caps, closed window, allocation failure and native funding order");
}
