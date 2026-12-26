import common.bindless;
import common.settings;
import tonemapping.tonemapping;
import common.scene;
import common.octahedron;
import common.hashes;
import lighting.clusters;
import common.fullscreen;

struct FogTrails {
	struct GunShot {
    	float4 origin;
    	float4 direction;
	} gunShots[4];

    float4 playerTrailPositions[24];
};

struct PushConstants
{
    uint hdrTargetIndex;
    uint bloomTargetIndex;
    uint depthIndex;
    uint normalRIndex;

    uint screenWidth;
    uint screenHeight;
    float time;
    uint _padding1;

};

[vk::push_constant]
ConstantBuffer<PushConstants> pc;

[vk::binding(0, 1)]
ConstantBuffer<BloomSettings> BloomSettingsUBO; // TODO: Rename to bloomSettings

[vk::binding(0, 2)]
ConstantBuffer<scene::Camera> CameraUBO; // TODO: Rename to camera

[vk::binding(0, 3)]
ConstantBuffer<scene::Scene> SceneUBO; // TODO: Rename to scene

[vk::binding(0, 4)]
ConstantBuffer<FogTrails> FogTrailsUBO; // TODO: Rename to fogTrails

[vk::binding(0, 5)]
RWStructuredBuffer<scene::PointLightArray> PointLightSSBO; // TODO: Rename to pointLights

[vk::binding(0, 6)]
StructuredBuffer<uint> AtomicCount; // TODO: Rename to atomicCount

[vk::binding(1, 6)]
StructuredBuffer<LightCell> LightCells; // TODO: Rename to lightCells

[vk::binding(2, 6)]
StructuredBuffer<uint> LightIndices; // TODO: Rename to lightIndices

struct FSOutput
{
	float4 color : SV_Target0;
};

float3 getSunDirection() {
    const float3 lightDir = normalize(SceneUBO.directionalLight.direction.xyz); //sunDirection
    return lightDir;
}


float linearize_depth(float d, float zNear, float zFar)
{
    return zNear * zFar / (zFar + d * (zNear - zFar));
}


// ---- Constants ----
#define VOLUMETRIC_HEIGHT_OFFSET 10.0
#define HOLE_FEATHER 0.1 // Smoothness of the hole edges
#define MAX_STEPS 128
#define MAX_DIST 64.0

static const float3x3 m = float3x3(0.00, 1.60, 1.20, -1.60, 0.72, -0.96, -1.20, -0.96, 1.28);

// hash function
float hash(float n)
{
    return fract(cos(n) * 114514.1919);
}

// 3d noise function
float noise(in float3 x)
{
    float3 p = floor(x);
    float3 f = smoothstep(0.0, 1.0, fract(x));

    float n = p.x + p.y * 10.0 + p.z * 100.0;

    return lerp(
        lerp(lerp(hash(n + 0.0), hash(n + 1.0), f.x),
            lerp(hash(n + 10.0), hash(n + 11.0), f.x), f.y),
        lerp(lerp(hash(n + 100.0), hash(n + 101.0), f.x),
            lerp(hash(n + 110.0), hash(n + 111.0), f.x), f.y), f.z);
}

// Fractional Brownian motion
float fbm(float3 p)
{
    p = p - float3(1.5, 0.2, 0.0) * pc.time * 0.15;

    float f = 0.5000 * noise(p);
    p = mul(m, p);
    f += 0.2500 * noise(p);
    p = mul(m, p);
    f += 0.1666 * noise(p);
    p = mul(m, p);
    f += 0.0834 * noise(p);
    return f;
}

// ---- Hole logic ----
float distPointToRay(float3 p, float3 rayOrigin, float3 rayDir) {
    float3 op = p - rayOrigin;
    float t = dot(op, rayDir);
    float3 closestPoint = rayOrigin + t * rayDir;
    return length(p - closestPoint);
}

//https://iquilezles.org/articles/distfunctions/
float sdVerticalCapsule(float3 p, float h, float r)
{
    p.y -= clamp(p.y, 0.0, h);
    return length(p) - r;
}

