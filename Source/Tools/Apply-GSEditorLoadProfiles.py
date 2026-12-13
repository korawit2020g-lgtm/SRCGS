"""One-time, byte-preserving editor loading change; keep every original in backup."""
from pathlib import Path
from datetime import datetime
import hashlib, json, shutil

root = Path(__file__).resolve().parents[1]
backup = root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-editor-load-profiles')
changes = {}

def read(name):
    if name not in changes:
        changes[name] = (root/name).read_bytes()
    return changes[name]

def replace(name, old, new, count=1):
    old = old.replace('\n','\r\n').encode('ascii')
    new = new.replace('\n','\r\n').encode('ascii')
    data = read(name)
    if data.count(old) != count:
        raise SystemExit(f'Unexpected match count in {name}: {data.count(old)} != {count}')
    changes[name] = data.replace(old, new)

for name, include in [('RanLogic/GLogicDataMan.h','"../EngineLib/ServiceProviderDefine.h"'),
                      ('RanLogicServer/DxServerInstance.h','"../RanLogic/Network/NetLogicDefine.h"')]:
    path = '"./EditorLoadProfile.h"' if name.startswith('RanLogic/') else '"../RanLogic/EditorLoadProfile.h"'
    replace(name, '#include '+include, '#include '+include+'\n#include '+path)

replace('RanLogic/GLogicDataMan.h', '    SUBPATH* m_pPath;', '''    bool m_editorLoadActive;
    unsigned int m_editorDataLoaded;
    unsigned int m_editorDataLoading;
    unsigned int m_editorDataFailed;
    SUBPATH* m_pPath;''')
replace('RanLogic/GLogicDataMan.h', '\t\tboost::function<void (unsigned int)> PercentCallbackFunc2=NULL);', '''        boost::function<void (unsigned int)> PercentCallbackFunc2=NULL,
        EditorLoad::Profile profile=EditorLoad::All);
    bool EnsureEditorData(EditorLoad::Data data,
        boost::function<void (std::string)> message=NULL);
    bool EnsureEditorAnimation(int charIndex);
    bool IsEditorLoadActive() const { return m_editorLoadActive; }''')
replace('RanLogicServer/DxServerInstance.h', '\t\tboost::function<void (unsigned int)> PercentCallbackFunc2=NULL);', '''        boost::function<void (unsigned int)> PercentCallbackFunc2=NULL,
        EditorLoad::Profile profile=EditorLoad::All);''')
replace('RanLogicServer/DxServerInstance.cpp', '\tboost::function<void (unsigned int)> PercentCallbackFunc2)\n{\n    HRESULT hr = S_OK;', '''    boost::function<void (unsigned int)> PercentCallbackFunc2,
    EditorLoad::Profile profile)
{
    HRESULT hr = S_OK;''')
replace('RanLogicServer/DxServerInstance.cpp', 'LoadData(TRUE, pPath, true, PercentCallbackFunc, PercentCallbackFunc2);', 'LoadData(TRUE, pPath, true, PercentCallbackFunc, PercentCallbackFunc2, profile);')
replace('RanLogic/GLogicDataMan.cpp', '    : m_pPath(NULL)', '''    : m_editorLoadActive(false)
    , m_editorDataLoaded(0)
    , m_editorDataLoading(0)
    , m_editorDataFailed(0)
    , m_pPath(NULL)''')
replace('RanLogic/GLogicDataMan.cpp', '\tboost::function<void (unsigned int)> PercentCallbackFunc2)\n{', '''    boost::function<void (unsigned int)> PercentCallbackFunc2,
    EditorLoad::Profile profile)
{
    if (profile < EditorLoad::All || profile > EditorLoad::MobNpcEdit)
        return E_INVALIDARG;
    m_editorLoadActive = bToolMode && profile != EditorLoad::All;
    m_editorDataLoaded = m_editorDataLoading = m_editorDataFailed = 0;''')
replace('RanLogic/GLogicDataMan.cpp', '        m_pLogicFile->LoadCountryFile();', '''        m_pLogicFile->LoadCountryFile();

    // Dedicated editors do not initialize the entire game/server data set.
    if (m_editorLoadActive)
    {
        EditorLoad::Data primary = EditorLoad::Items;
        if (profile == EditorLoad::SkillEdit) primary = EditorLoad::Skills;
        if (profile == EditorLoad::MobNpcEdit) primary = EditorLoad::Crows;
        GLStringTable::GetInstance().CLEAR();
        if (PercentCallbackFunc2) PercentCallbackFunc2(0);
        if (!EnsureEditorData(primary, PercentCallbackFunc)) return E_FAIL;
        if (PercentCallbackFunc) PercentCallbackFunc("Editor data ready");
        if (PercentCallbackFunc2) PercentCallbackFunc2(100);
        return S_OK;
    }''')
