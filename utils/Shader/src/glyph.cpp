//
// Created by 常笑男 on 2025/3/16.
//

#include "glyph.h"

#include "face.h"

namespace myUtil {

FontManager* FontManager::GetInstance() {
    static FontManager instance;
    return &instance;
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

void FontManager::SetFontFamilies(const std::vector<std::string>& families) {
    if (FaceManager* faceManager = FaceManager::GetInstance()) faceManager->SetFontFamilies(families);
}

const std::vector<std::string>& FontManager::GetFontFamilies() const {
    static const std::vector<std::string> kEmpty;
    FaceManager* faceManager = FaceManager::GetInstance();
    return faceManager ? faceManager->GetFontFamilies() : kEmpty;
}

void FontManager::AddFontFamily(const std::string& str) {
    if (FaceManager* faceManager = FaceManager::GetInstance()) faceManager->AddFontFamily(str);
}

void FontManager::SetCurDir(const std::string& dir) {
    if (FaceManager* faceManager = FaceManager::GetInstance()) faceManager->SetCurDir(dir);
}

FontManager::AtlasKey FontManager::MakeKey(uint8_t size, FontWeight weight) const {
    const auto& families = GetFontFamilies();
    std::string family   = families.empty() ? DEFAULT_FONT_FAMILY : families.front();
    return {family, size, weight};
}

GlyphAtlas* FontManager::GetOrCreateAtlas(uint8_t size, FontWeight weight) {
    if (FaceManager::GetInstance() == nullptr) return nullptr;
    AtlasKey key = MakeKey(size, weight);
    auto iter    = _atlasMap.find(key);
    if (iter != _atlasMap.end()) return iter->second.get();
    auto atlas     = std::make_shared<GlyphAtlas>(key.family, key.size, key.weight);
    _atlasMap[key] = atlas;
    return atlas.get();
}

const Character* FontManager::Get(CharCode code, uint8_t size, FontWeight weight) {
    GlyphAtlas* atlas = GetOrCreateAtlas(size, weight);
    if (atlas == nullptr) return nullptr;
    return atlas->Get(code);
}

uint32_t FontManager::GetAtlasCount(uint8_t size, FontWeight weight) const {
    auto iter = _atlasMap.find(MakeKey(size, weight));
    return iter != _atlasMap.end() ? iter->second->GetAtlasCount() : 0;
}

std::shared_ptr<myUtil::Texture> FontManager::GetAtlas(uint8_t size, FontWeight weight, uint32_t index) const {
    auto iter = _atlasMap.find(MakeKey(size, weight));
    return iter != _atlasMap.end() ? iter->second->GetAtlas(index) : nullptr;
}

void FontManager::BindAtlas(uint8_t size, FontWeight weight, uint32_t index) {
    std::shared_ptr<myUtil::Texture> atlas = GetAtlas(size, weight, index);
    if (atlas) atlas->activeTexture(GL_TEXTURE0);
}

void FontManager::Clear() {
    // 每个图集在 GL 上下文销毁前释放纹理（glDeleteTextures），见头文件注释
    for (auto& [key, atlas] : _atlasMap) {
        atlas->Clear();
    }
    _atlasMap.clear();
}
} // namespace myUtil
