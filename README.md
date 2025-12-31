# Space Invaders C++

A lightweight Space Invaders clone written in C++ using OpenGL 3.3.

## 🎮 Controls

| Key | Action |
| :--- | :--- |
| **Left Arrow** | Move Player Left |
| **Right Arrow** | Move Player Right |
| **Spacebar** | Fire Bullet |
| **ESC** | Exit Game |

## 🛠️ Build Instructions

1. **Navigate to build folder:** `cd build`
2. **Compile:** `cmake .. && make`
3. **Run:** `./SpaceInvaders`

## 📝 Technical Fixes
* **Compiler Error:** Resolved `expand_expr_real_2` ICE by moving sprite data to the static segment.
* **Alignment:** Implemented container-based centering for variable-width alien sprites.