import common.bindless;
import common.scene;
import common.octahedron;
import common.settings;
import clusters;
import common.fullscreen;

struct PushConstants
{
    uint albedoRMIndex;
    uint normalIndex;
    uint ssaoIndex;
    uint depthIndex;
    float2 screenSize;
    float2 padding;
    int3 clusterDimensions;
    float shadowMapSize;
    float ambientStrength;
    float ambientShadowStrength;
    float decalNormalThreshold;
};

[vk::push_constant]
ConstantBuffer<PushConstants> pc;

[vk::binding(0, 1)]
ConstantBuffer<scene::Camera> CameraUBO; // TODO: Rename to camera

[vk::binding(0, 2)]
ConstantBuffer<scene::Scene> SceneUBO; // TODO: Rename to scene

[vk::binding(0, 3)]
RWStructuredBuffer<scene::PointLightArray> PointLightSSBO; // TODO: Rename to pointLights

[vk::binding(0, 4)]
ConstantBuffer<BloomSettings> BloomSettingsUBO; // TODO: Rename to bloomSettings

[vk::binding(0, 5)]
StructuredBuffer<uint> AtomicCount; // TODO: Rename to atomicCount

[vk::binding(1, 5)]
StructuredBuffer<LightCell> LightCells; // TODO: Rename to lightCells

[vk::binding(2, 5)]
StructuredBuffer<uint> LightIndices; // TODO: Rename to lightIndices

[vk::binding(0, 6)]
ConstantBuffer<scene::DecalArray> DecalUB; // TODO: Rename to decals

struct FSOutput
{
    float4 color : SV_Target0;
    float4 brightness: SV_Target1;
};

const static float PI = 3.14159265359;

float DistributionGGX(float3 N, float3 H, float roughness);
float GeometrySchlickGGX(float NoV, float roughness);
float GeometrySmith(float3 N, float3 V, float3 L, float roughness);
float3 FresnelSchlick(float cosTheta, float3 F0);
float3 FresnelSchlickRoughness(float cosTheta, float3 F0, float roughness);
float3 CalculateBRDF(float3 normal, float3 view, float3 lightDir, float3 albedo, float3 F0, float metallic, float roughness, float3 lightColor);
float CalculateAttenuation(float3 lightPos, float3 position, float range);
float CalculateShadowBias(float cosTheta, float baseBias);
float3 CalculateDiffuseIBL(float3 normal, float3 albedo, uint irradianceIndex);
float3 CalculateSpecularIBL(float3 normal, float3 viewDir, float roughness, float3 F, uint prefilterIndex, uint brdfLUTIndex);
void DirectionalShadowMap(float3 position, float bias, inout float shadow);

float3 applyFog(in float3 color, in float distanceToPoint);

// stackoverflow.com/questions/51108596/linearize-depth
float LinearDepth(float z, float near, float far)
{
    return near * far / (far + z * (near - far));
}

