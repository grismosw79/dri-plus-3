#ifndef DRI_PORTAL_JOBS_H
#define DRI_PORTAL_JOBS_H
#include "portal_policy.h"
#include "portal_role_bands.h"
#include "portal_coverage.h"

enum { DRI_PORTAL_ROSTER_TARGET = 85 };
typedef struct {
 int rank, role, minimum, deficit, ordinal, quantity;
} DriPortalJob;

static int dri_job_role(const PortalQuality *q,int rank) {
 return rank<=q->starters?1:rank<=dri_portal_useful_depth(q)?2:3;
}
static int dri_job_role_rank(const PortalQuality *q,int candidate) {
 int i=0;
 while(i<q->count && q->rating[i]>=candidate)i++;
 return i+1;
}
static int dri_job_gap(const PortalQuality *q,int prestige) {
 int useful=dri_portal_useful_depth(q),tier=dri_group(prestige);
 for(int i=0;i<useful;i++) {
  if(i>=q->count && q->hs_reserved)break;
  int floor=dri_quality_floor[tier][q->pos][i];
  if(floor && (i>=q->count || (!q->incoming[i] && q->rating[i]*4<floor)))return i+1;
 }
 return 0;
}
/* Returners and signed HS establish the original quantity. Portal arrivals,
   including instant commits, consume those same seats on every reconstruction.
   Near the roster target, fill the most important rotation hole first. */
static int dri_job_quota(const PortalQuality *q,int prestige) {
 int empty=q->ideal-q->base_count-q->hs_reserved;
 if(empty<=0)return 1; /* one genuine quality repair, if still needed */
 /* A depleted returning two-deep can genuinely need two contributors even
    when there is only one count vacancy. Reconstruct this from the original
    room so the first arrival cannot manufacture or erase that second claim. */
 if(empty==1 && dri_portal_useful_depth(q)>=2 && !q->hs_reserved){
  int base_rank=0,weak=0,group=dri_group(prestige);
  for(int i=0;i<q->count && base_rank<2;i++)if(!q->incoming[i]){
   int floor=dri_quality_floor[group][q->pos][base_rank++];
   weak+=floor>0 && floor-q->rating[i]*4>=24;
  }
  if(weak==2)return 2;
 }
 if(q->job_team_base<DRI_PORTAL_ROSTER_TARGET-5 || empty==1)return empty;
 int shortage=dri_portal_useful_depth(q)-q->base_count-q->hs_reserved;
 if(q->pos==1 && shortage<2)shortage=2;
 if(shortage<1)shortage=1;
 return empty<shortage?empty:shortage;
}
static int dri_job_depth_rank(const PortalQuality *q,int ordinal) {
 int rank=q->count+1;
 /* An ordinary first receiver/TE/QB depth purchase can compete in the
    rotation. Subsequent purchases address genuinely deeper seats. */
 if(ordinal==1 && q->pos==4 && rank>3)rank=3;
 if(ordinal==1 && q->pos==0 && rank>3)rank=3;
 if(rank>q->ideal)rank=q->ideal;
 return rank<1?1:rank>22?22:rank;
}
static int dri_next_job(const PortalQuality *q,int prestige,DriPortalJob *job) {
 /* Encourage Transfers enforces the season roster size. Until then an
    opening depends on this position and the players already secured. */
 if(q->pos<0 || q->pos>=22 || q->ideal<=0 || q->count<0 || q->count>=192)return 0;
 int added=q->count-q->base_count;
 if(added<0 || added>=dri_job_quota(q,prestige))return 0;
 int quantity=q->count+q->hs_reserved<q->ideal;
 int gap=dri_job_gap(q,prestige);
 if(!quantity && !gap)return 0;
 int rank=gap?gap:dri_job_depth_rank(q,added+1);
 int current=rank<=q->count?q->rating[rank-1]:0;
 int floor=dri_quality_floor[dri_group(prestige)][q->pos][rank-1];
 int minimum=gap?current+3:0;
 if(!quantity && minimum<(floor+3)/4-2)minimum=(floor+3)/4-2;
 *job=(DriPortalJob){rank,dri_job_role(q,rank),minimum,gap?floor-4*current:0,added+1,quantity};
 return 1;
}
/* For uncovered transfers: a spare quantity seat can be used after normal
   priorities. One optional rotation place can only exist before a portal
   arrival at that position, inside the roster and existing admission limits. */
