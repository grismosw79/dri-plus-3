/* CFB27 offline dynasty. FBMM is responsible for loading this native Game DLL.
   All session activity is local to the already running game. No Frosty host. */
#include "fbmm_host.h"
#include <bcrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "fbmm_policy.h"
#include "fbmm_digest.inc"
#include "release_label.h"

#define FBMM_BUILD "3.1.0.4"
#define ARRAY_LEN(a) (sizeof(a)/sizeof((a)[0]))
static wchar_t data_file[1024],log_path[1200];
static char game_hash[65],module_hash[65];
static DWORD session_pid;
/* Each initialized DRI component uses this same root for logs and caches.
   Helpers expect a file path and remove the last component before use. */
DWORD DriDataFile(wchar_t *out,DWORD capacity){
 size_t len=wcslen(data_file);
 if(!len||!out||len>=capacity)return 0;
 memcpy(out,data_file,(len+1)*sizeof(*out));return (DWORD)len;
}
static int folder(const wchar_t *p){
 if(CreateDirectoryW(p,NULL))return 1;
 if(GetLastError()!=ERROR_ALREADY_EXISTS)return 0;
 DWORD a=GetFileAttributesW(p);
 return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY)!=0;
}
static int concat(wchar_t *s,size_t cap,const wchar_t *tail){
 size_t n=wcslen(s),k=wcslen(tail);if(n>=cap||k>=cap-n)return 0;
 memcpy(s+n,tail,(k+1)*sizeof(*s));return 1;
}
static int setup_data(void){
 wchar_t path[1024];
 DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,(DWORD)ARRAY_LEN(path));
 if(n<3||n>=ARRAY_LEN(path))return 0;
 if(!((path[1]==L':'&&path[2]==L'\\')||(path[0]==L'\\'&&path[1]==L'\\')))return 0;
 while(n>3&&path[n-1]==L'\\')path[--n]=0;
 const wchar_t *parts[]={L"\\DRIPlus",L"\\CFB27",L"\\Runtime"};
 for(size_t k=0;k<ARRAY_LEN(parts);k++){
  if(!concat(path,ARRAY_LEN(path),parts[k])||!folder(path))return 0;
 }
 if(wcslen(path)>740)return 0;
 if(swprintf(data_file,ARRAY_LEN(data_file),L"%ls\\DRIPlus3-FBMM.dll",path)<0)return 0;
 SYSTEMTIME now;GetSystemTime(&now);
 if(swprintf(log_path,ARRAY_LEN(log_path),L"%ls\\RM18R22_FBMM_%04u%02u%02u_%02u%02u%02u_%lu.txt",
             path,now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,(unsigned long)session_pid)<0)return 0;
 const wchar_t *caches[]={L"HC-Hire-Cache",L"HS-Plan-Cache",L"EPS1-Cache",L"Portal-Cache"};
 for(size_t k=0;k<ARRAY_LEN(caches);k++){
  wchar_t dest[1024];
  if(swprintf(dest,ARRAY_LEN(dest),L"%ls\\%ls",path,caches[k])<0||!folder(dest))return 0;
 }
 return 1;
}
static int record_line(const char *key,const char *value){
 if(!*log_path)return 0;
 FILE *f=_wfopen(log_path,L"ab");if(!f)return 0;
 int ok=fprintf(f,"%s=%s\r\n",key,value?value:"")>=0;
 return fclose(f)==0&&ok;
}
static int status_code(const char *key,unsigned long code){
 char text[48];snprintf(text,sizeof(text),"%lu",code);return record_line(key,text);
}
static DWORD stop_start(const char *code,const wchar_t *why){
 wchar_t msg[1300];
 record_line("status","FAILED");record_line("error",code);
 swprintf(msg,ARRAY_LEN(msg),L"%hs\n%ls\n\nClose CFB27 before loading or advancing a dynasty. Save this message for DRI support.",code,why);
 MessageBoxW(NULL,msg,L"DRI+ 3.1 | FBMM T1 | Could not start",MB_OK|MB_ICONERROR|MB_SETFOREGROUND|MB_TOPMOST);
 return 1;
}
static void fbmm_monitor_failed(const char *code,const char *row){
 record_line("status","MONITOR_STOPPED");record_line("monitor_error",code);
 if(row)record_line("detail",row);
}
static int fbmm_ready(void){
 if(!record_line("monitor","recruiting,positions_development,roster")||!record_line("status","READY")){
  stop_start("FBMM-LOG",L"DRI could not write the session status. Check free space and the local DRI data folder.");return 0;
 }
 MessageBoxW(NULL,L"DRI+ 3.1 is active. Recruiting, roster and development monitoring have started.\n\nYou can load your prepared offline dynasty.",
             L"DRI+ 3.1 | Ready | FBMM T1",MB_OK|MB_ICONINFORMATION|MB_SETFOREGROUND|MB_TOPMOST);
 return 1;
}
#include "launcher_monitor.inc"

