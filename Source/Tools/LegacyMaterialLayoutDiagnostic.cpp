#include <windows.h>
#include <d3dx9.h>
#include <cstdio>
#include <vector>
#include <fstream>
#include <cstring>
typedef D3DMATERIAL9 D3DMATERIALQ;
#include "LegacyMaterialDiskTypes.h"

static DWORD word(const std::vector<char>& d,size_t o) {
 DWORD value=0;if(o+4<=d.size())memcpy(&value,d.data()+o,4);return value;
}
int main(int argc,char**argv) {
 if(argc!=2)return 2;std::ifstream input(argv[1],std::ios::binary);std::vector<char>d((std::istreambuf_iterator<char>(input)),{});if(d.size()<140)return 3;
 printf("disk layout: specular=%zu material100=%zu old=%zu textureOffset=%zu\n",sizeof(DXMATERIAL_SPECULAR),sizeof(DXMATERIAL_CHAR_EFF_100),sizeof(DXMATERIAL_CHAR_EFF_OLD),offsetof(DXMATERIAL_CHAR_EFF_100,szTexture));
 size_t o=140;for(int i=0;i<2;++i){DWORD n=word(d,o);o+=4+n;}o+=4;o+=4+word(d,o);DWORD materialCount=word(d,o);o+=4;
 for(DWORD i=0;i<materialCount;++i){DWORD ver=word(d,o),size=word(d,o+4);o+=8+size;printf("piece material version=%lx bytes=%lu\n",ver,size);}
 DWORD traceCount=word(d,o);o+=4;for(DWORD i=0;i<traceCount;++i){o+=4+word(d,o);DWORD n=word(d,o+8+28);o+=8+32+8*n;}
 DWORD effects=word(d,o);o+=4;printf("effects=%lu firstOffset=%zu\n",effects,o);
 if(effects!=3 || word(d,o)!=8 || word(d,o+4)!=0x103)return 4;
 size_t first=o;DWORD block=word(d,o+8);o+=12;DWORD count=word(d,o+28);o+=32;
 for(DWORD i=0;i<count;++i){DXMATERIAL_CHAR_EFF_100 m;memcpy(&m,d.data()+o,sizeof(m));printf("effect material base=%.*s specular=%.*s\n",MAX_PATH,m.szTexture,MAX_PATH,m.szEffTex);o+=sizeof(m);}
 printf("effect block expectedEnd=%zu actualEnd=%zu nextType=%lu nextVersion=%lx\n",first+12+block,o,word(d,o),word(d,o+4));
 if(o!=first+12+block || word(d,o)!=1 || word(d,o+4)!=0x104)return 5;
 for(unsigned i=1;i<effects;++i){DWORD type=word(d,o),version=word(d,o+4),size=word(d,o+8);printf("effect %u type=%lu version=%lx bytes=%lu\n",i,type,version,size);o+=12+size;}
 printf("end=%zu fileBytes=%zu\n",o,d.size());return o==d.size()?0:6;
}
