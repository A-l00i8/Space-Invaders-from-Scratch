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

enum AlienType: uint8_t
{
    ALIEN_DEAD   = 0,
    ALIEN_TYPE_A = 1,
    ALIEN_TYPE_B = 2,
    ALIEN_TYPE_C = 3
};

struct Player 
{
    size_t x, y;
    size_t life;
};

struct Bullet 
{
    size_t x, y;
    int dir;
};

#define GAME_MAX_BULLETS 128
struct Game 
{
    size_t width, height;
    size_t numAliens;
    size_t numBullets;
    Alien* aliens;
    Player player;
    Bullet bullets[GAME_MAX_BULLETS];
};

struct SpriteAnimation 
{
    bool loop;
    size_t numFrames;
    size_t frameDuration;
    size_t time;
    Sprite** frames;
};



bool gameRunning = false;
int moveDir = 0; 
bool firePressed = false;

void errorCallback(int error, const char* description);
uint32_t rgbToUint32(uint8_t r, uint8_t g, uint8_t b);
void bufferClear(Buffer* buffer, uint32_t color);
void validateShader(GLuint shader, const char* file = 0);
bool validateProgram(GLuint program);
void bufferDrawSprite(Buffer* buffer, const Sprite& sprite, size_t x, size_t y, uint32_t color);
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
bool spriteOverlapCheck(
    const Sprite& sp_a, size_t x_a, size_t y_a,
    const Sprite& sp_b, size_t x_b, size_t y_b
);
void buffer_draw_text(
        Buffer* buffer,
        const Sprite& text_spritesheet,
        const char* text,
        size_t x, size_t y,
        uint32_t color);

void buffer_draw_number(
    Buffer* buffer,
    const Sprite& number_spritesheet, size_t number,
    size_t x, size_t y,
    uint32_t color);

