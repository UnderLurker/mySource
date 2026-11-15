//
// Created by 常笑男 on 2026/11/14.
//

#ifndef _DRAW_COMMAND_H
#define _DRAW_COMMAND_H

#include <string>
#include <variant>

#include "border.h"
#include "brush.h"
#include "font.h"

namespace ULGui::base {

struct ClearCmd {
    RGBA color;
};

struct RectCmd {
    float x;
    float y;
    float w;
    float h;
    ULBrush brush;
};

struct TriangleCmd {
    float x0;
    float y0;
    float x1;
    float y1;
    float x2;
    float y2;
    ULBrush brush;
};

struct LineCmd {
    float x0;
    float y0;
    float x1;
    float y1;
    float width;
    ULBrush brush;
};

struct CircleCmd {
    float cx;
    float cy;
    float r;
    float width;
    bool fill;
    ULBrush brush;
};

struct ArcCmd {
    float cx;
    float cy;
    float r;
    float startDeg;
    float endDeg;
    float width;
    ULBrush brush;
};

struct RoundedRectFillCmd {
    float x;
    float y;
    float w;
    float h;
    BorderRadius radius;
    ULBrush brush;
};

struct BorderCmd {
    float x;
    float y;
    float w;
    float h;
    Border border;
}; // 虚线分解在翻译端

struct TextCmd {
    float x;
    float y;
    FontWeight weight;
    uint8_t size;
    std::u16string text;
};

struct PointCmd {
    float x;
    float y;
    float w;
    RGBA color;
};

using DrawCommand = std::variant<ClearCmd,
                                 RectCmd,
                                 TriangleCmd,
                                 LineCmd,
                                 CircleCmd,
                                 ArcCmd,
                                 RoundedRectFillCmd,
                                 BorderCmd,
                                 TextCmd,
                                 PointCmd>;
} // namespace ULGui::base

#endif // !_DRAW_COMMAND_H
