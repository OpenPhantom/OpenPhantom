/* dll_main.c: entry point of editor_b3d_compatibility.dll.
 * See ../common/mod_entry.h for the contract. */
#include "editor_b3d_compatibility.h"

#include "common/mod_entry.h"

#include <windows.h>

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)reserved;

    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(instance);
    }

    return TRUE;
}

ENGINE_FIX_ENTRY
{
    editor_b3d_compatibility_install();
}
