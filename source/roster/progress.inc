/* Independent enrollment progress recorder. The callback only reads a copied
   status and OS timing. It never touches game records or the roster logger. */
typedef struct {
 const char *stage;
 int pid,dst,depth,pt_depth,pt_state;
 ULONGLONG since;
} RMGateProgress;
typedef struct {
 const char *work;
 int year,phase,pid,dst,step,limit,augment,completed,last_pid,last_dst,last_rc;
 ULONGLONG start,work_since;
 RMGateProgress gate;
} RMProgress;

static RMProgress rm_progress;
static SRWLOCK rm_progress_lock=SRWLOCK_INIT,rm_progress_output=SRWLOCK_INIT;
static HANDLE rm_progress_file=INVALID_HANDLE_VALUE,rm_progress_thread;
static PTP_TIMER rm_progress_timer;
volatile LONG dri_roster_progress_tid;

static void rm_work(const char *stage,int phase,int pid,int dst,int step,int limit){
 if(!dri_roster_progress_tid)return;
 AcquireSRWLockExclusive(&rm_progress_lock);
 rm_progress.work=stage;rm_progress.phase=phase;rm_progress.pid=pid;rm_progress.dst=dst;
 rm_progress.step=step;rm_progress.limit=limit;rm_progress.augment=-1;rm_progress.work_since=GetTickCount64();
 ReleaseSRWLockExclusive(&rm_progress_lock);
}
static void rm_augmentation(int value){
 if(!dri_roster_progress_tid)return;
 AcquireSRWLockExclusive(&rm_progress_lock);rm_progress.augment=value;ReleaseSRWLockExclusive(&rm_progress_lock);
}
#define RM_WORK(stage,phase,pid,dst,step,limit) rm_work(stage,phase,pid,dst,step,limit)
#define RM_AUGMENT(value) rm_augmentation(value)
#define RM_FLOW_CYCLE() log_line("RM18R22 MATCH_NEGATIVE_RESIDUAL_CYCLE; planning stopped before accepting this match")

static RMGateProgress rm_gate_enter(int pid,int dst){
 RMGateProgress previous={0};if(!dri_roster_progress_tid)return previous;
 AcquireSRWLockExclusive(&rm_progress_lock);
 previous=rm_progress.gate;
 rm_progress.gate=(RMGateProgress){"BEFORE_SNAPSHOTS",pid,dst,previous.depth+1,0,0,GetTickCount64()};
 ReleaseSRWLockExclusive(&rm_progress_lock);return previous;
}
static void rm_gate_stage(const char *stage){
 if(!dri_roster_progress_tid)return;
 AcquireSRWLockExclusive(&rm_progress_lock);
 rm_progress.gate.stage=stage;rm_progress.gate.since=GetTickCount64();
 ReleaseSRWLockExclusive(&rm_progress_lock);
}
static void rm_gate_leave(RMGateProgress previous,int rc){
 if(!dri_roster_progress_tid)return;
 AcquireSRWLockExclusive(&rm_progress_lock);
 rm_progress.last_pid=rm_progress.gate.pid;rm_progress.last_dst=rm_progress.gate.dst;rm_progress.last_rc=rc;
 rm_progress.completed++;rm_progress.gate=previous;
 ReleaseSRWLockExclusive(&rm_progress_lock);
}
/* The grade module calls this only on the observed game thread. WAIT is set
   before the existing grade lock; HELD is set only after acquisition. */
