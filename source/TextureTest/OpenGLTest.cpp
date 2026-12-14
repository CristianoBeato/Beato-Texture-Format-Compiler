

#include <cstdint>
#include <cstdarg>

#include <exception>
#include <iostream>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <GL/glcorearb.h>

static float cube_vertices[] = 
{
    -1.0f,  1.0f, 1.0f,
    -1.0f, -1.0f, 1.0f,
     1.0f,  1.0f, 1.0f,
     1.0f, -1.0f, 1.0f,
    .0f, .0f,-1.0f,
    .0f, .0f,-1.0f,
    .0f, .0f,-1.0f,
    .0f, .0f,-1.0f
};

static uint16_t cube_faces[] = 
{
    0, 1, 2
    1, 3, 2,
    
};

class TestApp
{
private:
    SDL_Window*     m_mainWindow;
    SDL_GLContext   m_openGL;

    void    Draw( void );

public:
    TestApp( void );
    ~TestApp( void );
    void    Run( void );
};

void TestApp::Draw(void)
{

    /// Present to screen
    SDL_GL_SwapWindow( m_mainWindow );
}

TestApp::TestApp(void)
{
    /// Initialize SDL3 lib
    if( !SDL_Init( SDL_INIT_VIDEO | SDL_INIT_EVENTS ) )
        throw std::runtime_error( SDL_GetError() );

    /// Load OpenGL local library 
    if( !SDL_GL_LoadLibrary( nullptr ))
        throw std::runtime_error( SDL_GetError() );

    /// Create main Window
    m_mainWindow = SDL_CreateWindow( "BTFTest", 600, 400, SDL_WINDOW_OPENGL );
    if( m_mainWindow )
        throw std::runtime_error( SDL_GetError() );

    ///
    /// Configure OpenGL Context Properties
    /// 
    SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );  // Double buffered 

    SDL_GL_SetAttribute( SDL_GL_MULTISAMPLEBUFFERS, 1 );    /// 
    SDL_GL_SetAttribute( SDL_GL_MULTISAMPLESAMPLES, 4 );    /// 4x MSAA

    /// 4.5 Core profile 
    SDL_GL_SetAttribute( SDL_GL_CONTEXT_MAJOR_VERSION, 4 ); 
    SDL_GL_SetAttribute( SDL_GL_CONTEXT_MINOR_VERSION, 5 );
    SDL_GL_SetAttribute( SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE );

    /// Creathe the context 
    m_openGL = SDL_GL_CreateContext( m_mainWindow );
    if( !m_openGL )
        throw std::runtime_error( SDL_GetError() );
}

TestApp::~TestApp( void )
{
}

void TestApp::Run( void )
{
    bool want_quit = false;
    while ( !want_quit )
    {
        SDL_Event evt{};

        /// Draw Last event
        Draw();

        while ( SDL_PollEvent( &evt ) )
        {
            if( evt.type == SDL_EVENT_QUIT )
            {
                want_quit = true;
                break;
            }   
        }
    }
}

int main( int arc, char* argv[] )
{
    try
    {
        TestApp app =   TestApp();
        app.Run();
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}