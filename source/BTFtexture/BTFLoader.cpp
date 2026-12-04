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

#include "precompiled.hpp"
#include "BTFLoader.hpp"

#include <zlib.h>
#include <SDL3/SDL_iostream.h>

// alignment DEVE ser potência de 2 
constexpr uint32_t Align(uint32_t value, uint32_t alignment) { return (value + alignment - 1) & ~(alignment - 1); }

static constexpr uint64_t CRC64_POLY = 0x42F0E1EBA9EA3693ULL;

static uint64_t CRC64(const void* data, size_t size)
{
    uint64_t crc = 0xFFFFFFFFFFFFFFFFULL;
    const uint8_t* p = (const uint8_t*)data;

    for (size_t i = 0; i < size; ++i)
    {
        crc ^= uint64_t(p[i]) << 56;
        for (int b = 0; b < 8; ++b)
        {
            crc = (crc & 0x8000000000000000ULL)
                ? (crc << 1) ^ CRC64_POLY
                : (crc << 1);
        }
    }

    return crc ^ 0xFFFFFFFFFFFFFFFFULL;
}

class StaticStream
{
public:
    StaticStream( const char* in_path, const char* in_mode ) : m_fstream( nullptr )
    {
        m_fstream = SDL_IOFromFile( in_path, in_mode );
    }

    ~StaticStream( void )
    {
        if( m_fstream )
        {
            SDL_CloseIO( m_fstream );
            m_fstream = nullptr;
        }
    }

    inline size_t Read( void* in_data, const size_t in_size )
    {
        return SDL_ReadIO( m_fstream,  in_data, in_size );
    }

    inline size_t Write( const void* out_data, const size_t in_size ) 
    {
        return SDL_WriteIO( m_fstream, out_data, in_size );
    }

    inline operator bool( void ) const 
    {
        return m_fstream != nullptr;
    }

private:
    SDL_IOStream*   m_fstream;

    // Local stream class can't be copied  
    StaticStream( const StaticStream& ) = delete;
    StaticStream operator = ( const StaticStream& ) = delete;
};

BTF::Result BTF::Texture::LoadFromFile( const char* in_filepath )
{
    Header_s tempHeader{};
    StaticStream file = StaticStream( in_filepath, "rb" );

    // check if not fail to open file 
    if( !file )
        return Result::FILE_NOT_FOUND;

    /// try read the file header
    auto header_len = file.Read( reinterpret_cast<bytes>(&tempHeader), sizeof(Header_s));
    if( header_len != sizeof(Header_s) ) 
        return Result::CORRUPTED_DATA;

    if ( tempHeader.magic != MAGIC_NUMBER )
        return Result::INVALID_MAGIC;

    m_header = tempHeader;
    if (!ValidateHeader()) 
    {
        m_header = Header_s{}; // Reseta em caso de falha
        return Result::UNSUPPORTED_FORMAT;
    }

    // if are compressed data
    m_data.resize( m_header.dataSize );
    if (( m_header.flags & static_cast<uint32_t>( Properties_t::COMPRESSED ) ) == static_cast<uint32_t>( Properties_t::COMPRESSED ) )
    {
        uint64_t compressedSize = 0;
        std::vector<byte> compresseddata;
        
        /// the first 64 bytes of the data are the compressed size
        auto cmpslen = file.Read( &compressedSize, sizeof(uint64_t) );
        if( cmpslen != sizeof( uint64_t ) ||  compressedSize == 0 )
        {
            m_data.clear();
            return Result::CORRUPTED_DATA;
        }

        compresseddata.resize( compressedSize );
        cmpslen = file.Read( compresseddata.data(), compressedSize );

        /// decompress file source 
        uLongf destlen = m_header.dataSize;
        int result = uncompress2( m_data.data(), &destlen, compresseddata.data(), &compressedSize );
        if ( result != Z_OK )
        {
            m_data.clear();
            return Result::CORRUPTED_DATA;
        }
    }
    else
    {
        auto pixbuff_len = file.Read( reinterpret_cast<bytes>(m_data.data()), m_header.dataSize );
        if ( static_cast<uint64_t>( pixbuff_len ) != m_header.dataSize )
        {
            m_data.clear();
            return Result::CORRUPTED_DATA;
        }
    }

    if( ( m_header.flags & static_cast<uint32_t>( Properties_t::HAVE_HASH ) ) == static_cast<uint32_t>( Properties_t::HAVE_HASH ) || 
        ( m_header.flags & static_cast<uint32_t>( Properties_t::HAVE_COMENT ) ) == static_cast<uint32_t>( Properties_t::HAVE_COMENT ))
    {
        file.Read( reinterpret_cast<bytes>(&m_footer), sizeof(m_footer));
        if ( ( m_header.flags & static_cast<uint32_t>( Properties_t::HAVE_HASH ) ) == static_cast<uint32_t>( Properties_t::HAVE_HASH ) )
        {
            auto crcsum = CRC64( m_data.data(), m_data.size() );
            if( crcsum != m_footer.contentHash )
                return Result::CORRUPTED_DATA;
        }

        if( ( m_header.flags & static_cast<uint32_t>( Properties_t::HAVE_COMENT ) ) == static_cast<uint32_t>( Properties_t::HAVE_COMENT ) && m_footer.nameLegent > 0 )
        {
            m_comments.resize( m_footer.nameLegent );
            file.Read( m_comments.data(), m_footer.nameLegent );
        }

        // TODO: Read comment string 
    }

    return Result::SUCCESS;
}

