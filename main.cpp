#include <cstdio>
#include <GL/glew.h> // load supported functions
#include <GLFW/glfw3.h>

void errorCallback(int error, const char* description);
int main() 
{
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


    auto window = glfwCreateWindow(640, 480, "Space Invaders", NULL, NULL);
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

    printf("Using OpenGL: &d.&d\n", glVersion[0], glVersion[1]);

    glClearColor(1.0, 0.0, 0.0, 1.0);
    while ( !glfwWindowShouldClose(window) )
    {
        glClear(GL_COLOR_BUFFER_BIT); // clear the back buffer with red
        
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