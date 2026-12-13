#pragma once
#include <windows.h>
#include <cstdio>
#include <string>

namespace sc { namespace logrun {
// Only an ASCII leaf name is allowed in the generated child directory.
inline std::string ExecutableName(const std::string& path)
{
    const size_t slash = path.find_last_of("\\/");
    std::string name = path.substr(slash == std::string::npos ? 0 : slash + 1);
    const size_t dot = name.find_last_of('.');
    if (dot != std::string::npos) name.resize(dot);
    for (size_t i=0; i<name.size(); ++i)
        if (!((name[i]>='A' && name[i]<='Z') || (name[i]>='a' && name[i]<='z') ||
              (name[i]>='0' && name[i]<='9') || name[i]=='-' || name[i]=='_')) name[i]='_';
    if (name.empty()) name="UnknownProcess";
    return name.substr(0,80);
}
inline std::string CurrentExecutable()
{
    char path[32768]={0};
    const DWORD length=GetModuleFileNameA(NULL,path,sizeof(path));
    return ExecutableName(length && length<sizeof(path) ? std::string(path,length) : "UnknownProcess");
}
inline std::string RunTag()
{
    SYSTEMTIME now; GetLocalTime(&now);
    char tag[120]={0};
    _snprintf_s(tag,sizeof(tag),_TRUNCATE,"%04u%02u%02u-%02u%02u%02u-%03u_PID%lu_T%llu",
        now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,now.wMilliseconds,
        GetCurrentProcessId(),GetTickCount64());
    return tag;
}
inline bool Directory(const std::string& path)
{
    if (CreateDirectoryA(path.c_str(),NULL)) return true;
    if (GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    const DWORD attributes=GetFileAttributesA(path.c_str());
    return attributes!=INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)!=0;
}
inline bool RunDirectory(const std::string& logRoot,const std::string& relative,std::string& output)
{
    const size_t slash=relative.find('\\');
    if (slash==std::string::npos) return false;
    const std::string app=logRoot+"\\"+relative.substr(0,slash);
    output=logRoot+"\\"+relative;
    return Directory(app) && Directory(output);
}
inline std::string Header(const std::string& relative,unsigned int slot)
{
    SYSTEMTIME now; GetLocalTime(&now);
    char line[512]={0};
    _snprintf_s(line,sizeof(line),_TRUNCATE,
        "[%04u-%02u-%02u %02u:%02u:%02u][INFO ]\t[LOG_RUN] v=2 run=%s pid=%lu slot=%u build=%s_%s\r\n",
        now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,
        relative.c_str(),GetCurrentProcessId(),slot,__DATE__,__TIME__);
    return line;
}
} }
