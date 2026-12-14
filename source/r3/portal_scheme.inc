/* School scheme targets are configuration. All roster membership, ownership,
   offers, NIL and reservations are still read from the current game state. */
typedef struct {U table;unsigned row;} PortalSchemeRecord;
typedef struct {
 uint64_t generation;
 U eval;
 PortalSchemeRecord team,config,offense,defense;
} PortalSchemeKey;
typedef struct {
 int valid;
 PortalSchemeKey key;
 int ideal[19],starters[19];
} PortalSchemeCopy;
static PortalSchemeCopy signing_schemes[138];
static SRWLOCK signing_scheme_lock=SRWLOCK_INIT;

static PortalSchemeRecord portal_scheme_record(Rec r) {
 return (PortalSchemeRecord){q((U)r+0x10),row(r)};
}
static int portal_scheme_same_record(PortalSchemeRecord a,PortalSchemeRecord b) {
 return a.table==b.table && a.row==b.row;
}
static int portal_scheme_same(const PortalSchemeKey *a,const PortalSchemeKey *b) {
 return a->generation==b->generation && a->eval==b->eval &&
  portal_scheme_same_record(a->team,b->team) && portal_scheme_same_record(a->config,b->config) &&
  portal_scheme_same_record(a->offense,b->offense) && portal_scheme_same_record(a->defense,b->defense);
}
static int portal_scheme_transient(const char *source) {
 return source && (!strcmp(source,"SCHEME") || !strcmp(source,"SCHEME_OFFENSE") ||
  !strcmp(source,"SCHEME_DEFENSE") || !strcmp(source,"SCHEME_POSITION"));
}
static int portal_scheme_read_once(Rec team,U eval,int deadline,int ideal[22],int starters[22],PortalRoomIssue *issue) {
 static const int fields[22]={5,2,1,9,8,4,3,0,6,7,3,6,1,4,5,7,0,2,8,1,6,4};
 int ok=0,missing=-1,total=0;
 unsigned holes=0,tid=scalar(team,383,0x100);
 int remember=deadline && tid<138 && mode==1 && portal_callback_generation!=0;
 Rec cfg=reference(team,64);
 Rec off=cfg?reference(cfg,5):0,def=cfg?reference(cfg,0):0;
 if(!cfg || !off || !def){portal_room_issue(issue,!cfg?"SCHEME":!off?"SCHEME_OFFENSE":"SCHEME_DEFENSE",-1);goto done;}
 PortalSchemeKey key={0};
 if(remember)key=(PortalSchemeKey){portal_callback_generation,eval,portal_scheme_record(team),
  portal_scheme_record(cfg),portal_scheme_record(off),portal_scheme_record(def)};
 for(int pos=0;pos<22;pos++) {
  Rec e=reference(pos<10?off:pos<19?def:cfg,fields[pos]);
  if(!e) {
   if(!remember || pos>=19){portal_room_issue(issue,"SCHEME_POSITION",pos);goto done;}
   if(missing<0)missing=pos;
   holes|=1u<<pos;continue;
  }
  int count=(int)scalar(e,2,0x100);
  int starts=(int)scalar(e,4,0x100)+(int)scalar(e,0,0x100);release(e);
  if(count<0 || count>30 || starts<0 || starts>11){portal_room_issue(issue,"SCHEME_LIMITS",pos);goto done;}
  ideal[pos]=count;starters[pos]=starts?starts:1;
 }
 if(holes) {
  AcquireSRWLockShared(&signing_scheme_lock);
  PortalSchemeCopy saved=signing_schemes[tid];
  ReleaseSRWLockShared(&signing_scheme_lock);
  int match=saved.valid && portal_scheme_same(&key,&saved.key);
  for(int p=0;p<19 && match;p++)if(!(holes&(1u<<p)) &&
    (saved.ideal[p]!=ideal[p] || saved.starters[p]!=starters[p]))match=0;
  if(!match){portal_room_issue(issue,"SCHEME_POSITION",missing);goto done;}
  for(int p=0;p<19;p++)if(holes&(1u<<p)){ideal[p]=saved.ideal[p];starters[p]=saved.starters[p];}
  log_line("PORTAL_SCHEME_RECOVER,%u,%d,%u,VERIFIED_SAME_SCHEME",tid,missing,holes);
 }
 for(int p=0;p<22;p++)total+=ideal[p];
 if(total<40 || total>110 || ideal[0]<1){portal_room_issue(issue,"SCHEME_TOTAL",total);goto done;}
 if(remember && !holes) {
  PortalSchemeCopy saved={.valid=1,.key=key};
  memcpy(saved.ideal,ideal,sizeof(saved.ideal));memcpy(saved.starters,starters,sizeof(saved.starters));
  AcquireSRWLockExclusive(&signing_scheme_lock);
  signing_schemes[tid]=saved;
  ReleaseSRWLockExclusive(&signing_scheme_lock);
 }
 ok=1;
done:
 release(def);release(off);release(cfg);return ok;
}
/* Reacquire the configuration and both groups together, after releasing every
   reference from the first read. Only a missing reference merits a retry. */
static int portal_scheme_read(Rec team,U eval,int deadline,int ideal[22],int starters[22],PortalRoomIssue *issue) {
 PortalRoomIssue first={0},again={0};
 if(portal_scheme_read_once(team,eval,deadline,ideal,starters,&first))return 1;
 if(!portal_scheme_transient(first.source))return portal_room_issue(issue,first.source,first.member);
 if(portal_scheme_read_once(team,eval,deadline,ideal,starters,&again)){
  log_line("PORTAL_SCHEME_REREAD_OK,%u,%s,%d",scalar(team,383,0x100),first.source,first.member);
  return 1;
 }
 return portal_room_issue(issue,again.source,again.member);
}
/* Used only after an ordinary one-room or class-quota scheme read failed. */
static int portal_scheme_recover(Rec team,U eval,int ideal[22],int starters[22],PortalRoomIssue *issue) {
 Rec f=context_ref(eval,6),season=f?reference(f,44):0;
 int deadline=season && scalar(season,5,0x108)==6 && scalar(season,4,0x100)==6;
 int ok=deadline && portal_ownership_scope(f) && portal_scheme_read(team,eval,1,ideal,starters,issue);
 release(season);release(f);return ok;
}
