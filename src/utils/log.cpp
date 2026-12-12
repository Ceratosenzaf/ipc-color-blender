#include "./log.h"

#include <iostream>
#include <sstream>
#include <string>

#include "../types.h"

template <typename... Args>
std::string concat(const Args&... args) {
  std::ostringstream stream;
  (stream << ... << args);
  return stream.str();
}

template <typename T>
std::string pad(T arg, int len) {
  std::string str = std::to_string(arg);
  if (len > str.size()) str.insert(0, len - str.size(), ' ');
  return str;
}

int toRGB(float c) { return c * 255; }

std::string formatColor(Color* c) {
  return concat("\033[38;2;", toRGB(c->r), ";", toRGB(c->g), ";", toRGB(c->b),
                "mX\033[0m");
}

std::string formatCoordinate(int x, int y) {
  return concat(pad(x, 3), ",", pad(y, 3));
}

void printBounds(Bounds* b) {
  std::cout << concat(formatCoordinate(b->x, b->y), " ⌜  ⌝ ",
                      formatCoordinate(b->x + b->w, b->y))
            << std::endl
            << concat(formatCoordinate(b->x, b->y + b->h), " ⌞  ⌟ ",
                      formatCoordinate(b->x + b->w, b->y + b->h))
            << std::endl;
}

void printRenderState(RenderState* s) {
  std::cout << std::endl;
  printBounds(&s->bounds);
  std::cout << std::endl;
  std::ostringstream out;
  for (int j = 0; j < s->bounds.h; j++) {
    int rowOffset = j * s->bounds.w;
    for (int i = 0; i < s->bounds.w; i++) {
      out << formatColor(&s->matrix.at(rowOffset + i)) << " ";
    }
    out << "\n";
  }
  std::cout << out.str() << std::endl;
}
