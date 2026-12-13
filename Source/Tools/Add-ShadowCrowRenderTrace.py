from pathlib import Path
from datetime import datetime
import shutil

root = Path(__file__).resolve().parents[1]
previous = sorted((root / 'Tools/Backups').glob('*-shadow-crow-trace'))
backup = previous[-1] if previous else root / 'Tools/Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-shadow-crow-trace')

def edit(relative, transform, include):
    p = root / relative
    data = p.read_bytes()
    if b'SkinRenderDiagnostic.h' in data:
        return
    dest = backup / relative
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(p, dest)
    # Latin-1 preserves all legacy source bytes while adding ASCII code.
    text = data.decode('latin1')
    pos = text.index('\n') + 1
    text = text[:pos] + '#include "' + include + '"\r\n' + text[pos:]
    text = transform(text)
    p.write_bytes(text.encode('latin1'))

def section(s, start, end, transform):
    a=s.index(start); b=s.index(end,a+len(start))
    return s[:a]+transform(s[a:b])+s[b:]

def char(s):
    def valid(t):
        t=t.replace('{\r\n','{\r\n\tSkinRenderDiagnostic::Once(m_szFileName, 0, "entered render validation");\r\n',1)
        t=t.replace('return FALSE;', '{ SkinRenderDiagnostic::Once(m_szFileName, 1, "waiting for active skeleton"); return FALSE; }',1)
        t=t.replace('\t\t\treturn FALSE;', '\t\t{ SkinRenderDiagnostic::Once(m_szFileName, 2, "waiting for default animation"); return FALSE; }',1)
        return t.replace('\treturn TRUE;', '\tSkinRenderDiagnostic::Once(m_szFileName, 3, "skeleton and default animation ready");\r\n\treturn TRUE;',1)
    s=section(s,'BOOL DxSkinChar::IsValidForRender()','HRESULT DxSkinChar::RenderFixed',valid)
    # Trace both fixed and material paths without changing their readiness policy.
    token='if( !m_bCompleted_PartLoad_FirstCreate )\r\n\t{'
    replacement=token+'\r\n\t\tif (SkinRenderDiagnostic::Matches(m_szFileName))\r\n\t\t{\r\n\t\t\tfor (DWORD tracePart=0; tracePart<PIECE_SIZE; ++tracePart)\r\n\t\t\t\tif (!m_PartArray[tracePart].IsCompletedLINK())\r\n\t\t\t\t\tSkinRenderDiagnostic::Once(m_szFileName, 4, sc::string::format("waiting for part %1% cps=%2%", tracePart, m_PartArray[tracePart].GetFileName()));\r\n\t\t}'
    s=s.replace(token,replacement)
    return s

def piece(s):
    def update(t):
        t=t.replace('{\r\n','{\r\n\tSkinRenderDiagnostic::Once(m_szFileName, 5, "piece update entered");\r\n',1)
        t=t.replace('if( m_skinMeshRes.Update() )\r\n\t\t{','if( m_skinMeshRes.Update() )\r\n\t\t{\r\n\t\t\tSkinRenderDiagnostic::Once(m_szFileName, 6, "mesh resource ready");',1)
        t=t.replace('\t\t\t\tm_pmcMesh = NULL;', '\t\t\t\tSkinRenderDiagnostic::Once(m_szFileName, 7, "waiting for material or effect textures");\r\n\t\t\t\tm_pmcMesh = NULL;',1)
        t=t.replace('m_bCompletedLOAD = TRUE;', 'm_bCompletedLOAD = TRUE;\r\n\t\t\tSkinRenderDiagnostic::Once(m_szFileName, 8, sc::string::format("piece ready mesh=%1% materials=%2% effects=%3% groups=%4%", m_szMeshName, m_dwMaterialNum, m_vecEFFECT.size(), m_pmcMesh->m_dwNumAttributeGroups));',1)
        return t
    s=section(s,'BOOL DxSkinPiece::NSThreadCORE_UpdateData','BOOL DxSkinPiece::ImmediatelyLoad',update)
    def material(t):
        t=t.replace('if ( !m_vecEFFECT[j]->IsEnableEffTexture( bTexThread ) )\r\n\t\t\treturn FALSE;', 'if ( !m_vecEFFECT[j]->IsEnableEffTexture( bTexThread ) )\r\n\t\t{\r\n\t\t\tSkinRenderDiagnostic::Once(m_szFileName, 9, sc::string::format("effect texture wait index=%1% type=%2%", j, m_vecEFFECT[j]->GetTypeID()));\r\n\t\t\treturn FALSE;\r\n\t\t}',1)
        t=t.replace('if ( !m_arrayMaterialPiece[i].IsLoadingOK_MainTexLoad() )\r\n\t\t\treturn FALSE;', 'if ( !m_arrayMaterialPiece[i].IsLoadingOK_MainTexLoad() )\r\n\t\t{\r\n\t\t\tSkinRenderDiagnostic::Once(m_szFileName, 10, sc::string::format("base texture wait index=%1% file=%2%", i, m_arrayMaterialPiece[i].m_strTexture));\r\n\t\t\treturn FALSE;\r\n\t\t}',1)
        return t
    return section(s,'BOOL DxSkinPiece::SetMaterialSetting','BOOL DxSkinPiece::SelectMesh',material)

