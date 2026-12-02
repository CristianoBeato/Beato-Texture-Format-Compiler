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
        FILENOTFOUND,
        INVALIDMAGIC,
        UNSUPPORTEDFORMAT,
        CORRUPTEDDATA
    };

    class Texture 
    {
    public:
        Texture( void ) = default;
        virtual ~Texture( void );

        // Importação e Exportação
        Result LoadFromFile(const std::string& filepath);
        Result SaveToFile(const std::string& filepath) const;

        // Criação programática (usado pelo seu conversor)
        void Create(TextureType type, PixelFormat format, uint32_t w, uint32_t h, uint32_t d = 1, uint16_t layers = 1, uint16_t mips = 1);

        // Getters limpos
        uint32_t GetWidth( void ) const { return m_header.width; }
        uint32_t GetHeight( void ) const { return m_header.height; }
        uint32_t GetDepth( void ) const { return m_header.depth; }
        uint16_t GetLayers( void ) const { return m_header.layers; }
        uint16_t GetMips( void ) const { return m_header.mips; }
        TextureType GetType( void ) const { return UnpackType(m_header.flags); }
        PixelFormat GetFormat( void ) const { return UnpackFormat(m_header.flags); }

        // Acesso direto aos pixels (C++20 std::span evita cópias)
        std::span<const uint8_t> GetPixelData( void ) const { return m_data; }
        std::span<uint8_t> GetMutablePixelData( void ) { return m_data; }

        // Calcula o offset de um Mip/Layer específico para upload na GPU
        size_t GetSubresourceOffset( uint16_t mip, uint16_t layer = 0) const;

    private:
        bool ValidateHeader( void ) const;

        Header_s m_header{};
        std::vector<uint8_t> m_data;
    };

};