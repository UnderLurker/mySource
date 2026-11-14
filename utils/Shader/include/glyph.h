//
// Created by 常笑男 on 2025/3/16.
//

#ifndef _GLYPH_H_
#define _GLYPH_H_

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "contants.h"
#include "enum.h"
#include "glyph_atlas.h"
#include "texture.h"

namespace myUtil {

/**
 * @brief 文字渲染入口：按 (字体, 字号, 字重) 管理多个 GlyphAtlas。
 *
 * FreeType 操作由 FaceManager 负责，字形纹理与缓存由 GlyphAtlas 负责；
 * FontManager 只做图集的查找/创建与转发。
 */
class FontManager {
    struct AtlasKey {
        std::string family;
        uint8_t size;
        FontWeight weight;
        bool operator<(const AtlasKey& other) const {
            if (family != other.family) return family < other.family;
            if (size != other.size) return size < other.size;
            return weight < other.weight;
        }
    };

public:
    using CharCode = unsigned long;

    static FontManager* GetInstance();
    static std::vector<CharCode> UTF16ToCodePoints(const std::u16string& utf16_str);

    /**
     * @brief 获取字形信息；对应 (size, weight) 配置的图集不存在时自动创建。
     */
    const Character* Get(CharCode code, uint8_t size = DEFAULT_FONT_SIZE, FontWeight weight = FontWeight::NORMAL);

    // 字体配置转发给 FaceManager 管理
    void SetFontFamilies(const std::vector<std::string>& families);
    const std::vector<std::string>& GetFontFamilies() const;
    void AddFontFamily(const std::string& str);
    void SetCurDir(const std::string& dir);

    /**
     * @brief 返回 (size, weight) 配置的图集页数；未创建过则返回 0。
     */
    uint32_t GetAtlasCount(uint8_t size      = DEFAULT_FONT_SIZE,
                           FontWeight weight = FontWeight::NORMAL) const;

    /**
     * @brief 返回 (size, weight) 配置第 index 页的图集纹理；未创建或越界返回 nullptr。
     */
    std::shared_ptr<myUtil::Texture> GetAtlas(uint8_t size      = DEFAULT_FONT_SIZE,
                                              FontWeight weight = FontWeight::NORMAL,
                                              uint32_t index    = 0) const;

    /**
     * @brief 绑定 (size, weight) 配置第 index 页图集纹理到 GL_TEXTURE0；越界不绑定。
     */
    void BindAtlas(uint8_t size = DEFAULT_FONT_SIZE, FontWeight weight = FontWeight::NORMAL, uint32_t index = 0);

    /**
     * @brief 释放所有图集的纹理与字形缓存。
     * @note 必须在 GL 上下文销毁前调用（如窗口关闭后、glfwTerminate 之前）：
     *       FontManager 是 thread_local 单例，图集要到线程退出才析构，届时上下文已
     *       销毁，glDeleteTextures 无当前上下文会崩溃。释放后再次使用时自动重建图集。
     */
    void Clear();

protected:
    GlyphAtlas* GetOrCreateAtlas(uint8_t size, FontWeight weight);
    AtlasKey MakeKey(uint8_t size, FontWeight weight) const;

private:
    std::map<AtlasKey, std::shared_ptr<GlyphAtlas>> _atlasMap;
};
} // namespace myUtil

#endif // _GLYPH_H_