replace('RanLogic/GLogicDataMan.cpp', 'HRESULT GLogicData::ClearData()\n{', '''HRESULT GLogicData::ClearData()
{
    // Getters must never reload a deferred file during shutdown.
    m_editorLoadActive = false;
    m_editorDataLoaded = m_editorDataLoading = m_editorDataFailed = 0;''')

implementation = '''namespace
{
    // UI messages are synchronous. Do not send one for every item/text row.
    class EditorLoadMessage
    {
        boost::function<void (std::string)> m_message;
        DWORD m_lastTick;
        bool m_first;
    public:
        explicit EditorLoadMessage(boost::function<void (std::string)> message)
            : m_message(message), m_lastTick(0), m_first(true) {}
        void operator()(std::string text)
        {
            DWORD now = GetTickCount();
            if (m_message && (m_first || DWORD(now - m_lastTick) >= 100))
            {
                m_first = false;
                m_lastTick = now;
                m_message(text);
            }
        }
    };
}

bool GLogicData::EnsureEditorData(EditorLoad::Data data,
    boost::function<void (std::string)> message)
{
    if (!m_editorLoadActive) return true;
    if (data != EditorLoad::Items && data != EditorLoad::Skills && data != EditorLoad::Crows)
        return false;
    const unsigned int bit = static_cast<unsigned int>(data);
    if (m_editorDataFailed & bit) return false;
    if ((m_editorDataLoaded | m_editorDataLoading) & bit) return true;
    m_editorDataLoading |= bit; // Guard recursive lookups made by the file readers.
    const DWORD started = GetTickCount();
    boost::function<void (std::string)> progress;
    if (message) progress = EditorLoadMessage(message);
    const char* label = "Items";
    HRESULT result = S_OK;
    if (data == EditorLoad::Items)
    {
        // Pet type labels are item fields; pet models and init files stay deferred.
        if (message) message(m_pLogicFile->GetPetCommentFileName());
        CGLPetCommentFile petComments;
        if (!petComments.LOADFILE(m_pLogicFile->GetPetCommentFileName(), true)) result = E_FAIL;
        // These files provide item options, grinding and tooltip values.
        if (SUCCEEDED(result))
        {
            if (message) message(m_pLogicFile->GetRandomOptionServerFileName());
            result = RandomOption::LoadFile(RandomOption::LOAD_SERVER, m_pLogicFile, true);
        }
        if (SUCCEEDED(result) && GLUseFeatures::GetInstance().IsUsingSetItemUse() &&
            !GLItemSet::GetInstance().LoadFile(m_pLogicFile->GetSetListFileName(), true))
            result = E_FAIL;
        if (SUCCEEDED(result))
        {
            GLItemLevelMan::Instance()->LoadData();
            GLItemBasicStatMan::Instance()->LoadData();
            GLItemLinkSkillMan::Instance()->LoadData();
            result = ItemPeriodExtension::LoadFile(m_pLogicFile, true);
        }
        if (SUCCEEDED(result)) result = RandomAddon::Manager::GetInstance().LoadFile(m_pLogicFile);
        if (SUCCEEDED(result))
        {
            GLStringTable::GetInstance().CLEAR(GLStringTable::ITEM);
            if (!GLStringTable::GetInstance().LOADFILE(GLItemMan::_STRINGTABLE, GLStringTable::ITEM, progress))
                result = E_FAIL;
        }
        if (SUCCEEDED(result))
        {
            if (message) message(m_pLogicFile->GetItemFileName());
            result = GLItemMan::GetInstance().LoadFile(m_pLogicFile->GetItemFileName(), progress);
        }
        if (FAILED(result)) GLItemMan::GetInstance().FinalCleanup();
    }
    else if (data == EditorLoad::Skills)
    {
        label = "Skills";
        // Skill effects use the experience and transformation definitions.
        SKILL::ExperiencePoint::LoadFile(m_pLogicFile->GetSkillSpecExperiencePointFileName(), true);
        // Small class constants are needed by the skill property pages.
        // The model/animation data is still loaded per selected class on demand.
        if (GLCONST_CHAR::LOADFILE(m_pLogicFile->GetDefaultCharClassFileName(), TRUE))
            m_editorDataLoaded |= 8;
        result = GLTRANSFORMSET::LoadFile(m_pLogicFile->GetTransformSkinSetFileName(), true);
        if (SUCCEEDED(result))
        {
            GLStringTable::GetInstance().CLEAR(GLStringTable::SKILL);
            if (!GLStringTable::GetInstance().LOADFILE(GLSkillMan::_STRINGTABLE, GLStringTable::SKILL, progress))
                result = E_FAIL;
        }
        if (SUCCEEDED(result))
        {
            if (message) message(m_pLogicFile->GetSkillFileName());
            result = GLSkillMan::GetInstance().LoadFile(m_pLogicFile->GetSkillFileName(), true);
        }
        if (FAILED(result)) GLSkillMan::GetInstance().FinalCleanup();
    }
    else
    {
        label = "Crows";
        GLStringTable::GetInstance().CLEAR(GLStringTable::CROW);
        if (!GLStringTable::GetInstance().LOADFILE(GLCrowDataMan::_STRINGTABLE, GLStringTable::CROW, progress))
            result = E_FAIL;
        if (SUCCEEDED(result))
        {
            if (message) message(m_pLogicFile->GetCrowFileName());
            // Editor previews read their selected model separately; no server animation/talk preload.
            result = GLCrowDataMan::GetInstance().LoadFile(m_pLogicFile->GetCrowFileName(), FALSE, true, progress);
        }
        if (FAILED(result)) GLCrowDataMan::GetInstance().FinalCleanup();
    }
    m_editorDataLoading &= ~bit;
    if (FAILED(result))
    {
        m_editorDataFailed |= bit;
        const std::string error(sc::string::format("Editor %1% data load failed. See log for file details.", label));
        sc::writeLogError(error);
        AfxMessageBox(error.c_str(), MB_OK | MB_ICONSTOP);
        return false;
    }
    m_editorDataLoaded |= bit;
    sc::writeLogInfo(sc::string::format("Editor data %1% loaded in %2% ms", label, DWORD(GetTickCount() - started)));
    return true;
}

bool GLogicData::EnsureEditorAnimation(int charIndex)
{
    if (charIndex < 0 || charIndex >= GLCI_NUM_ACTOR) return false;
    if (!m_editorLoadActive) return GLCONST_CHAR::cCONSTCLASS[charIndex].m_pSkinDataDummy != NULL;
    const unsigned int definitions = 8;
    if (m_editorDataFailed & definitions) return false;
    if (!(m_editorDataLoaded & definitions))
    {
        if (!GLCONST_CHAR::LOADFILE(m_pLogicFile->GetDefaultCharClassFileName(), TRUE))
        {
            m_editorDataFailed |= definitions;
            sc::writeLogError("Editor character definitions load failed");
            return false;
        }
        m_editorDataLoaded |= definitions;
    }
    GLCONST_CHARCLASS& character = GLCONST_CHAR::cCONSTCLASS[charIndex];
    if (!character.m_pSkinDataDummy)
        character.LoadAniSet(GLCONST_CHAR::szCharSkin[charIndex], true);
    return character.m_pSkinDataDummy != NULL;
}

'''
replace('RanLogic/GLogicDataMan.cpp', 'HRESULT GLogicData::LoadData(', implementation+'HRESULT GLogicData::LoadData(')

