//
// Created by 常笑男 on 2026/11/8.
//
#ifndef _GLYPH_ATLAS_H_
#define _GLYPH_ATLAS_H_

#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstdint>
#include <map>
#include <memory>
#include <string>

#include "common.h"
#include "contants.h"
#include "enum.h"
#include "texture.h"

namespace myUtil {
struct Character {
    SizeF size;       // 字形大小（像素）
    OffsetF bearing;  // 从基准线到字形左部/顶部的偏移值
    uint32_t advance; // 字距（像素，已从 26.6 转成整数）
    RangeF hRange;    // 水平纹理范围，[0, 1]
    RangeF vRange;    // 垂直纹理范围，[0, 1]
};

/**
 * @brief 字形图集：一张纹理 + 已缓存字形的度量/UV 信息。
 *
 * 一个实例绑定一个 (字体, 字号, 字重) 配置，由 FontManager 按配置各持一份；
 * 字形光栅化通过 FaceManager 完成，这里只负责图集纹理与缓存。
 */
class GlyphAtlas {
    using CharCode = unsigned long;

public:
    GlyphAtlas(const std::string& family, uint8_t fontSize, FontWeight weight)
        : _family(family), _size(fontSize), _weight(weight) {}

    /**
     * @brief 获取字形缓存；未缓存则现场光栅化并打包进图集。
     */
    const Character* Get(CharCode code);
    bool LoadChar(CharCode code, FT_Face* face);
    bool AddCharCode(CharCode code);
    bool CreateAtlas();
    bool PackBitmap(const FT_Bitmap& bitmap, Character& out);

    const std::string& GetFamily() const { return _family; }
    uint8_t GetSize() const { return _size; }
    FontWeight GetWeight() const { return _weight; }
    std::shared_ptr<myUtil::Texture> GetAtlas() const { return _atlas; }
    void bindAtlas();
    /**
     * @brief 释放图集纹理与字形缓存。
     * @note 必须在 GL 上下文销毁前调用（如窗口关闭后、glfwTerminate 之前），
     *       否则 glDeleteTextures 无当前上下文会崩溃。释放后再次使用时自动重建图集。
     */
    void Clear();

private:
    std::string _family;
    uint8_t _size      = DEFAULT_FONT_SIZE;  // 图集绑定的字号
    FontWeight _weight = FontWeight::NORMAL; // 图集绑定的字重
    std::map<CharCode, myUtil::Character> _characters;
    std::shared_ptr<myUtil::Texture> _atlas;
    uint32_t _atlasWidth  = DEFAULT_ATLAS_SIZE;
    uint32_t _atlasHeight = DEFAULT_ATLAS_SIZE;
    uint32_t _cursorX     = 0;
    uint32_t _cursorY     = 0;
    uint32_t _rowHeight   = 0;
};
} // namespace myUtil

#endif // !_GLYPH_ATLAS_H_
