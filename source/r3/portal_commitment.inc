/* Test25: acceptance reservations for the most recent per-opening plan.
   Numeric identities only; game records are reacquired from live boards. No
   destination, offer, stage, influence, player or roster is written here. */
typedef struct {U table;uint32_t rid;int pos,slot,round,priority;} PortalCommitEntry;
typedef struct {
 U franchise_table,franchise_handle,team_table;uint32_t franchise_row,team_row;
 unsigned year,week,type;int valid,count;
 PortalCommitEntry entries[MAX_BOARD];
 unsigned known_rooms;int initial_effective[22],initial_empty[22];
} PortalCommitPlan;
static PortalCommitPlan commitment_plans[138];
static SRWLOCK commitment_lock=SRWLOCK_INIT;
static int portal_commit_scope(PortalCommitPlan *p,Rec team,U eval) {
 Rec f=context_ref(eval,6),s=f?reference(f,44):0;
 if(!f || !s){release(s);release(f);return 0;}
 p->franchise_table=q((U)f+0x10);p->franchise_handle=(U)f;p->franchise_row=row(f);
 p->team_table=q((U)team+0x10);p->team_row=row(team);
 p->year=scalar(s,2,0x100);p->week=scalar(s,4,0x100);p->type=scalar(s,5,0x108);
 release(s);release(f);return 1;
}
static void portal_commit_plan_store(const PortalChoice *pool,int n,Rec team,U eval,const char *site,const PortalQuality *rooms) {
 if(mode!=1 || faulted)return;
 unsigned tid=scalar(team,383,0x100);if(tid>=138)return;
 PortalCommitPlan plan={0};if(!portal_commit_scope(&plan,team,eval))return;
 if(plan.type!=6 || plan.week<2 || plan.week>6)return;
 if(rooms)for(int p=0;p<22;p++){
  plan.known_rooms|=1u<<p;plan.initial_effective[p]=rooms[p].count+rooms[p].hs_reserved;
  plan.initial_empty[p]=rooms[p].ideal-plan.initial_effective[p];
 }
 for(int j=0;j<n;j++)if(pool[j].selected && pool[j].slot>0) {
  if(plan.count>=MAX_BOARD){portal_fault("commit_plan_capacity");return;}
  Rec rec=(Rec)pool[j].rec;
  plan.entries[plan.count++]=(PortalCommitEntry){q((U)rec+0x10),row(rec),pool[j].pos,pool[j].slot,pool[j].round,pool[j].priority};
 }
 plan.valid=1;
 AcquireSRWLockExclusive(&commitment_lock);commitment_plans[tid]=plan;ReleaseSRWLockExclusive(&commitment_lock);
 log_line("PORTAL_COMMIT_PLAN,%s,%u,%u,%d",site,tid,plan.week,plan.count);
}
static int portal_commit_plan_matches(const PortalCommitPlan *p,const PortalCommitPlan *now) {
 /* The final signing reaction may advance the week after its last funding
    pass. Permit that one transition, never a different year/save/team. */
 return p->valid && p->franchise_table==now->franchise_table && p->franchise_row==now->franchise_row && p->franchise_handle==now->franchise_handle &&
  p->team_table==now->team_table && p->team_row==now->team_row &&
  p->year==now->year && p->type==6 && now->type==6 && now->week>=p->week && now->week<=p->week+1;
}
static int portal_commit_index(const PortalCommitPlan *plan,Rec recruit) {
 for(int j=0;j<plan->count;j++)if(plan->entries[j].table==q((U)recruit+0x10) && plan->entries[j].rid==row(recruit))return j;
 return -1;
}
/* Close, unlocked top-three races can reserve an opening. Final NSD uses
   its existing threshold-free eligibility: positive earned progress and
   first preference here, rather than the weekly commitment-score threshold. */