int main() 
{
    const size_t buffer_width = 224;
    const size_t buffer_height = 256;

    // hand-over the error callback function to GLFW
    glfwSetErrorCallback(errorCallback);

    // initialize the GLFW library and resources
    if ( !glfwInit() )
    {
        return -1;
    }

    // settings for OpenGL version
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
    glfwSetKeyCallback(window, keyCallback); // hand-over the key callback function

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

    // shaders source code to be compiled and sent to GPU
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

    // get the uniform variable named buffer and set to our current texture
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

    // alien sprites
    Sprite alienSprites[6];

    alienSprites[0].width = 8;
    alienSprites[0].height = 8;
    alienSprites[0].data = new uint8_t[64]
    {
        0,0,0,1,1,0,0,0, // ...@@...
        0,0,1,1,1,1,0,0, // ..@@@@..
        0,1,1,1,1,1,1,0, // .@@@@@@.
        1,1,0,1,1,0,1,1, // @@.@@.@@
        1,1,1,1,1,1,1,1, // @@@@@@@@
        0,1,0,1,1,0,1,0, // .@.@@.@.
        1,0,0,0,0,0,0,1, // @......@
        0,1,0,0,0,0,1,0  // .@....@.
    };

    alienSprites[1].width = 8;
    alienSprites[1].height = 8;
    alienSprites[1].data = new uint8_t[64]
    {
        0,0,0,1,1,0,0,0, // ...@@...
        0,0,1,1,1,1,0,0, // ..@@@@..
        0,1,1,1,1,1,1,0, // .@@@@@@.
        1,1,0,1,1,0,1,1, // @@.@@.@@
        1,1,1,1,1,1,1,1, // @@@@@@@@
        0,0,1,0,0,1,0,0, // ..@..@..
        0,1,0,1,1,0,1,0, // .@.@@.@.
        1,0,1,0,0,1,0,1  // @.@..@.@
    };

    alienSprites[2].width = 11;
    alienSprites[2].height = 8;
    alienSprites[2].data = new uint8_t[88]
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

    alienSprites[3].width = 11;
    alienSprites[3].height = 8;
    alienSprites[3].data = new uint8_t[88]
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

    alienSprites[4].width = 12;
    alienSprites[4].height = 8;
    alienSprites[4].data = new uint8_t[96]
    {
        0,0,0,0,1,1,1,1,0,0,0,0, // ....@@@@....
        0,1,1,1,1,1,1,1,1,1,1,0, // .@@@@@@@@@@.
        1,1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@@
        1,1,1,0,0,1,1,0,0,1,1,1, // @@@..@@..@@@
        1,1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@@
        0,0,0,1,1,0,0,1,1,0,0,0, // ...@@..@@...
        0,0,1,1,0,1,1,0,1,1,0,0, // ..@@.@@.@@..
        1,1,0,0,0,0,0,0,0,0,1,1  // @@........@@
    };


    alienSprites[5].width = 12;
    alienSprites[5].height = 8;
    alienSprites[5].data = new uint8_t[96]
    {
        0,0,0,0,1,1,1,1,0,0,0,0, // ....@@@@....
        0,1,1,1,1,1,1,1,1,1,1,0, // .@@@@@@@@@@.
        1,1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@@
        1,1,1,0,0,1,1,0,0,1,1,1, // @@@..@@..@@@
        1,1,1,1,1,1,1,1,1,1,1,1, // @@@@@@@@@@@@
        0,0,1,1,1,0,0,1,1,1,0,0, // ..@@@..@@@..
        0,1,1,0,0,1,1,0,0,1,1,0, // .@@..@@..@@.
        0,0,1,1,0,0,0,0,1,1,0,0  // ..@@....@@..
    };

    Sprite alienDeathSprite;
    alienDeathSprite.width = 13;
    alienDeathSprite.height = 7;
    alienDeathSprite.data = new uint8_t[91]
    {
        0,1,0,0,1,0,0,0,1,0,0,1,0, // .@..@...@..@.
        0,0,1,0,0,1,0,1,0,0,1,0,0, // ..@..@.@..@..
        0,0,0,1,0,0,0,0,0,1,0,0,0, // ...@.....@...
        1,1,0,0,0,0,0,0,0,0,0,1,1, // @@.........@@
        0,0,0,1,0,0,0,0,0,1,0,0,0, // ...@.....@...
        0,0,1,0,0,1,0,1,0,0,1,0,0, // ..@..@.@..@..
        0,1,0,0,1,0,0,0,1,0,0,1,0  // .@..@...@..@.
    };

    static uint8_t rawData[] = {
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,
        0,1,0,1,0,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,1,0,1,0,0,1,0,1,0,1,1,1,1,1,0,1,0,1,0,1,1,1,1,1,0,1,0,1,0,0,1,0,1,0,
        0,0,1,0,0,0,1,1,1,0,1,0,1,0,0,0,1,1,1,0,0,0,1,0,1,0,1,1,1,0,0,0,1,0,0,
        1,1,0,1,0,1,1,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,1,1,0,1,0,1,1,
        0,1,1,0,0,1,0,0,1,0,1,0,0,1,0,0,1,1,0,0,1,0,0,1,0,1,0,0,0,1,0,1,1,1,1,
        0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,
        1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,
        0,0,1,0,0,1,0,1,0,1,0,1,1,1,0,0,0,1,0,0,0,1,1,1,0,1,0,1,0,1,0,0,1,0,0,
        0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,1,1,1,1,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,
        0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,

        0,1,1,1,0,1,0,0,0,1,1,0,0,1,1,1,0,1,0,1,1,1,0,0,1,1,0,0,0,1,0,1,1,1,0,
        0,0,1,0,0,0,1,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,1,1,0,
        0,1,1,1,0,1,0,0,0,1,0,0,0,0,1,0,0,1,1,0,0,1,0,0,0,1,0,0,0,0,1,1,1,1,1,
        1,1,1,1,1,0,0,0,0,1,0,0,0,1,0,0,0,1,1,0,0,0,0,0,1,1,0,0,0,1,0,1,1,1,0,
        0,0,0,1,0,0,0,1,1,0,0,1,0,1,0,1,0,0,1,0,1,1,1,1,1,0,0,0,1,0,0,0,0,1,0,
        1,1,1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0,0,1,0,0,0,0,1,1,0,0,0,1,0,1,1,1,0,
        0,1,1,1,0,1,0,0,0,1,1,0,0,0,0,1,1,1,1,0,1,0,0,0,1,1,0,0,0,1,0,1,1,1,0,
        1,1,1,1,1,0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,
        0,1,1,1,0,1,0,0,0,1,1,0,0,0,1,0,1,1,1,0,1,0,0,0,1,1,0,0,0,1,0,1,1,1,0,
        0,1,1,1,0,1,0,0,0,1,1,0,0,0,1,0,1,1,1,1,0,0,0,0,1,1,0,0,0,1,0,1,1,1,0,

        0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,
        0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,
        0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,
        1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,
        0,1,1,1,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,
        0,1,1,1,0,1,0,0,0,1,1,0,1,0,1,1,1,0,1,1,1,0,1,0,0,1,0,0,0,1,0,1,1,1,0,

        0,0,1,0,0,0,1,0,1,0,1,0,0,0,1,1,0,0,0,1,1,1,1,1,1,1,0,0,0,1,1,0,0,0,1,
        1,1,1,1,0,1,0,0,0,1,1,0,0,0,1,1,1,1,1,0,1,0,0,0,1,1,0,0,0,1,1,1,1,1,0,
        0,1,1,1,0,1,0,0,0,1,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,0,1,1,1,0,
        1,1,1,1,0,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,1,1,1,0,
        1,1,1,1,1,1,0,0,0,0,1,0,0,0,0,1,1,1,1,0,1,0,0,0,0,1,0,0,0,0,1,1,1,1,1,
        1,1,1,1,1,1,0,0,0,0,1,0,0,0,0,1,1,1,1,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,
        0,1,1,1,0,1,0,0,0,1,1,0,0,0,0,1,0,1,1,1,1,0,0,0,1,1,0,0,0,1,0,1,1,1,0,
        1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,1,1,1,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,
        0,1,1,1,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,1,1,0,
        0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,1,0,0,0,1,0,1,1,1,0,
        1,0,0,0,1,1,0,0,1,0,1,0,1,0,0,1,1,0,0,0,1,0,1,0,0,1,0,0,1,0,1,0,0,0,1,
        1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,1,1,1,1,
        1,0,0,0,1,1,1,0,1,1,1,0,1,0,1,1,0,1,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,
        1,0,0,0,1,1,0,0,0,1,1,1,0,0,1,1,0,1,0,1,1,0,0,1,1,1,0,0,0,1,1,0,0,0,1,
        0,1,1,1,0,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,0,1,1,1,0,
        1,1,1,1,0,1,0,0,0,1,1,0,0,0,1,1,1,1,1,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,
        0,1,1,1,0,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,1,0,1,1,0,0,1,1,0,1,1,1,1,
        1,1,1,1,0,1,0,0,0,1,1,0,0,0,1,1,1,1,1,0,1,0,1,0,0,1,0,0,1,0,1,0,0,0,1,
        0,1,1,1,0,1,0,0,0,1,1,0,0,0,0,0,1,1,1,0,1,0,0,0,1,0,0,0,0,1,0,1,1,1,0,
        1,1,1,1,1,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,
        1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,0,1,1,1,0,
        1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,0,1,0,1,0,0,0,1,0,0,
        1,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,1,0,1,1,0,1,0,1,1,1,0,1,1,1,0,0,0,1,
        1,0,0,0,1,1,0,0,0,1,0,1,0,1,0,0,0,1,0,0,0,1,0,1,0,1,0,0,0,1,1,0,0,0,1,
        1,0,0,0,1,1,0,0,0,1,0,1,0,1,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,
        1,1,1,1,1,0,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,0,1,1,1,1,1,

        0,0,0,1,1,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,1,1,
        0,1,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1,0,
        1,1,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,1,1,0,0,0,
        0,0,1,0,0,0,1,0,1,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,
        0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
    };

    Sprite text_spritesheet;
    text_spritesheet.width = 5;
    text_spritesheet.height = 7;
    text_spritesheet.data = rawData;

    Sprite number_spritesheet = text_spritesheet;
    number_spritesheet.data += 16 * 35;


    Sprite bulletSprite;
    bulletSprite.width = 1;
    bulletSprite.height = 3;
    bulletSprite.data = new uint8_t[1 * 3]
    {
        1, // @
        1, // @
        1  // @
    };

    // create the animation for the aliens;
    SpriteAnimation alienAnimation[3];

    // REPLACE YOUR ANIMATION SETUP LOOP WITH THIS
for (size_t i = 0; i < 3; ++i) 
    {
        alienAnimation[i].loop = true;
        alienAnimation[i].numFrames = 2;
        alienAnimation[i].frameDuration = 10;
        alienAnimation[i].time = 0;

        alienAnimation[i].frames = new Sprite*[2];
        alienAnimation[i].frames[0] = &alienSprites[2 * i];
        alienAnimation[i].frames[1] = &alienSprites[2 * i + 1];
    }

    // create and initialize the game struct
    Game game;
    game.width = buffer_width;
    game.height = buffer_height;

    game.numAliens = 55;
    game.aliens = new Alien[game.numAliens];

    game.numBullets = 0;

    game.player.x = 112 - 5;
    game.player.y = 32;

    game.player.life = 3;


    // initialize the aliens' positions
    for(size_t yi = 0; yi < 5; ++yi)
    {
        for(size_t xi = 0; xi < 11; ++xi)
        {
            Alien& alien = game.aliens[yi * 11 + xi];
            alien.type = (5 - yi) / 2 + 1;

            const Sprite& sprite = alienSprites[2 * (alien.type - 1)];

            alien.x = 16 * xi + 20 + (alienDeathSprite.width - sprite.width)/2;
            alien.y = 17 * yi + 128;
        }
    }

    uint8_t* deathCounters = new uint8_t[game.numAliens];
    for (size_t i = 0; i < game.numAliens; ++i)
    {
        deathCounters[i] = 10;
    }

    uint32_t clearColor = rgbToUint32(220, 220, 220);
    
    gameRunning = true;
    int playerMoveDir = 0;

    size_t score = 0;
    size_t credits = 0;

    // ------------------ GAME LOOP ---------------------
    while ( !glfwWindowShouldClose(window) && gameRunning)
    {
        bufferClear(&buffer, clearColor);
        
        // Draw
        buffer_draw_text(&buffer, text_spritesheet, "SCORE", 4, game.height - text_spritesheet.height - 7, rgbToUint32(200, 20, 20));

        char credit_text[16];
        sprintf(credit_text, "CREDIT %02lu", credits);
        buffer_draw_text(&buffer, text_spritesheet, credit_text, 164, 7, rgbToUint32(200, 20, 20));

        buffer_draw_number(&buffer, number_spritesheet, score, 4 + 2 * number_spritesheet.width, game.height - 2 * number_spritesheet.height - 12, rgbToUint32(200, 20, 20));

        for(size_t i = 0; i < game.width; ++i)
        {
            buffer.data[game.width * 16 + i] = rgbToUint32(200, 20, 20);
        }
        // draw aliens
        for (size_t ai = 0; ai < game.numAliens; ++ai) {

            if ( !deathCounters[ai] ) continue;

            const Alien& alien = game.aliens[ai];
            if ( alien.type == ALIEN_DEAD )
            {
                bufferDrawSprite(&buffer, alienDeathSprite, alien.x, alien.y, rgbToUint32(200, 20, 20));
            }
            else 
            {
                const SpriteAnimation& animation = alienAnimation[alien.type - 1];
                size_t currentFrame = alienAnimation->time / alienAnimation->frameDuration;
                const Sprite& sprite = *animation.frames[currentFrame];
                bufferDrawSprite(&buffer, sprite, alien.x, alien.y, rgbToUint32(0, 0, 0));
            }
        }

        // draw player
        bufferDrawSprite(&buffer, playerSprite, game.player.x, game.player.y, rgbToUint32(200, 20, 20));

        // draw bullets
        for (size_t bi = 0; bi < game.numBullets; ++bi)
        {
            const Bullet& bullet = game.bullets[bi];
            const Sprite& sprite = bulletSprite;
            bufferDrawSprite(&buffer, sprite, bullet.x, bullet.y, rgbToUint32(200, 20, 20));
        }

        // update animations
        for (size_t i = 0; i < 3; ++i)
        {
            ++alienAnimation[i].time;
            if (alienAnimation[i].time == alienAnimation[i].numFrames * alienAnimation[i].frameDuration)
            {
                alienAnimation[i].time = 0;
            }
        }

        glTexSubImage2D(
            GL_TEXTURE_2D, 0, 0, 0,
            buffer.width, buffer.height,
            GL_RGBA, GL_UNSIGNED_INT_8_8_8_8,
            buffer.data
        );
        
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 3);
        
        glfwSwapBuffers(window);

        // update death counters
        for (size_t ai = 0; ai < game.numAliens; ++ai)
        {
            const Alien& alien = game.aliens[ai];
            if ( alien.type == ALIEN_DEAD && deathCounters[ai])
            {
                --deathCounters[ai];
            }
        }

        // update projectiles' positions
        for (size_t bi = 0; bi < game.numBullets;)
        {
            game.bullets[bi].y += game.bullets[bi].dir;
            if (game.bullets[bi].y >= game.height ||
                game.bullets[bi].y < bulletSprite.height)
                {
                    // common technique to get O(1)
                    game.bullets[bi] = game.bullets[game.numBullets - 1]; // copy the data of last alive bullet into dead bullet
                    --game.numBullets; // the last bullet is considered "transferred" to the dead bullet
                    continue;
                }

                // check hit
                for (size_t ai = 0; ai < game.numAliens; ++ai)
        {
            const Alien& alien = game.aliens[ai];
            if ( alien.type == ALIEN_DEAD) continue;

            const SpriteAnimation& animation = alienAnimation[alien.type - 1];
            size_t currentFrame = animation.time / animation.frameDuration;
            const Sprite& alienSprite = *animation.frames[currentFrame];
            bool overlap = spriteOverlapCheck(
                bulletSprite, game.bullets[bi].x, game.bullets[bi].y,
                alienSprite, alien.x, alien.y
            );

            if ( overlap )
            {
                score += 10 * (4 - game.aliens[ai].type);
                game.aliens[ai].type = ALIEN_DEAD;
                game.aliens[ai].x -= (alienDeathSprite.width - alienSprite.width)/2;
                game.bullets[bi] = game.bullets[game.numBullets - 1];
                --game.numBullets;
                continue;
            }
        }
            ++bi;
        }

        // update player position
        playerMoveDir = 2 * moveDir;
        if ( playerMoveDir != 0 ) 
        {
            if (game.player.x + playerSprite.width + playerMoveDir >= game.width)
            {
                game.player.x = game.width - playerSprite.width - playerMoveDir;
            }
            else if ((int)game.player.x + playerMoveDir <= 0) 
            {
                game.player.x = 0;
            }
            else game.player.x += playerMoveDir;
        }
        
        // the player firing 
        if ( firePressed && game.numBullets < GAME_MAX_BULLETS )
        {
            game.bullets[game.numBullets].x = game.player.x + playerSprite.width / 2;
            game.bullets[game.numBullets].y = game.player.y + playerSprite.height;
            game.bullets[game.numBullets].dir = 2;
            ++game.numBullets;
        }
        firePressed = false;

        
        
        glfwSwapInterval(1);
        glfwPollEvents();
    }

    // exit properly (clean up)
    glfwDestroyWindow(window);
    glfwTerminate();

    glDeleteVertexArrays(1, &fullscreenTriangleVAO);

    for(size_t i = 0; i < 6; ++i)
    {
        delete[] alienSprites[i].data;
    }

    delete[] alienDeathSprite.data;

    for(size_t i = 0; i < 3; ++i)
    {
        delete[] alienAnimation[i].frames;
    }
    delete[] buffer.data;
    delete[] game.aliens;
    delete[] deathCounters;

    return 0;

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

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    switch(key)
    {
        case GLFW_KEY_ESCAPE :
            if ( action == GLFW_PRESS ) gameRunning = false;
            break;
        
        case GLFW_KEY_RIGHT :
            if ( action == GLFW_PRESS ) moveDir += 1;
            else if ( action == GLFW_RELEASE ) moveDir -= 1;
            break;

        case GLFW_KEY_LEFT :
            if ( action == GLFW_PRESS ) moveDir -= 1;
            else if ( action == GLFW_RELEASE ) moveDir += 1;
            break;

        case GLFW_KEY_SPACE :
            if ( action == GLFW_RELEASE ) firePressed = true;
            break;

        default :
            break;
    }
}

