//
// Created by 常笑男 on 2026/11/14.
//
#ifndef _GL_STATE_CACHE_H_
#define _GL_STATE_CACHE_H_

#include <cstdint>

namespace myUtil {

/**
 * @brief OpenGL 绑定状态缓存：仅在状态实际变化时发出 GL 绑定调用。
 *
 * 覆盖三类随命令段频繁切换的绑定：program、VAO、纹理（按纹理单元）。
 * Program / VertexArrayObj / Texture 的 bind 系列接口都经本类去重。
 *
 * 约定（违反会出"缓存与真实状态脱节"的隐蔽 bug）：
 *  - 任何绑定都必须走本类或上述包装类，不要裸调 glUseProgram / glBindVertexArray / glBindTexture；
 *  - 资源销毁时调用对应 invalidate*，防止 id 复用后错误跳过绑定；
 *  - 仅支持单 GL 上下文；多上下文时缓存需按上下文隔离。
 */
class GlStateCache {
public:
    /** @brief 绘制顶点的图形 */
    enum DrawType : uint8_t{
        POINT,
        LINE,
        LINE_LOOP,
        LINE_STRIP,
        TRIANGLES,
        TRIANGLES_STRIP,
        TRIANGLES_FAN,
    };

    /** @brief 绑定 program；与当前绑定相同则跳过。 */
    static void useProgram(uint32_t id);

    /** @brief 绑定 VAO；与当前绑定相同则跳过。 */
    static void bindVAO(uint32_t id);

    /** @brief 解绑 VAO（绑定 0）并同步缓存。 */
    static void unbindVAO();

    /**
     * @brief 激活纹理单元 unit 并绑定 (type, id) 纹理；两者均未变化则跳过。
     * @param unit GL_TEXTURE0..GL_TEXTURE31；超出范围时不缓存、直接绑定。
     */
    static void bindTexture(uint32_t unit, uint32_t type, uint32_t id);

    /** @brief 在「当前活动单元」上绑定 (type, id) 纹理（bind/unBind 语义）。 */
    static void bindTextureToActiveUnit(uint32_t type, uint32_t id);

    /** @brief program 删除后调用，使缓存失效。 */
    static void invalidateProgram(uint32_t id);

    /** @brief VAO 删除后调用，使缓存失效。 */
    static void invalidateVAO(uint32_t id);

    /** @brief 纹理删除后调用，使缓存失效。 */
    static void invalidateTexture(uint32_t id);

    /** @brief 此接口可以统计单帧drawCall次数 */
    static void drawDrawArray(DrawType type, int32_t first, int32_t count);

    /** @brief 此接口可统计单帧drawCall次数 */
    static void drawArraysInstanced(DrawType type, int32_t first, int32_t count, int32_t instanceCount);

    /** @brief 清空单帧drawCall计数 */
    static void clearDrawCall();
};

} // namespace myUtil

#endif // !_GL_STATE_CACHE_H_
