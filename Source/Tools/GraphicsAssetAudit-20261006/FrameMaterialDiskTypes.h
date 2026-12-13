#define D3DMATERIALQ D3DMATERIAL9
struct DXMATERIAL_MULTITEX_OLD
{
	D3DMATERIALQ	rgMaterial;
	DWORD           pTemp;
	char			szTexture[MAX_PATH];
};
struct DXUSERMATERIAL_OLD
{
public:
	BOOL				bGlowUse;
	BOOL				bColorUse;
	D3DCOLOR			cColor;
    DWORD               pTemp;
	char				szTexture[MAX_PATH];
	char				szGlowTex[MAX_PATH];
};
struct DXMATERIAL_NEON_OLD
{
	BOOL				bUse;
	D3DXVECTOR2			vMoveTex;		// 이동
	D3DXVECTOR2			vScaleUV;		// 스케일 용
	D3DCOLOR			vColor;
	DWORD               pTemp1;
    DWORD               pTemp2;
	char				szTexture[MAX_PATH];
	char				szNeonTex[MAX_PATH];
};
struct DXMATERIAL_SPECREFLECT_OLD
{
	BOOL	bSpecUse;
	DWORD   pTemp;
	char	szTexture[MAX_PATH];
	char	szSpecTex[MAX_PATH];
};
struct DXMATERIAL_SPEC2_OLD
{
	BOOL    bSpecUse;
	DWORD   pTemp;
	char    szTexture[MAX_PATH];
	char    szSpecTex[MAX_PATH];
};