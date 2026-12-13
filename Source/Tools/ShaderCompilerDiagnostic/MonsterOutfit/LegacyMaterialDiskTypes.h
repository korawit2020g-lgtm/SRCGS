struct DXMATERIAL_SPECULAR
{
	BOOL	bSpecUse;
    DWORD   pTemp; // Reserved 32-bit value in legacy asset files; never a runtime pointer.
	char	szTexture[MAX_PATH];
	char	szSpecTex[MAX_PATH];

	DXMATERIAL_SPECULAR ()
        : bSpecUse(FALSE)
        , pTemp(0)
	{
		memset(szTexture, 0, sizeof(char) * (MAX_PATH));
		memset(szSpecTex, 0, sizeof(char) * (MAX_PATH));
	}
};
struct DXMATERIAL_CHAR_EFF_100
{
	BOOL    bEffUse;
	float   fMaterial_Power;
	DWORD   pTemp; // Reserved 32-bit value in legacy asset files; never a runtime pointer.
	char    szTexture[MAX_PATH];
	char    szEffTex[MAX_PATH];

	DXMATERIAL_CHAR_EFF_100()
		: pTemp(0)
	{
		memset(szTexture, 0, sizeof(char) * (MAX_PATH));
		memset(szEffTex, 0, sizeof(char) * (MAX_PATH));
	}
};
struct DXMATERIAL_CHAR_EFF_OLD
{
	BOOL			bEffUse;
	D3DMATERIALQ	d3dMaterial;
    DWORD   pTemp; // Reserved 32-bit value in legacy asset files; never a runtime pointer.
	char			szTexture[MAX_PATH];
	char			szEffTex[MAX_PATH];
};