def part(s):
    def enable(t):
        t=t.replace('{\r\n','{\r\n\tif (SkinRenderDiagnostic::Matches(GetFileName()))\r\n\t\tSkinRenderDiagnostic::Once(GetFileName(), 11, sc::string::format("part gate mesh=%1% render=%2% matrices=%3% flags=%4% linked=%5%", m_rMeshContainer != NULL, m_bRender, GetBoneMatrices() != NULL, m_dwFlags, m_bCompletedLINK));\r\n',1)
        t=t.replace('\treturn TRUE;', '\tSkinRenderDiagnostic::Once(GetFileName(), 12, "part render ready");\r\n\treturn TRUE;',1)
        return t
    s=section(s,'BOOL DxCharPart::IsEnableRender()','const D3DXMATRIXA16* DxCharPart::GetBoneMatrices',enable)
    def opaque(t):
        t=t.replace('{\r\n','{\r\n\tSkinRenderDiagnostic::Once(GetFileName(), 13, sc::string::format("opaque draw mesh type=%1% groups=%2%", dynamic_cast<DxSkinMesh9_Material*>(m_rSkinMesh) != NULL, m_rMeshContainer ? m_rMeshContainer->m_dwNumAttributeGroups : 0));\r\n',1)
        return t
    return section(s,'BOOL DxCharPart::DrawMeshContainerMaterialOpaque','void DxCharPart::RenderMaterialHardAlpha',opaque)

def crow(s):
    def render(t):
        t=t.replace('{\r\n','{\r\n\tconst char* traceFile = m_pSkinChar ? m_pSkinChar->GetFileName() : NULL;\r\n\tSkinRenderDiagnostic::Once(traceFile, 20, sc::string::format("crow render entered quality=%1% detail=%2%", RENDERPARAM::g_emCharacterQulity, RANPARAM::emAroundDetail));\r\n',1)
        t=t.replace('return S_FALSE;', '{ SkinRenderDiagnostic::Once(traceFile, 21, "crow visibility rejected"); return S_FALSE; }',1)
        t=t.replace('if ( !NSOcclusionCulling::VisibleOcclusionCharZone( m_vMax, m_vMin ) )\r\n\t\treturn S_FALSE;', 'if ( !NSOcclusionCulling::VisibleOcclusionCharZone( m_vMax, m_vMin ) )\r\n\t{ SkinRenderDiagnostic::Once(traceFile, 22, "crow occlusion rejected"); return S_FALSE; }',1)
        marker='if ( !COLLISION::IsCollisionVolume ( cv, m_vMax, m_vMin ) )\r\n\t{'
        t=t.replace(marker,marker+'\r\n\t\tSkinRenderDiagnostic::Once(traceFile, 23, "crow frustum rejected");',1)
        t=t.replace('\tUpdateQuestNpcState();', '\tSkinRenderDiagnostic::Once(traceFile, 24, "crow passed visibility, occlusion and frustum");\r\n\tUpdateQuestNpcState();',1)
        return t
    return section(s,'HRESULT GLCrowClient::Render (','HRESULT GLCrowClient::RenderSoftAlpha',render)

def multi(s):
    def opaque(t):
        t=t.replace('{\r\n','{\r\n\tSkinRenderDiagnostic::Once(sMaterialSystem.m_strTexture.c_str(), 30, sc::string::format("material draw type=%1% baseOff=%2% alpha=%3% palette=%4% influences=%5% matrix0Y=%6%", m_vecType[ipattr], sMaterialSystem.m_bBaseRenderOff, fAlpha, pMeshContainer->m_dwNumPaletteEntries, pMeshContainer->m_dwNumInfl, arrayBoneMatrices ? arrayBoneMatrices[0]._42 : 0));\r\n',1)
        t=t.replace('\tm_vecMesh[ipattr]->Render\r\n', '\tSkinRenderDiagnostic::Once(sMaterialSystem.m_strTexture.c_str(), 31, "material opaque passed texture and baseOff gates");\r\n\tm_vecMesh[ipattr]->Render\r\n',1)
        return t
    return section(s,'void DxMultiMaterialSkinMesh::RenderOpaque','void DxMultiMaterialSkinMesh::RenderHardAlpha',opaque)

