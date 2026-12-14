#ifndef DRI_FBMM_HOST_H
#define DRI_FBMM_HOST_H
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#ifdef DRI_FBMM
/* DRI logs and persistent caches always live in the existing per-user data directory. */
DWORD DriDataFile(wchar_t *out,DWORD capacity);
BOOL DriFbmmAttach(HINSTANCE instance);
DWORD WINAPI DriInitialize(void *unused);
#else
/* Frosty extracts the runtime to the existing data directory. */
#define DriDataFile(path, capacity) GetModuleFileNameW(self_module, (path), (capacity))
#endif
#endif