[shader("fragment")]
FSOutput main_frag(fullscreen::VSOutput input)
{
    FSOutput output;

    float4 albedoRMSample = bindless_color_textures[pc.albedoRMIndex].Sample(input.texCoord);
    float4 normalSample = bindless_color_textures[pc.normalIndex].Sample(input.texCoord);
    float depthSample = bindless_depth_textures[pc.depthIndex].Sample(input.texCoord).r;
    float ambientOcclusion = bindless_color_textures[pc.ssaoIndex].Sample(input.texCoord).r;

    float linearDepthCulling = LinearDepth(1.0 - depthSample, CameraUBO.zNear, CameraUBO.zFar);

    float zFloat = pc.clusterDimensions.z;
    float log2FarDivNear = log2(CameraUBO.zFar / CameraUBO.zNear);
    float log2Near = log2(CameraUBO.zNear);

    float sliceScaling = zFloat / log2FarDivNear;
    float sliceBias = -(zFloat * log2Near / log2FarDivNear);
    uint zIndex = uint(max(log2(linearDepthCulling) * sliceScaling + sliceBias, 0.0));
    float2 tileSize =
    float2(pc.screenSize.x / float(16),
    pc.screenSize.y / float(9));

    uint3 cluster = uint3(
        uint(input.position.x / tileSize.x),
        uint(input.position.y / tileSize.y),
        zIndex);


    uint clusterIndex =
        cluster.x +
        cluster.y * pc.clusterDimensions.x +
        cluster.z * pc.clusterDimensions.x * pc.clusterDimensions.y;

    uint lightCount = LightCells[clusterIndex].count;
    uint lightIndexOffset = LightCells[clusterIndex].offset;

    float3 albedo = albedoRMSample.rgb;
    float roughness;
    float metallic;
    scene::DecodeRM(albedoRMSample.a, roughness, metallic);
    float3 normal = OctDecode(normalSample.rg);
    float3 position = scene::ReconstructWorldPosition(depthSample, input.texCoord, CameraUBO.inverseVP);

    if (normal.x == 0.0 && normal.y == 0.0)
    {
        discard;
    }

    // Decal calculations
    for (uint decalIndex = 0; decalIndex < DecalUB.count; decalIndex++)
    {
        scene::Decal currentDecal = DecalUB.decals[decalIndex];

        // transform pixel pos to decal box space
        float4 positionObjectSpace = mul(currentDecal.invModel, float4(position, 1.0f));

        // check if pixel is within decal box
        if (abs(positionObjectSpace.x) - 0.5f <= 0.0f &&
            abs(positionObjectSpace.y) - 0.5f <= 0.0f &&
            abs(positionObjectSpace.z) - 0.5f <= 0.0f)
        {
            // make sure there's no side stretching
            if (dot(normalize(normal), currentDecal.orientation) - pc.decalNormalThreshold > 0.0f)
            {
                float2 decalTexCoord = positionObjectSpace.xy + 0.5f;
                float4 decalAlbedo = bindless_color_textures[currentDecal.albedoIndex].Sample(decalTexCoord);
                float decalBlend = decalAlbedo.w;
                albedo = lerp(albedo, decalAlbedo.xyz, decalBlend);
            }
        }
    }

    // Start light calculations
    float3 Lo = float3(0.0);
    float3 N = normalize(normal);
    float3 V = normalize(CameraUBO.cameraPosition - position);
    float3 R = reflect(V, N);

    float3 F0 = float3(0.04);
    F0 = lerp(F0, albedo, metallic);
    float3 F = FresnelSchlickRoughness(max(dot(N, V), 0.0), F0, roughness);
    float3 kS = F;
    float3 kD = 1.0 - kS;
    //kD *= 1.0 - metallic;

    // Directional Light Calculations
    float3 lightDir = SceneUBO.directionalLight.direction.xyz;
    float cosTheta = max(dot(N, lightDir), 0.0);
    float bias = CalculateShadowBias(cosTheta, SceneUBO.directionalLight.direction.w);
    Lo += CalculateBRDF(N, V, lightDir, albedo, F0, metallic, roughness, SceneUBO.directionalLight.color.rgb);

    float3 pointLightLo = float3(0.0);
    for (int i = 0; i < lightCount; i++)
    {
        uint lightIndex = LightIndices[i + lightIndexOffset];
        scene::PointLight light = PointLightSSBO[0].lights[lightIndex];

        float3 lightPos = light.position.xyz;
        float3 L = normalize(lightPos - position);
        float attenuation = CalculateAttenuation(lightPos, position, light.range);
        float3 lightColor = light.color.rgb * attenuation * light.intensity;

        pointLightLo += CalculateBRDF(N, V, L, albedo, F0, metallic, roughness, lightColor);
    }

    // IBL Contributions
    float3 diffuseIBL = CalculateDiffuseIBL(N, albedo, SceneUBO.irradianceIndex);
    float3 ambient = (kD * diffuseIBL) * ambientOcclusion;

    float shadow = 0.0;
    DirectionalShadowMap(position, bias, shadow);

    float ambientShadow = (1.0 - (1.0 - shadow) * pc.ambientShadowStrength);

    float3 litColor = float3((Lo * shadow) + pointLightLo + (ambient * pc.ambientStrength) * ambientShadow);

    float linearDepth = distance(position, CameraUBO.cameraPosition);
    output.color = float4(applyFog(litColor, linearDepth), 1.0);

    // We store brightness for bloom later on
    float brightnessStrength = dot(output.color.rgb, BloomSettingsUBO.colorWeights);
    float3 brightnessColor = output.color.rgb * (brightnessStrength * BloomSettingsUBO.gradientStrength);
    brightnessColor = min(brightnessColor, BloomSettingsUBO.maxBrightnessExtraction);
    output.brightness = float4(brightnessColor, 1.0);

    return output;
}

float3 applyFog(in float3 color, in float distanceToPoint)
{
    float fogAmount = 1.0 - exp(-distanceToPoint * SceneUBO.fogDensity);
    return lerp(color, SceneUBO.fogColor, fogAmount);
}


