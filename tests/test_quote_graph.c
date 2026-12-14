#include <assert.h>
#include <stdio.h>
#include "rm_policy.h"
/* Captured candidate/school pairs with known native prices only. Costs and
   capacities below are controlled test inputs, independent of the game's
   missing 2031 role and final-plan data. */
typedef struct {int pid,team,price,p,edge;} Observed;
int main(int argc,char **argv){
 assert(argc==2);FILE *file=fopen(argv[1],"r");assert(file);
 Observed *quotes=calloc(6000,sizeof(*quotes));int index[65536]={0};int n=0,players=0,pid,src,dst,price;
 while(fscanf(file,"%d,%d,%d,%d",&pid,&src,&dst,&price)==4){
  assert(n<6000 && pid>=0 && pid<65536 && dst>=0 && dst<RM_TEAMS);
  if(!index[pid])index[pid]=++players;
  quotes[n++]=(Observed){pid,dst,price,index[pid],-1};
 }
 fclose(file);assert(n==5726 && players==1428);
 int base=1+players,sink=base+RM_TEAMS;
 for(int mode=0;mode<2;mode++){
  unsigned char *banned=calloc((size_t)n,1);assert(banned);
  for(int pass=0;pass<12;pass++){
   RMFlow graph={sink+1,0,2*(players+n+RM_TEAMS),NULL,NULL};
   graph.head=malloc((size_t)graph.n*sizeof(*graph.head));graph.e=malloc((size_t)graph.maxe*sizeof(*graph.e));assert(graph.head&&graph.e);
   for(int i=0;i<graph.n;i++)graph.head[i]=-1;
   for(int j=1;j<=players;j++)rm_flow_add(&graph,0,j,1,0);
   for(int t=0;t<RM_TEAMS;t++)rm_flow_add(&graph,base+t,sink,2+(t%7),0);
   for(int i=0;i<n;i++){
    Observed *q=&quotes[i];q->edge=-1;
    if(q->price<0||banned[i])continue;
    int64_t cost=mode?(int64_t)q->price*10000+q->team:q->team%3;
    q->edge=rm_flow_add(&graph,q->p,base+q->team,1,cost);assert(q->edge>=0);
   }
   int total=rm_flow_solve(&graph,0,sink);assert(total>0);
   int chosen=0,blocked=-1;
   for(int i=0;i<n;i++){
    Observed *q=&quotes[i];
    if(q->edge>=0 && !graph.e[q->edge].cap){
     printf("%d %d %d %d %d\n",mode,pass,q->pid,q->team,q->price);
     if(chosen++==pass%total)blocked=i;
    }
   }
   assert(chosen==total && blocked>=0);banned[blocked]=1;
   free(graph.e);free(graph.head);
  }
  free(banned);
 }
 free(quotes);
}
