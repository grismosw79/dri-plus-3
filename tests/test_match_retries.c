/* Compile with the planner include path for either revision. Print the exact
   action sequence, reservations, memberships and gate call order for diffing. */
#include <assert.h>
#include <stdio.h>
#include <time.h>
static int retries,flow_cycles;
#define RM_WORK(stage,phase,pid,dst,step,limit) do {if(!strcmp((stage),"MATCH_FLOW") && (step)>0)retries++;}while(0)
#define RM_AUGMENT(value) ((void)0)
#define RM_FLOW_CYCLE() (flow_cycles++)
#include "rm_policy.h"
typedef struct {unsigned hash;int total,salt;} Offers;
static int market(void *context,int p,int t,int *price){
 Offers *m=context;m->total++;m->hash=(m->hash^(unsigned)(p*203+t))*16777619u;
 *price=5+5*((p+3*t+m->salt)%3);return (p+t*7+m->salt)%11!=0;
}
static int add(RMState *s,int t,int pos,int id){
 int p=s->n++;RMPlayer *q=&s->p[p];q->id=id;q->original=t;q->team=-1;q->next=-1;
 q->pos=pos;q->ovr=58+id%29;q->dev=id%4;q->year=id%4;
 if(t>=0)rm_link(s,p,t);
 return p;
}
static void batch(int salt){
 RMState *s=calloc(1,sizeof(*s));assert(s);Offers market_state={2166136261u,0,salt};s->gate=market;s->ctx=&market_state;
 for(int t=0;t<RM_TEAMS;t++){
  s->t[t].head=-1;s->t[t].user=t>=5;s->t[t].budget=(int[]){10,15,20,30,40}[t%5];
  for(int pos=0;pos<RM_POS;pos++)s->t[t].config[pos]=(RMConfig){1,3,9,3};
  for(int k=0;k<80;k++)add(s,t,k%21,t*100+k);
  s->t[t].initial=s->t[t].count;
 }
 int c[24];for(int i=0;i<24;i++){c[i]=add(s,-1,1+(i%5),20000+i);s->p[c[i]].pool=1;s->p[c[i]].hs=1;}
 assert(rm_begin_quotes(s));int n=rm_match(s,c,24,RM_FLOOR);assert(!s->fault && n>0 && n<24);
 printf("case %d actions %d native_calls %d order %u\n",salt,n,market_state.total,market_state.hash);
 for(int i=0;i<n;i++){RMAction *a=&s->a[i];printf("action %d %d %d %d %d %d\n",s->p[a->player].id,a->src,a->dst,a->phase,a->role,a->quote);}
 for(int t=0;t<5;t++)printf("team %d count %d reserve %d\n",t,s->t[t].count,s->t[t].reserved);
 for(int i=0;i<24;i++)printf("candidate %d owner %d moved %d\n",i,s->p[c[i]].team,s->p[c[i]].moved);
 free(s->quotes);free(s);
}
int main(void){
 clock_t start=clock();for(int i=0;i<3;i++)batch(i);
 fprintf(stderr,"budget-retry workload: cpu_seconds=%.4f observed_retries=%d\n",(double)(clock()-start)/CLOCKS_PER_SEC,retries);
#ifdef CHECK_CYCLE
 assert(retries>0);
 RMFlow f={5,0,12,NULL,NULL};int head[5]={-1,-1,-1,-1,-1};RMFlowEdge edges[12];f.head=head;f.e=edges;
 rm_flow_add(&f,0,1,1,0);rm_flow_add(&f,1,2,1,-3);rm_flow_add(&f,2,3,1,1);rm_flow_add(&f,3,1,1,1);rm_flow_add(&f,3,4,1,0);
 assert(rm_flow_solve(&f,0,4)==-1 && flow_cycles==1);
 fprintf(stderr,"negative residual cycle detected before augmentation\n");
#else
 (void)flow_cycles;
#endif
}
