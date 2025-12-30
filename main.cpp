#include <cstdio>
#include <cstdint>
#include <GL/glew.h> // load supported functions
#include <GLFW/glfw3.h>


struct Buffer 
{
    size_t width, height;
    uint32_t* data;
};


void errorCallback(int error, const char* description);
uint32_t rgbToUint32(uint8_t r, uint8_t g, uint8_t b);
void bufferClear(Buffer* buffer, uint32_t color);
void validateShader(GLuint shader, const char* file = 0);
bool validateProgram(GLuint program);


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

    GLuint bufferTexture;
    glGenTextures(1, &bufferTexture);
    glBindTexture(GL_TEXTURE_2D, bufferTexture);

    // specifications for how to render
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLint location = glGetUniformLocation(shaderProgram, "buffer");
    glUniform1i(location, 0); 

    glDisable(GL_DEPTH_TEST);
    glBindVertexArray(fullscreenTriangleVAO);
    

    uint32_t clearColor = rgbToUint32(0, 128, 0);
    while ( !glfwWindowShouldClose(window) )
    {
        bufferClear(&buffer, clearColor);
        glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGB8,
        buffer.width, buffer.height, 0,
        GL_RGBA, GL_UNSIGNED_INT_8_8_8_8, buffer.data
        );
        glUseProgram(shaderProgram);
        
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glfwSwapBuffers(window);
        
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