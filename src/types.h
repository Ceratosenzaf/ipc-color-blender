#pragma once
#include <cstdint>
#include <vector>

struct Bounds {
  int x, y;
  int w, h;
};

struct Color {
  float r, g, b;
};

typedef int64_t Time;
typedef std::vector<Color> ColorMatrix;

struct BoundsAndTime {
  Bounds bounds;
  Time updatedAt;
};

struct WindowInfo : BoundsAndTime {
  Color color;
};

// TODO: divide in chunks
struct RenderState : BoundsAndTime {
  ColorMatrix matrix;
};

const int SHARED_MEMORY_PAGE_SIZE = 10;
struct SharedMemory {
  WindowInfo windows[SHARED_MEMORY_PAGE_SIZE];  // TODO: handle multiple pages
};
