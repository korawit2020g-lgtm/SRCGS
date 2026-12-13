#include "StdAfx.h"
#include "BugTrap.h"

#if !defined(_M_IX86)
#error BugTrap legacy ABI thunks are only valid for the x86 build.
#endif

// The native header hides this declaration behind _MANAGED, although the
// implementation is present in every build.
extern "C" LONG CALLBACK BT_NetFilter(PEXCEPTION_POINTERS pExceptionPointers);

// Unique jump thunks let the linker publish legacy undecorated aliases
// without replacing the decorated stdcall exports used by newer tools.
#define BT_LEGACY_FORWARD(api) \
    extern "C" __declspec(naked) void __cdecl BT_Legacy_##api(void) \
    { \
        __asm { jmp api } \
    }

BT_LEGACY_FORWARD(BT_GetAppName)
BT_LEGACY_FORWARD(BT_SetAppName)
BT_LEGACY_FORWARD(BT_GetAppVersion)
BT_LEGACY_FORWARD(BT_SetAppVersion)
BT_LEGACY_FORWARD(BT_ReadVersionInfo)
BT_LEGACY_FORWARD(BT_GetDialogMessage)
BT_LEGACY_FORWARD(BT_SetDialogMessage)
BT_LEGACY_FORWARD(BT_GetSupportURL)
BT_LEGACY_FORWARD(BT_SetSupportURL)
BT_LEGACY_FORWARD(BT_GetSupportEMail)
BT_LEGACY_FORWARD(BT_SetSupportEMail)
BT_LEGACY_FORWARD(BT_GetSupportHost)
BT_LEGACY_FORWARD(BT_SetSupportHost)
BT_LEGACY_FORWARD(BT_GetSupportPort)
BT_LEGACY_FORWARD(BT_SetSupportPort)
BT_LEGACY_FORWARD(BT_SetSupportServer)
BT_LEGACY_FORWARD(BT_GetNotificationEMail)
BT_LEGACY_FORWARD(BT_SetNotificationEMail)
BT_LEGACY_FORWARD(BT_GetFlags)
BT_LEGACY_FORWARD(BT_SetFlags)
BT_LEGACY_FORWARD(BT_GetDumpType)
BT_LEGACY_FORWARD(BT_SetDumpType)
BT_LEGACY_FORWARD(BT_GetReportFormat)
BT_LEGACY_FORWARD(BT_SetReportFormat)
BT_LEGACY_FORWARD(BT_GetUserMessage)
BT_LEGACY_FORWARD(BT_SetUserMessage)
BT_LEGACY_FORWARD(BT_SetUserMessageFromCode)
BT_LEGACY_FORWARD(BT_GetActivityType)
BT_LEGACY_FORWARD(BT_SetActivityType)
BT_LEGACY_FORWARD(BT_GetExitMode)
BT_LEGACY_FORWARD(BT_SetExitMode)
BT_LEGACY_FORWARD(BT_GetReportFilePath)
BT_LEGACY_FORWARD(BT_SetReportFilePath)
BT_LEGACY_FORWARD(BT_GetMailProfile)
BT_LEGACY_FORWARD(BT_SetMailProfile)
BT_LEGACY_FORWARD(BT_ExportRegistryKey)
BT_LEGACY_FORWARD(BT_AddLogFile)
BT_LEGACY_FORWARD(BT_AddRegFile)
BT_LEGACY_FORWARD(BT_DeleteLogFile)
BT_LEGACY_FORWARD(BT_ClearLogFiles)
BT_LEGACY_FORWARD(BT_GetLogFilesCount)
BT_LEGACY_FORWARD(BT_GetLogFileEntry)
BT_LEGACY_FORWARD(BT_GetPreErrHandler)
BT_LEGACY_FORWARD(BT_SetPreErrHandler)
BT_LEGACY_FORWARD(BT_GetPostErrHandler)
BT_LEGACY_FORWARD(BT_SetPostErrHandler)
BT_LEGACY_FORWARD(BT_OpenLogFile)
BT_LEGACY_FORWARD(BT_CloseLogFile)
BT_LEGACY_FORWARD(BT_FlushLogFile)
BT_LEGACY_FORWARD(BT_GetLogFileName)
BT_LEGACY_FORWARD(BT_GetLogSizeInBytes)
BT_LEGACY_FORWARD(BT_SetLogSizeInBytes)
BT_LEGACY_FORWARD(BT_GetLogSizeInEntries)
BT_LEGACY_FORWARD(BT_SetLogSizeInEntries)
BT_LEGACY_FORWARD(BT_GetLogFlags)
BT_LEGACY_FORWARD(BT_SetLogFlags)
BT_LEGACY_FORWARD(BT_GetLogLevel)
BT_LEGACY_FORWARD(BT_SetLogLevel)
BT_LEGACY_FORWARD(BT_GetLogEchoMode)
BT_LEGACY_FORWARD(BT_SetLogEchoMode)
BT_LEGACY_FORWARD(BT_ClearLog)
BT_LEGACY_FORWARD(BT_InsLogEntryV)
BT_LEGACY_FORWARD(BT_AppLogEntryV)
BT_LEGACY_FORWARD(BT_InsLogEntry)
BT_LEGACY_FORWARD(BT_AppLogEntry)
BT_LEGACY_FORWARD(BT_InstallSehFilter)
BT_LEGACY_FORWARD(BT_UninstallSehFilter)
BT_LEGACY_FORWARD(BT_SaveSnapshot)
BT_LEGACY_FORWARD(BT_SaveSnapshotEx)
BT_LEGACY_FORWARD(BT_SendSnapshot)
BT_LEGACY_FORWARD(BT_SendSnapshotEx)
BT_LEGACY_FORWARD(BT_MailSnapshot)
BT_LEGACY_FORWARD(BT_MailSnapshotEx)
BT_LEGACY_FORWARD(BT_SehFilter)
BT_LEGACY_FORWARD(BT_CppFilter)
BT_LEGACY_FORWARD(BT_NetFilter)

#undef BT_LEGACY_FORWARD

