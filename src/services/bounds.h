#pragma once
#include "../types.h"

ColorMatrix getColorMatrix(Bounds* bounds, std::vector<WindowInfo>* windows);
Bounds getRenderBounds(RenderState* prev, RenderState* curr);
