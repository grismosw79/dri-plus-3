#include "fbmm_host.h"
#define DriInitialize Rm18RosterInitialize
#define DriDisable Rm18RosterDisable
#define DriDiagnosticInfo Rm18RosterDiagnosticInfo
#define DriActivationInfo Rm18RosterActivationInfo
#define DllMain Rm18RosterAttach
#include "roster/rm17.c"
