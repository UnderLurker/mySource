//
// Created by Administrator on 2024/3/1.
//
#include "texture.h"

#include "gl_state_cache.h"

NAME_SPACE_START(myUtil)

Texture::Texture(myUtil::TextureType type)
    : _type(type) {
    glGenTextures(1, &_textureId);
}

Texture::~Texture() {
    glDeleteTextures(1, &_textureId);
    // 被删除的纹理可能还记录在绑定缓存里（id 复用会导致错误跳过绑定）
    GlStateCache::invalidateTexture(_textureId);
}

void Texture::bind() const {
    // bind 作用于当前活动单元，经缓存去重并与真实状态保持一致
    GlStateCache::bindTextureToActiveUnit(_type, _textureId);
}

void Texture::unBind() const {
    GlStateCache::bindTextureToActiveUnit(_type, 0);
}

void Texture::activeTexture(uint32_t texture) const {
    GlStateCache::bindTexture(texture, _type, _textureId);
}
NAME_SPACE_END()
