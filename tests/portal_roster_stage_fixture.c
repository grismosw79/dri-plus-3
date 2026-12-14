/* Replay real team rooms and portal candidates through the shipped C policy.
   The fixture runner extracts the production room builder into projection.inc. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "portal_allocation.h"
#include "class31_policy.h"
typedef uintptr_t U;
#define POSITIONS 22
#include "projection.inc"

static PortalChoice offered(unsigned rid,int pos,int raw,int base,int score) {
 return (PortalChoice){.rid=rid,.pos=pos,.ovr=portal_projected_ovr(raw,2),.raw_ovr=raw,
  .native_base=base,.score=score,.race_ok=1,.offered=1,.existing=1};
}

static void check_notre_dame(const PortalQuality initial[22],int prestige) {
 for(int punter_first=0;punter_first<=1;punter_first++) {
  PortalQuality rooms[22];memcpy(rooms,initial,sizeof(rooms));
  assert(rooms[0].job_team_count==89 && rooms[0].count==4 && rooms[0].rating[0]==75);
  assert(rooms[20].count==1 && rooms[20].ideal==2 && rooms[20].rating[0]==73);
  PortalChoice pair[]={offered(4199,0,89,497,937),offered(3864,20,80,550,885)};
  dri_portal_order(pair,2,2,rooms,prestige);
  for(int i=0;i<2;i++)assert(pair[i].selected && pair[i].round==1 && pair[i].job_rank==1);
  const int order[2]={punter_first?20:0,punter_first?0:20};
  for(int i=0;i<2;i++) {
   int pos=order[i],raw=pos==0?89:80,est=portal_projected_ovr(raw,2);
   DriPortalJob job;
   assert(rooms[pos].job_team_count==89+i && !dri_quality_block_candidate(&rooms[pos],prestige,est,raw));
   assert(dri_next_job(&rooms[pos],prestige,&job) && job.rank==1 && dri_job_fits(&job,est));
   if(pos==20)assert(dri_placement_job(&rooms[pos],prestige,est,raw,&job));
   dri_portal_project_add_candidate(&rooms[pos],est,raw);
   dri_portal_refresh_budget(rooms,prestige);
  }
  assert(rooms[0].job_team_count==91);
  assert(dri_quality_block_candidate(&rooms[0],prestige,90,88));
  assert(dri_quality_block_candidate(&rooms[20],prestige,82,80));
 }
 puts("PASS Notre Dame at 89 plans both starters, either can sign at 90, two additions reach 91, duplicate QB and punter stay closed");
 PortalQuality tackle={.pos=9,.ideal=3,.starters=1,.count=3,.base_count=0,
  .incoming_best=78,.rating={78,76,75},.incoming={1,1,1},.job_team_count=94};
 DriPortalJob job={0};
 assert(!dri_next_job(&tackle,prestige,&job) && !dri_placement_job(&tackle,prestige,99,97,&job));
 puts("PASS a full RT room with three secured portal arrivals closes to a fourth at both signing checks");
}

int main(int argc,char **argv) {
 int cover=argc==2 && !strcmp(argv[1],"--coverage");
 int test=argc==2 && !strcmp(argv[1],"--test");
 int key,team,prestige,year,step,population,queries,seen=0;
 while(scanf("%d%d%d%d%d%d%d",&key,&team,&prestige,&year,&step,&population,&queries)==7) {
  Hs15Snapshot s={0}; PortalQuality rooms[22];int reservations[22];
  assert(population>=0 && population<=HS15_MAX_PLAYERS && queries>=0);
  for(int i=0;i<22;i++)assert(scanf("%d%d%d",s.ideal+i,s.starters+i,reservations+i)==3);
  s.annual_valid=1;s.annual_target=class31_annual(s.ideal,team,year,s.annual);
  assert(s.annual_target>=0);s.used=population;
  for(int i=0;i<population;i++) {
   Hs15Player *p=&s.players[i];int tag;
   assert(scanf("%d%d%d%d%d",&p->pos,&p->ovr,&tag,&p->qb_young,&p->qb_priority)==5);
   assert(p->pos>=0 && p->pos<22 && tag>=0 && tag<=2);
   p->returning=tag==0;p->incoming=tag==2;p->hs=tag==1;
  }
  assert(hs15_portal_rooms(&s,rooms,prestige,step));
  dri_portal_set_hs_reservations(rooms,reservations,prestige);
  if(test){assert(team==66 && !seen);check_notre_dame(rooms,prestige);}
  for(int i=0;i<queries;i++) {
   int rid,pos,raw;assert(scanf("%d%d%d",&rid,&pos,&raw)==3 && pos>=0 && pos<22);
   PortalQuality *q=&rooms[pos];int estimate=portal_projected_ovr(raw,step);
   int gate=dri_quality_block_candidate(q,prestige,estimate,raw);
   DriPortalJob regular={0},wider={0};
   int normal=!gate && dri_next_job(q,prestige,&regular) && dri_job_fits(&regular,estimate);
   int placement=!gate && dri_placement_job(q,prestige,estimate,raw,&wider);
   if(cover){
    DriPortalJob job={0};int kind=normal?PORTAL_COVER_REGULAR:dri_placement_for(q,prestige,estimate,raw,2,&job);
    int pitch=normal?regular.rank:job.rank;
    printf("%d %d %d %d %d %d %d\n",key,rid,team,kind,pitch,dri_job_role_rank(q,estimate),
           kind && dri_cover_pitch(q,prestige,estimate,pitch));
    continue;
   }
   printf("%d %d %d %d %d %d %d %d %d %d %d\n",key,rid,team,q->job_team_count,q->count,q->ideal,
          gate,normal?regular.rank:0,placement?wider.rank:0,dri_job_role_rank(q,estimate),q->count?q->rating[0]:0);
  }
  seen++;
 }
 assert(seen && feof(stdin));return 0;
}
