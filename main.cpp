#include <cstdio>
#include <cstdint>
#include <GL/glew.h> // load supported functions
#include <GLFW/glfw3.h>


struct Buffer 
{
    size_t width, height;
    uint32_t* data;
};

struct Sprite
{
    size_t width, height;
    uint8_t* data;
};

struct Alien
{
    size_t x, y;
    uint8_t type;
};

struct Player 
{
    size_t x, y;
    size_t life;
};

struct Game 
{
    size_t width, height;
    size_t numAliens;
    Alien* aliens;
    Player player;
};

struct SpriteAnimation 
{
    bool loop;
    size_t numFrames;
    size_t frameDuration;
    size_t time;
    Sprite** frames;
};


void errorCallback(int error, const char* description);
uint32_t rgbToUint32(uint8_t r, uint8_t g, uint8_t b);
void bufferClear(Buffer* buffer, uint32_t color);
void validateShader(GLuint shader, const char* file = 0);
bool validateProgram(GLuint program);
void bufferDrawSprite(Buffer* buffer, const Sprite& sprite, size_t x, size_t y, uint32_t color);


int main() 
{
    const size_t buffer_width = 224;
    const size_t buffer_height = 256;

    // hand-over the error function to GLFW
    glfwSetErrorCallback(errorCallback);

    // initialize the GLFW library and resources
    if ( !glfwInit() )
    {
        return -1;
    }

    // setting for OpenGL version
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // ignore deprecated utilities


    GLFWwindow* window = glfwCreateWindow(640, 480, "Space Invaders", NULL, NULL);
    if ( !window )
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window); // subsequent OpenGL calls apply to window

    // initialize GLEW
    GLenum err = glewInit();
    if ( err != GLEW_OK )
    {
        fprintf(stderr, "Error initializing GLEW.\n");
        glfwTerminate();
        return -1;
    }

    // query the OpenGL version
    int glVersion[2] = {-1, 1};
    glGetIntegerv(GL_MAJOR_VERSION, &glVersion[0]);
    glGetIntegerv(GL_MINOR_VERSION, &glVersion[1]);

    printf("Using OpenGL: %d.%d\n", glVersion[0], glVersion[1]);

    glClearColor(1.0, 0.0, 0.0, 1.0);

    // create graphics buffer
    Buffer buffer;
    buffer.width  = buffer_width;
    buffer.height = buffer_height;
    buffer.data   = new uint32_t[buffer.width * buffer.height];

    bufferClear(&buffer, 0);

    const char* vertexShaderSource = 
        "\n"
        "#version 330\n"
        "noperspective out vec2 TexCoord;\n"
        "\n"
        "void main(void){\n"
        "\n"
        "     TexCoord.x  = (gl_VertexID == 2)? 2.0: 0.0;\n"
        "     TexCoord.y  = (gl_VertexID == 1)? 2.0: 0.0;\n"
        "     \n"
        "     gl_Position = vec4(2.0 * TexCoord - 1.0, 0.0, 1.0);\n"
        "}\n";

    const char* fragmentShaderSource =
        "\n"
        "#version 330\n"
        "\n"
        "uniform sampler2D buffer;\n"
        "noperspective in vec2 TexCoord;\n"
        "\n"
        "out vec3 outColor;\n"
        "\n"
        "void main(void){\n"
        "     outColor = texture(buffer, TexCoord).rgb;\n"
        "}\n";


    // create vao for generating fullscreen triangle
    GLuint fullscreenTriangleVAO;
    glGenVertexArrays(1, &fullscreenTriangleVAO);

    GLuint shaderProgram = glCreateProgram();

    // create vertex shader
    {
        GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);

        glShaderSource(vertexShader, 1, &vertexShaderSource, 0);
        glCompileShader(vertexShader);
        validateShader(vertexShader);
        glAttachShader(shaderProgram, vertexShader);

        glDeleteShader(vertexShader);
    }

    // create fragment shader
    {
        GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

        glShaderSource(fragmentShader, 1, &fragmentShaderSource, 0);
        glCompileShader(fragmentShader);
        validateShader(fragmentShader);
        glAttachShader(shaderProgram, fragmentShader);

        glDeleteShader(fragmentShader);
    }

    glLinkProgram(shaderProgram);

    if ( !validateProgram(shaderProgram) )
    {
        fprintf(stderr, "Error while validating shader.\n");
        glfwTerminate();
        glDeleteVertexArrays(1, &fullscreenTriangleVAO);
        delete[] buffer.data;
        return -1;
    }

    glUseProgram(shaderProgram);

    GLuint bufferTexture;
    glGenTextures(1, &bufferTexture);
    glBindTexture(GL_TEXTURE_2D, bufferTexture);
    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGB8,
        buffer.width, buffer.height, 0,
        GL_RGBA, GL_UNSIGNED_INT_8_8_8_8, buffer.data
        );
    // specifications for how to render
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLint location = glGetUniformLocation(shaderProgram, "buffer");
    glUniform1i(location, 0); 

    glDisable(GL_DEPTH_TEST);
    glBindVertexArray(fullscreenTriangleVAO);
    

    // player sprite
    Sprite playerSprite;
    playerSprite.width = 11;
    playerSprite.height = 7;
    playerSprite.data = new uint8_t[11 * 7]
    {
        0,0,0,0,0,1,0,0,0,0,0, // .....@.....
        0,0,0,0,1,1,1,0,0,0,0, // ....@@@....
        0,0,0,0,1,1,1,0,0,0,0, // ....@@@....
        0,1,1,1,1,1,1,1,1,1,0, // .@@@@@@@@@.
        1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@
        1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@
        1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@
    };

    // alien sprite
    Sprite alienSprite0;
    alienSprite0.width = 11;
    alienSprite0.height = 8;
    alienSprite0.data = new uint8_t[11 * 8]
    {
        0,0,1,0,0,0,0,0,1,0,0, // ..@.....@..
        0,0,0,1,0,0,0,1,0,0,0, // ...@...@...
        0,0,1,1,1,1,1,1,1,0,0, // ..@@@@@@@..
        0,1,1,0,1,1,1,0,1,1,0, // .@@.@@@.@@.
        1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@
        1,0,1,1,1,1,1,1,1,0,1, // @.@@@@@@@.@
        1,0,1,0,0,0,0,0,1,0,1, // @.@.....@.@
        0,0,0,1,1,0,1,1,0,0,0  // ...@@.@@...
    };

    Sprite alienSprite1;
    alienSprite1.width = 11;
    alienSprite1.height = 8;
    alienSprite1.data = new uint8_t[11 * 8]
    {
        0,0,1,0,0,0,0,0,1,0,0, // ..@.....@..
        1,0,0,1,0,0,0,1,0,0,1, // @..@...@..@
        1,0,1,1,1,1,1,1,1,0,1, // @.@@@@@@@.@
        1,1,1,0,1,1,1,0,1,1,1, // @@@.@@@.@@@
        1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@
        0,1,1,1,1,1,1,1,1,1,0, // .@@@@@@@@@.
        0,0,1,0,0,0,0,0,1,0,0, // ..@.....@..
        0,1,0,0,0,0,0,0,0,1,0  // .@.......@.
    };

    // create the animation for the aliens;
    SpriteAnimation* alienAnimation = new SpriteAnimation;

    alienAnimation->loop = true;
    alienAnimation->numFrames = 2;
    alienAnimation->frameDuration = 10;
    alienAnimation->time = 0;

    alienAnimation->frames = new Sprite*[2];
    alienAnimation->frames[0] = &alienSprite0;
    alienAnimation->frames[1] = &alienSprite1;

    // create and initialize the game struct
    Game game;
    game.width = buffer_width;
    game.height = buffer_height;
    game.numAliens = 55;
    game.aliens = new Alien[game.numAliens];

    game.player.x = 112 - 5;
    game.player.y = 32;

    game.player.life = 3;

    // initialize the aliens' positions
    for (size_t yi = 0; yi < 5; ++yi)
    {
        for (size_t xi = 0; xi < 11; ++xi)
        {
            game.aliens[yi * 11 + xi].x = 16 * xi + 20;
            game.aliens[yi * 11 + xi].y = 17 * yi + 128;
        }
    }
    uint32_t clearColor = rgbToUint32(0, 128, 0);
    int playerMoveDir = 1;
    while ( !glfwWindowShouldClose(window) )
    {
        bufferClear(&buffer, clearColor);
        
        // draw aliens and player
        for (size_t ai = 0; ai < game.numAliens; ++ai) {
            const Alien& alien = game.aliens[ai];
            size_t currentFrame = alienAnimation->time / alienAnimation->frameDuration;
            const Sprite& sprite = *alienAnimation->frames[currentFrame];
            bufferDrawSprite(&buffer, sprite, alien.x, alien.y, rgbToUint32(128, 0, 0));
        }
        bufferDrawSprite(&buffer, playerSprite, game.player.x, game.player.y, rgbToUint32(128, 0, 0));

        glTexSubImage2D(
            GL_TEXTURE_2D, 0, 0, 0,
            buffer.width, buffer.height,
            GL_RGBA, GL_UNSIGNED_INT_8_8_8_8,
            buffer.data
        );
        
        glDrawArrays(GL_TRIANGLES, 0, 3);

        ++alienAnimation->time;
        if (alienAnimation->time == alienAnimation->numFrames * alienAnimation->frameDuration)
        {
            if (alienAnimation->loop) alienAnimation->time = 0;
            else 
            {
                delete alienAnimation;
                alienAnimation = nullptr;
            }
        }

        if (game.player.x + playerSprite.width + playerMoveDir + 1 >= game.width - 1)
        {
            game.player.x = game.width - playerSprite.width - playerMoveDir - 1;
            playerMoveDir *= -1;
        }
        else if (game.player.x + playerMoveDir <= 0)
        {
            game.player.x = 0;
            playerMoveDir *= -1;
        }
        else game.player.x += playerMoveDir;

        glfwSwapBuffers(window);
        glfwSwapInterval(1);
        glfwPollEvents();
    }

    // exit properly (clean up)
    glfwDestroyWindow(window);
    glfwTerminate();

} 

