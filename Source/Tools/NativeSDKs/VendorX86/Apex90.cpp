#include <windows.h>
#include "../../../=APEX/interface/client/ApexClient.h"

// Forward the original primitive callback API to the supplied SDK, within
// the same VC90 CRT that the SDK was compiled against.
extern "C" long WINAPI GS_Apex_Start(_FUNC_C_SEND send, _FUNC_C_REC& receive)
{
    return CHCStart(send, receive);
}

extern "C" long WINAPI GS_Apex_End()
{
    return CHCEnd();
}
