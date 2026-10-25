//
// Created by 常笑男 on 2025/3/16.
//

#ifndef _GLYPH_H_
#define _GLYPH_H_

#include <ft2build.h>

#include "color.h"
#include "include/logger_wrapper.h"
#include "texture.h"
#include FT_FREETYPE_H
#define DEFAULT_FONT_SIZE   24
#define DEFAULT_FONT_FAMILY "consola"
#define DEFAULT_ATLAS_SIZE  1024

namespace myUtil {

template<typename T>
struct Offset {
    T x;
    T y;
};

template<typename T>
struct Size {
    T width;
    T height;
};

template<typename T>
struct Range {
    T left;
    T right;
};

using OffsetF = Offset<float>;
using SizeF   = Size<float>;
using RangeF  = Range<float>;

struct GlyphConfiguration {
    OffsetF position {};
    float scale {};
    Color color;
};

struct Character {
    SizeF size;       // 字形大小（像素）
    OffsetF bearing;  // 从基准线到字形左部/顶部的偏移值
    uint32_t advance; // 字距（像素，已从 26.6 转成整数）
    RangeF hRange;    // 水平纹理范围，[0, 1]
    RangeF vRange;    // 垂直纹理范围，[0, 1]
};

class FontManager {
public:
    using CharCode = unsigned long;
    ~FontManager() {
        if (_libFreeType && FT_Done_FreeType(_libFreeType)) {
            LOGE("CharacterManager release libraryFreeType failed.");
        }
    }

    static FontManager* GetInstance();
    static std::vector<CharCode> UTF16ToCodePoints(const std::u16string& utf16_str);

    const Character* Get(CharCode code);
    void Insert(const std::pair<CharCode, Character>& value);
    void SetFontFamilies(const std::vector<std::string>& families) { _fontFamilies = families; }
    const std::vector<std::string>& GetFontFamilies() const { return _fontFamilies; }
    void AddFontFamily(const std::string& str) { _fontFamilies.push_back(str); }
    void SetCurDir(const std::string dir) { _curDir = dir; }
    std::shared_ptr<myUtil::Texture> GetAtlas() const { return _atlas; }
    void bindAtlas();
    /**
     * @brief 释放图集纹理与字形缓存。
     * @note 必须在 GL 上下文销毁前调用（如窗口关闭后、glfwTerminate 之前）：
     *       FontManager 是 thread_local 单例，图集要到线程退出才析构，届时上下文已
     *       销毁，glDeleteTextures 无当前上下文会崩溃。释放后再次使用时自动重建图集。
     */
    void Clear();

protected:
    bool LoadChar(CharCode code, FT_Face* face);
    bool AddCharCode(CharCode code);
    bool InitFontLibrary() {
        if (FT_Init_FreeType(&_libFreeType)) {
            LOGE("CharacterManager: Could not init FreeType Library");
            return false;
        }
        // 图集不在这里创建：GetInstance() 可能在 GL 上下文就绪前被调用，
        // 延迟到首次加载字形时（渲染线程、上下文已就绪）再建，见 AddCharCode。
        return true;
    }
    bool CreateAtlas();
    bool PackBitmap(const FT_Bitmap& bitmap, Character& out);

private:
    std::map<CharCode, myUtil::Character> _characters;
    std::vector<std::string> _fontFamilies {DEFAULT_FONT_FAMILY};
    std::string _curDir;
    FT_Library _libFreeType = nullptr;
    static thread_local std::unique_ptr<FontManager> _instance; // TODO: 待改造多线程

    std::shared_ptr<myUtil::Texture> _atlas;
    uint32_t _atlasWidth  = DEFAULT_ATLAS_SIZE;
    uint32_t _atlasHeight = DEFAULT_ATLAS_SIZE;
    uint32_t _cursorX     = 0;
    uint32_t _cursorY     = 0;
    uint32_t _rowHeight   = 0;
};
} // namespace myUtil

#endif // _GLYPH_H_