void errorCallback(int error, const char* description) 
{
    fprintf(stderr, "Error: %s\n", description);
}

uint32_t rgbToUint32(uint8_t r, uint8_t g, uint8_t b)
{
    return (r << 24) | (g << 16) | (b << 8) | 255; // RGBA values
}

void bufferClear(Buffer* buffer, uint32_t color) 
{
    for (size_t i = 0; i < buffer->width * buffer->height; ++i) 
    {
        buffer->data[i] = color;
    }
}

void validateShader(GLuint shader, const char* file) 
{
    static const unsigned int BUFFER_SIZE = 512;
    char buffer[BUFFER_SIZE];
    GLsizei length = 0;

    glGetShaderInfoLog(shader, BUFFER_SIZE, &length, buffer);

    if ( length > 0 )
    {
        printf("Shader %d(%s) compile error: %s\n",
            shader, (file ? file: ""), buffer);
    }
}

bool validateProgram(GLuint program) 
{
    static const GLsizei BUFFER_SIZE = 512;
    GLchar buffer[BUFFER_SIZE];
    GLsizei length = 0;

    glGetProgramInfoLog(program, BUFFER_SIZE, &length, buffer);

    if ( length > 0 )
    {
        printf("Program %d link error: %s\n", program, buffer);
        return false;
    }
    return true;
}

void bufferDrawSprite(Buffer* buffer, const Sprite& sprite, size_t x, size_t y, uint32_t color) 
{
    for (size_t xi = 0; xi < sprite.width; ++xi) 
    {
        for (size_t yi = 0; yi < sprite.height; ++yi)
        {
            size_t sy = sprite.height - 1 + y - yi;
            size_t sx = x + xi;
            if ( sprite.data[yi * sprite.width + xi] && sx < buffer->width && sy < buffer->height )
            {
                buffer->data[sy * buffer->width + sx] = color;
            }
        }
    }
}