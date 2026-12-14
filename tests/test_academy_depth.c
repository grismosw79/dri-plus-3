#include <assert.h>
#include <stdio.h>
#include "../source/roster/rm_policy.h"

enum { MISSOURI=54, NAVY=55, CORNER=16, FIRST_PENDING=165, ORIGINAL_CB=5583 };
enum { NORMAL_QUOTES, ALL_DENIED, ALL_EXPENSIVE, GATE_ERROR, ONE_CHEAPER };
typedef struct { int mode, bids[RM_PLAYERS], calls; } CaseQuotes;

static int live_quote(void *context,int player,int team,int *quote) {
 CaseQuotes *q=context;
 assert(team==NAVY && player>=0 && player<RM_PLAYERS);
 q->calls++;
 if(q->mode==GATE_ERROR)return -1;
 if(q->mode==ALL_DENIED || q->bids[player]<0)return 0;
 *quote=q->mode==ALL_EXPENSIVE?15:q->bids[player];
 return 1;
}

static int add_player(RMState *s,int id,int pos,int ovr,int year,int dev,int source,int destination) {
 int i=s->n++;
 assert(i<RM_PLAYERS);
 s->p[i]=(RMPlayer){.id=id,.pos=pos,.ovr=ovr,.year=year,.dev=dev,
                     .original=source,.team=-1,.next=-1,.pool=source==-1,.hs=source==-1};
 if(destination>=0)rm_link(s,i,destination);
 return i;
}

static int by_id(const RMState *s,int id) {
 for(int i=0;i<s->n;i++)if(s->p[i].id==id)return i;
 assert(0 && "fixture player missing");return -1;
}

static RMState *load_case(const char *plan,const char *offers,CaseQuotes *q) {
 RMState *s=calloc(1,sizeof(*s));
 assert(s);
 for(int p=0;p<RM_PLAYERS;p++)q->bids[p]=-1;
 for(int t=0;t<RM_TEAMS;t++)s->t[t].head=-1;
 s->gate=live_quote;s->ctx=q;
 char header[256];
 FILE *f=fopen(plan,"r");assert(f && fgets(header,sizeof(header),f));
 int ordinal,pid,src,dst,phase,role,pos,ovr,year,dev,price;
 while(fscanf(f,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",&ordinal,&pid,&src,&dst,
              &phase,&role,&pos,&ovr,&year,&dev,&price)==11){
  assert(ordinal==s->na+1 && s->na<RM_ACTIONS);
  int p=add_player(s,pid,pos,ovr,year,dev,src,dst);
  s->p[p].moved=1;
  s->a[s->na++]=(RMAction){p,src,dst,phase,role,price};
  if(dst>=0)s->t[dst].reserved+=price;
 }
 assert(feof(f) && s->na==273);fclose(f);
 f=fopen(offers,"r");assert(f && fgets(header,sizeof(header),f));
 int supply=0;
 while(fscanf(f,"%d,%d,%d,%d",&pid,&ovr,&dev,&price)==4){
  int p=add_player(s,pid,CORNER,ovr,0,dev,-1,-1);
  q->bids[p]=q->mode==ONE_CHEAPER && pid==5017?5:price;
  supply++;
 }
 assert(feof(f) && supply==21);fclose(f);
 s->committed=FIRST_PENDING;
 assert(s->p[s->a[FIRST_PENDING].player].id==ORIGINAL_CB);
 assert(rm_note_stale(s,s->a[FIRST_PENDING].player,NAVY)==1);
 s->t[NAVY].academy=1;s->t[NAVY].budget=1130;
 s->t[NAVY].config[CORNER]=(RMConfig){2,7,8,4};
 int serial=-1;
 /* Unlogged incumbents complete the two test rooms. Their exact depth charts
    at Encourage Transfers are unavailable. All 273 moves and 21 bids use the run. */
 while(s->t[NAVY].count<85)add_player(s,serial--,3,70,2,0,NAVY,NAVY);
 s->t[MISSOURI].budget=680;
 s->t[MISSOURI].config[13]=s->t[MISSOURI].config[15]=(RMConfig){1,2,3,1};
 s->t[MISSOURI].config[CORNER]=(RMConfig){1,2,5,1};
 add_player(s,serial--,13,79,2,0,MISSOURI,MISSOURI);
 add_player(s,serial--,15,76,2,0,MISSOURI,MISSOURI);
 add_player(s,serial--,CORNER,82,3,0,MISSOURI,MISSOURI);
 add_player(s,serial--,CORNER,60,1,0,MISSOURI,MISSOURI);
 while(s->t[MISSOURI].count<86)add_player(s,serial--,3,70,2,0,MISSOURI,MISSOURI);
 s->source_rank[by_id(s,1597)]=7;
 s->source_rank[by_id(s,1111)]=3;s->source_young_rank[by_id(s,1111)]=3;
 assert(s->t[NAVY].reserved==125 && s->t[MISSOURI].reserved==30);
 assert(rm_promises(s,MISSOURI));
 return s;
}

