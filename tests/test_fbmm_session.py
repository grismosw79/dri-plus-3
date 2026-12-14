"""Exercise the FBMM adapter and session monitor with deterministic local Win32 stand-ins."""
from pathlib import Path
import subprocess,tempfile
test=Path(__file__).resolve().parent
src=test.parent/'source'
fixture=(test/'test_release_monitor.c').read_text().split('static DWORD WaitForSingleObject')[0]
host=(src/'fbmm_host.c').read_text()
for line in ['#include "fbmm_host.h"','#include <bcrypt.h>','#include "fbmm_digest.inc"']:
 assert line in host
 host=host.replace(line,'')
platform=r"""
#include <stdlib.h>
#define DRI_FBMM 1
#include "fbmm_policy.h"
typedef int BOOL;
typedef uint64_t ULONGLONG;
typedef void *HMODULE,*HWND,*HINSTANCE;
typedef intptr_t LPARAM;
typedef struct {unsigned wYear,wMonth,wDayOfWeek,wDay,wHour,wMinute,wSecond,wMilliseconds;} SYSTEMTIME;
#define WINAPI
#define CALLBACK
#define TRUE 1
#define FALSE 0
#define ERROR_ALREADY_EXISTS 183
#define INVALID_FILE_ATTRIBUTES 0xffffffffu
#define MB_ICONINFORMATION 64u
#define GW_OWNER 4
#define STACK_SIZE_PARAM_IS_A_RESERVATION 0x10000
#define _wcsicmp wcscasecmp
#define GetCurrentProcess() GAME
static int fb_ready,other_game,fail_dir,dirs,declined,duplicate,session_calls,missing_local,no_window,old_dri,read_error,bad_log;
static unsigned rc,elapsed,checks;
static const char *fingerprint;
static DWORD last_error;
static char data[4096];
static void GetSystemTime(SYSTEMTIME *tm){*tm=(SYSTEMTIME){2026,12,0,13,19,45,54,0};}
static DWORD GetEnvironmentVariableW(const wchar_t *key,wchar_t *out,DWORD len){
 assert(!wcscmp(key,L"LOCALAPPDATA")&&len>25);if(missing_local)return 0;
 wcscpy(out,L"C:\\Users\\Coach\\Local");return wcslen(out);
}
static DWORD GetCurrentProcessId(void){return 1234;}
static BOOL CreateDirectoryW(const wchar_t *path,void *attrs){
 assert(!attrs && wcsstr(path,L"Local\\DRIPlus"));dirs++;
 if(dirs==fail_dir){last_error=5;return 0;}
 if(dirs==4)assert(wcsstr(path,L"HC-Hire-Cache"));
 if(dirs==5)assert(wcsstr(path,L"HS-Plan-Cache"));
 if(dirs==6)assert(wcsstr(path,L"EPS1-Cache"));
 if(dirs==7)assert(wcsstr(path,L"Portal-Cache"));
 last_error=ERROR_ALREADY_EXISTS;return 0;
}
static DWORD GetFileAttributesW(const wchar_t *path){(void)path;return FILE_ATTRIBUTE_DIRECTORY;}
static void SetLastError(DWORD x){last_error=x;}
static DWORD GetLastError(void){return last_error;}
static HANDLE CreateMutexW(void *attrs,BOOL initial,const wchar_t *name){
 assert(!attrs && !initial && !wcscmp(name,L"Local\\DRIPlus3.Frosty.1234-504911232000000100"));last_error=duplicate?183:0;return (HANDLE)3;
}
static int CloseHandle(HANDLE h){if((uintptr_t)h>=10)closed++;return 1;}
static DWORD GetModuleFileNameW(HMODULE h,wchar_t *out,DWORD n){
 assert(n>100);wcscpy(out,h?L"C:\\GameMods\\DRIPlus3-FBMM.dll":other_game?L"C:\\Games\\Other.exe":L"C:\\Games\\CollegeFB27.exe");return wcslen(out);
}
static HMODULE GetModuleHandleW(const wchar_t *name){assert(wcsstr(name,L"RM18R22"));return old_dri?(HMODULE)2:NULL;}
static ULONGLONG GetTickCount64(void){return elapsed;}
static void Sleep(DWORD t){
 elapsed+=t;
 if(t==500){assert(fb_ready==1 && waits++==0);add(0,"FAULT,PP28_fixture,0xc0000005,stop\n");}
}
static DWORD GetWindowThreadProcessId(HWND win,DWORD *p){(void)win;*p=1234;return 2;}
static int IsWindowVisible(HWND w){return !!w;}
static HWND GetWindow(HWND win,int tag){(void)win;(void)tag;return NULL;}
static void EnumWindows(BOOL (*fn)(HWND,LPARAM),LPARAM arg){if(!no_window)fn((HWND)4,arg);}
static HANDLE CreateThread(void *a,size_t stack,DWORD(*fn)(void*),void *b,DWORD flags,void *id){
 (void)a;(void)stack;(void)fn;(void)b;(void)flags;(void)id;return (HANDLE)5;
}
static FILE *_wfopen(const wchar_t *path,const wchar_t *mode){
 assert(!wcscmp(mode,L"ab")&&wcsstr(path,L"\\DRIPlus\\CFB27\\Runtime\\RM18R22_FBMM_"));if(bad_log)return NULL;
 return fopen("log.txt","ab");
}
static int hash_file(const wchar_t *p,char out[65]){
 if(wcsstr(p,L".dll")){if(read_error==2)return 0;memset(out,'c',64);out[64]=0;return 1;}
 if(read_error==1)return 0;strcpy(out,fingerprint);return 1;
}
static int MessageBoxW(HWND h,const wchar_t *msg,const wchar_t *title,DWORD flags){
 (void)h;(void)flags;
 if(wcsstr(title,L"| Ready")){assert(session_calls==1&&!rc&&opened==3&&dirs==7&&!alerts&&cursor[0]==counts[0]);fb_ready++;}
 else{alerts++;wcscpy(message,msg);}
 return 1;
}
static DWORD DriInitialize(void *p){
 assert(!p&&session_calls==0&&elapsed>=1000 && dirs==7 && !old_dri&&!duplicate&&supported_game_hash(fingerprint));session_calls++;
 return rc;
}
"""
cases=r"""
static void begin(void){
 reset();remove("log.txt");wmemset(message,0,2048);data_file[0]=log_path[0]=0;
 fb_ready=other_game=fail_dir=dirs=declined=duplicate=session_calls=missing_local=no_window=old_dri=read_error=bad_log=0;
 rc=elapsed=last_error=0;fingerprint=GAME_HASH;add(0,"READY,ACTIVE,fixture\n");
}
static void execute(unsigned expected,int inits,int ok,int shows,const wchar_t *msg){
 DWORD ret=game_session((HMODULE)7);
 assert(ret==expected && inits==session_calls && ok==fb_ready && shows==alerts && opened==closed);
 assert(!msg||wcsstr(message,msg));
 FILE *fp=fopen("log.txt","rb");if(fp){size_t n=fread(data,1,sizeof(data)-1,fp);data[n]=0;fclose(fp);
 assert(!!strstr(data,"status=READY")==!!ok);
 if(ok){assert(strstr(data,"initialize_result=0")&&strstr(data,"status=MONITOR_STOPPED")&&strstr(data,fingerprint));}
 }
 checks++;
}
int main(void){
 begin();other_game=1;execute(0,0,0,0,NULL);
 begin();duplicate=1;execute(1,0,0,1,L"FBMM-SESSION");
 begin();missing_local=1;execute(1,0,0,1,L"MONITOR-5");
 for(int j=1;j<=7;j++){begin();fail_dir=j;execute(1,0,0,1,L"MONITOR-5");}
 begin();bad_log=1;execute(1,0,0,1,L"FBMM-LOG");
 begin();old_dri=1;execute(1,0,0,1,L"MONITOR-8");
 begin();no_window=1;execute(1,0,0,1,L"TIMEOUT");
 begin();read_error=1;execute(1,0,0,1,L"MONITOR-6");
 begin();fingerprint="unsupported digest";execute(1,0,0,1,L"MONITOR-6");
 begin();read_error=2;execute(1,0,0,1,L"MONITOR-7");
 unsigned codes[]={19,21,113,213,313,413,1012,1013,1014,1015,2013,3013,4012,4013,4015,5012,5013,5015,5020,5199};
 for(unsigned i=0;i<sizeof(codes)/sizeof(codes[0]);i++){begin();rc=codes[i];execute(1,1,0,1,L"ACTIVATION-");}
 for(int j=0;j<3;j++){
  begin();missing=j;execute(17,1,0,1,L"MONITOR_");
  begin();open_fail=j;execute(17,1,0,1,L"MONITOR_");
  begin();read_fail=j;execute(17,1,0,1,L"MONITOR_");
 }
 begin();add(0,"FAULT,CAR35_SIGN_INVARIANT,bad\n");execute(16,1,0,1,L"CAR35_SIGN_INVARIANT");
 begin();add(0,"MODE,0\n");execute(17,1,0,1,L"MONITOR_INACTIVE");
 begin();execute(16,1,1,1,L"PP28_fixture");
 begin();fingerprint=GAME_HASH_STEAM;execute(16,1,1,1,L"PP28_fixture");
 wchar_t path[820];assert(!DriDataFile(path,4));assert(DriDataFile(path,820)>0&&wcsstr(path,L"Local\\DRIPlus\\CFB27\\Runtime\\DRIPlus3-FBMM.dll"));
 DriWindowState ws={0};
 assert(!dri_window_stable(&ws,1,1)&&!dri_window_stable(&ws,1,970)&&!dri_window_stable(&ws,0,1500));
 assert(!dri_window_stable(&ws,2,1700)&&!dri_window_stable(&ws,3,1900)&&!dri_window_stable(&ws,3,2899)&&dri_window_stable(&ws,3,2900));
 printf("PASS %u FBMM session cases, stable window, data path and readiness checks. Windows APIs and game activation modeled.\n",checks);
}
"""
with tempfile.TemporaryDirectory() as tmp:
 path=Path(tmp)/'fbmm_fixture.c'
 path.write_text(fixture+platform+host+cases)
 exe=Path(tmp)/'fbmm-tests'
 subprocess.run(['cc','-DDRI_FBMM=1','-D_GNU_SOURCE','-std=c17','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-missing-braces','-Wno-misleading-indentation','-O2','-I'+str(src),str(path),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],cwd=tmp,check=True)
