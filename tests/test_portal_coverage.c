#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/r3/portal_coverage.h"

static void add(PortalCoverCandidate *c,int school,int kind,int merit) {
 assert(c->count<PORTAL_COVER_SCHOOLS);
 c->edge[c->count++]=(PortalCoverEdge){merit,(unsigned char)school,(unsigned char)kind};
}
int main(int argc,char **argv) {
 if(argc==2 && !strcmp(argv[1],"bids")){
  unsigned status,earned,paid,ask,previous;
  while(scanf("%u%u%u%u%u",&status,&earned,&paid,&ask,&previous)==5)
   printf("%d\n",portal_saved_bid(status,earned,paid,ask,previous));
  return !feof(stdin);
 }
 if(argc==2 && !strcmp(argv[1],"match")){
  int n;assert(scanf("%d",&n)==1 && n>0 && n<12000);
  PortalCoverCandidate *c=calloc((size_t)n,sizeof(*c));assert(c);
  for(int i=0;i<n;i++){
   int edges;assert(scanf("%u%d%d%d",&c[i].rid,&c[i].stars,&c[i].rating,&edges)==4);
   for(int j=0;j<edges;j++){int team,kind,merit;assert(scanf("%d%d%d",&team,&kind,&merit)==3);add(c+i,team,kind,merit);}
  }
  portal_cover_match(c,n);
  for(int i=0;i<n;i++)printf("%u %d\n",c[i].rid,c[i].school);
  free(c);return 0;
 }
 assert(!portal_cover_window(2,6) && !portal_cover_window(3,4) && portal_cover_window(3,5) &&
        portal_cover_window(4,6) && !portal_cover_window(5,6) && !portal_cover_window(3,7));
 assert(portal_saved_bid(2,29,80,80,29) && portal_saved_bid(2,8,10,85,1));
 assert(!portal_saved_bid(2,10,0,85,10) && !portal_saved_bid(1,12,100,100,12));
 assert(!portal_saved_bid(2,0,100,100,2) && !portal_saved_bid(2,10,0,0,0));
 assert(portal_saved_bid(2,10,0,0,9) && !portal_saved_bid(2,10,1024,0,1));
 PortalCoverCandidate c[4]={{.rid=1,.stars=4},{.rid=2,.stars=3},{.rid=3,.stars=3},{.rid=4,.stars=3}};
 add(c,17,1,90);add(c,18,1,30);add(c+1,17,1,100);add(c+2,17,1,110);
 assert(portal_cover_match(c,4)==2);
 for(int i=0;i<4;i++)if(c[i].rid==1)assert(c[i].school==18);
 PortalCoverCandidate *stress=calloc(139,sizeof(*stress));assert(stress);
 for(int i=0;i<139;i++){stress[i].rid=(unsigned)i;for(int t=0;t<138;t++)add(stress+i,t,1,t*i);}
 assert(portal_cover_match(stress,139)==138);
 unsigned char assigned[138]={0};for(int i=0;i<139;i++)if(stress[i].school>=0)assert(!assigned[stress[i].school]++);
 free(stress);
 puts("PASS live window, paid versus dormant board, zero ask with earned prior progress, scarce partner reassignment, offer collision and bounded 139-player market");
}
