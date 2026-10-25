//
// Created by XW on 2024/5/16.
//

#ifndef _ABSTRACTWIDGET_H
#define _ABSTRACTWIDGET_H

#include <GLFW/glfw3.h>
#include <map>
#include <memory>
#include <string>

#include "abstractAbility.h"
#include "paintEvent.h"
#include "ULGuiColor.h"
#include "ULGuiGVec.h"

namespace ULGui {

class AbstractWidget : public virtual base::AbstractAbility {
public:
    ~AbstractWidget() override = default;
    GInt32 width() const { return _size[0]; }
    GInt32 height() const { return _size[1]; }
    GInt32 x() const { return _location[0]; }
    GInt32 y() const { return _location[1]; }
    GVec2i location() const { return _location; }
    RGBA background() const { return _background; }
    /**
     * @return { width, height }
     */
    GVec2i size() const { return _size; }
    bool smooth() const { return _smooth; }
    AbstractWidget* parent() const { return _parent; }
    const char* title() const { return _title.c_str(); }

    void setWidth(const GInt32& width) { _size[0] = width, setViewPortSize(_size[0], _size[1]); }
    void setHeight(const GInt32& height) { _size[1] = height, setViewPortSize(_size[0], _size[1]); }
    void setX(const GInt32& xPos) { _location[0] = xPos; }
    void setY(const GInt32& yPos) { _location[1] = yPos; }
    void setLocation(const GInt32& xPos, const GInt32& yPos) { _location[0] = xPos, _location[1] = yPos; }
    void setBackground(const RGBA& background) { _background = background; }
    /**
     * @param size { width, height }
     */
    void resize(const GVec2i& size) { _size[0] = size[0], _size[1] = size[1]; }
    void setSmooth(bool smooth) { _smooth = smooth; }
    void setParent(AbstractWidget* parent) { _parent = parent; }
    void setTitle(char* title);
    void setTitle(const std::string& title);

    void addChild(AbstractWidget* widget);

    bool init();
    virtual bool show();
    virtual void paintEvent(event::PaintEvent*) {}

protected:
    void updateFrameSize();

private:
    void setWindowHint();

private:
    AbstractWidget* _parent {nullptr};
    std::string _title {DEFAULT_WIDGET_TITLE};
    GLFWwindow* _window {nullptr};
    GVec2i _size {DEFAULT_WIDGET_WIDTH, DEFAULT_WIDGET_HEIGHT}; // {width, height}
    GVec2i _location {0, 0};                                    // {left, top} or {x, y}
    RGBA _background = RGBA::WHITE;
    bool _smooth {true};
    bool _inited {false};
    std::map<size_t, AbstractWidget*> _childWidget;
};

} // namespace ULGui

#endif // _ABSTRACTWIDGET_H