for tool, profile in [('ItemEdit','ItemEdit'),('SkillEdit','SkillEdit'),('MobNpcEdit','MobNpcEdit')]:
    name = f'{tool}/{tool}Dlg.cpp'
    old = 'boost::bind(&CSplashFactory::DisplayProgress, &factory, _1) );' if tool == 'ItemEdit' else 'boost::bind(&CSplashFactory::DisplayProgress, &factory, _1));'
    replace(name, old, 'boost::bind(&CSplashFactory::DisplayProgress, &factory, _1), EditorLoad::'+profile+');')
    data = read(name)
    # Select the active call, ignoring any commented copy above it.
    lines = data.splitlines(keepends=True)
    offset = 0
    starts = []
    for line in lines:
        if b'GMTOOL::Create(' in line and not line.lstrip().startswith(b'//'):
            starts.append(offset + line.index(b'GMTOOL::Create('))
        offset += len(line)
    assert len(starts) == 1
    start = starts[0]
    marker = ('EditorLoad::'+profile+');').encode()
    finish = data.index(marker,start) + len(marker)
    call = b'if (FAILED('+data[start:finish-1]+b'))\r\n    {\r\n        EndDialog(IDCANCEL);\r\n        return FALSE;\r\n    }'
    changes[name] = data[:start]+call+data[finish:]
    typ = {'ItemEdit':'ITEM','SkillEdit':'SKILL','MobNpcEdit':'CROW'}[tool]
    data = read(name)
    replace(name, 'GLStringTable::GetInstance().CLEAR();', 'GLStringTable::GetInstance().CLEAR(GLStringTable::'+typ+');', data.count(b'GLStringTable::GetInstance().CLEAR();'))

