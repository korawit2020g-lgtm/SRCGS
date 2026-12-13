#include "stdafx.h"
#include "GMCharEdit.h"
#include "../EngineLib/Common/SUBPATH.h"
#include "../EngineLib/G-Logic/GLogic.h"
#include "../RanLogic/GLogicDataMan.h"
#include "../RanLogic/GLogicData.h"
#include "../RanLogic/Item/GLItemMan.h"
#include "../RanLogic/Skill/GLSkill.h"
#include "../RanLogic/Character/GLCharData.h"
#include "../RanLogicServer/DxServerInstance.h"
#include "../SigmaCore/SigmaCore.h"
#include <fstream>

CGMCharEditApp theApp;
BEGIN_MESSAGE_MAP(CGMCharEditApp, CWinApp)
END_MESSAGE_MAP()
CGMCharEditApp::CGMCharEditApp() {
    sc::initialize();
    GLogicData::GetInstance().LoadCountryFile();
    m_ServiceProvier = GLogicData::GetInstance().GetServiceProvider();
    m_pPath = new SUBPATH(m_ServiceProvier);
}
CGMCharEditApp::~CGMCharEditApp() {
    delete m_pPath;
    GLogicData::GetInstance().ReleaseInstance();
    sc::finalize();
}
void CGMCharEditApp::OnAppAbout() {}
static std::string Utf8Name(const char* name) {
    std::string result(name ? name : "");
    for(size_t i=0;i<result.size();++i) if(result[i]=='\t'||result[i]=='\r'||result[i]=='\n') result[i]=' ';
    int count=MultiByteToWideChar(874,0,result.c_str(),-1,NULL,0);
    if(count<1) return result;
    std::vector<wchar_t> wide(count);
    MultiByteToWideChar(874,0,result.c_str(),-1,&wide[0],count);
    count=WideCharToMultiByte(CP_UTF8,0,&wide[0],-1,NULL,0,NULL,NULL);
    std::vector<char> utf8(count);
    WideCharToMultiByte(CP_UTF8,0,&wide[0],-1,&utf8[0],count,NULL,NULL);
    return &utf8[0];
}
BOOL CGMCharEditApp::InitInstance() {
    InitCommonControls();
    CWinApp::InitInstance();
    if(!AfxOleInit()) return FALSE;
    char exe[MAX_PATH]={0}; GetModuleFileNameA(NULL,exe,MAX_PATH);
    std::string path(exe); path=path.substr(0,path.find_last_of("\\"));
    // The managed UI starts this helper inside the selected GS data folder.
    char data[MAX_PATH]={0}; GetCurrentDirectoryA(MAX_PATH,data);
    GLOGIC::SetGlogicPackFile(FALSE);
    GLOGIC::SetGlogicZipFile(TRUE);
    GLOGIC::SetEngineZipFile(TRUE);
    if(FAILED(GMTOOL::Create(data,m_pPath,m_ServiceProvier,NULL,
        boost::function<void(std::string)>(),boost::function<void(unsigned int)>(),EditorLoad::GMCharEdit))) return FALSE;
    if(!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Items) ||
       !GLogicData::GetInstance().EnsureEditorData(EditorLoad::Skills)) return FALSE;
    std::ofstream items((path+"\\items.tsv").c_str(),std::ios::binary);
    items<<"MID\tSID\tName\tWidth\tHeight\tMaxStack\tType\tVersion\tBasicAttackDamage\tBasicDefence\tMainColor\tSubColor\n";
    for(WORD mid=0;mid<GLItemMan::MAX_MID;++mid) for(WORD sid=0;sid<GLItemMan::MAX_SID;++sid) {
        SITEM* item=GLItemMan::GetInstance().GetItem(mid,sid); if(!item) continue;
        items<<mid<<'\t'<<sid<<'\t'<<Utf8Name(item->GetName())<<'\t'
             <<1<<'\t'<<1<<'\t'
             <<(item->ISPILE()?item->sDrugOp.wPileNum:1)<<'\t'<<(int)item->BasicType()<<'\t'
             <<SINVENITEM_SAVE::VERSION<<"\t-1\t-1\t0\t0\n";
    }
    std::ofstream skills((path+"\\skills.tsv").c_str(),std::ios::binary);
    skills<<"MID\tSID\tName\tMaxLevel\tClassMask\n";
    for(WORD mid=0;mid<EMSKILLCLASS_NSIZE;++mid) for(WORD sid=0;sid<GLSkillMan::MAX_CLASSSKILL;++sid) {
        GLSKILL* skill=GLSkillMan::GetInstance().GetData(mid,sid); if(!skill) continue;
        skills<<mid<<'\t'<<sid<<'\t'<<Utf8Name(skill->GetName())<<'\t'
              <<skill->m_sBASIC.dwMAXLEVEL<<'\t'<<skill->m_sLEARN.dwCLASS<<'\n';
    }
    std::ofstream format((path+"\\format.txt").c_str());
    format<<"SCHARSKILL="<<sizeof(SCHARSKILL)<<"\nItemVersion="<<SINVENITEM_SAVE::VERSION<<"\nDefaultLines="<<GLCONST_CHAR::wInvenDefaultLine<<"\n";
    items.close(); skills.close(); format.close();
    GMTOOL::CleanUp();
    return FALSE;
}