static BOOL CALLBACK main_game_window(HWND window,LPARAM found){
 DWORD pid=0;
 if(!GetWindowThreadProcessId(window,&pid)||pid!=session_pid||!IsWindowVisible(window)||GetWindow(window,GW_OWNER))return TRUE;
 *(HWND*)found=window;return FALSE;
}
static int wait_for_window(void){
 DriWindowState state={0};
 ULONGLONG start=GetTickCount64();
 while(GetTickCount64()-start<600000){
  HWND window=NULL;EnumWindows(main_game_window,(LPARAM)&window);
  if(dri_window_stable(&state,(uintptr_t)window,GetTickCount64()))return 1;
  Sleep(250);
 }
 return 0;
}
/* Same process ID / UTC start-tick key used by the 3.1 Windows manager.
   Keep the mutex handle until game exit, even on a failed initialization. */
static int claim_session(void){
 FILETIME start,exit_time,kernel,user;
 if(!GetProcessTimes(GetCurrentProcess(),&start,&exit_time,&kernel,&user))return 0;
 uint64_t ticks=((uint64_t)start.dwHighDateTime<<32)|start.dwLowDateTime;
 wchar_t key[160];
 if(swprintf(key,ARRAY_LEN(key),L"Local\\DRIPlus3.Frosty.%lu-%llu",(unsigned long)session_pid,
               (unsigned long long)(ticks+UINT64_C(504911232000000000)))<0)return 0;
 SetLastError(0);
 HANDLE claim=CreateMutexW(NULL,FALSE,key);
 if(!claim)return 0;
 if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(claim);return 0;}
 return 1;
}
static DWORD WINAPI game_session(void *param){
 HMODULE dll=(HMODULE)param;
 wchar_t image[32768],module[32768];
 DWORD n=GetModuleFileNameW(NULL,image,(DWORD)ARRAY_LEN(image));
 if(!n||n>=ARRAY_LEN(image))return 0;
 const wchar_t *name=wcsrchr(image,L'\\');
 if(!name||_wcsicmp(name+1,L"CollegeFB27.exe"))return 0;
 session_pid=GetCurrentProcessId();
 if(!claim_session())return stop_start("FBMM-SESSION",L"A DRI session already exists or Windows could not reserve the session. Use only one DRI plugin.");
 if(!setup_data())return stop_start("MONITOR-5",L"DRI could not prepare the cache folders under Local AppData. Check the DRIPlus CFB27 Runtime folder.");
 if(!record_line("plugin_version",FBMM_BUILD)||!record_line("manager","FBMM_T1")||!status_code("process_id",session_pid))
  return stop_start("FBMM-LOG",L"DRI could not create a session log in Local AppData.");
 if(!hash_file(image,game_hash))return stop_start("MONITOR-6",L"DRI could not read the running CFB27 executable to verify its version.");
 record_line("game_sha256",game_hash);
 if(!supported_game_hash(game_hash))return stop_start("MONITOR-6",L"This CFB27 executable does not match either verified December 10 build. The game hash is in the DRI session log.");
 n=GetModuleFileNameW(dll,module,(DWORD)ARRAY_LEN(module));
 if(!n||n>=ARRAY_LEN(module)||!hash_file(module,module_hash))
  return stop_start("MONITOR-7",L"DRI could not read its installed Game DLL. Verify the package in Football Mod Manager.");
 if(!record_line("combined_dll_sha256",module_hash)||!record_line("status","WAITING_FOR_GAME"))
  return stop_start("FBMM-LOG",L"DRI could not write the startup record.");
 if(!wait_for_window())return stop_start("LAUNCH-WINDOW-TIMEOUT",L"DRI did not see a stable CFB27 game window within ten minutes.");
 if(GetModuleHandleW(L"DRIPlus3-RM18R22.dll"))return stop_start("MONITOR-8",L"The Frosty runtime is already active. Close both managers and launch with only the FBMM plugin enabled.");
 if(!record_line("status","INITIALIZING"))return stop_start("FBMM-LOG",L"The DRI session log is no longer writable.");
 DWORD rc=DriInitialize(NULL);
 int logged=status_code("initialize_result",(unsigned long)rc);
 if(rc){
  char code[48];snprintf(code,sizeof(code),"ACTIVATION-%lu",(unsigned long)rc);
  return stop_start(code,dri_activation_reason(rc));
 }
 if(!logged||!record_line("mode","ACTIVE"))return stop_start("FBMM-LOG",L"DRI could not record its activation result.");
 return (DWORD)monitor_runtime(GetCurrentProcess(),data_file,session_pid);
}
BOOL DriFbmmAttach(HINSTANCE module){
 /* FBMM owns the game DLL for the lifetime of the game. Do not wait or
    initialize the dynasty runtime inside the Windows loader callback. */
 HANDLE thread=CreateThread(NULL,4u*1024u*1024u,game_session,module,STACK_SIZE_PARAM_IS_A_RESERVATION,NULL);
 if(!thread)return FALSE;
 CloseHandle(thread);return TRUE;
}
