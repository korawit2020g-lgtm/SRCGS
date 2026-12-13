#pragma once
// Internal: NativeSnapshot is defined by GmFarmPetNativeSave.h before this header.
#include "../../SigmaCore/MsgPack/MinMsgPack.h"
#include <cstdint>

namespace gsaifarmpet {
namespace recovery {
struct Envelope {
    DWORD version,itemVersion,customVersion,customSize;
    std::string lease;
    DWORD user,character,petId,card,crow;
    int type,full;
    WORD slots;
    sc::MGUID cardGuid;
    std::vector<DWORD> active;
    std::vector<std::pair<DWORD,WORD>> known;
    std::vector<SINVENITEM_SAVE> equipment;
    Envelope():version(2),itemVersion(SINVENITEM_SAVE::VERSION),customVersion(SITEMCUSTOM::VERSION),customSize(sizeof(SITEMCUSTOM)),user(0),character(0),petId(0),card(0),crow(0),type(0),full(0),slots(0){}
    MSGPACK_DEFINE(version,itemVersion,customVersion,customSize,lease,user,character,petId,card,crow,type,full,slots,cardGuid,active,known,equipment);
};
inline bool TokenValid(const std::string& token) {
    if(token.size()!=36)return false;
    for(size_t i=0;i<token.size();++i) {
        const char c=token[i];if(i==8||i==13||i==18||i==23){if(c!='-')return false;}
        else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;
    }
    return true;
}
inline std::uint32_t Checksum(const char* data,size_t size) {
    std::uint32_t hash=2166136261u;for(size_t i=0;i<size;++i){hash^=static_cast<unsigned char>(data[i]);hash*=16777619u;}return hash;
}
inline void U32(std::string& out,std::uint32_t value){for(unsigned i=0;i<4;++i)out.push_back(char((value>>(i*8))&255));}
inline std::uint32_t U32(const char* data){std::uint32_t value=0;for(unsigned i=0;i<4;++i)value|=std::uint32_t(static_cast<unsigned char>(data[i]))<<(i*8);return value;}
inline bool Validate(const Envelope& value,const gsaifarm::Lease& expected) {
    if(value.version!=2 || value.itemVersion!=SINVENITEM_SAVE::VERSION || value.customVersion!=SITEMCUSTOM::VERSION || value.customSize!=sizeof(SITEMCUSTOM) ||
       !expected.Valid() || !TokenValid(value.lease) || value.lease!=expected.token || value.user!=expected.user || value.character!=expected.character ||
       !value.petId || value.petId>0x7fffffffUL || value.type<0 || value.full<0 || value.full>MAX_PET_SATIATION ||
       value.slots>MAX_PETSKILLSLOT || value.card==NATIVEID_NULL().dwID || value.crow==NATIVEID_NULL().dwID || value.cardGuid==sc::MGUID() ||
       value.active.size()!=MAX_PETSKILLSLOT || value.known.size()>MAX_PETSKILL || value.equipment.size()>ACCETYPESIZE)return false;
    std::set<DWORD> learned;
    for(const auto& skill:value.known)if(skill.first==NATIVEID_NULL().dwID || skill.second>=SKILL::MAX_LEVEL || !learned.insert(skill.first).second)return false;
    for(size_t slot=0;slot<value.active.size();++slot)if(value.active[slot]!=NATIVEID_NULL().dwID &&
        (slot>=value.slots || !learned.count(value.active[slot])))return false;
    std::set<sc::MGUID> guids;std::set<WORD> positions;
    for(const auto& item:value.equipment)if(item.wPosX>=ACCETYPESIZE || item.wPosY!=0 || item.sItemCustom.GetRealNativeID()==NATIVEID_NULL() ||
        item.sItemCustom.GetGuid()==sc::MGUID() || item.sItemCustom.GetDbState()!=db::DB_UPDATE ||
        !guids.insert(item.sItemCustom.GetGuid()).second || !positions.insert(item.wPosX).second)return false;
    return true;
}
inline bool Encode(const gsaifarm::Lease& lease,const NativeSnapshot& snapshot,std::string& output) {
    try {
        Envelope value;value.lease=lease.token;value.user=snapshot.user;value.character=snapshot.character;value.petId=snapshot.petId;
        value.card=snapshot.card.dwID;value.crow=snapshot.crow.dwID;value.type=snapshot.type;value.full=snapshot.full;value.slots=snapshot.slots;
        value.cardGuid=snapshot.cardGuid;value.equipment=snapshot.equipment;
        for(const auto& id:snapshot.active)value.active.push_back(id.dwID);
        for(const auto& skill:snapshot.known)value.known.push_back(std::make_pair(skill.second.sNativeID.dwID,skill.second.wLevel));
        if(!Validate(value,lease))return false;
        msgpack::sbuffer buffer;msgpack::pack(buffer,value);if(buffer.size()>128*1024)return false;
        output="GS_FARM_PET_RECOVERY_V2\n";U32(output,std::uint32_t(buffer.size()));U32(output,Checksum(buffer.data(),buffer.size()));output.append(buffer.data(),buffer.size());return true;
    }catch(...){return false;}
}
inline bool Decode(const gsaifarm::Lease& expected,const std::string& input,NativeSnapshot& snapshot) {
    try {
        const std::string magic="GS_FARM_PET_RECOVERY_V2\n";const size_t head=magic.size()+8;
        if(input.size()<head || input.size()>head+128*1024 || input.compare(0,magic.size(),magic)!=0)return false;
        const std::uint32_t size=U32(input.data()+magic.size()),checksum=U32(input.data()+magic.size()+4);
        if(size!=input.size()-head || checksum!=Checksum(input.data()+head,size))return false;
        msgpack::unpacked unpacked;size_t offset=0;msgpack::unpack(&unpacked,input.data()+head,size,&offset);if(offset!=size)return false;
        const msgpack::object object=unpacked.get();
        if(object.type!=msgpack::type::ARRAY || object.via.array.size!=17)return false;
        const auto* fields=object.via.array.ptr;
        if(fields[14].type!=msgpack::type::ARRAY || fields[14].via.array.size!=MAX_PETSKILLSLOT ||
           fields[15].type!=msgpack::type::ARRAY || fields[15].via.array.size>MAX_PETSKILL ||
           fields[16].type!=msgpack::type::ARRAY || fields[16].via.array.size>ACCETYPESIZE)return false;
        Envelope value;object.convert(&value);if(!Validate(value,expected))return false;
        NativeSnapshot result;result.user=value.user;result.character=value.character;result.petId=value.petId;result.card=SNATIVEID(value.card);result.crow=SNATIVEID(value.crow);
        result.type=value.type;result.full=value.full;result.slots=value.slots;result.cardGuid=value.cardGuid;result.equipment=value.equipment;
        for(size_t slot=0;slot<value.active.size();++slot)result.active[slot]=SNATIVEID(value.active[slot]);
        for(const auto& skill:value.known)result.known.insert(std::make_pair(skill.first,PETSKILL(SNATIVEID(skill.first),skill.second)));
        snapshot=result;return true;
    }catch(...){return false;}
}
}
inline std::string RecoveryPath(const gsaifarm::Lease& lease,DWORD pet) {
    if(!lease.Valid()||!recovery::TokenValid(lease.token))return std::string();
    std::ostringstream path;path<<"Log\\FarmPetRecovery\\"<<lease.character<<"-"<<pet<<"-"<<lease.token<<".bin";return path.str();
}
inline bool WriteRecovery(const gsaifarm::Lease& lease,const NativeSnapshot& snapshot) {
    const std::string path=RecoveryPath(lease,snapshot.petId);std::string body;if(path.empty()||!recovery::Encode(lease,snapshot,body))return false;
    CreateDirectoryA("Log",NULL);CreateDirectoryA("Log\\FarmPetRecovery",NULL);const std::string temporary=path+".tmp";
    HANDLE file=CreateFileA(temporary.c_str(),GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0;const bool ok=WriteFile(file,body.data(),DWORD(body.size()),&written,NULL)&&written==body.size()&&FlushFileBuffers(file);
    CloseHandle(file);if(!ok){DeleteFileA(temporary.c_str());return false;}
    if(!MoveFileExA(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileA(temporary.c_str());return false;}return true;
}
inline bool ReadRecovery(const gsaifarm::Lease& expected,const std::string& path,NativeSnapshot& snapshot) {
    HANDLE file=CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);if(file==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER length={};if(!GetFileSizeEx(file,&length)||length.QuadPart<30||length.QuadPart>128*1024+64){CloseHandle(file);return false;}const DWORD size=DWORD(length.QuadPart);
    std::string body(size,'\0');DWORD read=0;const bool ok=ReadFile(file,&body[0],size,&read,NULL)&&read==size;CloseHandle(file);
    return ok && recovery::Decode(expected,body,snapshot);
}
}
