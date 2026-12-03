#version 450 core

layout( local_size_x = 8, local_size_y = 8, local_size_z = 1 ) in;

layout(binding = 0, rgba8) uniform readonly image2D u_InputImage;

// SSBO de saída: cada bloco 4x4 ocupa um uvec4 (16 bytes)
layout(std430, binding = 0) writeonly buffer OutputBuffer 
{
    uvec4 blocks[];
} u_Output;

layout(uniform, location = 0) uniform ivec2 u_BlockCount; // ceil(width/4), ceil(height/4)

// Calcula o erro quadrático total (SSD) e empacota os índices para um par de endpoints específico
uint EvaluateAndPack(uint values[16], uint ep0, uint ep1, out uvec2 outBlock) 
{
    uint palette[8];
    palette[0] = ep0;
    palette[1] = ep1;

    if (ep0 > ep1) 
    {
        // Modo de 8 níveis interpolados
        palette[2] = (6u * ep0 + 1u * ep1 + 3u) / 7u; // +3u para arredondamento correto
        palette[3] = (5u * ep0 + 2u * ep1 + 3u) / 7u;
        palette[4] = (4u * ep0 + 3u * ep1 + 3u) / 7u;
        palette[5] = (3u * ep0 + 4u * ep1 + 3u) / 7u;
        palette[6] = (2u * ep0 + 5u * ep1 + 3u) / 7u;
        palette[7] = (1u * ep0 + 6u * ep1 + 3u) / 7u;
    } 
    else 
    {
        // Modo de 6 níveis + 0 e 255 exatos (útil se o bloco tiver extremos puros)
        palette[2] = (4u * ep0 + 1u * ep1 + 2u) / 5u;
        palette[3] = (3u * ep0 + 2u * ep1 + 2u) / 5u;
        palette[4] = (2u * ep0 + 3u * ep1 + 2u) / 5u;
        palette[5] = (1u * ep0 + 4u * ep1 + 2u) / 5u;
        palette[6] = 0u;
        palette[7] = 255u;
    }

    uint low = ep0 | (ep1 << 8u);
    uint high = 0u;
    uint totalError = 0u;

    for (int i = 0; i < 16; ++i) 
    {
        int val = int(values[i]);
        uint bestIdx = 0u;
        uint minErr = 0xFFFFFFFFu;

        for (uint j = 0u; j < 8u; ++j) 
        {
            int diff = val - int(palette[j]);
            uint err = uint(diff * diff); // Erro quadrático (penaliza desvios grandes)
            if (err < minErr) 
            {
                minErr = err;
                bestIdx = j;
            }
        }

        totalError += minErr;

        uint bitOffset = 16u + uint(i) * 3u;
        if (bitOffset < 32u) 
        {
            low |= (bestIdx << bitOffset);
            if (bitOffset + 3u > 32u) {
                high |= (bestIdx >> (32u - bitOffset));
            }
        } 
        else 
        {
            high |= (bestIdx << (bitOffset - 32u));
        }
    }

    outBlock = uvec2(low, high);
    return totalError;
}

uvec2 CompressBC4HighQuality(uint values[16]) 
{
    uint maxVal = 0u;
    uint minVal = 255u;

    for (int i = 0; i < 16; ++i) 
    {
        maxVal = max(maxVal, values[i]);
        minVal = min(minVal, values[i]);
    }

    // Caso trivial: bloco sólido
    if (maxVal == minVal) 
    {
        uvec2 solidBlock;
        EvaluateAndPack(values, maxVal, minVal, solidBlock);
        return solidBlock;
    }

    // Inset inicial de ~1/16 da amplitude para evitar outliers
    uint inset = (maxVal - minVal) >> 4u;
    int baseMax = int(min(255u, maxVal - inset));
    int baseMin = int(max(0u, minVal + inset));

    uint bestError = 0xFFFFFFFFu;
    uvec2 bestBlock = uvec2(0u);

    // Refinamento: testa variações de -3 a +3 ao redor dos endpoints estimados
    for (int dMax = -3; dMax <= 3; ++dMax) 
    {
        for (int dMin = -3; dMin <= 3; ++dMin) 
        {
            uint ep0 = uint(clamp(baseMax + dMax, 0, 255));
            uint ep1 = uint(clamp(baseMin + dMin, 0, 255));

            uvec2 candidateBlock;
            uint err = EvaluateAndPack(values, ep0, ep1, candidateBlock);

            if (err < bestError) 
            {
                bestError = err;
                bestBlock = candidateBlock;
            }
        }
    }

    return bestBlock;
}

void main() 
{
    ivec2 blockCoord = ivec2(gl_GlobalInvocationID.xy);
    if (blockCoord.x >= u_BlockCount.x || blockCoord.y >= u_BlockCount.y) 
    {
        return;
    }

    ivec2 basePixel = blockCoord * 4;
    ivec2 inSize = imageSize(u_InputImage);

    uint redValues[16];
    uint greenValues[16];

    for (int y = 0; y < 4; ++y) 
    {
        for (int x = 0; x < 4; ++x) 
        {
            ivec2 samplePos = clamp(basePixel + ivec2(x, y), ivec2(0), inSize - ivec2(1));
            vec4 texel = imageLoad(u_InputImage, samplePos);

            int idx = y * 4 + x;
            redValues[idx]   = uint(round(texel.r * 255.0));
            greenValues[idx] = uint(round(texel.g * 255.0));
        }
    }

    uvec2 redBlock   = CompressBC4HighQuality(redValues);
    uvec2 greenBlock = CompressBC4HighQuality(greenValues);

    // Escreve no buffer linear (row-major), exatamente como a GPU espera ler de um arquivo
    uint linearIndex = uint(blockCoord.y * u_BlockCount.x + blockCoord.x);
    u_Output.blocks[linearIndex] = uvec4(redBlock, greenBlock);
}
