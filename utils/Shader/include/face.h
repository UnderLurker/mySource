//
// Created by 常笑男 on 2026/11/8.
//

#ifndef _FACE_H_
#define _FACE_H_

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "contants.h"
#include "enum.h"

namespace myUtil {

/**
 * @brief FreeType 库与字体面（FT_Face）的管理者。
 *
 * 所有 FreeType 相关操作（初始化库、创建/缓存 face、加载并渲染字形）
 * 都收敛在这里；GlyphAtlas 只负责图集纹理与字形缓存。
 */
class FaceManager {
    using CharCode = unsigned long;

public:
    FaceManager();
    ~FaceManager();

    static FaceManager* GetInstance();

    void SetCurDir(const std::string& dir) { _curDir = dir; }
    void SetFontFamilies(const std::vector<std::string>& families) { _fontFamilies = families; }
    void AddFontFamily(const std::string& family) { _fontFamilies.push_back(family); }
    const std::vector<std::string>& GetFontFamilies() const { return _fontFamilies; }

    /**
     * @brief 初始化 FreeType 库，失败返回 false。
     */
    bool InitLibrary();

    /**
     * @brief 按字体族名获取（或创建并缓存）FT_Face，失败返回 nullptr。
     */
    FT_Face GetOrCreateFace(const std::string& family);

    /**
     * @brief 在字体族列表里按顺序寻找能渲染 code 的 face，设置像素字号并渲染位图。
     * @return 成功时通过 face 返回所用 FT_Face；所有字体族都缺该字形时返回 false。
     */
    bool LoadChar(CharCode code, uint8_t size, FontWeight weight, FT_Face* face);

private:
    std::unordered_map<std::string, FT_Face> _faceMap;
    std::vector<std::string> _fontFamilies {DEFAULT_FONT_FAMILY};
    std::string _curDir;
    FT_Library _libFreeType = nullptr;
    static thread_local std::unique_ptr<FaceManager> _instance; // TODO: 待改造多线程
};
} // namespace myUtil

#endif // !_FACE_H_
