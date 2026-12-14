/* Each trial may move the candidate p and one previous arrival x. Removing
   either from its original list rewrites that member, its predecessor link
   and its team's head/count. Inserting at the front touches only the new
   team's head/count. rm_edge restores each destination before returning but
   can leave p at the front of its source list. After a failed recursive call
   the child has already restored its own members and teams in exact order.
   Native quote cache entries remain shared across trials as previously. */
typedef struct {
 int player,team,next,moved;
 int *original_link;
} RMCapacityMember;
typedef struct {
 RMTeam *team;
 int head,count,reserved;
} RMCapacityTeam;

static int rm_capacity_member(RMState *s,int index,RMCapacityMember *snapshot){
 RMPlayer *player=&s->p[index];
 *snapshot=(RMCapacityMember){index,player->team,player->next,player->moved,NULL};
 if(player->team==-1)return 1;
 if(player->team<0 || player->team>=RM_TEAMS){s->fault=1;return 0;}
 int *link=&s->t[player->team].head;
 for(int walked=0;*link!=index;walked++){
  if(*link<0 || *link>=s->n || walked>=s->n){s->fault=1;return 0;}
  link=&s->p[*link].next;
 }
 snapshot->original_link=link;return 1;
}
static void rm_restore_capacity_member(RMState *s,const RMCapacityMember *snapshot){
 RMPlayer *player=&s->p[snapshot->player];
 player->team=snapshot->team;player->next=snapshot->next;player->moved=snapshot->moved;
 if(snapshot->original_link)*snapshot->original_link=snapshot->player;
}
static RMCapacityTeam rm_capacity_team(RMState *s,int id){
 if(id<0)return (RMCapacityTeam){0};
 RMTeam *team=&s->t[id];
 return (RMCapacityTeam){team,team->head,team->count,team->reserved};
}
static void rm_restore_capacity_team(const RMCapacityTeam *snapshot){
 if(!snapshot->team)return;
 snapshot->team->head=snapshot->head;snapshot->team->count=snapshot->count;
 snapshot->team->reserved=snapshot->reserved;
}

/* Direct placements and displacements are considered in the existing order.
   Every displaced player still needs an equal or better role, native approval
   and an affordable price. Nothing in this search changes a live roster. */
static int rm_capacity_home(RMState *s,int p,int action,int maxrole,int depth,unsigned char *path){
 RM_WORK("CAPACITY_SEARCH",RM_CAPACITY,s->p[p].id,-1,depth,s->na);
 RMCapacityMember candidate;
 if(!rm_capacity_member(s,p,&candidate))return 0;
 const RMCapacityTeam source=rm_capacity_team(s,candidate.team);
 int best=-1,best_role=0,best_quote=0;
 int64_t best_cost=INT64_MAX;
 for(int t=0;t<RM_TEAMS && !s->fault;t++){
  int role,quote;
  if(!rm_edge(s,p,t,RM_CAPACITY,&role,&quote) || role>maxrole)continue;
  int64_t cost=role*1000000+(10-s->t[t].prestige)*10000+(s->t[t].count<85?0:1000)+t;
  if(cost<best_cost){best=t;best_role=role;best_quote=quote;best_cost=cost;}
 }
 if(s->fault)return 0;
 if(best>=0){
  if(candidate.team>=0)rm_unlink(s,p,candidate.team);
  rm_link(s,p,best);s->p[p].moved=1;s->t[best].reserved+=best_quote;
  if(action<0){
   if(s->na==RM_ACTIONS){s->fault=1;return 0;}
   action=s->na++;
  }
  s->a[action]=(RMAction){p,s->p[p].original,best,RM_CAPACITY,best_role,best_quote};
  return 1;
 }
 rm_restore_capacity_member(s,&candidate);
 rm_restore_capacity_team(&source);
 if(!depth)return 0;
 const int count=s->na;
 const int slot=action<0?count:action;
 for(int a=s->committed;a<count && !s->fault;a++){
  const RMAction old=s->a[a];int x=old.player,dst=old.dst;
  if(path[a] || a==action || old.phase!=RM_CAPACITY || dst<0 || dst==s->p[p].original ||
     (s->t[dst].count<90 && rm_unit(s->p[x].pos)!=rm_unit(s->p[p].pos)))continue;
  if(old.src<0 || old.src>=RM_TEAMS || s->p[x].team!=dst){s->fault=1;return 0;}
  RMCapacityMember displaced;
  if(!rm_capacity_member(s,x,&displaced))return 0;
  const RMCapacityTeam target=rm_capacity_team(s,dst),home=rm_capacity_team(s,old.src);
  const RMAction previous=slot<RM_ACTIONS?s->a[slot]:(RMAction){0};
  path[a]=1;
  rm_unlink(s,x,dst);rm_link(s,x,old.src);s->p[x].moved=0;
  s->t[dst].reserved-=old.quote;s->a[a].dst=-1;
  int role,quote;
  if(rm_edge(s,p,dst,RM_CAPACITY,&role,&quote) && role<=maxrole){
   if(action<0){
    if(count==RM_ACTIONS){s->fault=1;break;}
    s->na++;
   }
   if(candidate.team>=0)rm_unlink(s,p,candidate.team);
   rm_link(s,p,dst);s->p[p].moved=1;s->t[dst].reserved+=quote;
   s->a[slot]=(RMAction){p,s->p[p].original,dst,RM_CAPACITY,role,quote};
   if(rm_capacity_home(s,x,a,old.role,depth-1,path)){path[a]=0;return 1;}
  }
  path[a]=0;
  if(!s->fault){
   rm_restore_capacity_member(s,&candidate);rm_restore_capacity_member(s,&displaced);
   rm_restore_capacity_team(&source);rm_restore_capacity_team(&target);rm_restore_capacity_team(&home);
   s->na=count;s->a[a]=old;
   if(slot<RM_ACTIONS)s->a[slot]=previous;
  }
  RM_WORK("CAPACITY_SEARCH",RM_CAPACITY,s->p[p].id,-1,depth,s->na);
 }
 return 0;
}

#ifndef RM_CAPACITY_BEGIN
#define RM_CAPACITY_BEGIN() UINT64_C(0)
#define RM_CAPACITY_END(start) ((void)(start))
#endif
static int rm_capacity_candidate(RMState *s,int p){
 unsigned char path[RM_ACTIONS]={0};
 uint64_t start=RM_CAPACITY_BEGIN();
 int found=rm_capacity_home(s,p,-1,RM_SUCCESSION,3,path);
 RM_CAPACITY_END(start);
 return found;
}
