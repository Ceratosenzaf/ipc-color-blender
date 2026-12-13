#include "./bounds.h"

#include <algorithm>
#include <memory>

#include "../types.h"

void restrictBounds(Bounds* src, Bounds* dst) {
  int maxX = std::min(src->x + src->w, dst->x + dst->w);
  int maxY = std::min(src->y + src->h, dst->y + dst->h);
  src->x = std::max(src->x, dst->x);
  src->y = std::max(src->y, dst->y);
  src->w = std::max(maxX - src->x, 0);
  src->h = std::max(maxY - src->y, 0);
}

// TODO: cache already calculated chunks in shared memory
ColorMatrix getColorMatrix(Bounds* bounds, std::vector<WindowInfo>* windows) {
  int totalPixels = bounds->w * bounds->h;

  ColorMatrix matrix(totalPixels, Color{0, 0, 0});
  std::vector<int> counts(totalPixels, 0);

  for (WindowInfo& info : *windows) {
    Bounds clippedBounds = info.bounds;
    restrictBounds(&clippedBounds, bounds);

    if (clippedBounds.w <= 0 || clippedBounds.h <= 0) continue;

    for (int j = 0; j < clippedBounds.h; j++) {
      int y = clippedBounds.y - bounds->y + j;
      int xOffset = clippedBounds.x - bounds->x;
      int cellOffset = y * bounds->w + xOffset;

      Color* rowMatrix = matrix.data() + cellOffset;
      int* rowCounts = counts.data() + cellOffset;

      for (int i = 0; i < clippedBounds.w; i++) {
        rowMatrix[i].r += info.color.r;
        rowMatrix[i].g += info.color.g;
        rowMatrix[i].b += info.color.b;
        rowCounts[i]++;
      }
    }
  }

  for (int i = 0; i < totalPixels; i++) {
    int count = counts[i];
    if (count > 1) {
      matrix[i].r /= count;
      matrix[i].g /= count;
      matrix[i].b /= count;
    }
  }

  return matrix;
}

bool colorDiff(RenderState* prev, RenderState* curr, int i) {
  auto lhs = (prev->matrix)[i];
  auto rhs = (curr->matrix)[i];
  return lhs.r != rhs.r || lhs.g != rhs.g || lhs.b != rhs.b;
}

// TODO: draw only the visible part (not covered by another window)
Bounds getRenderBounds(RenderState* prev, RenderState* curr) {
  if (!curr || curr->bounds.w <= 0 || curr->bounds.h <= 0) return {0, 0, 0, 0};
  if (!prev) return {0, 0, curr->bounds.w, curr->bounds.h};

  bool wChanged = curr->bounds.w != prev->bounds.w;
  bool hChanged = curr->bounds.h != prev->bounds.h;
  if (wChanged || hChanged) return {0, 0, curr->bounds.w, curr->bounds.h};

  int minX = prev->bounds.w;
  int minY = prev->bounds.h;
  int maxX = 0;
  int maxY = 0;
  bool hasDiff = false;

  for (int i = 0; i < curr->matrix.size(); i++) {
    if (colorDiff(prev, curr, i)) {
      int y = i / curr->bounds.w;
      int x = i % curr->bounds.w;

      minX = std::min(minX, x);
      minY = std::min(minY, y);
      maxX = std::max(maxX, x);
      maxY = std::max(maxY, y);

      hasDiff = true;
    }
  }

  if (!hasDiff) return {0, 0, 0, 0};
  return {minX, minY, maxX - minX + 1, maxY - minY + 1};
}
