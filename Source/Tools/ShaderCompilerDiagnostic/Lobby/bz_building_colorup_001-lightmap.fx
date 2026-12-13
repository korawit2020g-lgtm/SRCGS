//-------------------------------------------------------------------------------------- 
// Global variables 
//-------------------------------------------------------------------------------------- 
float4x4 g_matWorld; 
float4x4 g_matWVP; 
float4   g_vLightDiffuse; 
float3   g_vLightAmbient; 
float3   g_vLightSpecular; 
float4   g_vLightDir; 
float2   g_vFog; 
float3   g_vCameraFrom; 
float3   g_vWorldNormal; 
float2   g_vLightMapUV_Offset; 
float2   g_vDayNightWeight; 

float4 g_vUniformPixelVector_0; 
 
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
    float4 vColor          : COLOR0; 
    float4 NormalTangent   : TEXCOORD0;	// NormalTangent.xyz - Normal.xyz  // NormalTangent.w  - Tangent.x 
    float2 TangentYZ       : TEXCOORD1;    // NormalTangent.xy  - Tangen.yz 
    float2 TexCoord0       : TEXCOORD2;    // UV 
    float2 TexCoord1       : TEXCOORD3;    // UV 
}; 
 
struct VS_OUTPUT  
{ 
    float4 Position    : POSITION; 
    float4 vColor0     : COLOR0; 
    float2 TexCoord    : TEXCOORD0; 
    float2 TexCoordLM  : TEXCOORD1; 
    float3 Normal      : TEXCOORD2; 
    float3 Tangent     : TEXCOORD3; 
    float3 Binormal    : TEXCOORD4; 
    float3 vHalfVector : TEXCOORD5; 
    float3 vEyeVector  : TEXCOORD6; 
    float  fFog        : FOG; 
}; 
 
VS_OUTPUT VS( VS_INPUT In )  
{ 
    VS_OUTPUT Out; 
     
    // Now that we have the calculated weight, add in the final influence 
    Out.Position = mul(g_matWVP, In.Position); 
    Out.Normal.xyz = mul(g_matWorld, In.NormalTangent.xyz/32767.f); 
    Out.Normal = normalize( Out.Normal ) * g_vLightDir.w; 
 
    // Tangent 
    float3 Tangent = float3( In.NormalTangent.w, In.TangentYZ.x, In.TangentYZ.y ); 
    Out.Tangent = mul(g_matWorld, Tangent/32767.f); 
    Out.Tangent = normalize( Out.Tangent ); 
 
    // Set up the tangent frame in world space 
    Out.Binormal = cross( Out.Normal, Out.Tangent ); 
 
    // Pass the texture coordinate 
    Out.TexCoord.xy = In.TexCoord0; 
 
    // Pass the texture coordinate 
    Out.TexCoordLM.xy = In.TexCoord1/32767.f; 
    Out.TexCoordLM.xy += g_vLightMapUV_Offset; 
 
    Out.vColor0 = In.vColor; 
 
    // HalfVector 
    float3 vHalf = g_vCameraFrom - mul(g_matWorld, In.Position); 
    vHalf = normalize( vHalf ); 
    Out.vEyeVector = vHalf; 
    vHalf += g_vLightDir; 
    Out.vHalfVector = normalize( vHalf ); 
 
    Out.fFog = saturate((g_vFog.x - Out.Position.z) / g_vFog.y); 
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
    return 0.5; 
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
 
    // 최종 계산 
    return tex2D( ShininessTexSampler, float2(fDot,GetShininessPower()*ShininessMap) );  
}   
 
//--------------------------------------------------------------------------------------------- 
//					S p e c u l a r 
float3 GetSpecular( VS_OUTPUT In ) 
{ 
    float3 Specular = 1.f;  
 
    // Specular * Shininess map  
    return Specular * GetShininess( In ) * GetSpecularPower() * g_vLightSpecular; 
}   
 
//--------------------------------------------------------------------------------------------- 
//					E m i s s i v e 
float3 GetEmissive( VS_OUTPUT In ) 
{ 
    float3 color; 
    color = 0.f; 
    color = (sin(0.628319*(tex2D(Texture2D_1,In.TexCoord.xy)).xyzw) * g_vUniformPixelVector_0); 
    return color; 
} 

//--------------------------------------------------------------------------------------------- 
//					O p a c i t y 
float GetOpacity( VS_OUTPUT In ) 
{ 
    float color = 1.f; 
    return color; 
} 

