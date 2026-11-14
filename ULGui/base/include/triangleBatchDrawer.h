//
// Created by cxn on 2026/10/18.
// 主批次三角形绘制器：一个 program 通吃纯色/渐变，批处理顶点，flush 时一次 glDrawArrays。
//

#ifndef _TRIANGLE_BATCH_DRAWER_H
#define _TRIANGLE_BATCH_DRAWER_H

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include "brush.h"
#include "font.h"
#include "program.h"
#include "texture.h"
#include "vertex_array_obj.h"

namespace ULGui::base {

/**
 * 主批次三角形绘制器：矩形/线段/圆/弧等图元都拆成三角形塞进这里。
 * 顶点格式（8 floats）：pos(2) + color(4) + uv(2)。
 * 段/命令列表由 Renderer 持有，本类只负责顶点暂存与绘制。
 */
class TriangleBatchDrawer {
public:
    static constexpr uint32_t kMaxVertices     = 1u << 16; // 65536 顶点，单帧容量
    static constexpr uint32_t kFloatsPerVertex = 8;

    TriangleBatchDrawer() = default;
    ~TriangleBatchDrawer();
    TriangleBatchDrawer(const TriangleBatchDrawer&)            = delete;
    TriangleBatchDrawer(TriangleBatchDrawer&&)                 = delete;
    TriangleBatchDrawer& operator=(const TriangleBatchDrawer&) = delete;
    TriangleBatchDrawer& operator=(TriangleBatchDrawer&&)      = delete;

    // 编译 renderer.vert/.frag、创建 1x1 白纹理与动态 VBO/VAO；GL 上下文就绪后调用
    bool init();
    void shutdown();
    void pushVertex(float x, float y, const RGBA& c, float u, float v);
    bool isFull() const { return _vertexCount >= kMaxVertices; }
    uint32_t vertexCount() const { return _vertexCount; }
    void updateBuffer();
    // 绘制顶点区间 [first, first+count)：bind program、上传 projection/tex/brush uniform、
    // bind 白纹理与 VAO、glDrawArrays；文字段按字形所在图集页拆分子区间，每页一次 draw call
    void drawRange(int32_t first, int32_t count, const glm::mat4& projection, const ULBrush& brush, bool useFont);
    void drawText(float x, float y, const std::u16string& context);
    // 清空顶点暂存（每帧 flush 结束后由 Renderer 调用）
    void clear();
    void setFontSize(uint8_t fontSize) { _fontSize = fontSize; }
    void setFontWeight(FontWeight fontWeight) { _fontWeight = fontWeight; }

private:
    // 文字段分页区间：drawText 按字形所在图集页切分，drawRange 时每页各发一次 draw call。
    // run 合并只发生在 (页, 字号, 字重) 完全一致时，跨命令段合并不会导致纹理错绑。
    struct FontRun {
        uint32_t start;    // 该页字形在本批顶点缓冲中的起始顶点下标
        uint32_t page;     // 字形所在图集页索引
        uint8_t size;      // 该 run 的字号
        FontWeight weight; // 该 run 的字重
    };

    bool createVAO();

    std::unique_ptr<myUtil::Program> _program;
    std::unique_ptr<myUtil::Texture> _texture; // 1x1 白纹理：纯色与纹理共用同一 shader
    std::unique_ptr<myUtil::VertexArrayObj> _vao;
    std::shared_ptr<myUtil::BufferF> _vertexBuffer; // 动态 VBO
    std::vector<float> _vertices;                   // CPU 暂存
    std::vector<FontRun> _fontRuns;                 // 文字分页区间，与 _vertices 同步 clear
    uint32_t _vertexCount {0};
    bool _inited {false};
    uint8_t _fontSize = DEFAULT_FONT_SIZE;
    FontWeight _fontWeight = FontWeight::Normal;
};

} // namespace ULGui::base

#endif // _TRIANGLE_BATCH_DRAWER_H
