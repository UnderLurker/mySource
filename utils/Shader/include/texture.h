//
// Created by Administrator on 2024/3/1.
//

#ifndef MAIN_TEXTURE_H
#define MAIN_TEXTURE_H

#include <glad/glad.h>

#include "Util.h"

NAME_SPACE_START(myUtil)

/**
 * @brief 纹理目标类型，取值与 OpenGL 的 GL_TEXTURE_1D / GL_TEXTURE_2D 一致。
 */
enum TextureType {
    TEXTURE_1D = 0x0DE0,
    TEXTURE_2D = 0x0DE1
};

/**
 * @brief 源像素格式，对应 glTexImage2D/glTexSubImage2D 的 format 参数。
 * @note 只列出常用项；值均与对应的 OpenGL 宏一致，可直接用于 GL 调用。
 */
enum class PixelFormat : uint32_t {
    RGBA         = GL_RGBA,         ///< 4 通道 RGBA。
    RGB          = GL_RGB,          ///< 3 通道 RGB。
    RG           = GL_RG,           ///< 2 通道 RG。
    RED          = GL_RED,          ///< 单通道，常用于字体/遮罩/灰度图。
    BGRA         = GL_BGRA,         ///< 通道顺序为 BGRA（常见于 Windows 位图）。
    RGBA_INTEGER = GL_RGBA_INTEGER, ///< 4 通道整数格式（配合整数类型使用）。
    RGB_INTEGER  = GL_RGB_INTEGER,  ///< 3 通道整数格式。
    RED_INTEGER  = GL_RED_INTEGER   ///< 1 通道整数格式。
};

/**
 * @brief 源像素数据类型，对应 glTexImage2D/glTexSubImage2D 的 type 参数。
 * @note 必须与 PixelFormat 匹配（如 RGBA + UNSIGNED_BYTE 为 8 位归一化）。
 */
enum class PixelType : uint32_t {
    UNSIGNED_BYTE  = GL_UNSIGNED_BYTE,  ///< 8 位无符号，最常用。
    BYTE           = GL_BYTE,           ///< 8 位有符号。
    UNSIGNED_SHORT = GL_UNSIGNED_SHORT, ///< 16 位无符号。
    SHORT          = GL_SHORT,          ///< 16 位有符号。
    UNSIGNED_INT   = GL_UNSIGNED_INT,   ///< 32 位无符号。
    INT            = GL_INT,            ///< 32 位有符号。
    HALF_FLOAT     = GL_HALF_FLOAT,     ///< 16 位半精度浮点。
    FLOAT          = GL_FLOAT           ///< 32 位浮点。
};

/**
 * @brief 纹理内部格式，对应 glTexImage2D 的 internalformat 参数。
 * @note 优先使用 sized 格式（如RGBA8、R8），驱动可据此选择最优存储布局；
 *       未指定尺寸的格式（如 RGBA）由驱动自行决定，通常等价于 RGBA8。
 */
enum class InternalFormat : uint32_t {
    RGBA         = GL_RGBA,         ///< 未指定尺寸，驱动自选（通常 RGBA8）。
    RGBA8        = GL_RGBA8,        ///< 4 通道，每通道 8 位归一化。
    RGB          = GL_RGB,          ///< 未指定尺寸的 3 通道格式。
    RGB8         = GL_RGB8,         ///< 3 通道，每通道 8 位归一化。
    RG           = GL_RG,           ///< 未指定尺寸的 2 通道格式。
    RG8          = GL_RG8,          ///< 2 通道，每通道 8 位归一化。
    RED          = GL_RED,          ///< 未指定尺寸的单通道格式。
    R8           = GL_R8,           ///< 单通道 8 位，适合字体/灰度图。
    R8I          = GL_R8I,          ///< 单通道 8 位整数。
    RGBA8I       = GL_RGBA8I,       ///< 4 通道 8 位整数。
    SRGB8_ALPHA8 = GL_SRGB8_ALPHA8, ///< sRGB 编码的 RGBA8，用于颜色纹理。
    R32F         = GL_R32F,         ///< 单通道 32 位浮点。
    RGBA32F      = GL_RGBA32F       ///< 4 通道 32 位浮点（HDR/计算）。
};

/**
 * @brief OpenGL 纹理对象封装。
 *
 * 约定：
 *  -  setImage2D() 负责一次性分配存储并记录尺寸；
 *  -  updateSubImage2D() 负责在已分配的存储上做局部更新。
 */
class Texture {
public:
    /**
     * @brief 默认构造，创建一个 2D 纹理对象（仅 glGenTextures，不分配存储）。
     */
    Texture()
        : Texture(myUtil::TEXTURE_2D) {}

    /**
     * @brief 构造并创建一个指定类型的纹理对象（仅 glGenTextures，不分配存储）。
     * @param type 纹理类型，TEXTURE_1D 或 TEXTURE_2D。
     */
    explicit Texture(TextureType type);

    /**
     * @brief 析构，释放底层 OpenGL 纹理对象。
     */
    virtual ~Texture() { glDeleteTextures(1, &_textureId); }

