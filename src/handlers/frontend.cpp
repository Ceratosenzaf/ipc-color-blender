#include "./frontend.h"

#include <GLFW/glfw3.h>

#include "../services/bounds.h"
#include "../services/memory.h"
#include "../types.h"
#include "../utils/colors.h"
#include "../utils/time.h"

GLFWwindow* window;
GLuint textureId;
Color color;
RenderState prevState;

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

WindowInfo getWinInfo() {
  int x, y, w, h;
  glfwGetWindowPos(window, &x, &y);
  glfwGetWindowSize(window, &w, &h);
  return {{x, y, w, h}, color};
}

RenderState getState() {
  WindowInfo info = getWinInfo();
  auto windows = getWindowsInfo(&info);
  return {info.bounds, getNow(), getColorMatrix(&info.bounds, &windows)};
}

void renderArea(Bounds* b) {
  glScissor(b->x, b->y, b->w, b->h);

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
}

void handleRender() {
  RenderState currState = getState();

  // TODO: get list of areas that changed instead of a single big area
  Bounds diffBounds = getRenderBounds(&prevState, &currState);

  // nothing to render
  if (!diffBounds.w || !diffBounds.h) return;

  glViewport(0, 0, (currState.bounds.w), (currState.bounds.h));

  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, (currState.bounds.w),
               (currState.bounds.h), 0, GL_RGB, GL_FLOAT,
               currState.matrix.data());

  glColor3f(1.0f, 1.0f, 1.0f);

  // glScissor y axis is bottom-up instead of top-down
  diffBounds.y =
      (currState.bounds.h) -
      (diffBounds.y + diffBounds.h);  // TODO: do this in the getter directly

  renderArea(&diffBounds);

  glfwSwapBuffers(window);

  prevState = std::move(currState);
}

void handleTick() {
  const int WIN_REFRESH_MS = 10;  // 100FPS
  setInterval(&handleRender, WIN_REFRESH_MS);
}

void setupWindow() {
  if (!glfwInit()) return handleClose();

  const int WIN_W = 400;
  const int WIN_H = 400;
  const char* WIN_TITLE = "Color Blender";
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

  glEnable(GL_SCISSOR_TEST);
}

void handleWindow() {
  setupWindow();

  while (!glfwWindowShouldClose(window)) {
    handleTick();
    glfwPollEvents();
  }

  return handleClose();
}
