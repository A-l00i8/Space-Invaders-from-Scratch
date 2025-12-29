cmake_minimum_required(VERSION 3.10)
project(SpaceInvaders)

# Find packages
find_package(glew REQUIRED)
find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(SpaceInvaders main.cpp)

# Link libraries to your executable
target_link_libraries(SpaceInvaders PRIVATE GLEW::GLEW glfw OpenGL::GL)