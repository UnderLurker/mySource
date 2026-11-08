//
// Created by XW on 2024/5/23.
//

#ifndef _ABSTRACTABILITY_H
#define _ABSTRACTABILITY_H

#include <vector>

#include "border.h"
#include "brush.h"
#include "coord.h"
#include "font.h"
#include "ULGuiGVec.h"

namespace ULGui::base {

// 线的类型 直线or点划线
enum LineType {
    NORMORAL,
    Stipple
};

// 控制是否点之间相连
enum LineMode {
    LINE       = 0x0001,
    LINE_LOOP  = 0x0002,
    LINE_STRIP = 0x0003
};

// 控制点划线样式
struct StippleStyle {
    GInt32 factor {DEFAULT_STIPPLE_FACTOR};
    GUint16 pattern {DEFAULT_STIPPLE_PATTERN};
};

// 线的样式
struct LineStyle {
    LineMode mode {LINE};
    LineType type {NORMORAL};
    float width {DEFAULT_PEN_WIDTH};
    RGBA color {DEFAULT_PEN_COLOR};
    StippleStyle stippleStyle;
};

class AbstractAbility {
public:
    AbstractAbility()                       = default;
    AbstractAbility(const AbstractAbility&) = default;
    AbstractAbility(AbstractAbility&&)      = default;
    virtual ~AbstractAbility()              = default;
    LineType lineType() const { return _style.type; }
    float penWidth() const { return _style.width; }
    uint32_t penColor() const { return (uint32_t)_style.color; }
    StippleStyle stippleStyle() const { return _style.stippleStyle; }
    LineMode lineMode() const { return _style.mode; }
    LineStyle lineStyle() const { return _style; }

    void setLineType(LineType type) { _style.type = type; }
    void setPenWidth(float width) { assert(width >= 0), _style.width = width; }
    void setPenColor(const RGBA& color) { _style.color = color; }
    void setPenColor(const uint32_t& color) { _style.color = color; }
    void setStippleStyle(const StippleStyle& style) { _style.stippleStyle = style; }
    void setLineMode(const LineMode& mode) { _style.mode = mode; }
    void setLineStyle(const LineStyle& style) { _style = style; }
    void setViewPortSize(const GInt32& width, const GInt32& height);
    void setBrush(const ULBrush& brush) { _brush = brush; }
    void setBorder(const Border& border) { _border = border; }
    void setText(float x, float y, const std::u16string& context, uint8_t size = 24, FontWeight weight = FontWeight::Normal);
    const Border& border() const { return _border; }

    void lineTo(const Point& start, const Point& end);
    void lineTo(const std::vector<Point>& pointList);
    void point(const Point& position);
    void circle(const Point& center, double radius, bool fill = false);
    void arc(const Point& center, double radius, float startAngle, float endAngle);
    void drawRect(const Point& leftTop, double width, double height);
    AbstractAbility& operator=(const AbstractAbility&) = default;
    AbstractAbility& operator=(AbstractAbility&&)      = default;

public:
    static GUint32 _count;

private:
    GUint32 _id {0};
    LineStyle _style;
    ULBrush _brush;
    Border _border;
};

} // namespace ULGui::base

#endif // _ABSTRACTABILITY_H
