//
// Created by cxn on 2026/10/18.
//
#include "triangleBatchDrawer.h"

#include <algorithm>
#include <glm/gtc/type_ptr.hpp>

#include "include/logger_wrapper.h"
#include "roundedRectDrawer.h" // uploadBrushUniforms（画刷 uniform 上传共用）

namespace ULGui::base {
namespace {
const std::string TRI_VERT_PATH = "base/shader/renderer.vert";
const std::string TRI_FRAG_PATH = "base/shader/renderer.frag";
void bindTexture(uint8_t fontSize, FontWeight fontWeight, uint32_t pageIndex) {
    auto* fm = myUtil::FontManager::GetInstance();
    if (!fm) return;
    fm->BindAtlas(fontSize, static_cast<myUtil::FontWeight>(fontWeight), pageIndex);
}
} // namespace

TriangleBatchDrawer::~TriangleBatchDrawer() { shutdown(); }

bool TriangleBatchDrawer::init() {
    if (_inited) return true;
    _program = std::make_unique<myUtil::Program>();
    if (!_program) {
        LOGE("[TriangleBatchDrawer] create Program fail.");
        return false;
    }
    _program->setName("TriangleBatchDrawer");
    std::unique_ptr<myUtil::Shader> vShader = std::make_unique<myUtil::VertexShader>(TRI_VERT_PATH);
    std::unique_ptr<myUtil::Shader> fShader = std::make_unique<myUtil::FragmentShader>(TRI_FRAG_PATH);
    if (!vShader || !fShader) return false;
    _program->push_back(std::move(vShader));
    _program->push_back(std::move(fShader));
    if (!_program->linkProgram()) {
        LOGE("[TriangleBatchDrawer] linkProgram fail!!!");
        return false;
    }

    // 1x1 白纹理：让纯色和纹理共用同一个 shader
    unsigned char white[4] = {255, 255, 255, 255};
    _texture               = std::make_unique<myUtil::Texture>();
    if (!_texture) {
        LOGE("[TriangleBatchDrawer] create Texture fail!!!");
        return false;
    }
    _texture->setImage2D(1, 1, white);
    _texture->setParam(GL_TEXTURE_MIN_FILTER, GL_LINEAR, GL_TEXTURE_MAG_FILTER, GL_LINEAR, GL_TEXTURE_WRAP_S,
                       GL_CLAMP_TO_EDGE, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    _vertexBuffer = std::make_shared<myUtil::BufferF>(myUtil::BufferType::VBO);
    _vao          = std::make_unique<myUtil::VertexArrayObj>();
    if (!_vertexBuffer || !_vao) {
        LOGE("[TriangleBatchDrawer] create buffer/vao fail.");
        return false;
    }
    if (!createVAO()) return false;
    _vertices.reserve(static_cast<size_t>(kMaxVertices) * kFloatsPerVertex);
    _inited = true;
    return true;
}

void TriangleBatchDrawer::shutdown() {
    _vertices.clear();
    _fontRuns.clear();
    _vertexCount = 0;
    _vertexBuffer.reset();
    _vao.reset();
    _texture.reset();
    _program.reset();
    _inited = false;
}

bool TriangleBatchDrawer::createVAO() {
    // 交错布局：pos(2) + color(4) + uv(2)，预留整帧容量，flush 时 glBufferSubData
    _vertexBuffer->setData(static_cast<int64_t>(kMaxVertices) * kFloatsPerVertex, myUtil::BufferUsage::DYNAMIC_DRAW);
    _vao->setVertexAttribPointer(_vertexBuffer, {.attrIndex = 0, .size = 2, .stride = 8, .offset = 0});
    _vao->setVertexAttribPointer(_vertexBuffer, {.attrIndex = 1, .size = 4, .stride = 8, .offset = 2});
    _vao->setVertexAttribPointer(_vertexBuffer, {.attrIndex = 2, .size = 2, .stride = 8, .offset = 6});
    return true;
}

void TriangleBatchDrawer::pushVertex(float x, float y, const RGBA& c, float u, float v) {
    _vertices.push_back(x);
    _vertices.push_back(y);
    _vertices.push_back(static_cast<float>(c.red()) / 255.0f);
    _vertices.push_back(static_cast<float>(c.green()) / 255.0f);
    _vertices.push_back(static_cast<float>(c.blue()) / 255.0f);
    _vertices.push_back(static_cast<float>(c.alpha()) / 255.0f);
    _vertices.push_back(u);
    _vertices.push_back(v);
    ++_vertexCount;
}

void TriangleBatchDrawer::updateBuffer() {
    if (!_inited || _vertexCount == 0) return;
    _vertexBuffer->update(_vertices);
}

void TriangleBatchDrawer::drawRange(int32_t first, int32_t count, const glm::mat4& projection, const ULBrush& brush, bool useFont) {
    if (!_inited || count == 0) return;
    _program->bind();
    _program->setMatrix4fv("projection", glm::value_ptr(projection));
    if (useFont) {
        _program->setInt("fontBitMap", 0);
        _program->setInt("uUseFont", 1);
    } else {
        _program->setInt("tex", 0);
        _program->setInt("uUseFont", 0); // 非文字段重置，避免上一文字段的状态泄漏
    }
    uploadBrushUniforms(*_program, brush);
    _vao->bind();

    if (!useFont) {
        _texture->activeTexture(GL_TEXTURE0);
        myUtil::GlStateCache::drawDrawArray(myUtil::GlStateCache::TRIANGLES, first, count);
        return;
    }

    // 文字段：字形可能落在不同图集页，按页拆分子区间，每页绑定对应纹理后各画一次。
    // run 可能跨命令段（相邻 drawText 同页合并），故子区间按 [first, first+count) 裁剪。
    const int32_t end = first + count;
    if (_fontRuns.empty()) {
        // 兜底：无分页记录时按第 0 页整段绘制
        bindTexture(_fontSize, _fontWeight, 0);
        myUtil::GlStateCache::drawDrawArray(myUtil::GlStateCache::TRIANGLES, first, count);
        return;
    }
    for (size_t i = 0; i < _fontRuns.size(); ++i) {
        const int32_t runStart = static_cast<int32_t>(_fontRuns[i].start);
        if (runStart >= end) break;
        const int32_t runEnd   = (i + 1 < _fontRuns.size()) ? static_cast<int32_t>(_fontRuns[i + 1].start) : end;
        const int32_t segStart = std::max(runStart, first);
        const int32_t segEnd   = std::min(runEnd, end);
        if (segStart >= segEnd) continue;
        bindTexture(_fontRuns[i].size, _fontRuns[i].weight, _fontRuns[i].page);
        myUtil::GlStateCache::drawDrawArray(myUtil::GlStateCache::TRIANGLES, segStart, segEnd - segStart);
    }
}

void TriangleBatchDrawer::drawText(float x, float y, const std::u16string& context) {
    auto* fm = myUtil::FontManager::GetInstance();
    if (!fm) return;

    const auto codepoints = myUtil::FontManager::UTF16ToCodePoints(context);
    if (codepoints.empty()) return;

    // TODO: drawText 暂不支持颜色参数，顶点色先填白色：纯色画刷下即白字，渐变画刷下由 shader 着色
    const RGBA color = RGBA::BLACK;
    float penX       = x;

    for (auto code : codepoints) {
        const auto* ch = fm->Get(code, _fontSize, static_cast<myUtil::FontWeight>(_fontWeight));
        if (!ch) continue;

        // 空格等空字形：只推进字距
        if (ch->size.width <= 0.0f || ch->size.height <= 0.0f) {
            penX += static_cast<float>(ch->advance);
            continue;
        }

        if (_vertexCount + 6 > kMaxVertices) {
            LOGE("[TriangleBatchDrawer] drawText: vertex buffer full");
            break;
        }

        // 字形页/字号/字重与上一 run 不同 → 新起一段分页区间（run 的 start 必须与顶点推进严格对应）
        if (_fontRuns.empty() || _fontRuns.back().page != ch->textureIndex ||
            _fontRuns.back().size != _fontSize || _fontRuns.back().weight != _fontWeight) {
            _fontRuns.push_back({_vertexCount, ch->textureIndex, _fontSize, _fontWeight});
        }

        const float xpos = penX + ch->bearing.x;
        const float ypos = y - ch->bearing.y; // y 向下，bearing.y 是基线到字形顶部
        const float w    = ch->size.width;
        const float h    = ch->size.height;

        const float u0 = ch->hRange.left;
        const float u1 = ch->hRange.right;
        const float v0 = ch->vRange.left;  // 字形底部
        const float v1 = ch->vRange.right; // 字形顶部

        // 两个三角形：左上、右上、右下 / 左上、右下、左下
        pushVertex(xpos, ypos, color, u0, v1);
        pushVertex(xpos + w, ypos, color, u1, v1);
        pushVertex(xpos + w, ypos + h, color, u1, v0);

        pushVertex(xpos, ypos, color, u0, v1);
        pushVertex(xpos + w, ypos + h, color, u1, v0);
        pushVertex(xpos, ypos + h, color, u0, v0);

        penX += static_cast<float>(ch->advance);
    }
}

void TriangleBatchDrawer::clear() {
    _vertices.clear();
    _fontRuns.clear();
    _vertexCount = 0;
}

} // namespace ULGui::base
