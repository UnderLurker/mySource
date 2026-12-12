//
// Created by cxn on 2026/10/06.
// 2D 渲染后端：一个 shader 通吃纯色/纹理，批处理，正交投影（左上角原点）。
//

#ifndef _RENDERER_H
#define _RENDERER_H

#include <cstdint>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

#include "border.h"
#include "brush.h"
#include "command/drawCommand.h"
#include "geometry.h"
#include "program.h"
#include "roundedRectDrawer.h"
#include "triangleBatchDrawer.h"

namespace ULGui::base {
struct BorderRadius;
class Renderer {
public:
    static Renderer& instance();

    /**
     * 初始化 GL 资源：加载 glad、编译 shader、链接 program、创建 VAO/VBO 与 1x1 白纹理。
     * 必须在 GL 上下文就绪（glfwMakeContextCurrent 之后）调用。
     * @param getProcAddress 由调用方传入
     * glfwGetProcAddress，用于加载 GL 函数指针。
     */
    bool init(int viewportWidth, int viewportHeight, void* (*getProcAddress)(const char*));
    void shutdown();

    // 更新视口尺寸并重算正交投影（窗口尺寸变化时调用）
    void setViewport(int width, int height);

    void submit(DrawCommand&& cmd);
    void submit(const DrawCommand& cmd);

    // 一次性上传所有顶点并绘制，然后清空缓冲区
    void flush();

private:
    Renderer() = default;
    ~Renderer();
    Renderer(const Renderer&)            = delete;
    Renderer(Renderer&&)                 = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer& operator=(Renderer&&)      = delete;

    void clear(const RGBA& color);
    void drawLine(float x0, float y0, float x1, float y1, float width, const ULBrush& brush);
    void drawPoint(float x, float y, float size, const ULBrush& brush);
    void drawCircle(float cx, float cy, float r, const ULBrush& brush, bool fill, float width);
    void drawRect(float x, float y, float w, float h, const ULBrush& brush);
    void drawTriangle(float x0, float y0, float x1, float y1, float x2, float y2, const ULBrush& brush);
    void drawArc(float cx, float cy, float r, float startDeg, float endDeg, float width, const ULBrush& brush);
    void drawRoundedRectFill(float x, float y, float w, float h, const BorderRadius& radius, const ULBrush& brush);
    void drawBorder(float x, float y, float w, float h, const Border& border);
    void drawSolidBorder(float x, float y, float w, float h, const Border& border);
    void drawText(float x, float y, const std::u16string& context, uint8_t size = 24, FontWeight weight = FontWeight::Normal);
    // 顶点格式：pos(2) + color(4) + uv(2)
    void pushVertex(float x, float y, const RGBA& c, float u, float v);
    void pushTriangle(float x0, float y0, float x1, float y1, float x2, float y2, const ULBrush& brush);
    // 圆环扇区：内半径 inner、外半径 outer、角度范围 [startRad, endRad]，拆成三角形
    void pushArc(float cx, float cy, float inner, float outer, float startRad, float endRad, const ULBrush& brush);
    // 切换当前批处理的画刷；画刷变化时关闭旧主批段、另起新段（不再中途 flush）
    void applyBrush(const ULBrush& brush);
    // 主批段未关闭时收成一条命令（切换到圆角矩形批前调用）
    void closeMainSegment(bool useFont = false);
    void translate(DrawCommand cmd);
    bool replay();
    void drainBatch();

private:
    // 保序命令：主批次与圆角矩形批次各自成段，按提交顺序回放
    struct DrawCmd {
        enum class Kind : uint8_t { Main, RoundedRect };
        Kind kind;
        uint32_t first;   // Main: 顶点偏移；RoundedRect: 实例偏移
        uint32_t count;
        ULBrush brush;
        bool useFont = false;
    };

    std::unique_ptr<TriangleBatchDrawer> _triangleBatch;   // 主批次（矩形/线/圆/弧等图元）
    std::unique_ptr<RoundedRectDrawer> _roundedRectDrawer; // 圆角矩形 SDF 实例化批次

    std::vector<DrawCmd> _cmds;
    uint32_t _mainSegStart {0}; // 当前主批段起点（顶点数）
    uint32_t _rectSegStart {0}; // 当前圆角矩形段起点（实例数）

    std::vector<DrawCommand> _pending;
    std::vector<DrawCommand> _retained;

    ULBrush _brush;
    ULBrush _rectBrush;
    bool _mainIsText {false};

    int _viewportW {0};
    int _viewportH {0};
    glm::mat4 _projection {1.0f};

    bool _inited {false};
};

} // namespace ULGui::base

#endif // _RENDERER_H