# Reloading an item string table must not load or erase unrelated editor tables.
for line in [
    '\t\tCGameTextMan::GetInstance().LoadText( RANPARAM::strSkillText.GetString(), CGameTextMan::EM_SKILL_TEXT, RANPARAM::strCountry, CGameTextMan::GAMETEXTMAN_LOADOP_REFACT );\n',
    '\t\tCGameTextMan::GetInstance().LoadText( RANPARAM::strCrowText.GetString(), CGameTextMan::EM_CROW_TEXT, RANPARAM::strCountry, CGameTextMan::GAMETEXTMAN_LOADOP_REFACT );\n',
    '\t\tGLStringTable::GetInstance().LOADFILE( GLCrowDataMan::GetInstance()._STRINGTABLE, GLStringTable::CROW );\n',
    '\t\tGLStringTable::GetInstance().LOADFILE( GLSkillMan::GetInstance()._STRINGTABLE, GLStringTable::SKILL );\n']:
    replace('ItemEdit/ItemEditDlg.cpp', line, '')
replace('MobNpcEdit/MobNpcEditDlg.cpp', 'LoadFile(dlg.GetFileName ().GetString(), TRUE, TRUE);', 'LoadFile(dlg.GetFileName ().GetString(), FALSE, TRUE);')
replace('SkillEdit/SkillViewDlg.cpp', '\tGLogicData::GetInstance().ClearData();', '''    // Closing a preview must not clear the editor's live, possibly edited tables.
    if (!GLogicData::GetInstance().IsEditorLoadActive())
        GLogicData::GetInstance().ClearData();''')
replace('SkillEdit/SkillEditDlg.cpp', '#include "../RanLogic/GLStringTable.h"', '#include "../RanLogic/GLStringTable.h"\n#include "../RanLogic/GLogicDataMan.h"')
replace('SkillEdit/SkillEditDlg.cpp', '\tGMTOOL::CleanUp ();\n\n\tm_pEngineDevice->FinalCleanup();', '\tGMTOOL::CleanUp ();\n    GLogicData::GetInstance().ClearData();\n\n\tm_pEngineDevice->FinalCleanup();')

replace('RanLogic/GLStringTable.h','\tvoid CLEAR(void);','\tvoid CLEAR(void);\n    void CLEAR(EMST_TYPE emType);')
replace('RanLogic/GLStringTable.cpp','void GLStringTable::SetCurrentMap(', '''void GLStringTable::CLEAR(EMST_TYPE emType)
{
    switch (emType)
    {
    case ITEM: m_mapItemStringTable.clear(); break;
    case SKILL: m_mapSkillStringTable.clear(); break;
    case CROW: m_mapCrowStringTable.clear(); break;
    default: GASSERT(FALSE); break;
    }
}

void GLStringTable::SetCurrentMap(''')
replace('RanLogic/GLStringTable.cpp', 'TEXT("String table load ( Item Manager )\\n( %d. )"), _iNextLine', 'TEXT("String table load ( %s )\\n( %d. )"),\n                emType == ITEM ? "Item Manager" : (emType == SKILL ? "Skill Manager" : "Crow Manager"), _iNextLine')

# All cross references use lazy lookups; unselected editors and game/server use All.
replace('RanLogic/Item/GLItemMan.cpp','#include "../GLogicData.h"','#include "../GLogicData.h"\n#include "../GLogicDataMan.h"')
replace('RanLogic/Crow/GLCrowDataMan.cpp','#include "./GLCrowDataMan.h"','#include "./GLCrowDataMan.h"\n#include "../GLogicDataMan.h"')
replace('RanLogic/Item/GLItemMan.cpp', 'SITEM* GLItemMan::GetItem(WORD wMID, WORD wSID)\n{', '''SITEM* GLItemMan::GetItem(WORD wMID, WORD wSID)
{
    if (wMID >= MAX_MID || wSID >= MAX_SID) return NULL;
    if (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Items)) return NULL;''')
