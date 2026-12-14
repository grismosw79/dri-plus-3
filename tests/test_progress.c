/* Portable concurrency fixture for the real recorder. Only the Windows API is
   replaced. The simulated game thread makes no calls while the sampler runs. */
#define _XOPEN_SOURCE 700
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
typedef int32_t LONG;
typedef uint32_t DWORD;
typedef uint64_t ULONGLONG;
typedef void *HANDLE,*PVOID,*PTP_CALLBACK_INSTANCE,*PTP_TIMER;
typedef void VOID;
typedef struct {DWORD dwLowDateTime,dwHighDateTime;} FILETIME;
typedef union {struct {uint32_t LowPart;int32_t HighPart;};int64_t QuadPart;} LARGE_INTEGER;
typedef struct {unsigned wYear,wMonth,wDay,wHour,wMinute,wSecond,wMilliseconds;} SYSTEMTIME;
typedef pthread_rwlock_t SRWLOCK;
#define SRWLOCK_INIT PTHREAD_RWLOCK_INITIALIZER
#define CALLBACK
#define TRUE 1
#define FALSE 0
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
enum {FILE_APPEND_DATA=1, FILE_SHARE_READ=2,FILE_SHARE_WRITE=4,OPEN_ALWAYS=1,FILE_ATTRIBUTE_NORMAL=0,THREAD_QUERY_LIMITED_INFORMATION=0};
#define AcquireSRWLockExclusive(l) ((void)pthread_rwlock_wrlock(l))
#define ReleaseSRWLockExclusive(l) ((void)pthread_rwlock_unlock(l))
#define AcquireSRWLockShared(l) ((void)pthread_rwlock_rdlock(l))
#define ReleaseSRWLockShared(l) ((void)pthread_rwlock_unlock(l))
#define TryAcquireSRWLockExclusive(l) (!pthread_rwlock_trywrlock(l))
static unsigned long long ticks;
static int fail_file,unavailable,armed;
static FILE *output;
typedef void (*TimerProc)(PTP_CALLBACK_INSTANCE,PVOID,PTP_TIMER);
static TimerProc tick;
static void log_line(const char *format,...){assert(strstr(format,"ROSTER_PROGRESS_UNAVAILABLE"));unavailable++;}
static void *GetCurrentProcess(void){return (void*)1;}
static void *GetCurrentThread(void){return (void*)2;}
static DWORD GetCurrentThreadId(void){return 20152;}
static DWORD GetCurrentProcessId(void){return 12292;}
static DWORD GetLastError(void){return 5;}
static DWORD DriDataFile(wchar_t *path,DWORD len){assert(len>32);wcscpy(path,L"C:\\Runtime\\test.dll");return (DWORD)wcslen(path);}
static void GetSystemTime(SYSTEMTIME *s){*s=(SYSTEMTIME){2026,12,3,19,0,0,0};}
static ULONGLONG GetTickCount64(void){return ticks;}
static void *CreateFileW(wchar_t *path,int access,int share,void *sa,int disposition,int flags,void *other){
 (void)access;(void)share;(void)sa;(void)disposition;(void)flags;(void)other;
 assert(wcsstr(path,L"RM18R22_Roster_Progress_")&&wcsstr(path,L"_12292_2031.txt"));
 return fail_file?INVALID_HANDLE_VALUE:output;
}
static int CloseHandle(void *h){(void)h;return 1;}
static int WriteFile(void *h,const void *b,DWORD n,DWORD *written,void *overlap){
 assert(h==output&&!overlap);*written=(DWORD)fwrite(b,1,n,output);return *written==n;
}
static void *CreateThreadpoolTimer(TimerProc callback,void *c,void *e){(void)c;(void)e;tick=callback;return (void*)3;}
static void SetThreadpoolTimer(void *timer,FILETIME *due,DWORD period,DWORD window){assert(timer==(void*)3&&!window);armed=due!=NULL;assert(!due||period==5000);}
static void WaitForThreadpoolTimerCallbacks(void *timer,int cancel){assert(timer==(void*)3&&cancel&&!armed);}
static void CloseThreadpoolTimer(void *timer){assert(timer==(void*)3&&!armed);}
static LONG InterlockedExchange(volatile LONG *p,LONG v){return __atomic_exchange_n(p,v,__ATOMIC_SEQ_CST);}
static int DuplicateHandle(void *p,void *t,void *dest,void **out,int access,int inherit,int flags){(void)p;(void)dest;(void)access;(void)inherit;(void)flags;*out=t;return 1;}
static int GetThreadTimes(void *thread,FILETIME *c,FILETIME *e,FILETIME *k,FILETIME *u){(void)c;(void)e;assert(thread==(void*)2);*k=(FILETIME){0,0};*u=(FILETIME){50000,0};return 1;}
#include "../source/roster/progress.inc"
static void *sample_on_other_thread(void *arg){(void)arg;assert(armed);tick(NULL,NULL,(void*)3);return NULL;}
static void sample(void){pthread_t other;ticks+=5000;assert(!pthread_create(&other,NULL,sample_on_other_thread,NULL));assert(!pthread_join(other,NULL));}
int main(void){
 output=tmpfile();assert(output);ticks=100;rm_progress_start(2031);
 rm_work("MATCH_FLOW",0,-1,-1,7,90);rm_augmentation(9);sample();
 RMGateProgress outer=rm_gate_enter(11212,129);
 rm_gate_stage("PLAYING_TIME_GRADE");dri_roster_progress_pt(1);sample();dri_roster_progress_pt(2);sample();
 RMGateProgress inner=rm_gate_enter(321,9);rm_gate_stage("ELIGIBILITY");sample();
 rm_gate_leave(inner,0);sample();dri_roster_progress_pt(0);rm_gate_stage("ROSTERED_NIL");sample();
 rm_gate_leave(outer,1);rm_progress_stop("PREP_APPLIED");assert(!armed&&!dri_roster_progress_tid);
 rewind(output);char buf[8192];size_t n=fread(buf,1,sizeof(buf)-1,output);buf[n]=0;
 assert(strstr(buf,"work=MATCH_FLOW")&&strstr(buf,"augment=9")&&strstr(buf,"gate=PLAYING_TIME_GRADE gate_pid=11212 gate_dst=129 gate_ms=5000 gate_depth=1 pt_lock=WAIT pt_depth=1"));
 assert(strstr(buf,"gate_ms=10000 gate_depth=1 pt_lock=HELD pt_depth=1")&&strstr(buf,"gate_pid=321 gate_dst=9 gate_ms=5000 gate_depth=2"));
 assert(strstr(buf,"gate_ms=20000 gate_depth=1 pt_lock=HELD pt_depth=1")&&strstr(buf,"gate=ROSTERED_NIL gate_pid=11212 gate_dst=129"));
 assert(strstr(buf,"PREP_APPLIED")&&strstr(buf,"gates_returned=2 last_pid=11212 last_dst=129 last_rc=1 gate=IDLE"));
 fclose(output);fail_file=1;rm_progress_start(2031);assert(unavailable==1&&!dri_roster_progress_tid&&!rm_progress_timer);
 puts("Independent progress recorder passed stalled grade, grade lock, nested gate, price, solver, shutdown and unavailable-file cases.");
}