    /**
     * @brief 将本纹理绑定到其类型对应的当前活动纹理单元。
     */
    void bind() const { glBindTexture(_type, _textureId); }

    /**
     * @brief 解绑当前类型的纹理（绑定 0）。
     */
    void unBind() const { glBindTexture(_type, 0); }

    /**
     * @brief 设置单个纹理参数。
     * @param name  参数名，如 GL_TEXTURE_MIN_FILTER、GL_TEXTURE_WRAP_S。
     * @param value 参数值，如 GL_LINEAR、GL_CLAMP_TO_EDGE。
     */
    void setParam(uint32_t name, int32_t value) const {
        bind();
        glTexParameteri(_type, name, value);
    }

    /**
     * @brief 变参批量设置纹理参数，按 (name, value) 成对展开。
     * @param name  第一个参数名。
     * @param value 第一个参数值。
     * @param args  后续的 (name, value) 参数对，个数必须为偶数。
     */
    template<typename... Args>
    void setParam(uint32_t name, int32_t value, Args... args) const {
        MYASSERT(sizeof...(args) % 2 == 0);
        bind();
        setParam(name, value);
        setParam(args...);
    }

    /**
     * @brief 分配整个纹理的存储（glTexImage2D），并记录尺寸用于后续子更新校验。
     * @param width          纹理宽度（纹素）。
     * @param height         纹理高度（纹素）。
     * @param data           像素数据指针；传nullptr 表示仅分配空间不初始化。
     * @param format         源数据像素格式，默认 PixelFormat::RGBA。
     * @param internalFormat 纹理内部格式，默认 InternalFormat::RGBA。
     * @param type           源数据类型，默认PixelType::UNSIGNED_BYTE。
     */
    void setImage2D(uint32_t width,
                    uint32_t height,
                    const void* data,
                    PixelFormat format            = PixelFormat::RGBA,
                    InternalFormat internalFormat = InternalFormat::RGBA,
                    PixelType type                = PixelType::UNSIGNED_BYTE) {
        bind();
        if (_type != TEXTURE_2D) return;
        glTexImage2D(_type, 0, static_cast<GLint>(static_cast<GLenum>(internalFormat)), static_cast<GLsizei>(width),
                     static_cast<GLsizei>(height), 0, static_cast<GLenum>(format), static_cast<GLenum>(type), data);
        _width  = width;
        _height = height;
    }

    /**
     * @brief 局部更新纹理的一块矩形子区域（glTexSubImage2D），不重新分配存储。
     * @param xoffset 子区域左上角在纹理中的 x 坐标（纹素）。
     * @param yoffset 子区域左上角在纹理中的 y 坐标（纹素）。
     * @param w       子区域宽度（纹素）。
     * @param h       子区域高度（纹素）。
     * @param data    新像素数据指针，长度至少为 w*h*每像素字节数。
     * @param format  源数据像素格式，必须与 setImage2D 时一致。
     * @param type    源数据类型，必须与 setImage2D 时一致。
     * @note 越界（xoffset+w>width 或 yoffset+h>height）会在断言处直接失败。
     * @note 内部临时把 GL_UNPACK_ALIGNMENT 设为 1，用完恢复为 4，
     *       以兼容宽度非 4 倍数的 RGB/RED 等格式。
     */
    void updateSubImage2D(int32_t xoffset,
                          int32_t yoffset,
                          uint32_t w,
                          uint32_t h,
                          const void* data,
                          PixelFormat format = PixelFormat::RGBA,
                          PixelType type     = PixelType::UNSIGNED_BYTE) const {
        bind();
        if (_type != TEXTURE_2D) return;
        MYASSERT(xoffset >= 0 && yoffset >= 0);
        MYASSERT(static_cast<uint32_t>(xoffset) + w <= _width);
        MYASSERT(static_cast<uint32_t>(yoffset) + h <= _height);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(_type, 0, xoffset, yoffset, static_cast<GLsizei>(w), static_cast<GLsizei>(h),
                        static_cast<GLenum>(format), static_cast<GLenum>(type), data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    }

    /**
     * @brief 激活指定纹理单元并绑定本纹理，用于后续绘制。
     * @param texture 纹理单元，如
     * GL_TEXTURE0、GL_TEXTURE1。
     */
    void drawTexture(uint32_t texture) const;

    /**
     * @brief 返回通过 setImage2D 记录的纹理宽度（纹素）。
     * @return 纹理宽度；若尚未 setImage2D 则为 0。

     */
    uint32_t width() const { return _width; }

    /**
     * @brief 返回通过 setImage2D 记录的纹理高度（纹素）。
     * @return 纹理高度；若尚未 setImage2D 则为 0。

     */
    uint32_t height() const { return _height; }

public:
    uint32_t _textureId {0};        ///< OpenGL 纹理对象 ID。
    TextureType _type {TEXTURE_2D}; ///< 纹理目标类型。

private:
    uint32_t _width {0};  ///< 由 setImage2D 记录，用于越界断言。
    uint32_t _height {0}; ///< 由 setImage2D 记录，用于越界断言。
};

NAME_SPACE_END()

#endif // MAIN_TEXTURE_H
