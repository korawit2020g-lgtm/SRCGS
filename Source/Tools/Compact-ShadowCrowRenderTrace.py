from pathlib import Path
import re

root=Path(__file__).resolve().parents[1]
p=root/'EngineLib/DxMeshs/SkinMesh/DxSkinChar.cpp'
s=p.read_bytes().decode('latin1')
a=s.index('\t\tif (SkinRenderDiagnostic::Matches(m_szFileName))')
b=s.index('\r\n\t\t}',a)+len('\r\n\t\t}')
block=s[a:b]
print('Removed repeated gate blocks:',s.count(block))
s=s.replace(block,'')
insert='''	if (SkinRenderDiagnostic::Matches(m_szFileName))
	{
		for (DWORD tracePart=0; tracePart<PIECE_SIZE; ++tracePart)
			if (!m_PartArray[tracePart].IsCompletedLINK())
				SkinRenderDiagnostic::Once(m_szFileName, 4, sc::string::format("waiting for part %1% cps=%2%", tracePart, m_PartArray[tracePart].GetFileName()));
	}
'''.replace('\n','\r\n')
s=s.replace('\tSkinRenderDiagnostic::Once(m_szFileName, 3,',insert+'\tSkinRenderDiagnostic::Once(m_szFileName, 3,',1)
p.write_bytes(s.encode('latin1'))
# Avoid formatting messages on every frame or for any other character model.
files=[
 'EngineLib/DxMeshs/SkinMesh/DxSkinChar.cpp',
 'EngineLib/DxMeshs/SkinMesh/DxSkinPieceContainer.cpp',
 'EngineLib/DxMeshs/SkinMesh/DxCharPart.cpp',
 'RanLogicClient/Crow/GLCrowClient.cpp',
 'EngineLib/DxTools/MaterialSkin/DxMultiMaterialSkinMesh.cpp',
 'EngineLib/DxTools/MaterialSkin/MaterialSkinMesh.cpp',
]
for relative in files:
 p=root/relative;s=p.read_bytes().decode('latin1')
 # The inserted calls use a one-line file expression and numeric stage.
 pattern=r'(?m)^(\s*)(SkinRenderDiagnostic::Once\((.+?), (\d+), sc::string::format\(.+)$'
 s=re.sub(pattern,lambda m:m[1]+'if (SkinRenderDiagnostic::Needed('+m[3]+', '+m[4]+'))\r\n'+m[1]+'\t'+m[2],s)
 p.write_bytes(s.encode('latin1'))
