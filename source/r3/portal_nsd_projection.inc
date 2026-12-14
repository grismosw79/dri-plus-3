/* A missing live scheme is an undecided offer. Preserve the candidate's
   scholarships until the native deadline retries can compare the entire set. */
typedef struct {
 U table;unsigned rid,team,checked;
 const char *source;int member;
} PortalProjectionHold;
static PortalProjectionHold projection_holds[12000]; /* maximum native portal pool */
static int projection_hold_count;
static void portal_nsd_hold_reset_locked(void){projection_hold_count=0;}
static int portal_nsd_hold_index(U table,unsigned rid) {
 int i=0;
 for(;i<projection_hold_count;i++)if(projection_holds[i].table==table && projection_holds[i].rid==rid)break;
 return i;
}
static int portal_nsd_is_held(Rec r) {
 U table=q((U)r+0x10);unsigned rid=row(r);
 AcquireSRWLockShared(&ownership_lock);
 int held=portal_nsd_hold_index(table,rid)<projection_hold_count;
 ReleaseSRWLockShared(&ownership_lock);return held;
}
static void portal_nsd_hold(Rec r,unsigned team,const PortalRoomIssue *issue) {
 U table=q((U)r+0x10);unsigned rid=row(r);int overflow=0,changed=0;
 AcquireSRWLockExclusive(&ownership_lock);
 int i=portal_nsd_hold_index(table,rid);
 if(issue){
  if(i>=12000 || portal_callback_generation!=portal_scope_generation)overflow=1;
  else{
   changed=i==projection_hold_count;
   if(changed)projection_hold_count++;
   projection_holds[i]=(PortalProjectionHold){table,rid,team,issue->checked_rid,issue->source,issue->member};
  }
 }else if(i<projection_hold_count){
  changed=1;projection_holds[i]=projection_holds[--projection_hold_count];
 }
 ReleaseSRWLockExclusive(&ownership_lock);
 if(overflow){portal_fault("NSD_projection_scope_or_bounds");return;}
 if(changed && issue)log_line("PORTAL_NSD_PROJECTION_HELD,%u,%u,%u,%s,%d,ALL_OFFERS_PRESERVED",
  rid,team,issue->checked_rid,issue->source,issue->member);
 if(changed && !issue)log_line("PORTAL_NSD_PROJECTION_RESOLVED,%u",rid);
}
static int portal_nsd_outstanding(PortalProjectionHold *first) {
 AcquireSRWLockShared(&ownership_lock);
 int n=projection_hold_count;
 if(n && first)*first=projection_holds[0];
 ReleaseSRWLockShared(&ownership_lock);return n;
}
static int portal_commitment_block_checked(Rec recruit,Rec team,U eval,const char *site,PortalRoomIssue *optional);
static int test29r1_capacity_block_checked(Rec recruit,Rec team,U eval,const char *site,PortalRoomIssue *optional);

/* -1 holds every offer on this recruit. Other returns preserve the existing
   separate eligibility, job and pair-priority reasons used by native pruning. */
static int portal_nsd_portal_offer(Rec recruit,Rec team,U eval,PortalOfferRole *role,
                                  int *gate,int *pair,int *keep,PortalRoomIssue *issue) {
 unsigned rid=row(recruit),tid=scalar(team,383,0x100);
 for(int attempt=0;attempt<2;attempt++){
  *issue=(PortalRoomIssue){0,-1,rid};*role=(PortalOfferRole){0};*pair=0;
  *gate=portal_job_decision(recruit,team,eval,"NSD_OFFER",issue,role);
  int eligible=0;
  if(!issue->source && !*gate && !faulted)eligible=native_recruit_eligible(eval,team,recruit);
  if(eligible && !faulted)*pair=portal_commitment_block_checked(recruit,team,eval,role->coverage_starter?"SELECT_COVER_STARTER":"SELECT_NSD",issue);
  if(eligible && !*pair && !faulted && !issue->source)
   *pair=test29r1_capacity_block_checked(recruit,team,eval,"SELECT_NSD",issue);
  if(faulted || !issue->source)return eligible;
  int transient=portal_scheme_transient(issue->source);
  if(!transient && attempt){
   portal_room_unavailable(issue,0,"role_projection","NSD_OFFER",tid,rid,position(recruit));return 0;
  }
  if(transient && !eligible && !native_recruit_eligible(eval,team,recruit)){
   if(faulted)return 0;
   /* Its native ineligibility settles this comparison; a missing room does
      not prove that its scholarship should be withdrawn. */
   *keep=1;
   log_line("PORTAL_NSD_PROJECTION_NATIVE_INELIGIBLE,%u,%u,%s,%d,OFFER_PRESERVED",rid,tid,issue->source,issue->member);
   return 0;
  }
  if(faulted)return 0;
  if(!attempt)log_line("PORTAL_NSD_PROJECTION_RETRY,%u,%u,%u,%s,%d",rid,tid,issue->checked_rid,issue->source,issue->member);
 }
 return -1;
}