static void run_case(const char *plan,const char *offers,int mode,int block_first) {
 CaseQuotes q={.mode=mode};
 RMState *s=load_case(plan,offers,&q);
 if(block_first){
  int first=by_id(s,5156);
  assert(rm_note_stale(s,first,NAVY)==1 && rm_note_stale(s,first,NAVY)==2);
 }
 RMState *before=malloc(sizeof(*before));assert(before);memcpy(before,s,sizeof(*s));
 int result=rm_replace_academy_depth(s);
 if(mode==ALL_DENIED || mode==ALL_EXPENSIVE || mode==GATE_ERROR){
  assert(result==(mode==GATE_ERROR?-1:0));
  assert(!memcmp(s,before,sizeof(*s)));
 }else{
  int selected=mode==ONE_CHEAPER?5017:block_first?5751:5156;
  assert(result==1 && s->committed==FIRST_PENDING && s->na==273);
  int old=before->a[FIRST_PENDING].player,new_player=by_id(s,selected);
  RMAction new=s->a[FIRST_PENDING];
  assert(new.player==new_player && new.quote==(mode==ONE_CHEAPER?5:10));
  assert(new.src==-1 && new.dst==NAVY && new.phase==RM_ACADEMY_FLOOR && new.role==RM_HS_DEPTH);
  assert(s->p[old].team==-1 && !s->p[old].moved && s->p[new_player].team==NAVY && s->p[new_player].moved);
  for(int i=0;i<s->na;i++)if(i!=FIRST_PENDING)assert(!memcmp(&s->a[i],&before->a[i],sizeof(RMAction)));
  for(int t=0;t<RM_TEAMS;t++){
   assert(s->t[t].count==before->t[t].count);
   assert(s->t[t].reserved==before->t[t].reserved-(t==NAVY?10-new.quote:0));
  }
  assert(s->t[NAVY].count==85 && s->t[MISSOURI].count==86 && rm_promises(s,MISSOURI));
  assert(q.calls==(block_first?20:21));
 }
 free(before);free(s->stale_edges);free(s);
}

static void test_guards(const char *plan,const char *offers) {
 CaseQuotes q={0};RMState *s=load_case(plan,offers,&q);
 /* Ineligible decoys each have a lower bid and a higher rating. */
 for(int i=0;i<6;i++){
  int p=add_player(s,-200-i,i==0?3:CORNER,90,0,3,-1,-1);
  q.bids[p]=0;
  if(i==1)s->p[p].held=1;
  if(i==2)s->p[p].hs=2;
  if(i==3)s->p[p].moved=1;
  if(i==4)s->p[p].original=2;
  if(i==5)s->p[p].pool=0;
 }
 assert(rm_replace_academy_depth(s)==1 && s->p[s->a[FIRST_PENDING].player].id==5156 && q.calls==21);
 s->t[NAVY].academy=0;
 assert(rm_replace_academy_depth(s)==0);
 s->t[NAVY].academy=1;
 s->a[FIRST_PENDING].phase=RM_FLOOR;
 assert(rm_replace_academy_depth(s)==0);
 s->a[FIRST_PENDING].phase=RM_ACADEMY_FLOOR;
 s->t[NAVY].budget=s->t[NAVY].reserved-1;
 assert(rm_replace_academy_depth(s)==0);
 free(s->stale_edges);free(s);
}

static void test_rewind(const char *plan,const char *offers) {
 CaseQuotes q={0};RMState *s=load_case(plan,offers,&q);
 assert(rm_promises(s,MISSOURI));assert(rm_rewind_pending(s));
 int actual,failed=rm_failed_promise(s,MISSOURI,&actual);
 assert(failed>=0 && s->p[s->a[failed].player].id==1597);
 assert(s->a[failed].role==RM_ROTATION && actual>RM_ROTATION);
 assert(s->t[MISSOURI].budget-s->t[MISSOURI].reserved==650);
 free(s->stale_edges);free(s);
}

int main(int argc,char **argv) {
 assert(argc==3);
 for(int mode=NORMAL_QUOTES;mode<=ONE_CHEAPER;mode++)run_case(argv[1],argv[2],mode,0);
 run_case(argv[1],argv[2],NORMAL_QUOTES,1);
 test_guards(argv[1],argv[2]);test_rewind(argv[1],argv[2]);
 puts("8 academy roster cases passed");
 return 0;
}
