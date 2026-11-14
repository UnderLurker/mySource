//
// Created by 常笑男 on 2026/11/8.
//

#include "glyph_atlas.h"

#include "face.h"
#include "include/logger_wrapper.h"

namespace myUtil {
const Character* GlyphAtlas::Get(CharCode code) {
    auto iter = _characters.find(code);
    if (iter != _characters.end()) return &iter->second;
    if (!AddCharCode(code)) return nullptr;
    iter = _characters.find(code);
    return iter != _characters.end() ? &iter->second : nullptr;
}

bool GlyphAtlas::LoadChar(CharCode code, FT_Face* face) {
    FaceManager* faceManager = FaceManager::GetInstance();
    if (faceManager == nullptr) return false;
    return faceManager->LoadChar(code, _size, _weight, face);
}

std::shared_ptr<myUtil::Texture> GlyphAtlas::GetAtlas(uint32_t index) const {
    return index < _atlas.size() ? _atlas[index] : nullptr;
}

void GlyphAtlas::BindAtlas(uint32_t index) {
    if (std::shared_ptr<myUtil::Texture> atlas = GetAtlas(index)) atlas->activeTexture(GL_TEXTURE0);
}

void GlyphAtlas::Clear() {
    _characters.clear();
    // 释放全部图集页纹理（glDeleteTextures）：调用方必须保证当前线程有 GL 上下文，
    // 否则留到 thread_local 析构时上下文已销毁会崩溃
    for (auto& tex : _atlas)
        tex.reset();
    _atlas.clear();
    _curTextureIndex = 0;
    _cursorX         = 0;
    _cursorY         = 0;
    _rowHeight       = 0;
}

bool GlyphAtlas::CreateAtlas() {
    // 新开一页图集：追加纹理页并把打包游标重置到页首
    auto atlas = std::make_shared<myUtil::Texture>(myUtil::TextureType::TEXTURE_2D);
    if (!atlas) return false;
    std::vector<uint8_t> empty(static_cast<size_t>(_atlasWidth) * _atlasHeight * 4, 0);
    atlas->setImage2D(_atlasWidth, _atlasHeight, empty.data());
    atlas->setParam(GL_TEXTURE_MIN_FILTER, GL_LINEAR, GL_TEXTURE_MAG_FILTER, GL_LINEAR, GL_TEXTURE_WRAP_S,
                    GL_CLAMP_TO_EDGE, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    _atlas.push_back(std::move(atlas));
    _cursorX   = 0;
    _cursorY   = 0;
    _rowHeight = 0;
    return true;
}

bool GlyphAtlas::PackBitmap(const FT_Bitmap& bitmap, Character& out) {
    uint32_t w = bitmap.width;
    uint32_t h = bitmap.rows;

    if (w <= 0 || h <= 0) {
        // 空字形（空格等）：无实际纹素，UV 指向 0；页索引取当前页（渲染端按 size==0 跳过）
        out.size         = {0.f, 0.f};
        out.hRange.left  = .0f;
        out.hRange.right = .0f;
        out.vRange.left  = .0f;
        out.vRange.right = .0f;
        out.textureIndex = _curTextureIndex;
        return true;
    }

    if (w > _atlasWidth || h > _atlasHeight) {
        // 单字形比整页还大（字号超过图集尺寸）：无法打包，丢弃并告警
        LOGE("GlyphAtlas: glyph (%u x %u) larger than atlas page (%u x %u)", w, h, _atlasWidth, _atlasHeight);
        return false;
    }

    // 图集延迟创建：可能先于 GL 上下文就绪被调用，此时建纹理无效
    if (_atlas.empty() && !CreateAtlas()) return false;

    if (_cursorX + w > _atlasWidth) {
        _cursorX    = 0;
        _cursorY   += _rowHeight;
        _rowHeight  = 0;
    }
    if (_cursorY + h > _atlasHeight) {
        // 当前页放不下：新开一页，从页首重新打包；旧页字形 UV 不受影响
        if (!CreateAtlas()) return false;
        _curTextureIndex = static_cast<uint32_t>(_atlas.size() - 1);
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

    _atlas.back()->updateSubImage2D(_cursorX, _cursorY, w, h, rgba.data());

    out.hRange.left  = static_cast<float>(_cursorX) / _atlasWidth;
    out.hRange.right = static_cast<float>(_cursorX + w) / _atlasWidth;
    out.vRange.left  = static_cast<float>(_cursorY) / _atlasHeight;
    out.vRange.right = static_cast<float>(_cursorY + h) / _atlasHeight;
    out.textureIndex = _curTextureIndex;

    _cursorX   += w;
    _rowHeight  = std::max(_rowHeight, h);
    return true;
}

bool GlyphAtlas::AddCharCode(CharCode code) {
    FT_Face face = nullptr;
    if (!LoadChar(code, &face)) {
        LOGE("GlyphAtlas: Failed to load Glyph");
        return false;
    }

    const FT_Bitmap& bitmap = face->glyph->bitmap;
    Character character {};
    character.size    = {static_cast<float>(bitmap.width), static_cast<float>(bitmap.rows)};
    character.bearing = {static_cast<float>(face->glyph->bitmap_left), static_cast<float>(face->glyph->bitmap_top)};
    character.advance = static_cast<uint32_t>(face->glyph->advance.x / 64); // 26.6 → 像素

    if (!PackBitmap(bitmap, character)) return false;

    _characters.insert({code, character});
    return true;
}
} // namespace myUtil
