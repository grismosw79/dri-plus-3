#ifndef DRI_FAILURE_DIALOG_H
#define DRI_FAILURE_DIALOG_H
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

/* Format a support code; keep the full original row in the diagnostics. */
static int dri_code_char(unsigned char c) {
 return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-';
}
static void dri_fault_code(const char *row,char out[192]) {
 strcpy(out,"RUNTIME_FAULT");
 if(!row || strncmp(row,"FAULT,",6))return;
 const char *part=row+6,*end=strchr(part,',');
 size_t size=end?(size_t)(end-part):strlen(part);
 if(!size || size>120)return;
 for(size_t i=0;i<size;i++)if(!dri_code_char((unsigned char)part[i]))return;
 memcpy(out,part,size);out[size]=0;
 if(!end)return;
 const char *exception=end+1;
 size_t length=strcspn(exception,",\r\n");
 if(length!=10 || exception[0]!='0' || (exception[1]!='x'&&exception[1]!='X'))return;
 for(size_t i=2;i<10;i++) {
  char c=exception[i];
  if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return;
 }
 memcpy(out+size," / ",3);memcpy(out+size+3,exception,10);out[size+13]=0;
}

/* Keep paths, raw exception frames and entire log lines out of player dialogs. */
static void dri_reason_words(const char *src,char *out,size_t capacity) {
 size_t n=0;
 if(!capacity)return;
 while(src && *src && n+1<capacity) {
  unsigned char c=(unsigned char)*src++;
  if(c=='"' || c=='\\' || c=='/' || c==':' || c==',' || c==';' || c<' ' || c>126)break;
  if(c=='0' && (*src=='x' || *src=='X'))break;
  if(c=='_')c=' ';
  if(c>='A' && c<='Z')c=(unsigned char)(c+('a'-'A'));
  out[n++]=(char)c;
 }
 while(n && out[n-1]==' ')n--;
 out[n]=0;
}
static const char *dri_component_detail(const char *row) {
 if(!row)return NULL;
 const char *p=strstr(row,"\"message\":\"");
 if(!p)return NULL;
 p+=11;
 const char *prefixes[]={"CAPTURE_FAILED ","DEV_ANNUAL_DEFER ","RM17R3 FAILED_DISCARD_BRANCH "};
 for(size_t i=0;i<sizeof(prefixes)/sizeof(prefixes[0]);i++)
  if(!strncmp(p,prefixes[i],strlen(prefixes[i])))return p+strlen(prefixes[i]);
 return NULL;
}
static void dri_fault_context(const char *row,char *out,size_t capacity) {
 if(!row || strncmp(row,"FAULT,",6) || !capacity)return;
 static const struct {const char *key,*label;} fields[]={
  {"coach_row","coach row"},{"team","team"},{"team_row","team row"},{"week","week"},
  {"role","role"},{"source_role","source role"},{"prestige","prestige grade index"},
  {"offered","years offered"},{"final","final years"},{"remaining","years remaining"}
 };
 size_t used=0;out[0]=0;
 for(const char *s=strchr(row,',');s;s=strchr(s,',')) {
  s++;
  for(size_t i=0;i<sizeof(fields)/sizeof(fields[0]);i++) {
   size_t key=strlen(fields[i].key);
   if(strncmp(s,fields[i].key,key) || s[key]!='=')continue;
   const char *value=s+key+1,*end=value;
   if(*end=='-')end++;
   const char *first=end;
   while(*end>='0' && *end<='9')end++;
   if(end==first || end-value>10 || (*end && *end!=',' && *end!='\r' && *end!='\n'))break;
   int n=snprintf(out+used,capacity-used,"%s%s %.*s",used?", ":"",fields[i].label,(int)(end-value),value);
   if(n<0 || (size_t)n>=capacity-used){out[used]=0;return;}
   used+=(size_t)n;break;
  }
 }
}
static const wchar_t *dri_failure_operation(const char *code) {
 static const struct {const char *code;const wchar_t *text;} reasons[]={
  {"MONITOR_CSV_NOT_FOUND",L"The recruiting log for this game session could not be found."},
  {"MONITOR_CSV_OPEN_FAILED",L"The monitor found the recruiting log but could not open it."},
  {"MONITOR_CSV_READ_FAILED",L"The monitor could not read the current recruiting log."},
  {"MONITOR_DEVELOPMENT_LOG_OPEN_FAILED",L"The monitor could not locate or open the position and development log."},
  {"MONITOR_ROSTER_LOG_OPEN_FAILED",L"The monitor could not locate or open the roster management log."},
  {"MONITOR_DEVELOPMENT_READ_FAILED",L"The monitor lost read access to the position and development log."},
  {"MONITOR_ROSTER_READ_FAILED",L"The monitor lost read access to the roster management log."},
  {"MONITOR_PROCESS_WAIT_FAILED",L"Windows could not report whether this game session was still running."},
  {"ROSTER_PROCESSING_FAILED",L"The roster manager reported a failure while preparing or checking the roster."},
  {"DEVELOPMENT_PROCESSING_FAILED",L"The position and development component could not finish the recorded operation."},
  {"CAROUSEL-004",L"A saved head coach selection conflicts with the C+ promotion minimum. Reload the checkpoint from before the job application or acceptance."},
  {"CAR35_PROMOTION_INVARIANT",L"A coordinator below the required C+ prestige reached the head-coach signing stage."},
  {"CAR35_SIGN_INVARIANT",L"The completed coaching assignment or contract disagreed with the accepted offer."},
  {"RUNTIME_FAULT",L"The recruiting runtime reported a fault without a recognizable operation name."}
 };
 for(size_t i=0;i<sizeof(reasons)/sizeof(reasons[0]);i++)
  if(!strcmp(code,reasons[i].code))return reasons[i].text;
 if(!strncmp(code,"PP28",4))return L"The Pro Potential grade evaluator stopped during the reported operation.";
 return L"The gameplay runtime stopped during the operation named in the error code.";
}
static void dri_failure_message(const char *code,const char *row,wchar_t *out,size_t capacity) {
 if(!capacity)return;
 char detail[110]={0};
 dri_reason_words(dri_component_detail(row),detail,sizeof(detail));
 if(!detail[0])dri_fault_context(row,detail,sizeof(detail));
 const wchar_t *exception=strstr(code,"0xc0000005") || strstr(code,"0xC0000005")?
       L" Windows reported an access violation.":L"";
 int result=swprintf(out,capacity,
  L"Error code: %hs\n%ls%ls%ls%hs\n\nStop advancing and close the game. Run COLLECT-DRI-DIAGNOSTICS.cmd and send the ZIP with your last good dynasty save.",
  code,dri_failure_operation(code),exception,detail[0]?L"\nDetails: ":L"",detail);
 if(result<0 || (size_t)result>=capacity)
  swprintf(out,capacity,L"Error code: %hs\n%ls",code,dri_failure_operation(code));
 out[capacity-1]=0;
}
#endif
