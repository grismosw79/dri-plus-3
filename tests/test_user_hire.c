/* Game-domain record fixtures for the production 3.1 filter and recovery path.
   Simulate the game database and dialog. Never open or write a dynasty save. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>
#include "../source/r3/car35_policy.h"

enum {MB_OK=0,MB_ICONWARNING=1,MB_SETFOREGROUND=2,MB_TOPMOST=4,IDOK=1,
      INVALID_HANDLE_VALUE=-1};
typedef int SRWLOCK;
#define SRWLOCK_INIT 0
static int TryAcquireSRWLockExclusive(SRWLOCK *l){if(*l)return 0;*l=1;return 1;}
static void ReleaseSRWLockExclusive(SRWLOCK *l){assert(*l);*l=0;}
static int mode=1,log_file=-1,retained,removed,alerts,exit_requests,dialog_result=IDOK;
typedef struct Record {
 int v[410],row;
 struct Record *ref[410],*list[8];size_t count;
} Record;
static Record module,jobs,job,home,target,coach,other,other_team,interests,unused;
static wchar_t message[700],title[100];
static int car35_get(void *r,unsigned f,int kind){(void)kind;return r?((Record*)r)->v[f]:-1;}
static unsigned car35_row(void *r){return r?(unsigned)((Record*)r)->row:0;}
static void *retain(Record *r){if(r)retained++;return r;}
static void *car35_retain_reference(void *r,unsigned f){return retain(r?((Record*)r)->ref[f]:NULL);}
static void car35_release_reference(void *r){if(r)assert(retained-->0);}
static int car35_same_record(void *a,void *b){return a && a==b;}
static void *car35_contract_array(void *r,unsigned f){return car35_retain_reference(r,f);}
static int car35_contract_count(void *r,size_t *n){if(!r)return 0;*n=((Record*)r)->count;return 1;}
static void *car35_contract_at(void *r,size_t i){return r && i<((Record*)r)->count?retain(((Record*)r)->list[i]):NULL;}
static size_t car35_remove_array_entry(void *r,size_t i){Record *a=r;assert(i<a->count);
 memmove(a->list+i,a->list+i+1,(a->count-i-1)*sizeof(*a->list));a->list[--a->count]=NULL;removed++;return i;}
static int car35_record_reference_present(void *r,unsigned f,int *out){if(!r)return 0;*out=((Record*)r)->ref[f]!=NULL;return 1;}
static void log_line(const char *fmt,...){(void)fmt;}
static void FlushFileBuffers(int f){(void)f;}
static int MessageBoxW(void *owner,const wchar_t *msg,const wchar_t *caption,unsigned flags){assert(!owner&&flags==7);wcscpy(message,msg);wcscpy(title,caption);alerts++;return dialog_result;}
static void ExitProcess(unsigned code){assert(code==0x44524904);exit_requests++;}
#include "../source/r3/car35_user_hire.inc"

static void reset(int role,int grade){
 Record *all[]={&module,&jobs,&job,&home,&target,&coach,&other,&other_team,&interests,&unused};
 assert(retained==0);for(size_t i=0;i<sizeof(all)/sizeof(all[0]);i++)memset(all[i],0,sizeof(Record));
 removed=alerts=exit_requests=0;mode=1;dialog_result=IDOK;
 module.ref[21]=&jobs;jobs.count=1;jobs.list[0]=&job;
 job.row=78;job.ref[4]=&interests;job.ref[10]=&target;job.v[2]=50;
 interests.list[0]=&other_team;interests.list[1]=&home;interests.count=2;
 home.v[383]=132;target.v[383]=57;home.ref[407]=&coach;
 home.ref[role==1?183:role==2?58:111]=&coach;
 coach.row=75;coach.v[0]=1;coach.v[8]=132;coach.v[12]=4;coach.v[16]=role;coach.v[17]=role;coach.v[112]=grade;
}
static void same_employment(int role){
 assert(home.ref[407]==&coach && home.ref[role==1?183:role==2?58:111]==&coach);
 assert(coach.v[8]==132 && job.v[2]==50 && target.ref[111]==NULL && retained==0);
}
static void saved_case(const char *file){
 FILE *f=fopen(file,"r");assert(f);char line[320],label[12],week[32];assert(fgets(line,sizeof(line),f));
 int role,prev,grade,status,source,owner,slot,active,filled,selected,interest,dest_slot,rows=0;
 while(fgets(line,sizeof(line),f)){
  assert(sscanf(line,"%11[^,],%31[^,],%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",label,week,&role,&prev,&grade,&status,&source,&owner,&slot,&active,&filled,&selected,&interest,&dest_slot)==14);
  reset(role,grade);coach.v[17]=prev;coach.v[12]=status;coach.v[8]=source;home.ref[407]=owner?&coach:NULL;home.ref[183]=slot?&coach:NULL;
  jobs.count=active;job.v[1]=filled;job.ref[9]=selected?&coach:NULL;interests.count=interest?2:1;
  target.ref[111]=dest_slot?&coach:&other;
  int stop=car35_check_selected_user_hire(&module,NULL,NULL);
  assert(removed==(rows==0));assert(stop==(rows==1));assert(exit_requests==(rows==1));
  assert(home.ref[407]==(owner?&coach:NULL) && home.ref[183]==(slot?&coach:NULL) && target.ref[111]==(dest_slot?&coach:&other));
  assert(coach.v[8]==source && job.v[2]==50 && retained==0);
  printf("PASS %s (%s), interest removed %d, checkpoint recovery %d, employment writes 0.\n",label,week,removed,stop);rows++;
 }
 assert(rows==3);fclose(f);
}
int main(int argc,char **argv){
 for(int role=1;role<=2;role++)for(int grade=5;grade<=8;grade++){
  reset(role,grade);car35_filter_open_jobs(&module,&target);car35_filter_open_jobs(&module,&target);
  assert(removed==(grade>6)&&interests.count==(grade>6?1u:2u)&&interests.list[0]==&other_team);
  assert(!alerts && coach.v[12]==4);same_employment(role);
  reset(role,grade);job.ref[9]=&coach;job.v[1]=1;coach.v[12]=6;interests.count=0;
  assert(car35_check_selected_user_hire(&module,&target,&coach)==(grade>6));
  assert(exit_requests==(grade>6) && alerts==(grade>6) && !removed);
  if(alerts)assert(wcsstr(message,L"CAROUSEL-004")&&wcsstr(message,L"before you accepted")&&wcsstr(title,L"3.1"));
  same_employment(role);
 }
 reset(1,7);assert(!car35_remove_current_interest(&job,&interests,0,&home) && !removed);
 car35_user_interest_lock=1;car35_filter_open_jobs(&module,&target);assert(!removed);car35_user_interest_lock=0;
 reset(1,7);car35_filter_open_jobs(&module,&unused);assert(!removed);
 mode=0;car35_filter_open_jobs(&module,&target);assert(!removed);
 mode=1;coach.v[0]=0;car35_filter_open_jobs(&module,&target);assert(!removed);
 reset(2,8);home.ref[58]=&other;car35_filter_open_jobs(&module,&target);assert(!removed);
 reset(1,7);job.v[6]=1;car35_filter_open_jobs(&module,&target);assert(!removed);
 reset(0,7);coach.v[17]=1;car35_filter_open_jobs(&module,&target);assert(!removed);
 reset(1,7);job.ref[9]=&other;car35_filter_open_jobs(&module,&target);assert(!removed);
 reset(1,7);job.v[1]=1;job.ref[9]=&coach;coach.v[12]=6;
 assert(!car35_check_selected_user_hire(&module,&unused,&coach));
 assert(!car35_check_selected_user_hire(&module,&target,&other));assert(!alerts);
 job.v[1]=0;assert(!car35_check_selected_user_hire(&module,NULL,NULL));assert(!alerts);
 job.v[1]=1;coach.v[12]=0;assert(!car35_check_selected_user_hire(&module,NULL,NULL));
 coach.v[12]=1;assert(!car35_check_selected_user_hire(&module,NULL,NULL));
 coach.v[12]=7;assert(car35_check_selected_user_hire(&module,NULL,NULL));assert(alerts==1);
 coach.v[0]=0;assert(!car35_check_selected_user_hire(&module,NULL,NULL));
 reset(1,7);job.ref[9]=&coach;job.v[1]=1;coach.v[12]=6;mode=0;
 assert(!car35_check_selected_user_hire(&module,NULL,NULL));assert(!alerts);
 mode=1;jobs.count=0;assert(!car35_check_selected_user_hire(&module,NULL,NULL));assert(!alerts);
 jobs.count=1;dialog_result=0;assert(car35_check_selected_user_hire(&module,NULL,NULL));assert(alerts==1&&!exit_requests);
 if(argc==2)saved_case(argv[1]);
 assert(retained==0);puts("PASS live-source application and pending-hire fixtures: OC/DC grade boundaries, CPU, incumbent HC, source ownership, wrong destination, renewal, duplicate, reload, no local offer and UI failure.");
}