static int portal_commit_viable(Rec recruit,Rec target,Rec team,U eval,int deadline,unsigned *rank_out,PortalRoomIssue *optional,const PortalRoleProjection *projection) {
 PortalChoice p={.rec=(U)recruit,.existing=1};
 if(!portal_choice_race(&p,target,team,eval))return -1;
 if(p.stage>=5 || !p.offered || !p.race_ok || p.influence<=0 || p.leader<=0)return 0;
 unsigned tid=scalar(team,383,0x100),rank=1;int found=0;
 Rec top=array_field(recruit,13);if(!top)return -1;
 U n=array_count(top);if(n>64){release(top);return -1;}
 for(U j=0;j<n;j++) {
  Rec e=array_at(top,j);if(!e){release(top);return -1;}
  unsigned school=scalar(e,0,0x100),points=scalar(e,1,0x100);release(e);
  if(school==tid)found=1;else if(points>(unsigned)p.influence)rank++;
 }
 release(top);*rank_out=rank;
 if(!found && p.stage!=0)return 0;
 if(rank>3 || (int64_t)p.influence*4<(int64_t)p.leader*3)return 0;
 if(deadline && rank!=1)return 0;
 if(!native_recruit_eligible(eval,team,recruit))return 0;
 return !portal_projected_job_decision(recruit,team,eval,"PRIORITY_CHECK",optional,0,projection) && !faulted;
}
static int portal_own_primary(Rec recruit,Rec other,Rec team,U eval) {
 unsigned tid=scalar(team,383,0x100);PortalCommitPlan plan,now={0};
 if(tid>=138 || !portal_commit_scope(&now,team,eval))return 0;
 AcquireSRWLockShared(&commitment_lock);plan=commitment_plans[tid];ReleaseSRWLockShared(&commitment_lock);
 if(!portal_commit_plan_matches(&plan,&now))return 0;
 int a=portal_commit_index(&plan,recruit),b=portal_commit_index(&plan,other);
 return a>=0 && b>=0 && plan.entries[a].pos==plan.entries[b].pos && plan.entries[a].slot==plan.entries[b].slot &&
  plan.entries[a].round==1 && plan.entries[b].round>1;
}
static int portal_commit_room(PortalRoster *room,Rec team,Rec recruit,U eval,int pos,
                              const char *site,const char *reason,PortalRoomIssue *optional) {
 PortalRoomIssue local={0},*issue=optional?optional:&local;
 if(portal_rosters_collect(room,1,team,eval,pos,issue))return 1;
 portal_room_unavailable(issue,optional!=0,reason,site,scalar(team,383,0x100),row(recruit),pos);
 return 0;
}
#include "rc4_qb_pairs.inc"
static int portal_commitment_block_checked(Rec recruit,Rec team,U eval,const char *site,PortalRoomIssue *optional) {
 if(mode!=1 || faulted || !transfer_recruit(recruit) || scalar(recruit,9,0x108)>=5)return 0;
 Rec user=reference(team,407);if(user){release(user);return 0;}
 unsigned tid=scalar(team,383,0x100);if(tid>=138 || !portal_academy_allowed(recruit,tid))return 0;
 int pair_decision=rc4_pair_gate(recruit,team,eval,site,optional);
 if(pair_decision)return pair_decision<0?0:pair_decision;
 PortalCommitPlan plan,now={0};
 AcquireSRWLockExclusive(&commitment_lock);plan=commitment_plans[tid];ReleaseSRWLockExclusive(&commitment_lock);
 if(!plan.valid || !portal_commit_scope(&now,team,eval) || !portal_commit_plan_matches(&plan,&now))return 0;
 int own=portal_commit_index(&plan,recruit),pos=position(recruit),deadline=strncmp(site,"SIGN_",5)==0 || strncmp(site,"SELECT_",7)==0;
 if(pos<0 || pos>=POSITIONS)return 0;
 Rec own_player=reference(recruit,5);int own_ovr=own_player?(int)scalar(own_player,191,0x100):-1;release(own_player);
 int closed[129]={0},best[129];unsigned ranks[MAX_BOARD]={0};
 for(int k=0;k<129;k++)best[k]=-1;
 Rec targets=board_array(team);if(!targets)return 0;
 U n=array_count(targets);if(n>MAX_BOARD){release(targets);portal_fault("commit_board_bounds");return 0;}
 int error=0,cover_site=!strcmp(site,"SELECT_COVER_STARTER") || !strcmp(site,"SIGN_COVER_STARTER");
 U acquired_table[MAX_BOARD];unsigned acquired_row[MAX_BOARD];int acquired=0,identities=1;
 for(U j=0;j<n;j++) {
  Rec target=array_at(targets,j),r=target?reference(target,10):0;
  if(!target || !r){release(r);release(target);error=1;break;}
  int k=portal_commit_index(&plan,r);
  if(k>=0 && plan.entries[k].pos==pos) {
   PortalCommitEntry *e=&plan.entries[k];int slot=e->slot;
   if(slot<1 || slot>128){release(r);release(target);error=1;break;}
   unsigned stage=scalar(r,9,0x108);
   if(stage>=5) {
    int owner=-1,secured=0;
    if(stage==5)secured=portal_hard_owner(r,eval,&owner);
    else {
     Rec player=reference(r,5);
     if(player)secured=portal_signed_destination(r,player,&owner);
     release(player);
     if(!secured)secured=portal_published_owner(r,eval,&owner);
    }
    if(secured<0)error=1;
    if(secured>0 && owner==(int)tid){
     closed[slot]=1;
     if(cover_site){
      Rec person=reference(r,5);
      if(!person || acquired>=MAX_BOARD)identities=0;
      else{acquired_table[acquired]=q((U)person+0x10);acquired_row[acquired++]=row(person);}
      release(person);
     }
    }
   } else if(!portal_same_record(r,recruit)) {
    int viable=portal_commit_viable(r,target,team,eval,deadline,&ranks[k],optional,0);
    if(faulted || (optional && optional->source)){release(r);release(target);break;}
    if(viable<0)error=1;
    /* Do not let an older preference for an inferior fallback create a cycle
       with the material-upgrade capacity guard. Both gates use the same gap. */
    Rec player=reference(r,5);int other_ovr=player?(int)scalar(player,191,0x100):-1;release(player);
    int same_fallback=own>=0 && plan.entries[own].slot==slot && plan.entries[own].round>e->round;
    if(!same_fallback && own_ovr>=0 && other_ovr>=0 && own_ovr>=other_ovr+4)viable=0;
    if(viable>0 && (best[slot]<0 || e->round<plan.entries[best[slot]].round ||
       (e->round==plan.entries[best[slot]].round && e->priority<plan.entries[best[slot]].priority)))best[slot]=k;
   }
  }
  release(r);release(target);if(error || faulted)break;
 }
 release(targets);
 if(error){portal_fault("commit_plan_read");return 0;}if(faulted || (optional && optional->source))return 0;
 int blocker=-1,reason=0;
 if(own>=0) {
  PortalCommitEntry *e=&plan.entries[own];int slot=e->slot;
  if(slot<1 || slot>128){portal_fault("commit_plan_slot");return 0;}
  if(closed[slot]) {
   PortalRoster room;if(!portal_commit_room(&room,team,recruit,eval,pos,site,"commit_closed_room",optional))return 0;
   int reserved=0,claimed=0;for(int k=1;k<129;k++){claimed+=closed[k]!=0;reserved+=!closed[k] && best[k]>=0;}
   /* An alternate may move to a genuinely separate unclaimed quantity seat.
      The live decision already checked affordability and position quality.
      The same job is never paid for twice. */
   int holds[22]={0};test29_hs_reserved(team,eval,holds);
   int effective=room.count+holds[pos],available=room.ideal-effective;
   /* The board can publish a hard commit before the incoming count catches up.
      Bound the live count by distinct original vacancies minus visible claims.
      A newly vacated seat is credited only when the live count actually falls. */
   if(plan.known_rooms&(1u<<pos)){
    int released=plan.initial_effective[pos]-effective;
    int independent=plan.initial_empty[pos]-claimed+(released>0?released:0);
    if(available>independent)available=independent;
   }else available=0;
   int separate_starter=cover_site && !reserved && !holds[pos] && identities && acquired>0;
   /* Each hard/signed portal player occupying a recorded job must appear in
      the projection. A delayed publication cannot create a second purchase. */
   for(int i=0;i<acquired && separate_starter;i++){
    int seen=0;
    for(int j=0;j<room.count && !seen;j++)seen=room.players[j].portal &&
     room.players[j].table==acquired_table[i] && room.players[j].row==acquired_row[i];
    if(!seen)separate_starter=0;
   }
   if(available<=reserved && !separate_starter)reason=10;
   if(faulted || (optional && optional->source))return 0;
  }
  else if(best[slot]>=0) {
   int b=best[slot];PortalCommitEntry *better=&plan.entries[b];
   if(better->round<e->round || (better->round==e->round && better->priority<e->priority)){reason=9;blocker=b;}
  }
 } else {
  /* Native leftovers may use unreserved vacancies, but cannot consume the
     final place reserved for another opening's viable first choice. */
  PortalRoster room;if(!portal_commit_room(&room,team,recruit,eval,pos,site,"commit_room",optional))return 0;
  int holds[22]={0};test29_hs_reserved(team,eval,holds);
  int remaining=room.ideal-room.count-holds[pos],reserved=0;
  for(int s=1;s<129;s++)if(!closed[s] && best[s]>=0){reserved++;blocker=best[s];}
  if(reserved && remaining<=reserved)reason=9;
 }
 if(reason)log_line("PORTAL_COMMIT_DEFER,%s,%u,%u,%d,%d,%d,%u,%u",site,tid,row(recruit),pos,own>=0?plan.entries[own].slot:0,reason,blocker>=0?plan.entries[blocker].rid:0,blocker>=0?ranks[blocker]:0);
 return reason;
}
static int portal_commitment_block(Rec recruit,Rec team,U eval,const char *site) {
 return portal_commitment_block_checked(recruit,team,eval,site,0);
}
#ifdef DRI_EMULATION_TEST
__declspec(dllexport) void DriTestCommitPlan(const PortalChoice *pool,int n,Rec team,U eval){portal_commit_plan_store(pool,n,team,eval,"FIXTURE",0);}
__declspec(dllexport) int DriTestCommitBlock(Rec r,Rec team,U eval,int deadline){return portal_commitment_block(r,team,eval,deadline?"SIGN_FIXTURE":"WEEKLY");}
__declspec(dllexport) void DriTestCommitReset(void){memset(commitment_plans,0,sizeof(commitment_plans));}
#endif