float DistributionGGX(float3 N, float3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NoH = max(dot(N, H), 0.0);
    float NoH2 = NoH * NoH;

    float nom = a2;
    float denom = (NoH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}

float GeometrySchlickGGX(float NoV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;

    float nom = NoV;
    float denom = NoV * (1.0 - k) + k;

    return nom / denom;
}

float GeometrySmith(float3 N, float3 V, float3 L, float roughness)
{
    float NoV = max(dot(N, V), 0.0);
    float NoL = max(dot(N, L), 0.0);
    float ggx1 = GeometrySchlickGGX(NoV, roughness);
    float ggx2 = GeometrySchlickGGX(NoL, roughness);

    return ggx1 * ggx2;
}

float3 FresnelSchlick(float cosTheta, float3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float3 FresnelSchlickRoughness(float cosTheta, float3 F0, float roughness)
{
    return F0 + (max(float3(1.0 - roughness), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float CalculateAttenuation(float3 lightPos, float3 position, float range) {
    float distance = length(lightPos - position);
    return max(1.0 - (distance / range), 0.0) / (distance * distance);
}

float CalculateShadowBias(float cosTheta, float baseBias) {
    float bias = max(baseBias * (1.0 - cosTheta), baseBias);
    return clamp(bias, 0.0, baseBias);
}

float3 CalculateDiffuseIBL(float3 normal, float3 albedo, uint irradianceIndex) {
    float3 irradiance = bindless_cubemap_textures[irradianceIndex].Sample(-normal).rgb;
    return irradiance * albedo;
}

float3 CalculateSpecularIBL(float3 normal, float3 viewDir, float roughness, float3 F, uint prefilterIndex, uint brdfLUTIndex) {
    const float MAX_REFLECTION_LOD = 5.0;
    float3 R = reflect(viewDir, normal);
    float3 prefilteredColor = bindless_cubemap_textures[prefilterIndex].SampleLevel(R, roughness * MAX_REFLECTION_LOD).rgb;
    float2 envBRDF = bindless_color_textures[brdfLUTIndex].Sample(float2(clamp(dot(normal, viewDir), 0.0, 0.99), roughness)).rg;
    return prefilteredColor * (F * envBRDF.x + envBRDF.y);
}

void DirectionalShadowMap(float3 position, float bias, inout float shadow)
{
    const float4 shadowCoord = mul(SceneUBO.directionalLight.depthBiasMVP, float4(position, 1.0));
    const float4 testCoord = mul(SceneUBO.directionalLight.lightVP, float4(position, 1.0));

    float staticVisibility = 1.0;
    float dynamicVisibility = 1.0;
    const float depthFactor = testCoord.z - bias;

    for (int i = 0;i < 4; i++) {
        const int index = int(16.0 * scene::randomIndex(floor(shadowCoord.xyx * SceneUBO.directionalLight.poissonWorldOffset), i)) % 16;
        staticVisibility -= 0.25 * (1.0 - bindless_shadowmap_textures[SceneUBO.staticShadowMapIndex].SampleCmpLevelZero(shadowCoord.xy + scene::poissonDisk[index] / SceneUBO.directionalLight.poissonConstant, depthFactor / testCoord.w).r);
        dynamicVisibility -= 0.25 * (1.0 - bindless_shadowmap_textures[SceneUBO.dynamicShadowMapIndex].SampleCmpLevelZero(shadowCoord.xy + scene::poissonDisk[index] / SceneUBO.directionalLight.poissonConstant, depthFactor / testCoord.w).r);
    }
    shadow = min(staticVisibility, dynamicVisibility);
}


float3 CalculateBRDF(float3 normal, float3 view, float3 lightDir, float3 albedo, float3 F0, float metallic, float roughness, float3 lightColor)
{
    float3 H = normalize(view + lightDir);
    float3 F = FresnelSchlick(max(dot(H, view), 0.0), F0);
    float NDF = DistributionGGX(normal, H, roughness);
    float G = GeometrySmith(normal, view, lightDir, roughness);

    float3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(normal, view), 0.0) * max(dot(normal, lightDir), 0.0) + 0.0001;
    float3 specular = numerator / denominator;

    float3 kS = F;
    float3 kD = float3(1.0) - kS;
    kD *= 1.0 - metallic;

    float NoL = max(dot(normal, lightDir), 0.0);

    return (kD * albedo / PI + specular) * lightColor * NoL;
}