void dri_roster_progress_pt(int state){
 AcquireSRWLockExclusive(&rm_progress_lock);
 if(rm_progress.gate.depth){
  RMGateProgress *gate=&rm_progress.gate;
  if(state==1)gate->pt_depth++;
  if(!state && gate->pt_depth)gate->pt_depth--;
  gate->pt_state=state?state:(gate->pt_depth?2:0);
 }
 ReleaseSRWLockExclusive(&rm_progress_lock);
}
static ULONGLONG rm_filetime_value(FILETIME ft){
 return ((ULONGLONG)ft.dwHighDateTime<<32)|ft.dwLowDateTime;
}
static void rm_progress_write(const char *event){
 if(!TryAcquireSRWLockExclusive(&rm_progress_output))return;
 RMProgress s;
 AcquireSRWLockShared(&rm_progress_lock);s=rm_progress;ReleaseSRWLockShared(&rm_progress_lock);
 FILETIME c,e,k,u;long long cpu=-1;
 if(rm_progress_thread && GetThreadTimes(rm_progress_thread,&c,&e,&k,&u))
  cpu=(long long)((rm_filetime_value(k)+rm_filetime_value(u))/10000);
 ULONGLONG now=GetTickCount64();SYSTEMTIME utc;GetSystemTime(&utc);
 char line[840];DWORD written;
 int n=snprintf(line,sizeof(line),
   "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ %s build=3.0.22.11 year=%d tid=%lu elapsed_ms=%llu worker_cpu_ms=%lld work=%s work_ms=%llu phase=%d player=%d team=%d step=%d limit=%d augment=%d gates_returned=%d last_pid=%d last_dst=%d last_rc=%d gate=%s gate_pid=%d gate_dst=%d gate_ms=%llu gate_depth=%d pt_lock=%s pt_depth=%d\r\n",
   utc.wYear,utc.wMonth,utc.wDay,utc.wHour,utc.wMinute,utc.wSecond,utc.wMilliseconds,event,s.year,
   (unsigned long)dri_roster_progress_tid,(unsigned long long)(now-s.start),cpu,s.work,(unsigned long long)(now-s.work_since),
   s.phase,s.pid,s.dst,s.step,s.limit,s.augment,s.completed,s.last_pid,s.last_dst,s.last_rc,
   s.gate.depth?s.gate.stage:"IDLE",s.gate.depth?s.gate.pid:-1,s.gate.depth?s.gate.dst:-1,
   (unsigned long long)(s.gate.depth?now-s.gate.since:0),s.gate.depth,
   s.gate.pt_state==1?"WAIT":s.gate.pt_state==2?"HELD":"IDLE",s.gate.pt_depth);
 if(n>0 && (size_t)n<sizeof(line))WriteFile(rm_progress_file,line,(DWORD)n,&written,NULL);
 ReleaseSRWLockExclusive(&rm_progress_output);
}
static VOID CALLBACK rm_progress_tick(PTP_CALLBACK_INSTANCE instance,PVOID context,PTP_TIMER timer){
 (void)instance;(void)context;(void)timer;rm_progress_write("SAMPLE");
}
static void rm_progress_start(int year){
 wchar_t path[32768];DWORD n=DriDataFile(path,32000);
 if(!n||n>=32000)goto unavailable;
 while(n && path[n-1]!=L'\\')n--;
 SYSTEMTIME t;GetSystemTime(&t);
 swprintf(path+n,32768-n,L"RM18R22_Roster_Progress_%04u%02u%02u_%02u%02u%02u_%lu_%d.txt",
          t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,(unsigned long)GetCurrentProcessId(),year);
 rm_progress_file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(rm_progress_file==INVALID_HANDLE_VALUE)goto unavailable;
 rm_progress_timer=CreateThreadpoolTimer(rm_progress_tick,NULL,NULL);
 if(!rm_progress_timer){CloseHandle(rm_progress_file);rm_progress_file=INVALID_HANDLE_VALUE;goto unavailable;}
 rm_progress_thread=NULL;
 DuplicateHandle(GetCurrentProcess(),GetCurrentThread(),GetCurrentProcess(),&rm_progress_thread,THREAD_QUERY_LIMITED_INFORMATION,FALSE,0);
 rm_progress=(RMProgress){0};rm_progress.year=year;
 rm_progress.last_pid=rm_progress.last_dst=rm_progress.last_rc=-1;rm_progress.start=GetTickCount64();
 InterlockedExchange(&dri_roster_progress_tid,(LONG)GetCurrentThreadId());
 rm_work("COLLECT",-1,-1,-1,0,0);rm_progress_write("BEGIN");
 LARGE_INTEGER due;due.QuadPart=-50000000;FILETIME first={due.LowPart,(DWORD)due.HighPart};
 SetThreadpoolTimer(rm_progress_timer,&first,5000,0);
 return;
unavailable:
 log_line("RM18R22 ROSTER_PROGRESS_UNAVAILABLE year=%d winerr=%lu",year,(unsigned long)GetLastError());
}
static void rm_progress_stop(const char *event){
 if(!rm_progress_timer)return;
 SetThreadpoolTimer(rm_progress_timer,NULL,0,0);
 WaitForThreadpoolTimerCallbacks(rm_progress_timer,TRUE);CloseThreadpoolTimer(rm_progress_timer);rm_progress_timer=NULL;
 rm_progress_write(event);InterlockedExchange(&dri_roster_progress_tid,0);
 if(rm_progress_thread)CloseHandle(rm_progress_thread);
 CloseHandle(rm_progress_file);rm_progress_thread=NULL;rm_progress_file=INVALID_HANDLE_VALUE;
}
