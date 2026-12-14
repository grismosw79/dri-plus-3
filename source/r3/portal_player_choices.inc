/* Compare real scholarships using existing interest, the actual bid and the job.
   No school, score, stage or budget is changed by the comparison. */
static unsigned portal_role_offer_merit(Rec recruit,Rec team,unsigned interest,const PortalOfferRole *role) {
 Rec target=t36_target(team,recruit);
 int paid=target?(int)scalar(target,2,0x100):0,ask=target?(int)scalar(target,4,0x100):0;
 release(target);
 if(paid>1023 || ask>1023)return interest*100;
 return dri_player_offer_value(interest,role->role,role->late,role->playing_time,paid,ask);
}
static int portal_better_weekly_offer(Rec recruit,Rec team,U eval,const PortalOfferRole *own) {
 if(own->role<=1 || mode!=1 || faulted)return 0;
 Rec user=reference(team,407);int human=user!=0;release(user);if(human)return 0;
 if(!market29_portal.ready || !market29_portal_scope(team,eval))return 0;
 unsigned tid=scalar(team,383,0x100);
 Market29PortalRecruit *m=market29_portal_find(q((U)recruit+0x10),row(recruit));
 if(!m || !market29_portal_sum(m->pressure.firm,tid))return 0;
 Rec target=t36_target(team,recruit);PortalChoice bidder={.rec=(U)recruit,.existing=1};
 int live=target && portal_choice_race(&bidder,target,team,eval) && bidder.offered && bidder.influence>0;
 release(target);if(!live)return 0;
 unsigned own_value=portal_role_offer_merit(recruit,team,(unsigned)bidder.influence,own);
 unsigned best_tid=138,best=own_value;
 for(unsigned t=0;t<138 && !faulted;t++){
  if(t==tid || !market29_has(m->pressure.firm,t))continue;
  Rec other=portal_team_by_id(eval,t);if(!other)continue;
  Rec b=t36_target(other,recruit);unsigned mask=0;PortalChoice rival={.rec=(U)recruit,.existing=1};
  int ready=b && test31_productive_allocated(b,other,eval,&mask)>0 && portal_choice_race(&rival,b,other,eval) &&
   rival.offered && rival.race_ok && rival.commit_score>0 && rival.influence>=rival.commit_score &&
   native_recruit_eligible(eval,other,recruit) && !locked_out(recruit,other,eval);
  release(b);
  if(ready){
   PortalOfferRole role={0};PortalRoomIssue issue={0,-1,row(recruit)};
   if(!portal_job_decision(recruit,other,eval,"PLAYER_OFFER",&issue,&role) && !faulted && !issue.source && role.role>0 &&
      role.role<own->role && test29r2_portal_priority_checked(recruit,other,eval,"PLAYER_OFFER",&issue) && !issue.source){
    unsigned merit=portal_role_offer_merit(recruit,other,(unsigned)rival.influence,&role);
    if(merit>best){best=merit;best_tid=t;}
   }
   if(!faulted && portal_scheme_transient(issue.source)){
    int pending=portal_weekly_projection_issue(&issue,recruit,other,"PLAYER_OFFER");
    release(other);return pending;
   }
  }
  release(other);
 }
 if(faulted || best_tid==138)return 0;
 log_line("PORTAL_JOB_PLAYER_PREF,%u,%u,%u,%u,%u",row(recruit),tid,best_tid,own_value,best);
 return 22;
}
