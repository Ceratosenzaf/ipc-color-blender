#include <GLFW/glfw3.h>

#include <thread>

#include "colors.cpp"
#include "memory.cpp"
#include "types.h"

const int WIN_W = 400;
const int WIN_H = 400;
const char* WIN_TITLE = "Color Blender";
const int WIN_REFRESH_MS = 10;  // 100FPS

GLFWwindow* window;
GLuint textureId;
Color color;
ColorMatrix prevMatrix;
Bounds prevBounds;

void handleClose() {
  glBindTexture(GL_TEXTURE_2D, 0);
  if (textureId) glDeleteTextures(1, &textureId);
  if (window) glfwDestroyWindow(window);
  glfwTerminate();
}

void changeColorOnClick() {
  glfwSetWindowUserPointer(window, &color);
  glfwSetMouseButtonCallback(
      window, [](GLFWwindow* win, int button, int action, int mods) {
        auto updateColor = [&win](Color newColor) {
          Color* color = static_cast<Color*>(glfwGetWindowUserPointer(win));
          *color = newColor;
        };

        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
          updateColor(getRandomColor());

        if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
          updateColor(getNextPaletteColor());
      });
}

Bounds getBounds() {
  int x, y, w, h;
  glfwGetWindowPos(window, &x, &y);
  glfwGetWindowSize(window, &w, &h);
  return Bounds{x, y, w, h};
}

// TODO: draw only the visible part (not covered by another window)
Bounds getDiffBounds(ColorMatrix* newMatrix, Bounds* newBounds) {
  if (!prevMatrix.size() || newBounds->w != prevBounds.w ||
      newBounds->h != prevBounds.h)
    return Bounds{0, 0, newBounds->w, newBounds->h};

  bool changed = false;
  int minX = prevBounds.w;
  int minY = prevBounds.h;
  int maxX = 0;
  int maxY = 0;

  for (int i = 0; i < prevMatrix.size(); i++) {
    if (prevMatrix[i] != (*newMatrix)[i]) {
      int y = i / prevBounds.w;
      int x = i % prevBounds.w;

      minX = std::min(minX, x);
      minY = std::min(minY, y);
      maxX = std::max(maxX, x);
      maxY = std::max(maxY, y);
      changed = true;
    }
  }

  if (!changed) return Bounds{0, 0, 0, 0};
  return Bounds{minX, minY, maxX - minX + 1, maxY - minY + 1};
}

void handleRender() {
  WindowInfo info = {getBounds(), color};
  auto windows = handleCommunication(&info);
  ColorMatrix matrix = getColorMatrix(&info.bounds, &windows);

  Bounds diffBounds = getDiffBounds(&matrix, &info.bounds);
  if (!diffBounds.w || !diffBounds.h) return;

  // ? glScissor y axis is top-down instead of bottom-up
  int glY = info.bounds.h - (diffBounds.y + diffBounds.h);

  glEnable(GL_SCISSOR_TEST);
  glViewport(0, 0, info.bounds.w, info.bounds.h);
  glScissor(diffBounds.x, glY, diffBounds.w, diffBounds.h);

  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, info.bounds.w, info.bounds.h, 0,
               GL_RGB, GL_FLOAT, matrix.data());

  glColor3f(1.0f, 1.0f, 1.0f);

  glBegin(GL_QUADS);

  // bottom-left
  glTexCoord2f(0.0f, 1.0f);
  glVertex2f(-1.0f, -1.0f);

  // bottom-right
  glTexCoord2f(1.0f, 1.0f);
  glVertex2f(1.0f, -1.0f);

  // top-right
  glTexCoord2f(1.0f, 0.0f);
  glVertex2f(1.0f, 1.0f);

  // top-left
  glTexCoord2f(0.0f, 0.0f);
  glVertex2f(-1.0f, 1.0f);

  glEnd();

  glfwSwapBuffers(window);

  prevMatrix = matrix;
  prevBounds = info.bounds;
}

void handleTick() {
  Time start = getNow();
  handleRender();
  Time sleep = WIN_REFRESH_MS - getElapsed(start);
  std::this_thread::sleep_for(std::chrono::milliseconds(sleep));
}

void setupWindow() {
  if (!glfwInit()) return handleClose();

  window = glfwCreateWindow(WIN_W, WIN_H, WIN_TITLE, NULL, NULL);
  if (!window) return handleClose();

  color = getRandomColor();
  changeColorOnClick();

  glfwMakeContextCurrent(window);
  glfwSwapInterval(0);

  glGenTextures(1, &textureId);
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, textureId);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

void handleWindow() {
  setupWindow();

  while (!glfwWindowShouldClose(window)) {
    handleTick();
    glfwPollEvents();
  }

  return handleClose();
}