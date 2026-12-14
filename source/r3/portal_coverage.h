#ifndef DRI_PORTAL_COVERAGE_H
#define DRI_PORTAL_COVERAGE_H
#include <stdint.h>
#include <stdlib.h>

enum { PORTAL_COVER_SCHOOLS=138, PORTAL_COVER_REGULAR=1, PORTAL_COVER_WIDER=2, PORTAL_COVER_STARTER=3 };
static inline int portal_cover_window(int stars,int week) {
 /* Native stars are zero-based. */
 return stars>=3 && stars<=4 && week>=5 && week<=6;
}
static inline int portal_saved_bid(unsigned status,unsigned earned,unsigned paid,unsigned ask,unsigned previous) {
 /* A live target's NIL and progress belong to this save branch. Zero is a
    funded price only when it is the actual ask and progress survived a week. */
 return status>=2 && status<=4 && earned>0 && earned<=65535 && paid<=1023 && ask<=1023 &&
        (paid>0 || (!ask && previous>0 && previous<=65535));
}
typedef struct {int merit;unsigned char school,kind;} PortalCoverEdge;
typedef struct {
 unsigned rid;int index,stars,rating,count,school;
 PortalCoverEdge edge[PORTAL_COVER_SCHOOLS];
} PortalCoverCandidate;
static int portal_cover_order(const void *aa,const void *bb) {
 const PortalCoverCandidate *a=aa,*b=bb;
 if(a->stars!=b->stars)return b->stars-a->stars;
 if(a->count!=b->count)return a->count-b->count;
 if(a->rating!=b->rating)return b->rating-a->rating;
 return (a->rid>b->rid)-(a->rid<b->rid);
}
static int portal_cover_edge_order(const void *aa,const void *bb) {
 const PortalCoverEdge *a=aa,*b=bb;
 if(a->kind!=b->kind)return (int)a->kind-b->kind;
 if(a->merit!=b->merit)return (a->merit<b->merit)-(a->merit>b->merit);
 return (int)a->school-b->school;
}
/* One extra nomination per school in this forecast. Existing school jobs,
   counteroffers and the post-funding search keep their ordinary capacities.
   A displaced nominee must get a different school in the same successful path.
   Each school can be revisited at most once per search. */
static int portal_cover_assign(PortalCoverCandidate *pool,int candidate,int owner[PORTAL_COVER_SCHOOLS],
                               unsigned char seen[PORTAL_COVER_SCHOOLS]) {
 PortalCoverCandidate *p=pool+candidate;
 for(int occupied=0;occupied<=1;occupied++)for(int j=0;j<p->count;j++){
  int t=p->edge[j].school;
  if(seen[t] || (owner[t]>=0)!=occupied)continue;
  seen[t]=1;
  if(owner[t]<0 || portal_cover_assign(pool,owner[t],owner,seen)){
   owner[t]=candidate;p->school=t;return 1;
  }
 }
 return 0;
}
static inline int portal_cover_match(PortalCoverCandidate *pool,int count) {
 int owner[PORTAL_COVER_SCHOOLS],matched=0;
 for(int t=0;t<PORTAL_COVER_SCHOOLS;t++)owner[t]=-1;
 qsort(pool,(size_t)count,sizeof(*pool),portal_cover_order);
 for(int i=0;i<count;i++){
  pool[i].school=-1;qsort(pool[i].edge,(size_t)pool[i].count,sizeof(*pool[i].edge),portal_cover_edge_order);
  unsigned char seen[PORTAL_COVER_SCHOOLS]={0};
  if(matched<PORTAL_COVER_SCHOOLS && portal_cover_assign(pool,i,owner,seen))matched++;
 }
 return matched;
}
#endif
