#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/r3/portal_allocation.h"
#include "../source/r3/test36r3_recovery.h"

static PortalChoice choice(int id,int pos,int raw,int base){
 return (PortalChoice){.rid=(unsigned)id,.pos=pos,.raw_ovr=raw,.ovr=raw>97?99:raw+2,
  .score=base,.native_base=base,.race_ok=1};
}
static PortalChoice *selected_primary(PortalChoice *pool,int n,int slot){
 for(int i=0;i<n;i++)if(pool[i].selected && pool[i].round==1 && pool[i].slot==slot)return &pool[i];
 return NULL;
}
static void check_ohio(PortalQuality rooms[22],int tier,int scenario){
 PortalOpening jobs[682];int n=dri_portal_openings(rooms,tier,jobs),per[22]={0};
 for(int i=0;i<n;i++){per[jobs[i].pos]++;printf("JOB %d %d %d %d\n",jobs[i].pos,jobs[i].ordinal,jobs[i].rank,jobs[i].role);}
 if(scenario=='B'){
  int desired[22]={1,2,0,0,1,0,0,1,0,1,1,0,1,1,0,0,0,0,0,1,1,0};
  assert(n==11 && !memcmp(desired,per,sizeof(per)) && rooms[0].job_team_count==81);
  assert(rooms[6].count==4 && rooms[6].incoming[0] && rooms[6].rating[0]==93);
  PortalChoice rb[]={choice(4629,1,93,750),choice(9674,1,92,750),
                      choice(1,1,80,700),choice(2,1,74,625)};
  dri_portal_order(rb,4,50,rooms,tier);
  PortalChoice *one=selected_primary(rb,4,1),*two=selected_primary(rb,4,2);
  assert(one && two && one->rid==1 && two->rid==2 && one->job_rank==3 && two->job_rank>3);
  PortalChoice sole=choice(4629,1,93,775);dri_portal_order(&sole,1,50,rooms,tier);
  assert(sole.selected && sole.job_rank==3 && sole.job_fit>0);
  PortalChoice te[]={choice(1,4,89,710),choice(2,4,87,700),choice(3,4,75,650)};
  dri_portal_order(te,3,50,rooms,tier);
  assert(te[0].selected && te[0].rid==3 && te[0].job_rank==3);
  for(int k=1;k<3;k++)assert(!te[k].selected || (te[k].slot==1 && te[k].round>1));
  PortalQuality live[22];memcpy(live,rooms,sizeof(live));dri_portal_project_add_candidate(&live[4],77,75);
  dri_portal_refresh_budget(live,tier);
  DriPortalJob job;
  assert(!dri_next_job(&live[4],tier,&job) && !dri_placement_job(&live[4],tier,91,89,&job));
  PortalChoice te2=choice(2,4,87,700);te2.placement=1;dri_portal_order(&te2,1,50,live,tier);assert(!te2.selected);
  PortalChoice wr=choice(100,3,86,650);dri_portal_order(&wr,1,50,rooms,tier);assert(!wr.selected);
  wr.placement=1;dri_portal_order(&wr,1,50,rooms,tier);assert(wr.selected);
  dri_portal_project_add_candidate(&live[1],82,80);dri_portal_refresh_budget(live,tier);
  assert(dri_next_job(&live[1],tier,&job) && job.ordinal==2 && job.rank>3);
  dri_portal_project_add_candidate(&live[1],76,74);dri_portal_refresh_budget(live,tier);
  assert(!dri_next_job(&live[1],tier,&job));
  assert(dri_player_offer_value(1000,1,1,1,125,125)>dri_player_offer_value(1020,3,1,1,25,25));
  assert(dri_player_offer_value(1000,2,0,0,400,400)>dri_player_offer_value(1000,1,0,0,25,25));
  assert(r3_recovery_stars(1,2) && r3_recovery_stars(1,3) && r3_recovery_stars(1,4));
  assert(!r3_recovery_stars(1,1) && !r3_recovery_stars(0,2));
  /* The filled RB room stays closed even below 90. A legal scholarship
     for a distinct WR rotation role stays available above 90. */
  live[1].job_team_count=89;
  assert(!dri_placement_job(&live[1],tier,93,91,&job) && !dri_next_job(&live[1],tier,&job));
  PortalQuality full_wr=rooms[3];full_wr.job_team_count=96;
  assert(!dri_next_job(&full_wr,tier,&job) && dri_placement_job(&full_wr,tier,88,86,&job));
  puts("OHIO_B_ASSERTIONS_OK");
 }
}
int main(int argc,char **argv){
 assert(argc==2);int code=argv[1][0];
 int nt,np;assert(scanf("%d%d",&nt,&np)==2 && nt==138 && np>=1000 && np<4000);
 int pos[4000],raw[4000],stars[4000],id[4000],normal[4000]={0},wider[4000]={0};
 for(int i=0;i<np;i++)assert(scanf("%d%d%d%d",id+i,pos+i,raw+i,stars+i)==4);
 int healthy=0,cpu=0,healthy_open=0,under90=0;
 for(int t=0;t<nt;t++){
  PortalQuality rooms[22]={0};int tid,prestige,skip;
  assert(scanf("%d%d%d",&tid,&prestige,&skip)==3);
  for(int p=0;p<22;p++){
   PortalQuality *q=&rooms[p];int n;assert(scanf("%d%d%d",&q->ideal,&q->starters,&n)==3);
   q->pos=p;q->incoming_best=-1;if(!q->starters)q->starters=1;
   for(int i=0;i<n;i++){
    int value,tag,young;assert(scanf("%d%d%d",&value,&tag,&young)==3);
    int projected=value+(tag==1?0:2);if(projected>99)projected=99;
    int k=q->count++;
    while(k && q->rating[k-1]<projected){q->rating[k]=q->rating[k-1];q->incoming[k]=q->incoming[k-1];k--;}
    q->rating[k]=projected;q->incoming[k]=tag==2;
    if(tag!=2)q->base_count++;else if(projected>q->incoming_best)q->incoming_best=projected;
    if(tag==1)q->hs_count++;
    /* Conservative when a young QB ties a veteran in projected OVR. */
    dri_qb_observe(q,value,projected,young,young);
   }
  }
  dri_portal_refresh_budget(rooms,prestige);
  if(tid==68)check_ohio(rooms,prestige,code);
  if(skip)continue;
  cpu++;if(rooms[0].job_team_count<90)under90++;
  DriPortalJob job;const PortalQuality *wr=rooms+3;
  if(wr->count>=wr->ideal && wr->ideal && !dri_job_gap(wr,prestige)){
   healthy++;healthy_open+=dri_next_job(wr,prestige,&job);
  }
  for(int i=0;i<np;i++){
   if(stars[i]<3)continue;
   const PortalQuality *q=&rooms[pos[i]];int estimate=raw[i]>97?99:raw[i]+2;
   if(dri_quality_block_candidate(q,prestige,estimate,raw[i]))continue;
   if(dri_next_job(q,prestige,&job) && dri_job_fits(&job,estimate))normal[i]++;
   else if(dri_placement_job(q,prestige,estimate,raw[i],&job))wider[i]++;
  }
 }
 assert(cpu==134 && healthy>=20 && !healthy_open);
 printf("LEAGUE %d %d %d %d\n",cpu,healthy,healthy_open,under90);
 for(int i=0;i<np;i++)if(stars[i]>=3)printf("PLAYER %d %d %d %d\n",id[i],stars[i],normal[i],wider[i]);
}
