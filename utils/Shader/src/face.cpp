//
// Created by 常笑男 on 2026/11/8.
//

#include "face.h"

#include "include/logger_wrapper.h"

namespace myUtil {
thread_local std::unique_ptr<FaceManager> FaceManager::_instance = nullptr;

FaceManager::FaceManager() = default;

FaceManager::~FaceManager() {
    for (auto& [family, face] : _faceMap) {
        if (face) FT_Done_Face(face);
    }
    if (_libFreeType && FT_Done_FreeType(_libFreeType)) { 
        LOGE("FaceManager release libraryFreeType failed.");
    }
}

FaceManager* FaceManager::GetInstance() {
    if (_instance) return _instance.get();
    auto tmp = std::make_unique<FaceManager>();
    if (tmp->InitLibrary()) {
        _instance = std::move(tmp);
        return _instance.get();
    }
    return nullptr;
}

bool FaceManager::InitLibrary() {
    if (FT_Init_FreeType(&_libFreeType)) {
        LOGE("FaceManager: Could not init FreeType Library");
        return false;
    }
    return true;
}

FT_Face FaceManager::GetOrCreateFace(const std::string& family) {
    if (_faceMap.count(family)) return _faceMap[family];
    std::string fontFile = _curDir + "/fonts/" + family + ".ttf";
    FT_Face f            = nullptr;
    if (FT_New_Face(_libFreeType, fontFile.c_str(), 0, &f)) {
        LOGW("FaceManager create face fail!");
        return nullptr;
    }
    LOGI("FaceManager create face: %s", family.c_str());
    _faceMap[family] = f;
    return f;
}

bool FaceManager::LoadChar(CharCode code, uint8_t size, FontWeight weight, FT_Face* face) {
    if (face == nullptr) return false;
    for (const auto& family : _fontFamilies) {
        FT_Face f = GetOrCreateFace(family);
        if (f == nullptr) continue;
        // 该字体族没有此字形（如 consola 缺中文），换下一个字体族，而不是渲染 .notdef 豆腐块
        if (FT_Get_Char_Index(f, code) == 0) continue;
        if (FT_Set_Pixel_Sizes(f, 0, size) != 0) continue;
        if (weight == FontWeight::BOLD) {
            // 加粗：FT_LOAD_RENDER 直接渲染无法加粗，需先加载 outline、加粗后再渲染
            if (FT_Load_Char(f, code, FT_LOAD_DEFAULT)) continue;
            FT_Outline_Embolden(&f->glyph->outline, size * 4); // 26.6 单位，约加粗 size/16 px
            if (FT_Render_Glyph(f->glyph, FT_RENDER_MODE_NORMAL)) continue;
        } else {
            if (FT_Load_Char(f, code, FT_LOAD_RENDER)) continue;
        }
        *face = f;
        return true;
    }
    return false;
}
} // namespace myUtil
