# Space Invaders C++ (From Scratch)

A lightweight, high-performance **Space Invaders** clone written in C++ using **OpenGL 3.3** and **GLFW**. This project features custom sprite rendering, frame-based animation, and a software-defined graphics buffer.

![Game Gameplay](screenshot.png)

## 🚀 Features
* **Custom Software Renderer:** Draws pixels directly to a buffer before uploading to the GPU via textures.
* **Pixel-Perfect Sprites:** Hand-coded bitmap sprites for Aliens (Types A, B, and C), the Player, and UI text.
* **Sprite Animation:** Multi-frame animations for aliens with adjustable timing.
* **Collision System:** A specialized AABB (Axis-Aligned Bounding Box) overlap check for bullet detection.
* **Modern OpenGL Pipeline:** Uses GLSL shaders for noperspective texture mapping.

## 🛠️ Tech Stack
* **Language:** C++
* **Graphics API:** OpenGL 3.3 (Core Profile)
* **Libraries:** * `GLFW` (Window management & Input)
    * `GLEW` (OpenGL Function Loading)
* **Build System:** CMake / Make

## 🎮 Controls
| Key | Action |
| :--- | :--- |
| **Left Arrow** | Move Player Left |
| **Right Arrow** | Move Player Right |
| **Spacebar** | Fire Bullet |
| **ESC** | Exit Game |

## 🏗️ Building and Running

### Prerequisites
Ensure you have a C++ compiler (GCC/MinGW), CMake, and the GLFW/GLEW libraries installed.

### Compilation
```bash
mkdir build && cd build
cmake ..
make
./SpaceInvaders