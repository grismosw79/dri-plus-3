/* Only consider real native candidates after the ordinary forecasts are known.
   Matching spends no resources. School funding will recheck each nomination. */
static void portal_cover_forecast(Market29PortalSchool *schools,U eval,unsigned week) {
 int n=0,cost[2]={hs28_recovery_cost(eval,0),hs28_recovery_cost(eval,1)};
 if(!rc4.window || !portal_cover_window(3,(int)week) || cost[0]<=0 || cost[1]<=0)return;
 for(int i=0;i<market29_portal.count;i++){
  Market29PortalRecruit *m=market29_portal.recruits+i;
  if(portal_cover_window(m->stars,(int)week) && !market30_count(m->pressure.firm))m->cover_index=++n;
 }
 /* Keep all high-star players ahead of routine late depth work, even when
    an originally firm destination loses its primary during native funding. */
 if(!n){
  for(int i=0;i<market29_portal.count;i++)if(portal_cover_window(market29_portal.recruits[i].stars,(int)week))
   market29_portal.cover_order[market29_portal.cover_count++]=i;
  return;
 }
 PortalCoverCandidate *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(size_t)n*sizeof(*c));
 if(!c){log_line("PORTAL_COVER_MARKET,%u,%d,0,FORECAST_MEMORY",week,n);return;}
 for(int i=0;i<market29_portal.count;i++){
  Market29PortalRecruit *m=market29_portal.recruits+i;
  if(m->cover_index)c[m->cover_index-1]=(PortalCoverCandidate){.index=i,.rid=m->rid,.stars=m->stars,.rating=m->raw_ovr};
 }
 for(unsigned t=0;t<138;t++){
  Market29PortalSchool *s=schools+t;
  if(!s->team || !s->capacity || portal_academy(t))continue;
  unsigned claim[22]={0};int claims[22]={0};
  for(int j=0;j<s->n;j++){
   PortalChoice *p=s->pool+j;
   if(p->selected && p->round==1 && p->offered && dri_portal_competitive(p)){claim[p->pos]=p->rid;claims[p->pos]++;}
  }
  for(int j=0;j<s->n;j++){
   PortalChoice *p=s->pool+j;
   Market29PortalRecruit *m=market29_portal_find(q(p->rec+0x10),p->rid);
   if(!m || !m->cover_index || !p->race_ok || p->native_base<=0 ||
      (!p->existing && s->board_count>=MAX_BOARD) ||
      (!p->offered && market30_count(m->pressure.protected_offer)>=market30_limit(1)) ||
      (!market29_has(m->pressure.active,t) && s->cover_hours<cost[!!p->offered]) ||
      (claims[p->pos] && (claims[p->pos]>1 || claim[p->pos]!=p->rid)))continue;
   DriPortalJob job;PortalQuality *room=s->rooms+p->pos;
   int kind=dri_next_job(room,s->prestige,&job) && dri_job_fits(&job,p->ovr)?PORTAL_COVER_REGULAR:
            dri_placement_for(room,s->prestige,p->ovr,p->raw_ovr,2,&job);
   if(!kind || !dri_cover_pitch(room,s->prestige,p->ovr,job.rank))continue;
   PortalCoverCandidate *entry=&c[m->cover_index-1];
   entry->edge[entry->count++]=(PortalCoverEdge){p->native_base+p->influence,(unsigned char)t,(unsigned char)kind};
  }
 }
 int matched=portal_cover_match(c,n);
 for(int k=0;k<n;k++){
  PortalCoverCandidate *entry=c+k;Market29PortalRecruit *m=market29_portal.recruits+entry->index;
  market29_portal.cover_order[market29_portal.cover_count++]=entry->index;
  if(entry->school<0)continue;
  unsigned tid=(unsigned)entry->school;Market29PortalSchool *s=schools+tid;
  m->cover_team=(int)tid+1;market29_bit(m->recovery_primary,tid,1);
  for(int j=0;j<s->n;j++){
   PortalChoice *p=s->pool+j;Market29PortalRecruit *other=market29_portal_find(q(p->rec+0x10),p->rid);
   if(!other)continue;
   market29_bit(other->pressure.planned,tid,0);market29_bit(other->pressure.primary,tid,0);
   if(other==m){p->placement=2;p->coverage_priority=p->cover_nominee=1;}
  }
  dri_portal_order(s->pool,s->n,s->capacity,s->rooms,s->prestige);market29_portal_propose(s,eval);
  log_line("PORTAL_COVER_NOMINATION,%u,%u,%u,%d,%d",week,m->rid,tid,entry->count,market29_has(m->pressure.primary,tid));
 }
 for(int i=0;i<market29_portal.count;i++){
  Market29PortalRecruit *m=market29_portal.recruits+i;
  if(!m->cover_index && portal_cover_window(m->stars,(int)week))market29_portal.cover_order[market29_portal.cover_count++]=i;
 }
 log_line("PORTAL_COVER_MARKET,%u,%d,%d",week,n,matched);
 HeapFree(GetProcessHeap(),0,c);
}