BTF::Result BTF::Texture::SaveToFile(const char *in_filepath) const
{
    StaticStream file = StaticStream( in_filepath, "rb" );

    // check if not fail to open file 
    if( !file )
        return Result::FILE_NOT_FOUND;    

    // Just Write the header
    auto headerlen = file.Write( reinterpret_cast<const byte*>(&m_header), sizeof(Header_s));
    if( headerlen != sizeof(Header_s) )
        return Result::CORRUPTED_DATA; // somenthing gone wrong

    if (( m_header.flags & static_cast<uint32_t>( Properties_t::COMPRESSED ) ) == static_cast<uint32_t>( Properties_t::COMPRESSED ) )
    {
        // Calcula o tamanho máximo necessário para o buffer comprimido
        uLong compressedSize = compressBound( m_header.dataSize );

        std::vector<byte> compressedData(compressedSize);

        ///Compress pixel buffer to the best zlib compression
        int result = compress2( 
            compressedData.data(),                           // out compressed data
            &compressedSize,                                 // out compressed data size
            reinterpret_cast<const Bytef*>( m_data.data() ), // input uncompressed data
            m_header.dataSize,                               // input uncompressed data size
            Z_BEST_COMPRESSION );                            // compression level
        
        /// check for zlib erros
        if (result != Z_OK) 
            return Result::CORRUPTED_DATA;
    
        // first 64 bytes of the data are the size of the compressed data
        file.Write( static_cast<const byte*>( &(static_cast<uint64_t>( compressedSize ))), sizeof(uint64_t) );
        file.Write( compressedData.data(), compressedSize );
    }
    else
    {
        auto datalen = file.Write( static_cast<const byte*>(m_data.data()), m_header.dataSize );
        if( datalen != m_header.dataSize )
            return Result::CORRUPTED_DATA; // somenthing gone wrong    
    }


    if( ( m_header.flags & static_cast<uint32_t>( Properties_t::HAVE_HASH | Properties_t::HAVE_COMENT ) ) != 0 ) 
    {
        file.Write( reinterpret_cast<const byte*>( &m_footer ), sizeof( Footer_s) );

        if( m_header.flags & static_cast<uint32_t>( Properties_t::HAVE_COMENT ) ) == static_cast<uint32_t>( Properties_t::HAVE_COMENT )
            file.Write( m_comments.data(), m_footer.nameLen );   
    }



    return file.good() ? Result::Success : Result::CorruptedData;
}

bool BTF::Texture::ValidateHeader(void) const
{
    if (    m_header.width == 0 || 
            m_header.height == 0 ||
            m_header.depth == 0 ) 
        return false;

    if (    m_header.layers == 0 ||
            m_header.mips == 0) 
            return false;
    
    auto fmt = GetFormat();
    if ( fmt == PixelFormat_t::UNKNOWN || fmt > PixelFormat_t::EAC ) 
        return false;

    auto type = GetType(); 
    if ( type  == TextureType_t::CUBEMAP && m_header.layers != 6 ) 
        return false;

    return true;
}