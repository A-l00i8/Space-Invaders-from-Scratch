#include <cstdio>
#include <GL/glew.h> // to automatically load supported OpenGL functions
#include <GLFW/glfw3.h> // the framework used to create the window, context ..etc

void error_callback(int error, const char* description);

int main() {
    // need to explicitly set the error function before commencing program
    glfwSetErrorCallback(error_callback); 

    // initialize the glfw library
    if ( !glfwInit() ) {
        return -1;
    }

    // set the preferred setting before creating a window

    // at least 3.3 version
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // use core-profile (modern and optimized)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); // 3.x
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); // 3.3 minimum
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // clean context from deprecated features

    auto window = glfwCreateWindow(640, 480, "Space Invaders", NULL, NULL);
    if ( !window ) {
        glfwTerminate(); // destroy the resources if any problem happens during window creation
        return -1;
    }
    // give the context to our current window in this thread
    glfwMakeContextCurrent(window); // now OpenGL operates on our current window

    GLenum err = glewInit(); 
    if (err != GLEW_OK) {
        fprintf(stderr, "Error Initializing GLEW.\n");
        glfwTerminate(); 
        return -1;
    }

    // query the version we got
    int glVersion[2] = {-1, 1};
    glGetIntegerv(GL_MAJOR_VERSION, &glVersion[0]);
    glGetIntegerv(GL_MINOR_VERSION, &glVersion[1]);
    printf("Using OpenGL: %d.%d\n", glVersion[0], glVersion[1]);

    glClearColor(1.0, 0.0, 0.0, 1.0); // set the clear color to red

    while ( !glfwWindowShouldClose(window) ) {
        glClear(GL_COLOR_BUFFER_BIT); // clear the back buffer with red

        glfwSwapBuffers(window); // swap to the back buffer

        glfwPollEvents(); // listen for events
    }    

    // exit properly
    glfwDestroyWindow(window);
    glfwTerminate();

}

void error_callback(int error, const char* description) {
    fprintf(stderr, "Error: %s\n", description);
}