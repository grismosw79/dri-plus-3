#include "fbmm_host.h"
#define DRI_ROSTER_PROGRESS 1
#define DRI_STARTER_NIL 1
#define DriInitialize Rm18R3Initialize
#define DriDisable Rm18R3Disable
#define DriDiagnosticInfo Rm18R3DiagnosticInfo
#define DriActivationInfo Rm18R3ActivationInfo
#define DllMain Rm18R3Attach
#include "r3/retention.c"
