//-------------------------------------------------------------------------------------- 
// Global variables 
//-------------------------------------------------------------------------------------- 
float4x4 g_matVP; 
float4   g_vLightDiffuse; 
float3   g_vLightAmbient; 
float3   g_vLightSpecular; 
float3   g_vLightDir; 
float3   g_vCameraFrom; 
float3   g_vWorldNormal; 
float3   g_vLightLevel; 
float3   g_vLevelFlowColor; 
float4   g_vUserColor1; 
float4   g_vUserColor2; 
int      g_nPointLightNum; 
float4   g_vPos_Range_PL[4]; 
float4   g_vDiff_PL[4]; 
int      g_nCurNumBones; 
 
static const int MAX_MATRICES = 26;
float4x3 g_matWorldMatrixArray[MAX_MATRICES] : WORLDMATRIXARRAY;

 
texture Texture_0; 
texture Texture_1; 
texture ShininessTex; 
 
sampler Texture2D_0 = sampler_state 
{ 
    Texture = (Texture_0); 
}; 
 
sampler Texture2D_1 = sampler_state 
{ 
    Texture = (Texture_1); 
}; 
 
 
sampler ShininessTexSampler = sampler_state  
{ 
    Texture = (ShininessTex); 
    AddressU  = MIRROR; 
    AddressV  = MIRROR; 
}; 
 
texture LevelFlowTex; 
 
sampler LevelFlowTexSampler = sampler_state  
{ 
    Texture = (LevelFlowTex); 
    AddressU  = MIRROR; 
    AddressV  = MIRROR; 
}; 
 
texture LightMapDayTex; 
 
sampler LightMapDayTexSampler = sampler_state  
{ 
    Texture = (LightMapDayTex); 
    AddressU  = MIRROR; 
    AddressV  = MIRROR; 
}; 
 
texture LightMapNightTex; 
 
sampler LightMapNightTexSampler = sampler_state  
{ 
    Texture = (LightMapNightTex); 
    AddressU  = MIRROR; 
    AddressV  = MIRROR; 
}; 
 
texture LightMapAvgTex; 
 
sampler LightMapAvgTexSampler = sampler_state  
{ 
    Texture = (LightMapAvgTex); 
    AddressU  = MIRROR; 
    AddressV  = MIRROR; 
}; 
 
//-------------------------------------------------------------------------------------- 
// Basic vertex transformation 
//-------------------------------------------------------------------------------------- 
struct VS_INPUT { 
    float4 Position        : POSITION; 
    float4 NormalTangent   : TEXCOORD0;	// NormalTangent.xyz - Normal.xyz   // NormalTangent.w  - Tangent.x 
    float4 TangentTexCoord : TEXCOORD1;    // TangentTexCoord.xy  - Tangen.yz  // TangentTexCoord.zw - TexCoord.xy 
    float4 BlendWeights    : BLENDWEIGHT;  
    float4 BlendIndices    : BLENDINDICES; 
}; 
 
struct VS_OUTPUT  
{ 
    float4 Position    : POSITION; 
    float4 vColor0     : COLOR0; 
    float2 TexCoord    : TEXCOORD0; 
    float3 Normal      : TEXCOORD1; 
    float3 Tangent     : TEXCOORD2; 
    float3 Binormal    : TEXCOORD3; 
    float3 vHalfVector : TEXCOORD4; 
    float3 vEyeVector  : TEXCOORD5; 
}; 
 
