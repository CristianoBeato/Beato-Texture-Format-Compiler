/*
===========================================================================================
    This file is part of BTFEdit BTF Texture format framework.

    Copyright (c) 2026 Cristiano B. Santos <cristianobeato_dm@hotmail.com>
    Contributor(s): none yet.

-------------------------------------------------------------------------------------------

 This file is part of the BTFEdit library and is licensed under the
 MIT License with Attribution Requirement.

 You are free to use, modify, and distribute this file (even commercially),
 as long as you give credit to the original author:

     “Based on BTFEdit by Cristiano Beato – https://github.com/CristianoBeato”

 For full license terms, see the LICENSE file in the root of this repository.
===============================================================================================
*/

#pragma once 

#include <cstdint>

namespace BTF
{
    /// @brief BTF format magic number
    inline constexpr uint32_t MAGIC_NUMBER = 'B' | 'T' << 8 | 'F' << 16 | 1 << 24;// "BTF\x01"

    /// @brief BTF Texture Type 
    enum class TextureType_t : uint8_t 
    {
        INVALID = 0u,
        1D,
        2D,
        2D_ARRAY,
        3D,             
        CUBEMAP,
        CUBEMAP_ARRAY
    };

    enum class PixelFormat_t : uint8_t 
    {
        UNKNOWN = 0u,
     
        // nom compressed 
        RED8U,       // 8  bits unsigned 1 component ( red only ) ( Suport sRGB )
        RED16U,      // 16 bits unsigned 1 component ( red only ) 
        RG8U,        // 8  bits unsigned 2 components ( red green ) ( Suport sRGB )
        RG16U,       // 16 bits unsigned 2 components ( red green ) 
        RGBA8U,      // 8  bits unsigned 4 components ( RGB + Alpha ) ( Suport sRGB )
        RGBA16U,     // 16 bits unsigned 4 components ( RGB + Alpha )
        RGBA16F,     // 16 bits half float 4 components ( RGB + Alpha )
        RGBA32U,     // 32 bits unsigned 4 components ( RGB + Alpha )
        RGBA32F,     // 32 bits true float 4 components ( RGB + Alpha )

        // compressed 
        BC1,         // 4 bits per pixel (bpp), 4×4 block, RGB (no Alpha), 6:1 compression ratio ( DXT1 ) ( Suport sRGB )
        BC3,         // 8 bits per pixel (bpp), 4×4 block, RGBA, high quality Alpha (interpolated) ( DXT5 ) ( Suport sRGB )
        BC5,         // 8 bits per pixel (bpp), 4×4 block, 2 components ( RG ), ideal for Normal Maps ( RGTC2 ) 
        BC7,         // 8 bits per pixel (bpp), 4×4 block, high quality RGBA, reduces artifacts in gradients ( BPTC ) ( Suport sRGB )
        BC6H,        // 8 bits per pixel (bpp), 4×4 block, RGB Half Float ( HDR support )
        ETC2,        // 8 bits per pixel (bpp), 4×4 block, 4 components ( RGBA ) ( Suport sRGB )
        EAC,         // 8 bits per pixel (bpp), 4×4 block, 2 components ( RG ), high precision (11 bits per channel)
        
        COUNT,
    };

    enum Properties_t : uint32_t 
    {
        SRGB        = 1u << 12, // sRGB curve
        COMPRESSED  = 1u << 13, // zip suport 
        HAVE_HASH   = 1u << 14, // 
        HAVE_COMENT = 1u << 15, // have coment string at end
    };

    // Helpers para empacotar/desempacotar as flags (4 bits tipo, 8 bits formato)
    inline constexpr uint32_t PackFlags( const TextureType_t in_type, const PixelFormat_t in_format ) 
    {
        return ( static_cast<uint32_t>(in_type) & 0xF ) | 
                ( ( static_cast<uint32_t>(in_format) & 0xFF ) << 4 );
    }

    inline constexpr PixelFormat_t UnpackFormat(uint32_t flags) { return static_cast<PixelFormat_t>((flags >> 4) & 0xFF); }

    inline constexpr TextureType_t UnpackType(uint32_t flags) { return static_cast<TextureType_t>(flags & 0xF); }

    #pragma pack(push, 1)
    struct Header_s
    {
        uint32_t magic      = MAGIC_NUMBER;
        uint32_t width      = 1u;
        uint32_t height     = 1u;
        uint32_t depth      = 1u;
        uint16_t layers     = 1u;
        uint16_t mips       = 1u;
        uint32_t flags      = 0u;
        uint64_t dataSize   = 0u; // 64 bits prevents 4GB file limit (Header total = 32 bytes)
    };
    
    // optional file footer
    struct Footer_s
    {
        /// @brief a hash CRC64 of the pixel buffer, to ensure source integrity
        uint64_t contentHash = 0u;
        // optional comment string legenth
        uint32_t nameLegent = 0u;
    };

    #pragma pack(pop)

    static_assert( sizeof(Header_s) == 32, "The BTF header must be exactly 32 bytes!");
};