// ---- Infinite Density Field ----
float density(float3 pos)
{



    // Just noise-based, optionally bias for "height" (e.g., less dense at y>2 or y<-2)
    float base = smoothstep(0.5, 1.0, fbm(float3(pos.x * 0.1, pos.y * 0.2, pos.z * 0.1)));
    float den = base * 1.4 - 0.2 - smoothstep(2.0, 4.0, abs(pos.y));

    // Fade out when z > 105 (starts at 105, fully gone at 110 for example)
    float zFade = 1.0 - smoothstep(95.0, 100.0, pos.z);
    den *= zFade;

    den = clamp(den, 0.0, 1.0);

    for (int i = 0; i < 8; i++) {

        const FogTrails::GunShot pcGunShot = FogTrailsUBO.gunShots[i];
        const float decay = pcGunShot.origin.a;
        if (decay < 0.001)
        {
            continue; // Skip if the gunshot is not active
        }
        float3 origin = pcGunShot.origin.xyz;
        origin.y -= VOLUMETRIC_HEIGHT_OFFSET; // Offset the origin to match the hole height
        float3 rayDir = normalize(pcGunShot.direction.xyz);
        //rayDir.y -= VOLUMETRIC_HEIGHT_OFFSET; // Offset the ray direction to match the hole height

        float dpr = distPointToRay(pos, origin, rayDir);
        float holeInfluence = smoothstep(decay + HOLE_FEATHER, decay, dpr);
        den *= (1.0 - holeInfluence);
        // Hole (as before)
    }

    // Now apply player trail
    for (int i = 0; i < 24; i++) {
        const float4 playerTrail = FogTrailsUBO.playerTrailPositions[i];
        const float decay = playerTrail.a;
        if (decay < 0.001)
        {
            continue; // Skip if the player trail is not active
        }
        float3 origin = playerTrail.xyz;
        origin.y -= VOLUMETRIC_HEIGHT_OFFSET; // Offset the origin to match the hole height
        origin.y -= 1.6; // Additional offset to lower the hole height
        float dpr = sdVerticalCapsule(pos - origin, 2.1, 0.08);
        float holeInfluence = smoothstep(decay + 0.4, decay, dpr);
        den *= (1.0 - holeInfluence);
    }

    // same thing for player
    float3 playerPos = CameraUBO.cameraPosition;
    playerPos.y -= VOLUMETRIC_HEIGHT_OFFSET; // Offset the player position to match the hole height
    float dpr = distance(playerPos, pos);
    float holeInfluence = smoothstep(1.6 + HOLE_FEATHER, 1.6, dpr);
    den *= (1.0 - holeInfluence);

    den = clamp(den, 0.0, 0.85);
    return den;
}


float3 color(float den, float y)
{
    // add animation
    float3 result = lerp(float3(1.0, 0.9, 0.8 + sin(pc.time) * 0.1),
                      float3(0.5, 0.15, 0.1 + sin(pc.time) * 0.1), den * den);


    float3 colBot = 3.0 * float3(1.0, 0.9, 0.5);
    float3 colTop = 2.0 * float3(0.5, 0.55, 0.55);
    result *= lerp(colBot, colTop, smoothstep(-3.0, 3.0, y));
    result *= float3(0.1, 0.05, 0.05);
    return result;
}

float CalculateAttenuation(float3 lightPos, float3 position, float range) {
    float distance = length(lightPos - position);
    return max(1.0 - (distance / range), 0.0) / (distance * distance);
}

