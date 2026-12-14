#ifndef DRI_FBMM_POLICY_H
#define DRI_FBMM_POLICY_H
#include <stdint.h>
#include <wchar.h>
#include "game_identity.h"
typedef struct {uintptr_t window; uint64_t since;} DriWindowState;
static int dri_window_stable(DriWindowState *s,uintptr_t current,uint64_t ms){
 if(!current || s->window!=current || ms<s->since){s->window=current;s->since=ms;return 0;}
 return ms-s->since>=1000;
}
static const wchar_t *dri_activation_reason(unsigned code){
 switch(code){
 case 19:return L"Another DRI runtime is already active. Close Frosty and enable only one DRI Game DLL in FBMM.";
 case 21:return L"DRI has already been initialized for this session.";
 case 113:return L"The positions and player development check failed.";
 case 213:return L"The enrollment capacity check failed.";
 case 313:return L"The roster management check failed.";
 case 413:return L"The recruiting reservation check failed.";
 case 1012:return L"Recruiting could not open its session log.";
 case 1013:return L"The game build or recruiting data layout does not match this release.";
 case 1014:return L"Recruiting could not allocate its session storage.";
 case 1015:return L"Recruiting and the coaching carousel could not finish activation.";
 case 4012:return L"Positions and development could not open the log or allocate session storage.";
 case 4013:return L"Positions and development found incompatible game data.";
 case 4015:return L"Positions and development could not finish activation.";
 case 5012:return L"Roster management could not open its log or allocate session storage.";
 case 5013:return L"Roster management found incompatible game data.";
 case 5015:return L"Roster management could not finish activation.";
 case 5020:return L"The enrollment capacity check failed before roster activation.";
 default:break;
 }
 switch(code/1000){
 case 1:return L"Recruiting or coaching carousel initialization failed.";
 case 2:return L"The recruiting reservation component could not start.";
 case 3:return L"The enrollment capacity component could not start.";
 case 4:return L"The position and development component could not start.";
 case 5:return L"The roster component could not start.";
 default:return L"DRI could not complete the initial game checks.";
 }
}
#endif
