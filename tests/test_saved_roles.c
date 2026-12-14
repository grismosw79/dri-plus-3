#include <assert.h>
#include <stdio.h>
#include <time.h>
#include "rm_policy.h"
#ifndef RM_SAVED_QUOTE_ROWS
#define RM_SAVED_QUOTE_ROWS 5726
#endif
/* Compare role decisions on the saved PLV roster and the subset of captured
   2031 queries whose players had the recorded source in that earlier save. */
typedef struct {int player,answer,price,calls;} FocusQuote;
static int focused_offer(void *ctx,int player,int team,int *price){
 FocusQuote *q=ctx;assert(player==q->player && team==129);q->calls++;*price=q->price;return q->answer;
}
int main(int argc,char **argv){
 assert(argc==4);RMState *s=calloc(1,sizeof(*s));assert(s);
 int ids[65536];for(int i=0;i<65536;i++)ids[i]=-1;
 for(int t=0;t<RM_TEAMS;t++)s->t[t].head=-1;
 FILE *cfg=fopen(argv[1],"r");assert(cfg);
 int team,pos,a,b,c,d;int cfg_count=0;
 while(fscanf(cfg,"%d,%d,%d,%d,%d,%d",&team,&pos,&a,&b,&c,&d)==6){
  assert(team>=0&&team<RM_TEAMS&&pos>=0&&pos<RM_POS);s->t[team].config[pos]=(RMConfig){a,b,c,d};cfg_count++;
 }
 fclose(cfg);assert(cfg_count==RM_TEAMS*RM_POS);
 FILE *ros=fopen(argv[2],"r");assert(ros);
 int id,ovr,dev,year,inj,user,kp,ka,aw;
 while(fscanf(ros,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",&team,&id,&pos,&ovr,&dev,&year,&inj,&user,&kp,&ka,&aw)==11){
  assert(id>=0 && (id>=65536 || ids[id]<0) && pos>=0 && pos<RM_POS);
  int i=s->n++;assert(i<RM_PLAYERS);if(id<65536)ids[id]=i;
  s->p[i]=(RMPlayer){.id=id,.original=team,.team=-1,.pos=pos,.ovr=ovr,.dev=dev,.year=year,.injured=inj,.user=user,.next=-1};
  s->kicking[i][0]=kp;s->kicking[i][1]=ka;s->kicking[i][2]=aw;rm_link(s,i,team);
 }
 fclose(ros);
 rm_protect(s);assert(!s->fault);
 clock_t start=clock();for(int i=0;i<s->n;i++)printf("home %d %d\n",s->p[i].id,rm_role(s,i,s->p[i].original));
 FILE *queries=fopen(argv[3],"r");assert(queries);int src,dst,price,matched=0,rows=0;
 while(fscanf(queries,"%d,%d,%d,%d",&id,&src,&dst,&price)==4){
  rows++;assert(id>=0&&id<65536);int i=ids[id];if(i<0||s->p[i].original!=src)continue;
  assert(rm_unlink(s,i,src));rm_link(s,i,dst);
  printf("visit %d %d %d %d\n",id,dst,price,rm_role(s,i,dst));matched++;
  assert(rm_unlink(s,i,dst));rm_link(s,i,src);
 }
 fclose(queries);assert(!s->fault && rows==RM_SAVED_QUOTE_ROWS);
 /* The stopped pair has no observed price. Exercise its normal role and quote
    paths with labelled model answers, independent of the historical matrix. */
 int fowler=ids[11212];assert(fowler>=0 && s->p[fowler].team==137 && s->p[fowler].pos==8);
 assert(rm_unlink(s,fowler,137));rm_link(s,fowler,129);
 printf("unpriced role-only 11212 129 %d\n",rm_role(s,fowler,129));
 assert(rm_unlink(s,fowler,129));rm_link(s,fowler,137);
 for(int scenario=0;scenario<4;scenario++){
  FocusQuote mock={fowler,scenario<2?1:scenario==2?0:-1,scenario==1?25:scenario==3?-1:0,0};
  s->gate=focused_offer;s->ctx=&mock;s->fault=0;assert(rm_begin_quotes(s));
  int expected=scenario<2?mock.price:-1;
  assert(rm_quote(s,fowler,129)==expected && rm_quote(s,fowler,129)==expected);
  assert(mock.calls==1 && s->fault==(scenario==3));
  free(s->quotes);s->quotes=NULL;
 }
 fprintf(stderr,"saved_roles=%d queries_with_matching_source=%d out_of=%d cpu_seconds=%.4f\n",s->n,matched,rows,(double)(clock()-start)/CLOCKS_PER_SEC);
 free(s);
}