// ---- Raymarching through infinite volume ----
float4 raymarching(float3 ro, float3 rd, float tmin, float tmax, float3 sceneDepthPosition, float2 fragCoord)
{
    // Clusters fetching
	int width, height;
	bindless_color_textures[pc.depthIndex].GetDimensions(width, height);
    const int2 texSize = int2(width, height);

    const float zFloat = 24;
    const float log2FarDivNear = log2(CameraUBO.zFar / CameraUBO.zNear);
    const float log2Near = log2(CameraUBO.zNear);

    const float sliceScaling = zFloat / log2FarDivNear;
    const float sliceBias = -(zFloat * log2Near / log2FarDivNear);
    const float2 tileSize = float2((texSize.x / 6.0) / float(16), (texSize.y / 6.0) / float(9));

    const uint3 clusterNoZ = uint3(uint(fragCoord.x / tileSize.x), uint(fragCoord.y / tileSize.y), 0);
    //



    float4 sum = float4(0.0);
    float t = tmin;

    // Calculate the distance from the ray origin to the opaque object's position
    // This value represents how far we need to march along 'rd' to hit the opaque object.
    float distToOpaqueObject = distance(ro, sceneDepthPosition);

    float lightTransmittance = 1.0;



    for (int i = 0; i < MAX_STEPS; i++)
    {
        // Stop if we've accumulated enough opacity or gone too far
        if (sum.a > 0.99 || t > tmax) break;

        // Early out if the current raymarching distance 't' has exceeded
        // the distance to the opaque object.
        // Also check sum.a to ensure we don't prematurely clip a dense cloud
        // that starts before the opaque object but extends slightly past its depth.

        if (t > distToOpaqueObject) {
            break;
        }

        float3 pos = ro + rd * t;

        if (pos.y > 25.0 || pos.y < -3.0) {
            break; // outside volume
        }

        float den = density(pos);
        float stepSize = 0.03; // Minimum step size
        if (den < 0.005) { // If very low density, step faster
                           stepSize = 0.3;
        } else if (den > 0.8) { // If very high density, step slower for detail
                                stepSize = 0.03;
        } else {
            stepSize = lerp(0.03, 0.3, den); // Interpolate
        }

        // Combine ambient and directional light
        float3 baseCloudColor = color(den, pos.y);

        float3 scatteredLight = float3(0.0);

        const uint zIndex = uint(max(log2(t) * sliceScaling + sliceBias, 0.0));
        const uint clusterIndex = clusterNoZ.x + clusterNoZ.y * 16 + zIndex * 16 * 9;
        const uint lightCount = LightCells[clusterIndex].count;
        const uint lightIndexOffset = LightCells[clusterIndex].offset;
        for (int i = 0; i < lightCount; i++)
        {
            uint lightIndex = LightIndices[i + lightIndexOffset];
            scene::PointLight light = PointLightSSBO[0].lights[lightIndex];

            float3 lightPos = light.position.xyz;
            lightPos.y -= VOLUMETRIC_HEIGHT_OFFSET; // Offset the light position to match the hole height
            float attenuation = CalculateAttenuation(lightPos, pos, light.range);

            float phase = 1.0; // Or use Henyey-Greenstein, etc.
            // Optionally, add a shadow test here

            scatteredLight += light.color.rgb * attenuation * light.intensity * phase;

        }

        scatteredLight *= den * stepSize;
        float3 fogColor = (baseCloudColor + scatteredLight);

        float4 col = float4(fogColor, den); // Step alpha = extinction * step size
        col.rgb *= col.a; // Premultiply alpha


        sum = sum + col * (1.0 - sum.a);

        t += stepSize + 0.01 * float(i);
    }
    sum = clamp(sum, 0.0, 1.0);
    return sum;
}


//



float3 rayDirection(float fieldOfView, float2 size, float2 fragCoord)
{
    float2 xy = fragCoord - size / 2.0;
    xy.y = -xy.y; // Invert Y coordinate to match OpenGL's coordinate system
    float z = (size.y / 2.0) / tan((fieldOfView) / 2.0);
    return normalize(float3(xy, -z));
}

float getLinearSceneDepth(float rawDepthValue, float near, float far) {
    // This formula inverts the common perspective projection depth buffer mapping
    // where 1.0 is near and 0.0 is far.
    // It correctly converts the non-linear, inverted depth to a linear world-space distance.
    return 1.0 / (rawDepthValue * (1.0 / near - 1.0 / far) + 1.0 / far);
}


[shader("fragment")]
FSOutput main_frag(fullscreen::VSOutput input)
{
	FSOutput output;

	int width, height;
    bindless_color_textures[pc.depthIndex].GetDimensions(width, height);
	const int2 texSize = int2(width, height);
    float depthSample = bindless_depth_textures[pc.depthIndex].Sample(input.texCoord).r;

    const int2 pixelCoords = int2(input.texCoord * float2(texSize));
    const float3 earlyRay = rayDirection(CameraUBO.fov, texSize, float2(pixelCoords));
    const float3 rayDirection = normalize(mul(transpose(float3x3(CameraUBO.view)), earlyRay));


    float3 ro = CameraUBO.cameraPosition;
    ro.y -= VOLUMETRIC_HEIGHT_OFFSET;

    float3 pixelWorldPos = scene::ReconstructWorldPosition(depthSample, input.texCoord, CameraUBO.inverseVP);
    pixelWorldPos.y -= VOLUMETRIC_HEIGHT_OFFSET;

    float dynamicMaxDist = MAX_DIST;
    dynamicMaxDist += max(0.0, ro.y) * 1.1f;

    output.color = raymarching(ro, rayDirection, 0.0, dynamicMaxDist, pixelWorldPos, input.position.xy);

	return output;
}