def skin(s):
    start=s.index('BOOL MaterialSkinMesh::Render(')
    end=s.index('BOOL MaterialSkinMesh::RenderObject',start)
    t=s[start:end]
    t=t.replace('if ( !m_pMesh )\r\n\t\treturn FALSE;', 'if ( !m_pMesh )\r\n\t{ SkinRenderDiagnostic::Once(sMaterialSystem.m_strTexture.c_str(), 32, "material mesh missing"); return FALSE; }',1)
    t=t.replace('if ( !pFX )\r\n\t\treturn FALSE;', 'if ( !pFX )\r\n\t{ SkinRenderDiagnostic::Once(sMaterialSystem.m_strTexture.c_str(), 33, "material shader missing"); return FALSE; }',1)
    t=t.replace('RenderCommon( pFX, m_pMesh );','RenderCommon( pFX, m_pMesh, sMaterialSystem.m_strTexture.c_str() );')
    t=t.replace('if ( hr != D3D_OK )\r\n\t\t{\r\n\t\t\treturn FALSE;', 'if ( hr != D3D_OK )\r\n\t\t{\r\n\t\t\tSkinRenderDiagnostic::Once(sMaterialSystem.m_strTexture.c_str(), 34, sc::string::format("material technique failed hr=%1%", hr));\r\n\t\t\treturn FALSE;')
    s=s[:start]+t+s[end:]
    s=s.replace('void MaterialSkinMesh::RenderCommon( ID3DXEffect* pFX, LPD3DXMESH pMesh )','void MaterialSkinMesh::RenderCommon( ID3DXEffect* pFX, LPD3DXMESH pMesh, const char* traceFile )',1)
    def common(t):
        t=t.replace('if ( hr == D3D_OK )\r\n\t{','SkinRenderDiagnostic::Once(traceFile, 35, sc::string::format("effect Begin hr=%1% passes=%2% selected=%3%", hr, SUCCEEDED(hr) ? numPasses : 0, nPass));\r\n\tif ( hr == D3D_OK )\r\n\t{',1)
        t=t.replace('hr = pFX->BeginPass( nPass );','hr = pFX->BeginPass( nPass );\r\n\t\t\tSkinRenderDiagnostic::Once(traceFile, 36, sc::string::format("effect BeginPass hr=%1%", hr));',1)
        t=t.replace('pMesh->DrawSubset( 0 );','HRESULT drawResult = pMesh->DrawSubset( 0 );\r\n\t\t\t\tSkinRenderDiagnostic::Once(traceFile, 37, sc::string::format("DrawSubset hr=%1% vertices=%2% faces=%3%", drawResult, pMesh->GetNumVertices(), pMesh->GetNumFaces()));',1)
        return t
    return section(s,'void MaterialSkinMesh::RenderCommon(','void MaterialSkinMesh::RenderCommonPass',common)

edit('EngineLib/DxMeshs/SkinMesh/DxSkinChar.cpp',char,'SkinRenderDiagnostic.h')
edit('EngineLib/DxMeshs/SkinMesh/DxSkinPieceContainer.cpp',piece,'SkinRenderDiagnostic.h')
edit('EngineLib/DxMeshs/SkinMesh/DxCharPart.cpp',part,'SkinRenderDiagnostic.h')
edit('RanLogicClient/Crow/GLCrowClient.cpp',crow,'../../EngineLib/DxMeshs/SkinMesh/SkinRenderDiagnostic.h')
edit('EngineLib/DxTools/MaterialSkin/DxMultiMaterialSkinMesh.cpp',multi,'../../DxMeshs/SkinMesh/SkinRenderDiagnostic.h')
edit('EngineLib/DxTools/MaterialSkin/MaterialSkinMesh.cpp',skin,'../../DxMeshs/SkinMesh/SkinRenderDiagnostic.h')
p=root/'EngineLib/DxTools/MaterialSkin/MaterialSkinMesh.h'
dest=backup/p.relative_to(root);dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest)
s=p.read_bytes();old=b'void RenderCommon( ID3DXEffect* pFX, LPD3DXMESH pMesh );';assert s.count(old)==1
p.write_bytes(s.replace(old,b'void RenderCommon( ID3DXEffect* pFX, LPD3DXMESH pMesh, const char* traceFile = NULL );'))
for rel in ('_Bin/x64/Release/Game.exe','_Bin/x64/Release/Game.pdb'):
 p=root/rel;dest=backup/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest)
print('Backup:',backup)
