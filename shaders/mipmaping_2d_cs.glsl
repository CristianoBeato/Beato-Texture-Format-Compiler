#version 450 core

layout( local_size_x = 8, local_size_y = 8, local_size_z = 1 ) in;

layout( binding = 0 ) uniform sampler2D u_SrcMip; // Mip anterior (N - 1) com sampler linear
layout( binding = 0, rgba32f) uniform writeonly image2D u_DstMip; // Mip atual (N)

layout( location = 0 ) uniform ivec2 u_DstSize;
layout( location = 1 ) uniform int u_TextureType; // 0 = Linear/Dados, 1 = sRGB, 2 = Normal Map, 3 = HDR
layout( location = 2 ) uniform int u_MipLevel;    // Nível de destino (1, 2, 3...)

// Conversões sRGB <-> Linear exatas
vec3 SRGBToLinear( vec3 c ) 
{
    bvec3 cutoff = lessThanEqual(c, vec3(0.04045));
    vec3 higher = pow((c + vec3(0.055)) / vec3(1.055), vec3(2.4));
    vec3 lower = c / vec3(12.92);
    return mix(higher, lower, cutoff);
}

vec3 LinearToSRGB(vec3 c) 
{
    bvec3 cutoff = lessThanEqual(c, vec3(0.0031308));
    vec3 higher = vec3(1.055) * pow(c, vec3(1.0 / 2.4)) - vec3(0.055);
    vec3 lower = c * vec3(12.92);
    return mix(higher, lower, cutoff);
}

// Luminância para Karis Average (HDR)
float Luminance(vec3 c) 
{
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

// Filtro Kaiser/Lanczos simplificado (amostragem 4x4 bicúbica de alta nitidez)
float MitchellNetravali(float x) 
{
    x = abs(x);
    const float B = 1.0 / 3.0;
    const float C = 1.0 / 3.0;
    if (x < 1.0) 
    {
        return ((12.0 - 9.0 * B - 6.0 * C) * x * x * x +
                (-18.0 + 12.0 * B + 6.0 * C) * x * x +
                (6.0 - 2.0 * B)) / 6.0;
    } 
    else if (x < 2.0) 
    {
        return ((-B - 6.0 * C) * x * x * x +
                (6.0 * B + 30.0 * C) * x * x +
                (-12.0 * B - 48.0 * C) * x +
                (8.0 * B + 24.0 * C)) / 6.0;
    }
    return 0.0;
}

void main() 
{
    ivec2 dstCoord = ivec2(gl_GlobalInvocationID.xy);
    if (dstCoord.x >= u_DstSize.x || dstCoord.y >= u_DstSize.y) 
    {
        return;
    }

    vec2 srcSize = vec2(textureSize(u_SrcMip, 0));
    vec2 invSrcSize = 1.0 / srcSize;
    
    // Centro do pixel correspondente na textura de origem
    vec2 srcCenter = (vec2(dstCoord) + 0.5) * (srcSize / vec2(u_DstSize));
    ivec2 baseTexel = ivec2(floor(srcCenter - 0.5));

    vec4 accumColor = vec4(0.0);
    float totalWeight = 0.0;

    // Janela 4x4 para filtragem de alta qualidade
    for (int y = -1; y <= 2; ++y) 
    {
        for (int x = -1; x <= 2; ++x) 
        {
            ivec2 sampleCoord = baseTexel + ivec2(x, y);
            vec2 uv = (vec2(sampleCoord) + 0.5) * invSrcSize;
            
            vec4 sampleVal = textureLod(u_SrcMip, uv, 0.0);

            // Pré-processamento por tipo
            if (u_TextureType == 1) 
            {
                sampleVal.rgb = SRGBToLinear(sampleVal.rgb);
            } 
            else if (u_TextureType == 2) 
            {
                sampleVal.xyz = sampleVal.xyz * 2.0 - 1.0;
            }

            // Peso espacial (Mitchell-Netravali evita ringing excessivo do Lanczos puro)
            vec2 dist = vec2(sampleCoord) + 0.5 - srcCenter;
            float weight = MitchellNetravali(dist.x) * MitchellNetravali(dist.y);

            // Karis Average no primeiro mip de imagens HDR para evitar fireflies
            if (u_TextureType == 3 && u_MipLevel == 1) 
            {
                weight /= (1.0 + Luminance(max(sampleVal.rgb, vec3(0.0))));
            }

            accumColor += sampleVal * weight;
            totalWeight += weight;
        }
    }

    vec4 result = accumColor / max(totalWeight, 1e-6);

    // Pós-processamento por tipo
    if (u_TextureType == 1) 
    {
        result.rgb = LinearToSRGB(max(result.rgb, vec3(0.0)));
    } 
    else if (u_TextureType == 2) 
    {
        float len = length(result.xyz);
        result.xyz = (len > 1e-5) ? (result.xyz / len) : vec3(0.0, 0.0, 1.0);
        result.xyz = result.xyz * 0.5 + 0.5;
    }

    imageStore(u_DstMip, dstCoord, result);
}
