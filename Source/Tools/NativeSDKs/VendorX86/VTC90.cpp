#include <afxwin.h>
#include "../../../AutoPatchMan/VtcGuardLauncher.h"

class GSVtcModule : public CWinApp {};
GSVtcModule gs_vtc_module;

// Keep the SDK's private MFC/CRT state in this module. Every argument and
// return value is forwarded unchanged to the real supplied SDK.
bool gs_vt_run(LPCSTR argument, LPSTR message)
{
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    return vt_run(argument, message);
}

void gs_vt_Autoupdate(LPCSTR domain, LPCSTR folder, int port,
                     LPCSTR game_path, LPSTR message)
{
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    vt_Autoupdate(domain, folder, port, game_path, message);
}
