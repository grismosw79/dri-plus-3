/* T2 Monitor. Game DLL builds monitor the same DRI logs from the session worker. */
#include "runtime_log_monitor.h"
#include "failure_dialog.h"
#include "release_label.h"
static int find_runtime_log(HANDLE game,const wchar_t *dll_path,DWORD pid,const wchar_t *kind,const wchar_t *extension,wchar_t out[32768]) {
 wchar_t pattern[32768];size_t n=wcslen(dll_path);
 while(n && dll_path[n-1]!=L'\\')n--;
 if(n+128>=32768)return 0;
 memcpy(pattern,dll_path,n*sizeof(wchar_t));
 swprintf(pattern+n,32768-n,L"RM18R22_%ls_*_%lu.%ls",kind,(unsigned long)pid,extension);
 FILETIME started,ended,kernel,user;
 if(!GetProcessTimes(game,&started,&ended,&kernel,&user))return 0;
 WIN32_FIND_DATAW data;HANDLE search=FindFirstFileW(pattern,&data);
 if(search==INVALID_HANDLE_VALUE)return 0;
 FILETIME newest={0};int found=0;
 do {
  if((data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) ||
     CompareFileTime(&data.ftCreationTime,&started)<0)continue;
  if(found && CompareFileTime(&data.ftCreationTime,&newest)<=0)continue;
  size_t length=wcslen(data.cFileName);if(n+length>=32768)continue;
  memcpy(out,dll_path,n*sizeof(wchar_t));wcscpy(out+n,data.cFileName);
  newest=data.ftCreationTime;found=1;
 }while(FindNextFileW(search,&data));
 FindClose(search);return found;
}
static void runtime_monitor_alert(const char *code,const char *row) {
 wchar_t message[33792];
 dri_failure_message(code,row,message,sizeof(message)/sizeof(message[0]));
#ifdef DRI_FBMM
 fbmm_monitor_failed(code,row);
#else
 fprintf(stderr,"\n%ls\n",message);fflush(stderr);
#endif
 MessageBoxW(0,message,DRI_PRODUCT_W L" | Runtime stopped",MB_OK|MB_ICONERROR|MB_SETFOREGROUND|MB_TOPMOST);
}
static int monitor_runtime(HANDLE game,const wchar_t *dll_path,DWORD pid) {
 wchar_t path[32768];
 if(!find_runtime_log(game,dll_path,pid,L"Recruiting",L"csv",path)) {
  runtime_monitor_alert("MONITOR_CSV_NOT_FOUND",NULL);return 17;
 }
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(file==INVALID_HANDLE_VALUE) {
  runtime_monitor_alert("MONITOR_CSV_OPEN_FAILED",NULL);return 17;
 }

#ifndef DRI_FBMM
  printf("Monitoring: %ls\n",path);
#endif
 HANDLE prep_files[2]={INVALID_HANDLE_VALUE,INVALID_HANDLE_VALUE};
 DriPrepMonitor prep[2]={{0},{0}};
 const wchar_t *prep_kinds[2]={L"Positions_Development",L"Roster"};
 for(unsigned k=0;k<2;k++) {
  if(find_runtime_log(game,dll_path,pid,prep_kinds[k],L"jsonl",path))
   prep_files[k]=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
  if(prep_files[k]==INVALID_HANDLE_VALUE) {
   for(unsigned j=0;j<k;j++)CloseHandle(prep_files[j]);CloseHandle(file);
   runtime_monitor_alert(k?"MONITOR_ROSTER_LOG_OPEN_FAILED":"MONITOR_DEVELOPMENT_LOG_OPEN_FAILED",NULL);return 17;
  }

#ifndef DRI_FBMM
  printf("Monitoring: %ls\n",path);
#endif
 }
#ifdef DRI_FBMM
 int announced=0;
#else
 puts("DRI_MONITOR_READY: all session logs are open; runtime monitoring is active.");fflush(stdout);
#endif
 DriLogMonitor state={0};char buffer[32768];int result=0,process_exited=0;
 for(;;) {
  DWORD prep_bytes=0;
  for(unsigned k=0;k<2;k++) {
   DWORD got=0;
   if(!ReadFile(prep_files[k],buffer,sizeof(buffer),&got,0)) {
    runtime_monitor_alert(k?"MONITOR_ROSTER_READ_FAILED":"MONITOR_DEVELOPMENT_READ_FAILED",NULL);result=17;goto finished;
   }
   prep_bytes+=got;dri_prep_monitor_feed(&prep[k],buffer,got);
   if(prep[k].fault) {
    /* Preserve the complete component status row in redirected launcher output. */

#ifndef DRI_FBMM
  fprintf(stderr,"%s\n",prep[k].reason);fflush(stderr);
#endif
    runtime_monitor_alert(k?"ROSTER_PROCESSING_FAILED":"DEVELOPMENT_PROCESSING_FAILED",prep[k].reason);
    result=16;goto finished;
   }
  }
  DWORD got=0;
  if(!ReadFile(file,buffer,sizeof(buffer),&got,0)) {
   runtime_monitor_alert("MONITOR_CSV_READ_FAILED",NULL);result=17;break;
  }
  if(got) {
   dri_log_monitor_feed(&state,buffer,got);
   if(state.fault) {
    char code[192];dri_fault_code(state.reason,code);

#ifndef DRI_FBMM
  fprintf(stderr,"%s\n",state.reason);fflush(stderr);
#endif
    runtime_monitor_alert(code,state.reason);result=16;break;
   }
   continue;
  }
  /* Inspect intentional mode changes only after draining the existing log:
     a later MODE,1 can reactivate an earlier diagnostic/disabled session. */
  if(prep_bytes)continue;
  if(state.stopped){
#ifdef DRI_FBMM
   runtime_monitor_alert("MONITOR_INACTIVE",NULL);result=17;
#else
   puts("The runtime was intentionally disabled or switched to diagnostic mode. Monitoring has ended.");
#endif
   break;
  }
#ifdef DRI_FBMM
  /* Read the first backlog before notifying the player. Never announce a failed startup. */
  if(!announced){
   if(!fbmm_ready()){result=17;break;}
   announced=1;
  }
#endif
  if(process_exited){puts("Game closed. Session diagnostics retained.");break;}
#ifdef DRI_FBMM
  Sleep(500);
  DWORD status=WAIT_TIMEOUT;
#else
  DWORD status=WaitForSingleObject(game,1000);
#endif
  /* Drain once more after process exit: its final row may have arrived
     between the previous EOF and the signaled process handle. */
  if(status==WAIT_OBJECT_0){process_exited=1;continue;}
  if(status!=WAIT_TIMEOUT) {
   runtime_monitor_alert("MONITOR_PROCESS_WAIT_FAILED",NULL);result=17;break;
  }
 }
 finished:
 for(unsigned k=0;k<2;k++)CloseHandle(prep_files[k]);
 CloseHandle(file);return result;
}