VS_OUTPUT VS( VS_INPUT In, uniform int NumBones )  
{ 
    VS_OUTPUT Out; 
 
    float3 vPos = 0.0f; 
    float3 vNormal = 0.0f; 
    float3 vTangent = 0.0f; 
    float3 vNormal_IN = In.NormalTangent.xyz/32767.f; 
    float3 vTangent_IN = float3( In.NormalTangent.w, In.TangentTexCoord.x, In.TangentTexCoord.y ); 
    vTangent_IN = vTangent_IN.xyz/32767.f; 
    float  fLastWeight = 0.0f; 
 
    float BlendWeightsArray[4] = (float[4])In.BlendWeights; 
    int   IndexArray[4]        = (int[4])In.BlendIndices; 
    for (int i = 0; i < 4; ++i) 
    { 
        BlendWeightsArray[i] = BlendWeightsArray[i]/32767.f; 
    } 
 
    for (int iBone = 0; iBone < NumBones-1; iBone++) 
    { 
        fLastWeight = fLastWeight + BlendWeightsArray[iBone]; 
        vPos += mul(In.Position, g_matWorldMatrixArray[IndexArray[iBone]]) * BlendWeightsArray[iBone]; 
        vNormal += mul(vNormal_IN, g_matWorldMatrixArray[IndexArray[iBone]]) * BlendWeightsArray[iBone]; 
        vTangent += mul(vTangent_IN, g_matWorldMatrixArray[IndexArray[iBone]]) * BlendWeightsArray[iBone]; 
    } 
    fLastWeight = 1.0f - fLastWeight; 
 
    vPos += (mul(In.Position, g_matWorldMatrixArray[IndexArray[NumBones-1]]) * fLastWeight); 
    vNormal += (mul(vNormal_IN, g_matWorldMatrixArray[IndexArray[NumBones-1]]) * fLastWeight); 
    vTangent += (mul(vTangent_IN, g_matWorldMatrixArray[IndexArray[NumBones-1]]) * fLastWeight); 
 
    Out.Position = mul(float4(vPos.xyz, 1.0f), g_matVP); 
 
    // Set up the tangent frame in world space 
    Out.Normal = normalize( vNormal ); 
    Out.Tangent = normalize( vTangent ); 
    Out.Binormal = cross( Out.Normal, Out.Tangent ); 
 
    if( In.TangentTexCoord.z < 0.f )
    {
        Out.Binormal = -Out.Binormal; 
    }
 
    // Pass the texture coordinate 
    Out.TexCoord.xy = In.TangentTexCoord.zw/32767.f; 
 
    float3 vPointColor = 0.f; 
    for ( int i=0; i<g_nPointLightNum; ++i ) 
    { 
        float3 afPosDir = g_vPos_Range_PL[i].xyz - vPos; 
        float fLength = length( afPosDir ); 
        fLength = (g_vPos_Range_PL[i].w-fLength)/g_vPos_Range_PL[i].w; 
        fLength = max( fLength, 0 ); 
        afPosDir = normalize( afPosDir ); 
        float fDotPL = saturate( dot( afPosDir, Out.Normal ) ); 
        vPointColor += g_vDiff_PL[i].xyz * fLength * fDotPL; 
    } 
    Out.vColor0.xyz = vPointColor; 
    Out.vColor0.w = 1.f; 
 
    // HalfVector 
    float3 vHalf = g_vCameraFrom - vPos; 
    vHalf = normalize( vHalf ); 
    Out.vEyeVector = vHalf; 
    vHalf += g_vLightDir; 
    Out.vHalfVector = normalize( vHalf ); 
 
    return Out; 
} 

//--------------------------------------------------------------------------------------------- 
//					R e f l e c t i o n  V e c t o r 
float3 GetReflectionVector( VS_OUTPUT In ) 
{ 
    float fDot = dot( In.vEyeVector, g_vWorldNormal ); 
    return (2*fDot*g_vWorldNormal) - In.vEyeVector; 
} 

//--------------------------------------------------------------------------------------------- 
//					D i f f u s e 
float4 GetDiffuse( VS_OUTPUT In ) 
{ 
    float4 color; 
    color = 1.f; 
    color.xyzw = (tex2D(Texture2D_0,In.TexCoord.xy)).xyzw; 
    return color; 
} 

//--------------------------------------------------------------------------------------------- 
//					U s e r C o l o r 1 
float4 GetUserColor1( VS_OUTPUT In ) 
{ 
    float4 color = 0.f; 
    return color; 
} 

