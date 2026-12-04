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
        TEXTURE_INVALID = 0,
        TEXTURE_1D,
        TEXTURE_2D,
        TEXTURE_2D_ARRAY,
        TEXTURE_3D,             
        TEXTURE_CUBEMAP,
        TEXTURE_CUBEMAP_ARRAY = 6
    };

    enum class PixelFormat_t : uint8_t 
    {
        FORMAT_UNKNOWN = 0,
     
        // nom compressed 
        FORMAT_RED8U,       // 8  bits unsigned 1 component ( red only ) ( Suport sRGB )
        FORMAT_RED16U,      // 16 bits unsigned 1 component ( red only ) 
        FORMAT_RG8U,        // 8  bits unsigned 2 components ( red green ) ( Suport sRGB )
        FORMAT_RG16U,       // 16 bits unsigned 2 components ( red green ) 
        FORMAT_RGBA8U,      // 8  bits unsigned 4 components ( RGB + Alpha ) ( Suport sRGB )
        FORMAT_RGBA16U,     // 16 bits unsigned 4 components ( RGB + Alpha )
        FORMAT_RGBA16F,     // 16 bits half float 4 components ( RGB + Alpha )
        FORMAT_RGBA32U,     // 32 bits unsigned 4 components ( RGB + Alpha )
        FORMAT_RGBA32F,     // 32 bits true float 4 components ( RGB + Alpha )

        // compressed 
        FORMAT_BC1,         // 4 bits per pixel (bpp), 4×4 block, RGB (no Alpha), 6:1 compression ratio ( DXT1 ) ( Suport sRGB )
        FORMAT_BC3,         // 8 bits per pixel (bpp), 4×4 block, RGBA, high quality Alpha (interpolated) ( DXT5 ) ( Suport sRGB )
        FORMAT_BC5,         // 8 bits per pixel (bpp), 4×4 block, 2 components ( RG ), ideal for Normal Maps ( RGTC2 ) 
        FORMAT_BC7,         // 8 bits per pixel (bpp), 4×4 block, high quality RGBA, reduces artifacts in gradients ( BPTC ) ( Suport sRGB )
        FORMAT_BC6H,        // 8 bits per pixel (bpp), 4×4 block, RGB Half Float ( HDR support )
        FORMAT_ETC2,        // 8 bits per pixel (bpp), 4×4 block, 4 components ( RGBA ) ( Suport sRGB )
        FORMAT_EAC,         // 8 bits per pixel (bpp), 4×4 block, 2 components ( RG ), high precision (11 bits per channel)
        
        FORMAT_COUNT,
    };

    inline constexpr uint32_t PIXEL_FORMAT_BITFIELD = 9;    
    enum class Properties_t : uint32_t 
    {
        PROPERTIES_SRGB         = 1 << 12, // sRGB curve
        PROPERTIES_COMPRESSED   = 1 << 13, // zip suport 
        PROPERTIES_HAVE_CRCHASH = 1 << 14,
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
        uint32_t width      = 1;    /// texture width 
        uint32_t height     = 1;    /// texture height 
        uint32_t depth      = 1;
        uint16_t layers     = 1;
        uint16_t mips       = 1;
        uint32_t flags      = 0;
        uint64_t dataSize   = 0; // 64 bits prevents 4GB file limit (Header total = 32 bytes)
    };
    
    struct Footer_s
    {
        /// @brief a hash CRC64 of the pixel buffer, to ensure source integrity
        uint64_t contentHash;   
        // optional comment string legenth
        uint32_t nameOffset;    
        uint32_t nameLegent;
    };

    #pragma pack(pop)

    static_assert( sizeof(Header_s) == 32, "The BTF header must be exactly 32 bytes!");
};
