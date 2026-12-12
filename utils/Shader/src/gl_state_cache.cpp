//
// Created by 常笑男 on 2026/11/14.
//
#include "gl_state_cache.h"

#include <glad/glad.h>
#include "include/logger_wrapper.h"

namespace myUtil {
namespace {
constexpr uint32_t kMaxCachedUnits     = 32;          // GL_TEXTURE0 .. GL_TEXTURE31
uint32_t g_activeProgram               = 0;           // 当前绑定的 program
uint32_t g_boundVAO                    = 0;           // 当前绑定的 VAO
uint32_t g_activeUnit                  = GL_TEXTURE0; // 当前活动纹理单元
uint32_t g_boundTexId[kMaxCachedUnits] = {0};         // 每个单元当前绑定的纹理 id（0 = 无纹理）
uint32_t g_drawCallCount               = 0;           // draw call单帧计数
} // namespace

void GlStateCache::useProgram(uint32_t id) {
    if (g_activeProgram != id) {
        glUseProgram(id);
        g_activeProgram = id;
    }
}

void GlStateCache::bindVAO(uint32_t id) {
    if (g_boundVAO != id) {
        glBindVertexArray(id);
        g_boundVAO = id;
    }
}

void GlStateCache::unbindVAO() { bindVAO(0); }

void GlStateCache::bindTexture(uint32_t unit, uint32_t type, uint32_t id) {
    if (g_activeUnit != unit) {
        glActiveTexture(unit);
        g_activeUnit = unit;
    }
    bindTextureToActiveUnit(type, id);
}

void GlStateCache::bindTextureToActiveUnit(uint32_t type, uint32_t id) {
    uint32_t idx = g_activeUnit - GL_TEXTURE0;
    if (idx >= kMaxCachedUnits) {
        glBindTexture(type, id); // 超出缓存范围：直接绑定
        return;
    }
    if (g_boundTexId[idx] != id) {
        glBindTexture(type, id);
        g_boundTexId[idx] = id;
    }
}

void GlStateCache::invalidateProgram(uint32_t id) {
    // glDeleteProgram 会把当前绑定的 program 清为 0，缓存同步成 0
    if (g_activeProgram == id) g_activeProgram = 0;
}

void GlStateCache::invalidateVAO(uint32_t id) {
    // glDeleteVertexArrays 会把当前绑定的 VAO 清为 0，缓存同步成 0
    if (g_boundVAO == id) g_boundVAO = 0;
}

void GlStateCache::invalidateTexture(uint32_t id) {
    for (auto& bound : g_boundTexId) {
        if (bound == id) bound = 0;
    }
}

void GlStateCache::drawDrawArray(DrawType type, int32_t first, int32_t count) {
    glDrawArrays(type, first, count);
    g_drawCallCount++;
}

void GlStateCache::drawArraysInstanced(DrawType type, int32_t first, int32_t count, int32_t instanceCount) {
    glDrawArraysInstanced(type, first, count, instanceCount);
    g_drawCallCount++;
}

void GlStateCache::clearDrawCall() {
    // 后续如果做多线程可以考虑atomic
    // LOGD("drawCall count: %d", g_drawCallCount);
    g_drawCallCount = 0;
}
} // namespace myUtil