//--------------------------------------------------------------------------------------------- 
//					U s e r C o l o r 2 
float4 GetUserColor2( VS_OUTPUT In ) 
{ 
    float4 color = 0.f; 
    return color; 
} 

//--------------------------------------------------------------------------------------------- 
//					U s e r  C o l o r 
float4 AddUserColor( float4 vDiffuseColor, float4 vUserTexMask1, float4 vUserTexMask2 ) 
{ 
    float4 color; 
    float4 vColor1, vColor2;       
    vColor1 = ( 2 * vDiffuseColor ) * g_vUserColor1; 
    vColor2 = ( 2 * vDiffuseColor ) * g_vUserColor2; 
    float4 vDestColor = vDiffuseColor - ( ( vDiffuseColor * vUserTexMask1 ) + ( vDiffuseColor * vUserTexMask2 ) ); 
    float4 vOverlay = ( vColor1 * vUserTexMask1 ) + ( vColor2 * vUserTexMask2 ); 
    color = vDestColor + vOverlay; 
    return color; 
} 

//--------------------------------------------------------------------------------------------- 
//					D i f f u s e P o w e r 
float GetDiffusePower()  
{ 
    return 1; 
} 

//--------------------------------------------------------------------------------------------- 
//					A m b i e n t P o w e r 
float GetAmbientPower()  
{ 
    return 1; 
} 

//--------------------------------------------------------------------------------------------- 
//					S p e c u l a r P o w e r 
float GetSpecularPower()  
{ 
    return 1; 
} 

//--------------------------------------------------------------------------------------------- 
//					S h i n i n e s s P o w e r 
float GetShininessPower()  
{ 
    return 0.25; 
} 

//--------------------------------------------------------------------------------------------- 
//					Level P o w e r 
float GetLevelPower()  
{ 
    return 1.5; 
} 

//--------------------------------------------------------------------------------------------- 
//					L e v e l F l o w P o w e r 
float GetLevelFlowPower()  
{ 
    return 0.7; 
} 

//--------------------------------------------------------------------------------------------- 
//					S h i n i n e s s 
float GetShininess( VS_OUTPUT In ) 
{ 
    float ShininessMap = 1.f;  
 
    // 내적 계산   
    float fDot = saturate( dot( In.vHalfVector, g_vWorldNormal ) ); 
 
    // ShininessMap 
    ShininessMap = (tex2D(Texture2D_1,In.TexCoord.xy)).xxxx; 
 
    // 최종 계산 
    return tex2D( ShininessTexSampler, float2(fDot,GetShininessPower()*ShininessMap) );  
}   
 
//--------------------------------------------------------------------------------------------- 
//					S p e c u l a r 
float3 GetSpecular( VS_OUTPUT In ) 
{ 
    float3 Specular = 1.f;  
 
    // Specular * Shininess map  
    Specular = (tex2D(Texture2D_1,In.TexCoord.xy)).zzzz; 
    return Specular * GetShininess( In ) * GetSpecularPower() * g_vLightSpecular; 
}   
 
//--------------------------------------------------------------------------------------------- 
//					E m i s s i v e 
float3 GetEmissive( VS_OUTPUT In ) 
{ 
    float3 color; 
    color = 0.f; 
    color = ((tex2D(Texture2D_0,In.TexCoord.xy)).xyzw *  pow(((1.00000000) - max((0.00000000),dot(In.vEyeVector,g_vWorldNormal))),(5)) ); 
    return color; 
} 

//--------------------------------------------------------------------------------------------- 
//					O p a c i t y 
float GetOpacity( VS_OUTPUT In ) 
{ 
    float color = 1.f; 
    color = (tex2D(Texture2D_0,In.TexCoord.xy)).wwww; 
    return color; 
} 

