//
// Created by 常笑男 on 2025/3/16.
//

#include "glyph.h"

#include "include/logger_wrapper.h"

namespace myUtil {
thread_local std::unique_ptr<FontManager> FontManager::_instance = nullptr;
FontManager* FontManager::GetInstance() {
    if (_instance) return _instance.get();
    auto tmp = std::make_unique<FontManager>();
    if (tmp->InitFontLibrary()) {
        _instance = std::move(tmp);
        return _instance.get();
    }
    return nullptr;
}
std::vector<FontManager::CharCode> FontManager::UTF16ToCodePoints(const std::u16string& utf16_str) {
    std::vector<FontManager::CharCode> codepoints;
    for (size_t i = 0; i < utf16_str.size();) {
        FontManager::CharCode codepoint;
        char16_t c1 = utf16_str[i];

        if ((c1 & 0xFC00) == 0xD800) {            // 高代理对（0xD800-0xDBFF）
            if (i + 1 >= utf16_str.size()) break; // 无效代理对
            char16_t c2 = utf16_str[i + 1];
            if ((c2 & 0xFC00) == 0xDC00) { // 低代理对（0xDC00-0xDFFF）
                codepoint  = 0x10000 + ((c1 - 0xD800) << 10) + (c2 - 0xDC00);
                i         += 2;
            } else {
                i++; // 无效代理对，跳过
            }
        } else {
            codepoint = c1;
            i++;
        }
        codepoints.push_back(codepoint);
    }
    return codepoints;
}

void FontManager::Insert(const std::pair<CharCode, Character>& value) { _characters.insert(value); }

const Character* FontManager::Get(CharCode code) {
    auto iter = _characters.find(code);
    if (iter != _characters.end()) return &iter->second;
    if (!AddCharCode(code)) return nullptr;
    iter = _characters.find(code);
    return iter != _characters.end() ? &iter->second : nullptr;
}
void FontManager::bindAtlas() {
    if (_atlas) _atlas->drawTexture(GL_TEXTURE0);
}

void FontManager::Clear() {
    _characters.clear();
    // 释放图集纹理（glDeleteTextures）：调用方必须保证当前线程有 GL 上下文，
    // 否则留到 thread_local 析构时上下文已销毁会崩溃
    _atlas.reset();
    _cursorX   = 0;
    _cursorY   = 0;
    _rowHeight = 0;
}

bool FontManager::LoadChar(CharCode code, FT_Face* face) {
    for (auto fontFamily : _fontFamilies) {
        std::string fontFile = _curDir + "/fonts/" + fontFamily + ".ttf";
        FT_Face f            = nullptr;
        if (FT_New_Face(_libFreeType, fontFile.c_str(), 0, &f)) { continue; }
        // 该字体族没有此字形（如 consola 缺中文），换下一个字体族，而不是渲染 .notdef 豆腐块
        if (FT_Get_Char_Index(f, code) == 0) {
            FT_Done_Face(f);
            continue;
        }
        FT_Set_Pixel_Sizes(f, 0, DEFAULT_FONT_SIZE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (FT_Load_Char(f, code, FT_LOAD_RENDER)) {
            FT_Done_Face(f);
            continue;
        }
        *face = f;
        return true;
    }
    return false;
}

bool FontManager::CreateAtlas() {
    if (_atlas) return true;
    _atlas = std::make_shared<myUtil::Texture>(myUtil::TextureType::TEXTURE_2D);
    std::vector<uint8_t> empty(static_cast<size_t>(_atlasWidth) * _atlasHeight * 4, 0);
    _atlas->setImage2D(_atlasWidth, _atlasHeight, empty.data());
    _atlas->setParam(GL_TEXTURE_MIN_FILTER, GL_LINEAR, GL_TEXTURE_MAG_FILTER, GL_LINEAR, GL_TEXTURE_WRAP_S,
                     GL_CLAMP_TO_EDGE, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    _cursorX   = 0;
    _cursorY   = 0;
    _rowHeight = 0;
    return true;
}

bool FontManager::PackBitmap(const FT_Bitmap& bitmap, Character& out) {
    uint32_t w = bitmap.width;
    uint32_t h = bitmap.rows;

    if (w <= 0 || h <= 0) {
        // 空字形（空格等）：给 1x1 透明区域，UV 指向它
        out.size         = {0.f, 0.f};
        out.hRange.left  = .0f;
        out.hRange.right = .0f;
        out.vRange.left  = .0f;
        out.vRange.right = .0f;
        return true;
    }

    if (_cursorX + w > _atlasWidth) {
        _cursorX    = 0;
        _cursorY   += _rowHeight;
        _rowHeight  = 0;
    }
    if (_cursorY + h > _atlasHeight) {
        // TODO: 超出一张图集区域，需要扩展新的图集，暂时不支持
        LOGE("FontManager: atlas is full");
        return false;
    }

    // 转 RGBA：白色 RGB + 灰度 alpha，并翻转行让图集里字形正立
    std::vector<uint8_t> rgba(w * h * 4);
    for (uint32_t y = 0; y < h; ++y) {
        const uint8_t* src = bitmap.buffer + y * bitmap.pitch;
        uint8_t* dst       = rgba.data() + (h - 1 - y) * w * 4;
        for (uint32_t x = 0; x < w; ++x) {
            dst[x * 4 + 0] = 255;
            dst[x * 4 + 1] = 255;
            dst[x * 4 + 2] = 255;
            dst[x * 4 + 3] = src[x];
        }
    }

    _atlas->updateSubImage2D(_cursorX, _cursorY, w, h, rgba.data());

    out.hRange.left  = static_cast<float>(_cursorX) / _atlasWidth;
    out.hRange.right = static_cast<float>(_cursorX + w) / _atlasWidth;
    out.vRange.left  = static_cast<float>(_cursorY) / _atlasHeight;
    out.vRange.right = static_cast<float>(_cursorY + h) / _atlasHeight;

    _cursorX   += w;
    _rowHeight  = std::max(_rowHeight, h);
    return true;
}

bool FontManager::AddCharCode(CharCode code) {
    FT_Face face = nullptr;
    if (!LoadChar(code, &face)) {
        LOGE("CharacterManager: Failed to load Glyph");
        return false;
    }

    // 图集延迟创建：GetInstance() 可能在 GL 上下文就绪前被调用，此时建纹理无效
    if (!CreateAtlas()) {
        FT_Done_Face(face);
        return false;
    }

    const FT_Bitmap& bitmap = face->glyph->bitmap;
    Character character {};
    character.size    = {static_cast<float>(bitmap.width), static_cast<float>(bitmap.rows)};
    character.bearing = {static_cast<float>(face->glyph->bitmap_left), static_cast<float>(face->glyph->bitmap_top)};
    character.advance = static_cast<uint32_t>(face->glyph->advance.x / 64); // 26.6 → 像素

    bool ok = PackBitmap(bitmap, character);
    FT_Done_Face(face);
    if (!ok) return false;

    _characters.insert({code, character});
    return true;
}
} // namespace myUtil