//--------------------------------------------------------------------------------------------- 
//					N o r m a l 
float3 GetNormal( VS_OUTPUT In ) 
{ 
    float4 color; 
    color = 1.f; 
 
    float3 Normal; 
    Normal = normalize( In.Normal ); 
 
    return Normal;  
}  
 
//---------------------------------------------------------------------------------------------------------- 
//					P	S	_	2	0 
float4 PS( VS_OUTPUT In ) : COLOR0  
{ 
    // NormalTexture 
    g_vWorldNormal = GetNormal( In ); 
 
    // DiffuseTexture 
    float4 vColor = GetDiffuse( In ); 
    vColor *= In.vColor0; 
 
    // Specular값 계산      
    float3 vSpecular = GetSpecular( In ); 
     
    // EmissiveTexture 
    float3 vEmissive = GetEmissive( In ); 
     
    // NormalTexture  
    float fOpacity = GetOpacity( In ); 
    fOpacity = fOpacity * In.vColor0.w; 
     
    // 내적 계산 
    float fDiffuseDot = saturate( dot( g_vLightDir, g_vWorldNormal ) ); 
    float3 vDiffuse = g_vLightDiffuse * fDiffuseDot * GetDiffusePower(); 
 
    // Ambient + Specular 
    float3 vColorTemp = (g_vLightAmbient * GetAmbientPower()) + vDiffuse; // Diffuse + Ambient
    vColor.xyz *= vColorTemp;                                         // Texture * (Diff+Ambient+Point) 
    vColor.xyz += vSpecular;                                          // Texture * (Diff+Ambient+Point) + Spec 
    vColor.xyz += vEmissive;                                          // Texture * (Diff+Ambient+Point) + Spec + Emissive 
    vColor.w = fOpacity * g_vLightDiffuse.w; 
 
    return vColor; 
} 
 
//---------------------------------------------------------------------------------------------------------- 
//					P	S   LightMap	_	2	0 
float4 PS_LM( VS_OUTPUT In ) : COLOR0  
{ 
    // NormalTexture 
    g_vWorldNormal = GetNormal( In ); 
 
    // DiffuseTexture 
    float4 vColor = GetDiffuse( In ); 
    vColor *= In.vColor0; 
 
    float4 vLightMapDay = tex2D( LightMapDayTexSampler, In.TexCoordLM ); 
    float4 vLightMapNight = tex2D( LightMapNightTexSampler, In.TexCoordLM ); 
 
    // Specular값 계산      
    float3 vSpecular = GetSpecular( In ); 
 
    // EmissiveTexture 
    float3 vEmissive = GetEmissive( In ); 
 
    // NormalTexture  
    float fOpacity = GetOpacity( In ); 
    fOpacity = fOpacity * In.vColor0.w; 
 
    // 기본 내적 계산 
    float3 vDiffuseColor = g_vLightDiffuse * GetDiffusePower(); 
    float3 vAmbientColor = g_vLightAmbient * GetAmbientPower(); 
    float fBaseDot = dot( g_vLightDir, normalize( In.Normal ) ); 
 
    // NormalMap 내적 계산 
    float fNormalDot = dot( g_vLightDir, normalize( g_vWorldNormal ) ); 
 
    // Ambient + Specular 
    float4 vLightColor = ( vLightMapDay*g_vDayNightWeight.x + vLightMapNight*g_vDayNightWeight.y ) * 2; 
    fNormalDot = (fNormalDot - fBaseDot)*1.f; 
    fNormalDot = max( fNormalDot, -1.f ) + 1.f;       // -1~1 -> 0~2 
    vColor.xyz *= vLightColor * fNormalDot;                                  // Texture * (Diff+Ambient+Point) 
    vColor.xyz += vLightColor.xyz * vSpecular;       // Texture * (Diff+Ambient+Point) + Spec 
    vColor.xyz += vEmissive;                                   // Texture * (Diff+Ambient+Point) + Spec + Emissive 
    vColor.w = fOpacity * g_vLightDiffuse.w; 
 
    return vColor; 
} 

///////////////////////////////////////////////////////////////////////  
//	Techniques 
technique VisualMaterial 
{ 
    pass P0 
    { 
 
        VertexShader = compile vs_2_0 VS(); 
        PixelShader  = compile ps_2_0 PS_LM(); 
    } 
    pass P1 
    { 
 
        VertexShader = compile vs_2_0 VS(); 
        PixelShader  = compile ps_2_0 PS(); 
    } 
} 