//--------------------------------------------------------------------------------------------- 
//					N o r m a l 
float3 GetNormal( VS_OUTPUT In ) 
{ 
    float4 color; 
    color = 1.f; 
    color.xyzw = (tex2D(Texture2D_1,In.TexCoord.xy)).xyzw; 
     
    // If using a signed texture, we must unbias the normal map data 
    float3 Normal; 
    Normal.xy = (color.wy * 2) - 1; 
    Normal.z = 1.f - saturate( dot( Normal.xy, Normal.xy ) ); 
    
    // Move the normal from tangent space to world space 
    float3x3 mTangentFrame = { In.Tangent, In.Binormal, In.Normal }; 
    Normal = mul( Normal, mTangentFrame ); 
    Normal = normalize( Normal ); 
 
    return Normal;  
}  
 
//--------------------------------------------------------------------------------------------- 
//					L e v e l 
float GetLevel( VS_OUTPUT In ) 
{ 
    float fLevel = 0.f;  
 
    return fLevel; 
}   
 
//---------------------------------------------------------------------------------------------------------- 
//					P	S	_	2	0 
float4 PS( VS_OUTPUT In ) : COLOR0  
{ 
    // NormalTexture 
    g_vWorldNormal = GetNormal( In ); 
 
    // DiffuseTexture 
    float4 vColor = GetDiffuse( In ); 
 
    // UserColor 
    vColor = AddUserColor( vColor, GetUserColor1( In ), GetUserColor2( In ) ); 
 
    // Specular값 계산      
    float3 vSpecular = GetSpecular( In ); 
     
    // EmissiveTexture 
    float3 vEmissive = GetEmissive( In ); 
     
    // NormalTexture  
    float fOpacity = GetOpacity( In ); 
     
    // 내적 계산 
    float fDiffuseDot = saturate( dot( g_vLightDir, g_vWorldNormal ) ); 
    float3 vDiffuse = g_vLightDiffuse * fDiffuseDot * GetDiffusePower(); 
 
    // Ambient + Specular 
    float3 vColorTemp = (g_vLightAmbient * GetAmbientPower()) + vDiffuse; // Diffuse + Ambient
    vColorTemp += In.vColor0.xyz;                                       // (Diff+Ambient+Point) PointLight 색 추가 
    vColor.xyz *= vColorTemp;                                         // Texture * Level 
    vColor.xyz += vSpecular;                                          // Texture * Level + Spec 
    vColor.xyz += vEmissive;                                          // Texture * Level + Spec + Emissive 
    vColor.w = fOpacity * g_vLightDiffuse.w; 
 
    return vColor; 
} 

//---------------------------------------------------------------------------------------------------------- 
//					P	S	_	2	0 
float4 PS_Level( VS_OUTPUT In ) : COLOR0  
{ 
    // NormalTexture 
    g_vWorldNormal = GetNormal( In ); 
 
    // Level 
    float fLevel = GetLevel( In ); 
 
    // DiffuseTexture 
    float4 vColor = GetDiffuse( In ); 
 
    // UserColor 
    vColor = AddUserColor( vColor, GetUserColor1( In ), GetUserColor2( In ) ); 
 
    // Specular값 계산      
    float3 vSpecular = GetSpecular( In ); 
     
    // EmissiveTexture 
    float3 vEmissive = GetEmissive( In ); 
     
    // NormalTexture  
    float fOpacity = GetOpacity( In ); 
     
    // 내적 계산 
    float fDiffuseDot = saturate( dot( g_vLightDir, g_vWorldNormal ) ); 
    float3 vDiffuse = g_vLightDiffuse * fDiffuseDot * GetDiffusePower(); 
 
    // Ambient + Specular 
    float fLevelA = min( 1.f, fLevel ); 
    float3 vColorTemp = (g_vLightAmbient * GetAmbientPower()) + vDiffuse; // Diffuse + Ambient
    vColorTemp += In.vColor0.xyz;                                       // (Diff+Ambient+Point) PointLight 색 추가 
    vColorTemp = (g_vLightLevel*GetLevelPower()*fLevelA) + (vColorTemp)*(1-fLevelA);  // Level적용(Diff+Ambient+Point) 
    vColor.xyz *= vColorTemp;                                         // Texture * Level 
    vColor.xyz += vSpecular;                                          // Texture * Level + Spec 
    vColor.xyz += vEmissive;                                          // Texture * Level + Spec + Emissive 
    vColor.w = fOpacity; 
 
    return vColor; 
} 

