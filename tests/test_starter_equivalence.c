/* Compare the shortcut and the original full weighted assignment on the same
   lineups. Includes ties at slot boundaries, paired labels, injured players,
   zero jobs, absent candidates, and non-dominant kicking attributes. */
#include <assert.h>
#include <stdio.h>
#include "../source/roster/rm_policy.h"
static unsigned seed=17201;
static unsigned next_value(void){seed=1664525u*seed+1013904223u;return seed>>8;}
int main(void){
 unsigned checks=0,results[10]={0};
 for(int k=0;k<160;k++){
  RMState *s=calloc(1,sizeof(*s));assert(s);int t=0;s->t[t].head=-1;
  for(int pos=0;pos<RM_POS;pos++)s->t[t].config[pos]=(RMConfig){(int)(next_value()%4),4,7,1};
  for(int i=0;i<74;i++){
   int pos=i<44?i%22:(int)(next_value()%22);
   int ovr=k%4==0?74:k%4==1?(int)(next_value()%5)+68:(int)(next_value()%100);
   s->p[i]=(RMPlayer){.id=7000-i,.ovr=ovr,.original=1,.team=-1,.next=-1,.pos=pos,.year=(int)(next_value()%4),.dev=(int)(next_value()%4),.injured=(next_value()%6==0)};
   s->n++;s->source_rank[i]=s->source_young_rank[i]=8;
   for(int j=0;j<3;j++)s->kicking[i][j]=(int)(next_value()%100);
   if(i<72)rm_link(s,i,t);
  }
  for(int p=0;p<s->n;p++){
   s->starter_shape_ok[t]=0;int full=rm_role(s,p,t);
   s->starter_shape_ok[t]=1;int fast=rm_role(s,p,t);
   assert(fast==full && !s->fault);results[fast]++;checks++;
  }
  free(s);
 }
 assert(results[RM_STARTER] && results[RM_ROTATION] && results[RM_SUCCESSION] && results[RM_NO_ROLE]);
 printf("%u comparisons agree with the full chart assignment\n",checks);
}
