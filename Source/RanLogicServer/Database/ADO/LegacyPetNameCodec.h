#pragma once
#include <windows.h>
#include <oleauto.h>
#include <string>
#include <limits>

namespace gspetname {
// Validated PetInfo stores wire-name bytes in VARCHAR/CP1252 or CP874. This is a
// byte-preserving SQL envelope with explicit storage conversion. Explicitly converting
// through the verified storage page keeps server Windows ACP out of the path.
inline bool SupportedStorage(int databasePage,int columnPage,int sqlType,int maxBytes){
    return (databasePage==1252||databasePage==874)&&databasePage==columnPage&&sqlType==167&&maxBytes>=12;
}
inline bool FromSql(BSTR input,UINT page,std::string& output){
    if((page!=1252&&page!=874)||!input)return false;
    const UINT size=SysStringLen(input);
    if(size>static_cast<UINT>((std::numeric_limits<int>::max)()))return false;
    for(UINT i=0;i<size;++i)if(!input[i])return false;
    if(!size){output.clear();return true;}
    BOOL substituted=FALSE;
    const int count=WideCharToMultiByte(page,WC_NO_BEST_FIT_CHARS,input,static_cast<int>(size),NULL,0,NULL,&substituted);
    if(count<=0||substituted)return false;
    std::string bytes(count,'\0');substituted=FALSE;
    if(WideCharToMultiByte(page,WC_NO_BEST_FIT_CHARS,input,static_cast<int>(size),&bytes[0],count,NULL,&substituted)!=count||substituted)return false;
    const int restoredSize=MultiByteToWideChar(page,0,bytes.data(),count,NULL,0);
    if(restoredSize!=static_cast<int>(size))return false;
    std::wstring restored(restoredSize,L'\0');
    if(MultiByteToWideChar(page,0,bytes.data(),count,&restored[0],restoredSize)!=restoredSize||restored.compare(0,restored.size(),input,size)!=0)return false;
    output.swap(bytes);return true;
}
inline bool ToSql(const std::string& input,UINT page,BSTR* output){
    if((page!=1252&&page!=874)||!output||*output||input.find('\0')!=std::string::npos||input.size()>static_cast<size_t>((std::numeric_limits<int>::max)()))return false;
    if(input.empty()){*output=SysAllocStringLen(L"",0);return *output!=NULL;}
    const int count=MultiByteToWideChar(page,0,input.data(),static_cast<int>(input.size()),NULL,0);
    if(count<=0)return false;
    std::wstring text(count,L'\0');
    if(MultiByteToWideChar(page,0,input.data(),static_cast<int>(input.size()),&text[0],count)!=count)return false;
    BSTR value=SysAllocStringLen(text.data(),static_cast<UINT>(count));if(!value)return false;
    std::string roundtrip;
    if(!FromSql(value,page,roundtrip)||roundtrip!=input){SysFreeString(value);return false;}
    *output=value;return true;
}
inline bool BinaryToBytes(const VARIANT& raw,std::string& output){
    if(raw.vt!=(VT_ARRAY|VT_UI1)||!raw.parray||SafeArrayGetDim(raw.parray)!=1||SafeArrayGetElemsize(raw.parray)!=1)return false;
    LONG lower=0,upper=-1;
    if(FAILED(SafeArrayGetLBound(raw.parray,1,&lower))||FAILED(SafeArrayGetUBound(raw.parray,1,&upper)))return false;
    const LONGLONG count=static_cast<LONGLONG>(upper)-lower+1;
    if(count<0||count>8000)return false; // non-MAX VARCHAR cannot exceed 8000 bytes
    if(!count){output.clear();return true;}
    void* buffer=NULL;if(FAILED(SafeArrayAccessData(raw.parray,&buffer)))return false;
    std::string bytes;
    try {
        if(!buffer){SafeArrayUnaccessData(raw.parray);return false;}
        bytes.assign(static_cast<const char*>(buffer),static_cast<size_t>(count));
    }catch(...){SafeArrayUnaccessData(raw.parray);return false;}
    if(FAILED(SafeArrayUnaccessData(raw.parray)))return false;
    if(bytes.find('\0')!=std::string::npos)return false;
    output.swap(bytes);return true;
}
}