//---------------------------------------------------------------------------------------------------------- 
//					P	S	_	2	0 
float4 PS_Flow( VS_OUTPUT In ) : COLOR0  
{ 
    // NormalTexture 
    g_vWorldNormal = GetNormal( In ); 
 
    // Level 
    float fLevel = GetLevel( In ); 
 
    // DiffuseTexture 
    float4 vColor = GetDiffuse( In ); 
 
    // UserColor 
    vColor = AddUserColor( vColor, GetUserColor1( In ), GetUserColor2( In ) ); 
 
    // Specular값 계산      
    float3 vSpecular = GetSpecular( In ); 
     
    // EmissiveTexture 
    float3 vEmissive = GetEmissive( In ); 
     
    // NormalTexture  
    float fOpacity = GetOpacity( In ); 
     
    // 내적 계산 
    float fDiffuseDot = saturate( dot( g_vLightDir, g_vWorldNormal ) ); 
    float3 vDiffuse = g_vLightDiffuse * fDiffuseDot * GetDiffusePower(); 
 
    // Ambient + Specular 
    float fLevelA = min( 1.f, fLevel ); 
    float3 vColorTemp = (g_vLightAmbient * GetAmbientPower()) + vDiffuse; // Diffuse + Ambient
    vColorTemp += In.vColor0.xyz;                                       // (Diff+Ambient+Point) PointLight 색 추가 
    vColorTemp = (g_vLightLevel*GetLevelPower()*fLevelA) + (vColorTemp)*(1-fLevelA);  // Level적용(Diff+Ambient+Point) 
    vColor.xyz *= vColorTemp;                                         // Texture * Level 
    vColor.xyz += vSpecular;                                          // Texture * Level + Spec 
    vColor.xyz += vEmissive;                                          // Texture * Level + Spec + Emissive 
    vColor.w = fOpacity; 
 
    // LevelFlow 
    fLevelA = min( 1.f, fLevel ); 
    float3 vLevelFlow = tex2D( LevelFlowTexSampler, float2(g_vWorldNormal.x, g_vWorldNormal.y) ); 
    vLevelFlow *= g_vLevelFlowColor * GetLevelFlowPower() * fLevelA; 
    vColor.xyz += vLevelFlow; 
    return vColor; 
} 

 VertexShader g_vsArray[4] = { compile vs_2_0 VS(1), 
                               compile vs_2_0 VS(2), 
                               compile vs_2_0 VS(3), 
                               compile vs_2_0 VS(4) }; 
 
///////////////////////////////////////////////////////////////////////  
//	Techniques 
technique VisualMaterial 
{ 
    pass P0 
    { 
        ALPHATESTENABLE = TRUE; 
        ALPHAFUNC = GREATEREQUAL; 
        ALPHAREF = 84; 
 
        VertexShader = (g_vsArray[g_nCurNumBones]); 
        PixelShader  = compile ps_2_0 PS(); 
    } 
    pass P1 
    { 
        ALPHATESTENABLE = TRUE; 
        ALPHAFUNC = GREATEREQUAL; 
        ALPHAREF = 84; 
 
        VertexShader = (g_vsArray[g_nCurNumBones]); 
        PixelShader  = compile ps_2_0 PS_Level(); 
    } 
    pass P2 
    { 
        ALPHATESTENABLE = TRUE; 
        ALPHAFUNC = GREATEREQUAL; 
        ALPHAREF = 84; 
 
        VertexShader = (g_vsArray[g_nCurNumBones]); 
        PixelShader  = compile ps_2_0 PS_Flow(); 
    } 
} 
