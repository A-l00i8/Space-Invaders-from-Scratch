#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>

struct Player {
    float x = 0.0f;
    float y = -0.8f; // Near the bottom of the screen
    float speed = 0.01f;
    float width = 0.1f;
    float height = 0.05f;
};

int main() {
    if (!glfwInit()) return -1;

    GLFWwindow* window = glfwCreateWindow(800, 600, "Space Invaders - Move Ship", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glewInit();

    Player player;

    while (!glfwWindowShouldClose(window)) {
        // --- 1. INPUT ---
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
            player.x -= player.speed;
        }
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
            player.x += player.speed;
        }

        // --- 2. RENDER ---
        glClear(GL_COLOR_BUFFER_BIT);

        // Draw Player (a simple white rectangle)
        glBegin(GL_QUADS);
            glVertex2f(player.x - player.width, player.y - player.height);
            glVertex2f(player.x + player.width, player.y - player.height);
            glVertex2f(player.x + player.width, player.y + player.height);
            glVertex2f(player.x - player.width, player.y + player.height);
        glEnd();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}