static int dri_placement_job(const PortalQuality *q,int prestige,int projected,int raw,DriPortalJob *job) {
 if(q->pos<0 || q->pos>=22 || q->ideal<=0 || q->count>=192 ||
    dri_quality_block_candidate(q,prestige,projected,raw))return 0;
 int added=q->count-q->base_count;
 if(added<0)return 0;
 int quantity=q->count+q->hs_reserved<q->ideal;
 int rank=quantity?dri_job_depth_rank(q,added+1):dri_portal_quality_depth_rank(q,prestige,projected);
 if(!quantity && (added || q->hs_reserved || !rank ||
    q->count>=dri_portal_normal_cap(q)))return 0;
 *job=(DriPortalJob){rank,dri_job_role(q,rank),0,0,added+1,quantity};
 return 1;
}
static int dri_job_fits(const DriPortalJob *job,int estimate) {
 return job->quantity || estimate>=job->minimum;
}
/* A separate starting place at a multi-starter position. The player at
   the edge of the starting unit must be a returning incumbent. Preserve
   every secured starter, outstanding HS job, and single-starter protection. */
static int dri_cover_starter(const PortalQuality *q,int prestige,int projected,int raw,DriPortalJob *job) {
 if(q->pos<1 || q->pos>18 || q->starters<2 || q->starters>22 || q->starters>q->ideal ||
    q->count<q->starters || q->count>=192 || q->hs_reserved ||
    dri_quality_block_candidate(q,prestige,projected,raw))return 0;
 int added=q->count-q->base_count,holes=q->ideal>q->base_count?q->ideal-q->base_count:0;
 if(added<0 || added>=q->starters || added>=holes+2)return 0;
 int marginal=q->starters-1,rank=dri_job_role_rank(q,projected);
 if(rank>q->starters || q->incoming[marginal] || dri_portal_hs_at_rating(q,q->rating[marginal]) ||
    !dri_portal_seat_upgrade(q,prestige,projected,raw,marginal))return 0;
 int floor=dri_quality_floor[dri_group(prestige)][q->pos][rank-1];
 if(!floor || projected*4<floor)return 0;
 *job=(DriPortalJob){rank,1,dri_portal_upgrade_minimum(q,prestige,marginal),0,added+1,0};
 return 1;
}
static inline int dri_placement_for(const PortalQuality *q,int prestige,int projected,int raw,int access,DriPortalJob *job) {
 if(access && dri_placement_job(q,prestige,projected,raw,job))return PORTAL_COVER_WIDER;
 if(access>=2 && dri_cover_starter(q,prestige,projected,raw,job))return PORTAL_COVER_STARTER;
 return 0;
}
/* The calibrated target and upper quartile describe a plausible job. Keep
   every legal candidate positive so weak markets and adjacent roles work. */
static int dri_job_fit(const PortalQuality *q,int prestige,int rank,int candidate) {
 if(rank<1 || rank>22 || rank<=q->starters)return 100;
 int tier=dri_group(prestige),floor=dri_quality_floor[tier][q->pos][rank-1];
 DriRoleBand band=dri_role_bands[tier][q->pos][rank-1];
 if(!floor || !band.upper)return 100;
 int above=candidate-(band.upper+3)/4-2;
 int below=(floor+3)/4-candidate-2;
 int actual=dri_job_role_rank(q,candidate);
 int penalty=above>0?above*7:below>0?below*4:0;
 if(above>0 && actual<rank){
  int jump=rank-actual;
  penalty+=(jump>3?3:jump)*6;
 }
 return penalty>=88?12:100-penalty;
}
/* Schools may have an ordinary deep vacancy even when this transfer would
   lead the starting unit. Extra late attention must match the job on offer.
   Use the existing role fit for meaningful rotation places. */
static inline int dri_cover_pitch(const PortalQuality *room,int prestige,int projected,int job_rank) {
 int actual=dri_job_role_rank(room,projected);
 if(job_rank<1 || job_rank>22)return 0;
 if(actual>room->starters || job_rank<=room->starters || job_rank-actual<3)return 1;
 return job_rank<=dri_portal_useful_depth(room) && dri_job_fit(room,prestige,job_rank,projected)>=55;
}
static unsigned dri_player_offer_value(unsigned interest,int role,int late,int playing_time,int paid,int ask) {
 /* Compare existing offers. Keep a sole eligible offer winnable, even at
    zero earned points, and never write this comparison back as influence. */
 int snap=role==1?100:role==2?94:88;
 if(role>1 && late)snap-=role==2?3:6;
 if(role>1 && playing_time)snap-=role==2?4:8;
 int pay=paid/25;if(pay>12)pay=12;
 if(ask>0)pay+=paid>=ask?4:(4*paid/ask);
 return interest*(unsigned)(snap+pay);
}
#endif
