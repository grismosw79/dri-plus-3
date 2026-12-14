/* Run the production pre-publication retry loop with a deterministic native
   signing service. The callback itself is exercised in the signing fixture. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t U;
typedef struct {U r13,rbp;} Registers;
typedef struct {U table;unsigned rid,team,checked;const char *source;int member;} PortalProjectionHold;
static int faulted,mode=1,passes,plan,open,held,finished,retry_logs;
static void portal_fault(const char *why){assert(!strcmp(why,"NSD_projection_unresolved"));faulted=1;}
static void r3_closed_recovery(U e,const char *where){(void)e;(void)where;}
static int portal_nsd_outstanding(PortalProjectionHold *f){
 if(held && f)*f=(PortalProjectionHold){1,4141,42,4141,"SCHEME_POSITION",1};
 return held;
}
static int test29r2_portal_pending(U eval,int *left,int *total){
 (void)eval;*total=5;*left=open;return open;
}
#define log_line(f,...) do{if(0)printf(f,__VA_ARGS__);if(!strcmp(f,"PORTAL_NSD_PROJECTION_COMPLETE,%d,%d,0"))finished++;if(!strcmp(f,"PORTAL_NSD_PROJECTION_FINAL_RETRY,%d,%d"))retry_logs++;}while(0)
static void portal_cover_unsigned(U eval){(void)eval;}
static void native_pass(void){
 passes++;
 if(plan==1 && passes==2){held=0;open--;}
 if(plan==3 && passes==1)open--;
 if(plan==4){held=0;open--;}
}
#include "projection_retry_body.inc"
static int run(int scenario,int unresolved,int count){
 plan=scenario;held=unresolved;open=count;passes=retry_logs=finished=faulted=0;
 Registers r={0};return test29r2_portal_retry(&r);
}
int main(void){
 /* A failed read on the sole remaining recruit still gets a second pass. */
 assert(run(1,1,1)==1 && passes==2 && retry_logs==1 && !faulted && finished==1);
 assert(run(2,1,1)==-1 && passes==2 && retry_logs==1 && faulted && !finished);
 assert(run(3,1,3)==-1 && passes==3 && retry_logs==1 && faulted && !finished);
 assert(run(2,0,3)==0 && passes==1 && !retry_logs && !faulted && finished==1);
 assert(run(4,0,3)==3 && passes==3 && !retry_logs && !faulted && finished==1);
 assert(run(2,1,0)==-1 && !passes && faulted && !finished);
 puts("PASS native finalizer progress, sole held recruit, one extra pass after a stall, persistent-read escalation before completion and ordinary no-progress behavior");
}