replace('RanLogic/Item/GLItemMan.cpp', 'CItemNode* GLItemMan::GetItemNode ( WORD wMID, WORD wSID )\n{', '''CItemNode* GLItemMan::GetItemNode ( WORD wMID, WORD wSID )
{
    if (wMID >= MAX_MID || wSID >= MAX_SID) return NULL;
    if (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Items)) return NULL;''')
replace('RanLogic/Crow/GLCrowDataMan.cpp', 'SCROWDATA* GLCrowDataMan::GetCrowData(WORD wMID, WORD wSID)\n{', '''SCROWDATA* GLCrowDataMan::GetCrowData(WORD wMID, WORD wSID)
{
    if (wMID >= MAX_CROW_MID || wSID >= MAX_CROW_SID) return NULL;
    if (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Crows)) return NULL;''')
replace('RanLogic/Crow/GLCrowDataMan.cpp', 'SCROWDATA* GLCrowDataMan::GetMainCrowData ( WORD wMID )\n{', '''SCROWDATA* GLCrowDataMan::GetMainCrowData ( WORD wMID )
{
    if (wMID >= MAX_CROW_MID) return NULL;
    if (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Crows)) return NULL;''')
replace('RanLogic/Skill/GLSkill.cpp', 'GLSKILL* GLSkillMan::GetData(WORD wClass, WORD Index)\n{', '''GLSKILL* GLSkillMan::GetData(WORD wClass, WORD Index)
{
    if (wClass >= EMSKILLCLASS_NSIZE || Index >= MAX_CLASSSKILL) return NULL;
    if (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Skills)) return NULL;''')
replace('RanLogic/Skill/GLSkill.cpp', '    const GLSKILL* pSkillData = m_pSkills[MainId][SubId];', '''    if (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Skills)) return std::string();
    const GLSKILL* pSkillData = m_pSkills[MainId][SubId];''')

# Prevent unrelated NPC inventories from loading while looking up a monster name.
replace('RanLogic/Crow/GLCrowData.cpp', 'if ( GLItemMan::GetInstance().ValidTable() )', 'if ( !GLogicData::GetInstance().IsEditorLoadActive() && GLItemMan::GetInstance().ValidTable() )')

replace('SkillEdit/Edit/SkillData.cpp','#include "../../RanLogic/GLogicData.h"','#include "../../RanLogic/GLogicData.h"\n#include "../../RanLogic/GLogicDataMan.h"')
for name, skill in [('SkillEdit/Edit/SkillData.cpp','m_Item'),('RanLogic/Skill/GLSkill.cpp',None)]:
    old = '\t\tSANIMCONINFO* pAnimInfo = GLCONST_CHAR::cCONSTCLASS[emCharIndex].m_pSkinDataDummy->FindAniInfo('
    new = '''        SANIMCONINFO* pAnimInfo = GLogicData::GetInstance().EnsureEditorAnimation(emCharIndex)
            ? GLCONST_CHAR::cCONSTCLASS[emCharIndex].m_pSkinDataDummy->FindAniInfo('''
    # Limit replacements to the two animation reader sites, retaining their arguments.
    replace(name,old,new,2)
    args = 'm_Item.m_sEXT_DATA.emANIMTYPE, m_Item.m_sEXT_DATA.emANISTYPE);' if skill else 'm_sEXT_DATA.emANIMTYPE, m_sEXT_DATA.emANISTYPE);'
    replace(name,args,args[:-1]+' : NULL;',2)

# Validate every replacement in memory before touching any source file.
backup.mkdir(parents=True)
rows=[]
for name,new in changes.items():
    original=root/name
    saved=backup/name
    saved.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(original,saved)
    rows.append({'file':name,'before':hashlib.sha256(original.read_bytes()).hexdigest(),
                 'after':hashlib.sha256(new).hexdigest()})
for name,new in changes.items(): (root/name).write_bytes(new)
report={'created_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,
        'profiles':['ItemEdit','SkillEdit','MobNpcEdit'],'original_files_deleted':False}
(root/'Tools/editor-load-profiles-source.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Changed source files:',len(rows))
print('Backup:',backup)