bool spriteOverlapCheck(
    const Sprite& sp_a, size_t x_a, size_t y_a,
    const Sprite& sp_b, size_t x_b, size_t y_b
)
{
    if ( x_a < x_b + sp_b.width && x_a + sp_a.width > x_b &&
         y_a < y_b + sp_b.height && y_a + sp_a.height > y_b)
         {
            return true;
         }

         return false;
}

void buffer_draw_text(
        Buffer* buffer,
        const Sprite& text_spritesheet,
        const char* text,
        size_t x, size_t y,
        uint32_t color)
    {
        size_t xp = x;
        size_t stride = text_spritesheet.width * text_spritesheet.height;
        Sprite sprite = text_spritesheet;
        for(const char* charp = text; *charp != '\0'; ++charp)
        {
            char character = *charp - 32;
            if(character < 0 || character >= 65) continue;

            sprite.data = text_spritesheet.data + character * stride;
            bufferDrawSprite(buffer, sprite, xp, y, color);
            xp += sprite.width + 1;
        }
}

void buffer_draw_number(
    Buffer* buffer,
    const Sprite& number_spritesheet, size_t number,
    size_t x, size_t y,
    uint32_t color)
{
    uint8_t digits[64];
    size_t num_digits = 0;

    size_t current_number = number;
    do
    {
        digits[num_digits++] = current_number % 10;
        current_number = current_number / 10;
    }
    while(current_number > 0);

    size_t xp = x;
    size_t stride = number_spritesheet.width * number_spritesheet.height;
    Sprite sprite = number_spritesheet;
    for(size_t i = 0; i < num_digits; ++i)
    {
        uint8_t digit = digits[num_digits - i - 1];
        sprite.data = number_spritesheet.data + digit * stride;
        bufferDrawSprite(buffer, sprite, xp, y, color);
        xp += sprite.width + 1;
    }
}