#include "fbmm_host.h"
#define DriInitialize Rm18PositionsInitialize
#define DriDisable Rm18PositionsDisable
#define DriDiagnosticInfo Rm18PositionsDiagnosticInfo
#define DriActivationInfo Rm18PositionsActivationInfo
#define DllMain Rm18PositionsAttach
#include "positions_dev/rm12.c"
