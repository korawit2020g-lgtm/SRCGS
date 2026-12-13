#define BONELISTEFF_TEXNAME_SIZE 64
struct EFFCHAR_PROPERTY {};
template < class T > class CMinMax
{
public:
	CMinMax()				
	{	
		min = T();	
		max = T();	
	}
	CMinMax( T min, T max ) 
	{	
		min = min;	
		max = max;	
	}

	virtual ~CMinMax() { }

public:
	T min;
	T max;


	T GetRange()
	{
		return abs( max - min ); 
	}	
};
struct EFFCHAR_PROPERTY_LINE2BONEEFF_0100 : public EFFCHAR_PROPERTY
{
	DWORD		m_dwFlag;
	DWORD		m_dwOtherColor;
	DWORD		m_dwParticlePec;	// 초당 나오는 파티클 갯수
	DWORD		m_dwColor;
	DWORD		m_dwColor2;
	D3DXVECTOR2	m_vLife;			// 최소,최대
	D3DXVECTOR3 m_vSize;			// 최소,최대,변화률
	D3DXVECTOR2	m_vScaleX;			// 스케일 확장.		~!! 처음스케일, 마지막 스케일
	D3DXVECTOR3	m_vScaleY;			// 스케일 확장.		~!! 처음스케일, Top 스케일, Botton스케일
	float		m_fShake;			// 흔들림 강도
	DWORD		m_dwSequenceCol;
	DWORD		m_dwSequenceRow;
	float		m_fCreateLength;	// 생성 될때 일정거리만큼 떨어뜨려준다.
	char		m_szTexture[BONELISTEFF_TEXNAME_SIZE];
	char		m_szTexture2[BONELISTEFF_TEXNAME_SIZE];

	EFFCHAR_PROPERTY_LINE2BONEEFF_0100() :
		m_dwFlag(0L),
		m_dwOtherColor(0),		// 1,2,3
		m_dwParticlePec(70),
		m_dwColor(0xffffffff),
		m_vLife(0.5f,0.5f),
		m_vSize(2.f,3.f,1.f),
		m_vScaleX(2.f,0.8f),
		m_vScaleY(10.f,1.f,0.f),
		m_fShake(0.1f),
		m_dwSequenceCol(8),
		m_dwSequenceRow(8),
		m_fCreateLength(1.f)
	{
		m_dwFlag = 0L;
		StringCchCopy( m_szTexture, BONELISTEFF_TEXNAME_SIZE, "" );
		StringCchCopy( m_szTexture2, BONELISTEFF_TEXNAME_SIZE, "" );
	}
};
struct EFFCHAR_PROPERTY_LINE2BONEEFF_0101 : public EFFCHAR_PROPERTY	//	데이터 포맷 변경 진행	
{
	DWORD		m_dwFlag;
	DWORD		m_dwOtherColor;
	DWORD		m_dwParticlePec;	// 초당 나오는 파티클 갯수
	DWORD		m_dwColor;
	DWORD		m_dwColor2;
	D3DXVECTOR2	m_vLife;			// 최소,최대
	D3DXVECTOR3 m_vSize;			// 최소,최대,변화률
	D3DXVECTOR2	m_vScaleX;			// 스케일 확장.		~!! 처음스케일, 마지막 스케일
	D3DXVECTOR3	m_vScaleY;			// 스케일 확장.		~!! 처음스케일, Top 스케일, Botton스케일
	float		m_fShake;			// 흔들림 강도
	DWORD		m_dwSequenceCol;
	DWORD		m_dwSequenceRow;
	float		m_fCreateLength;	// 생성 될때 일정거리만큼 떨어뜨려준다.
	CMinMax<float> m_fMinMaxDist;   // 본 to 카메라 사이의 거리
	CMinMax<float> m_fMinMaxTexRotate; // 텍스쳐 회전
	bool		m_bWithCamMove;		// 카메라에 따라 이동
	char		m_szTexture[BONELISTEFF_TEXNAME_SIZE];
	char		m_szTexture2[BONELISTEFF_TEXNAME_SIZE];

};
struct EFFCHAR_PROPERTY_LINE2BONEEFF : public EFFCHAR_PROPERTY  // 102, 103 은 동일하다.
{
	DWORD		m_dwFlag;
	DWORD		m_dwOtherColor;
	DWORD		m_dwParticlePec;	// 초당 나오는 파티클 갯수
	DWORD		m_dwColor;
	DWORD		m_dwColor2;
	DWORD		m_dwSequenceCol;
	DWORD		m_dwSequenceRow;
	float		m_fShake;			// 흔들림 강도
	float		m_fCreateLength;	// 생성 될때 일정거리만큼 떨어뜨려준다.
	bool		m_bWithCamMove;		// 카메라에 따라 이동
	D3DXVECTOR2	m_vLife;			// 최소,최대
	D3DXVECTOR3 m_vSize;			// 최소,최대,변화률
	D3DXVECTOR2	m_vScaleX;			// 스케일 확장.		~!! 처음스케일, 마지막 스케일
	D3DXVECTOR3	m_vScaleY;			// 스케일 확장.		~!! 처음스케일, Top 스케일, Botton스케일
	CMinMax<float> m_fMinMaxDist;   // 본 to 카메라 사이의 거리
	CMinMax<float> m_fMinMaxTexRotate; // 텍스쳐 회전
	char		m_szTexture[BONELISTEFF_TEXNAME_SIZE];
	char		m_szTexture2[BONELISTEFF_TEXNAME_SIZE];

	EFFCHAR_PROPERTY_LINE2BONEEFF() :
		m_dwFlag(0L),
		m_dwOtherColor(0),		// 1,2,3
		m_dwParticlePec(70),
		m_dwColor(0xffffffff),
		m_vLife(0.5f,0.5f),
		m_vSize(2.f,3.f,1.f),
		m_vScaleX(2.f,0.8f),
		m_vScaleY(10.f,1.f,0.f),
		m_fShake(0.1f),
		m_dwSequenceCol(8),
		m_dwSequenceRow(8),
		m_fCreateLength(1.f),
		m_bWithCamMove(TRUE)
	{
		m_fMinMaxDist.min = 4.0f;
		m_fMinMaxDist.max = 4.0f;
		m_fMinMaxTexRotate.min = 0.0f;
		m_fMinMaxTexRotate.max = 0.0f;
		m_dwFlag = 0L;
		StringCchCopy( m_szTexture, BONELISTEFF_TEXNAME_SIZE, "" );
		StringCchCopy( m_szTexture2, BONELISTEFF_TEXNAME_SIZE, "" );
	}

	void Assign( EFFCHAR_PROPERTY_LINE2BONEEFF_0100 &sOldProperty );
	void Assign( EFFCHAR_PROPERTY_LINE2BONEEFF_0101 &sOldProperty );
};