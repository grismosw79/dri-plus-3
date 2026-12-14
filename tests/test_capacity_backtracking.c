/* Exercise the production displacement search at depths 0-3, with donors
   shared by competing players, non-head roster members and committed moves.
   Identical executables, apart from their include path, compare every byte
   of modeled state, all cached prices, and the ordered native gate calls. */
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <time.h>
static unsigned visits;
#define RM_WORK(stage,phase,pid,dst,step,limit) ((void)(!strcmp(stage,"CAPACITY_SEARCH") && ++visits))
#define RM_AUGMENT(value) ((void)0)
#define RM_FLOW_CYCLE() ((void)0)
#include "rm_policy.h"
typedef struct {int tag[RM_PLAYERS],mode,hosts,pricecase;unsigned calls;uint64_t trace;} Market;
static uint64_t digest(uint64_t h,const void *data,size_t n){
 const unsigned char *p=data;while(n--){h^=*p++;h*=UINT64_C(1099511628211);}return h;
}
static int market_gate(void *ctx,int p,int t,int *quote){
 Market *m=ctx;int tag=m->tag[p];int input[]={p,t};m->calls++;m->trace=digest(m->trace,input,sizeof(input));
 *quote=m->pricecase?10*(1+((tag+t)%4)):0;
 if(t==55 && m->mode==6 && tag==1){*quote=-1;return -1;}
 if(m->mode==0 || m->mode==5)return t<55;
 if(m->mode==1)return t==55;
 if(t==55)return tag==m->mode-1;
 if(t<20||t>=20+m->hosts)return 0;
 if(m->mode==6)return t==20;
 if(m->mode==7)return (t+tag)%3!=0;
 return t==20+tag;
}
static int add(RMState *s,int t,int pos,int ovr,int tag,Market *m){
 int i=s->n++;assert(i<RM_PLAYERS);
 s->p[i]=(RMPlayer){.id=1000+i,.original=t,.team=-1,.next=-1,.pos=pos,.ovr=ovr,.dev=1,.year=3};
 m->tag[i]=tag;rm_link(s,i,t);return i;
}
static double seconds;
static int deepest,failed,successful,faulted;
static void run(int mode,int depth,int variant,int hosts){
 RMState *s=calloc(1,sizeof(*s));Market *m=calloc(1,sizeof(*m));assert(s&&m);
 m->trace=UINT64_C(14695981039346656037);m->mode=mode;m->hosts=hosts;m->pricecase=variant%2;
 s->gate=market_gate;s->ctx=m;int prior[22],placed[22];
 for(int t=0;t<RM_TEAMS;t++){
  s->t[t].head=-1;s->t[t].user=1;s->t[t].budget=70;s->t[t].prestige=t%11;
  for(int pos=0;pos<RM_POS;pos++)s->t[t].config[pos]=(RMConfig){pos==21?0:1,3,8,1};
 }
 for(int t=0;t<4;t++){s->t[t].user=0;for(int k=0;k<94;k++)add(s,t,1+k%18,65+k%18,-1,m);}
 for(int t=0;t<hosts;t++){int team=20+t;s->t[team].user=0;
  for(int k=0;k<89;k++)add(s,team,k==0?0:1+k%18,k==0?56:65+k%20,-1,m);
 }
 s->t[55].user=0;for(int k=0;k<85;k++)add(s,55,k==0?0:1+k%18,k==0?48:65+k%20,-1,m);
 int p=add(s,0,0,83,0,m);
 for(int i=0;i<hosts;i++){prior[i]=(i+variant)%4;placed[i]=add(s,prior[i],0,80+i%4,i+1,m);}
 for(int k=0;k<4;k++)add(s,k,3,65,-1,m);
 if(variant&2){assert(rm_unlink(s,p,0));rm_link(s,p,0);}
 for(int t=0;t<RM_TEAMS;t++)s->t[t].initial=s->t[t].count;
 rm_protect(s);assert(!s->fault);
 for(int i=0;i<hosts;i++){
  int x=placed[i],dest=20+i;int cost=m->pricecase?10*(1+((i+1+dest)%4)):0;
  assert(rm_unlink(s,x,prior[i]));rm_link(s,x,dest);s->p[x].moved=1;s->t[dest].reserved=cost;
  s->a[s->na++]=(RMAction){x,prior[i],dest,RM_CAPACITY,RM_STARTER,cost};
  if(i%2==variant%2){int other=s->p[x].next;assert(rm_unlink(s,other,dest));rm_link(s,other,dest);}
 }
 s->committed=variant/4;
 if(mode==5)s->t[55].budget=0;
 if(mode==6)s->committed=0;
 s->a[s->na]=(RMAction){777,-1,137,RM_FLOOR,RM_HS_DEPTH,33}; /* Inactive slot to restore. */
 assert(rm_begin_quotes(s));size_t quote_count=(size_t)s->n*RM_TEAMS;
 if(variant==3){s->stale_edges=calloc((quote_count+3)/4,1);assert(s->stale_edges);rm_note_stale(s,p,20);rm_note_stale(s,p,20);}
 unsigned char path[RM_ACTIONS]={0};
 clock_t began=clock();int ok=rm_capacity_home(s,p,-1,RM_SUCCESSION,depth,path);seconds+=(double)(clock()-began)/CLOCKS_PER_SEC;
 if(ok)successful++;else if(s->fault)faulted++;else failed++;
 if(ok && mode==4 && depth==3 && s->p[placed[2]].team==55)deepest++;
 uint64_t hash=UINT64_C(14695981039346656037);
 int *quotes=s->quotes;unsigned char *stale=s->stale_edges;s->quotes=NULL;s->stale_edges=NULL;s->ctx=NULL;s->gate=NULL;
 hash=digest(hash,s,sizeof(*s));hash=digest(hash,quotes,quote_count*sizeof(*quotes));hash=digest(hash,path,sizeof(path));
 printf("%d %d %d %d %d %d %u %016" PRIx64 " %016" PRIx64 "\n",mode,depth,variant,hosts,ok,s->fault,m->calls,m->trace,hash);
 free(quotes);free(stale);free(s);free(m);
}
int main(void){
 for(int mode=0;mode<8;mode++)for(int v=0;v<5;v++)for(int depth=0;depth<=3;depth++)run(mode,depth,v,4+v%2);
 run(0,3,0,10);
 assert(deepest && successful && failed && faulted);
 fprintf(stderr,"capacity cases=161 visited_markers=%u succeeded=%d declined=%d faults=%d three_displacements=%d cpu_seconds=%.4f state_bytes=%zu\n",visits,successful,failed,faulted,deepest,seconds,sizeof(RMState));
}
