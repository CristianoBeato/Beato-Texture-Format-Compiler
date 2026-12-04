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

namespace BTF
{
    enum class Result 
    {
        SUCCESS = 0,
        FILE_NOT_FOUND,
        INVALID_MAGIC,
        UNSUPPORTED_FORMAT,
        CORRUPTED_DATA
    };

    class Texture 
    {
    public:
        Texture( void ) = default;
        virtual ~Texture( void );

        // Importação e Exportação
        Result LoadFromFile( const char* in_filepath );

        Result SaveToFile( const char* in_filepath ) const;

        // Criação programática (usado pelo seu conversor)
        void Create( const TextureType_t type, const PixelFormat_t format, const uint32_t w, const uint32_t h, const uint32_t d = 1, const uint16_t layers = 1, const uint16_t mips = 1);

        /// @brief Retrieve the top level image width or legent of a gradient
        /// @return a integer to the width of the image 
        uint32_t GetWidth( void ) const 
        { 
            return m_header.width; 
        }

        /// @brief Retrieve the image height or the count of layers for gradient array
        /// @return a integer to the image height of the number of layers
        uint32_t GetHeight( void ) const 
        { 
            return m_header.height; 
        }
        
        /// @brief  
        /// @return 
        uint32_t        GetDepth( void ) const { return m_header.depth; }
        uint16_t        GetLayers( void ) const { return m_header.layers; }
        uint16_t        GetMips( void ) const { return m_header.mips; }
        TextureType_t   GetType( void ) const { return UnpackType(m_header.flags); }
        PixelFormat_t   GetFormat( void ) const { return UnpackFormat(m_header.flags); }

        // Acesso direto aos pixels (C++20 std::span evita cópias)
        
        /// @brief Direct acess to the pixel buffer 
        /// @return the pointer to the pixel array buffer or 
        const uint8_t*  GetPixelData( void ) const { return m_data.data(); }
        uint8_t*        GetMutablePixelData( void ) { return m_data.data(); }

        // Calcula o offset de um Mip/Layer específico para upload na GPU
        size_t GetSubresourceOffset( uint16_t mip, uint16_t layer = 0) const;

    private:
        bool ValidateHeader( void ) const;

        Header_s                m_header{};
        Footer_s                m_footer{};
        std::string             m_comments;
        std::vector<uint8_t>    m_data;
    };

};