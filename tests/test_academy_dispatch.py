"""Exercise the release's refresh loop with the game's per-move result stubbed."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent.parent
source = (root / "source/roster/native_actions.inc").read_text()
loop = source[source.index("static int rm_run_plan(void){"):source.index("static int rm_phase_team(U tp);")]
outcomes = next(line for line in source.splitlines() if line.startswith("enum { RM_REPRICE="))
stub = r'''
#define main policy_case_main
#include "tests/test_academy_depth.c"
#undef main
enum { ANOTHER_DECLINE, REPRICE, NO_REPLACEMENT, HARD_ERROR };
static RMState *rm_state;
static int rm_executed,capture_fault,attempts,refreshes,full_replans,stopped,scenario;
static char rm_first_tx_issue[128];
static const char *reason;
static void rm_abort(const char *why){stopped++;reason=why;}
static void log_line(const char *message,...){(void)message;}
static void rm_handoff_capacity_if_clean(void){}
static int mock_full_replan(RMState *s){assert(s==rm_state);full_replans++;return 0;}
#define rm_replan_remaining mock_full_replan
static int rm_plan_ready(int revision){
 refreshes++;
 assert(revision==refreshes && rm_state->na==273 && rm_state->committed==FIRST_PENDING);
 assert(rm_promises(rm_state,NAVY) && rm_promises(rm_state,MISSOURI));
 assert(rm_state->t[NAVY].reserved==125 && rm_state->t[MISSOURI].reserved==30);
 return 1;
}
static int rm_native_execute(RMAction *a,int ordinal){
 assert(ordinal==rm_executed+1);
 attempts++;
 if(attempts==1){
  assert(rm_state->p[a->player].id==ORIGINAL_CB);
  if(scenario==REPRICE)return RM_REPRICE;
  if(scenario==HARD_ERROR)return 0;
  return RM_DECLINED;
 }
 if(attempts==2 && scenario==ANOTHER_DECLINE){
  assert(rm_state->p[a->player].id==5156);
  ((CaseQuotes*)rm_state->ctx)->bids[a->player]=-1;
  return RM_DECLINED;
 }
 if(attempts==3 && scenario==ANOTHER_DECLINE)assert(rm_state->p[a->player].id==5751);
 return 1;
}
'''
main = r'''
int main(int argc,char **argv){
 assert(argc==3);
 for(scenario=ANOTHER_DECLINE;scenario<=HARD_ERROR;scenario++){
  CaseQuotes q={.mode=scenario==NO_REPLACEMENT?ALL_DENIED:NORMAL_QUOTES};
  rm_state=load_case(argv[1],argv[2],&q);
  free(rm_state->stale_edges);rm_state->stale_edges=NULL;
  attempts=refreshes=full_replans=stopped=0;rm_executed=FIRST_PENDING;reason=NULL;
  int completed=rm_run_plan();
  if(scenario==ANOTHER_DECLINE){
   assert(completed && !stopped && full_replans==0 && refreshes==2);
   assert(rm_executed==273 && rm_state->committed==273 && attempts==110);
  }else{
   assert(!completed && stopped==1 && refreshes==0 && rm_executed==FIRST_PENDING);
   assert(attempts==1 && rm_state->committed==FIRST_PENDING);
   if(scenario==HARD_ERROR)assert(!full_replans && !strcmp(reason,"TRANSACTION_OR_REQUALIFICATION_FAILED"));
   else assert(full_replans==1 && !strcmp(reason,"PENDING_PLAN_REFRESH_FAILED"));
  }
  free(rm_state->stale_edges);free(rm_state);
 }
 puts("4 refresh-loop cases passed");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    unit = work / "dispatch.c"
    unit.write_text(outcomes + "\n" + stub + loop + main)
    binary = work / "dispatch"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c17", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-function", "-Wno-misleading-indentation", "-I", str(root),
                    str(unit), "-o", str(binary)], check=True)
    subprocess.run([str(binary), str(root / "tests/fixtures/year2-roster-plan.csv"),
                    str(root / "tests/fixtures/year2-navy-cornerbacks.csv")], check=True)
