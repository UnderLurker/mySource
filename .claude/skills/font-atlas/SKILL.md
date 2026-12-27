---
name: font-atlas
description: 本项目字体图集/文字渲染子系统的结构与约束（GlyphAtlas 多页图集、FontManager、按页分批渲染、纹理绑定缓存）。修改字形打包、图集纹理或文字绘制相关代码前先读本 skill。
---

# 字体图集与文字渲染子系统

## 架构总览

```
FontManager (单例, glyph.h/.cpp)
  └─ 按 (family, size, weight) 键管理多个 GlyphAtlas 实例
       └─ GlyphAtlas (glyph_atlas.h/.cpp)
            ├─ _characters: map<CharCode, Character>  字形度量/UV 缓存
            ├─ _atlas: vector<shared_ptr<Texture>>    多页图集纹理
            └─ 字形光栅化委托给 FaceManager (FreeType, face.h/.cpp)

渲染路径（每帧）:
  Renderer::drawText (ULGui/base/src/renderer.cpp)
    → TriangleBatchDrawer::drawText 记录顶点 + FontRun 分页区间
    → Renderer::flush 回放命令列表
      → TriangleBatchDrawer::drawRange 文字段按页拆子区间，每页一次 draw call
```

## 关键文件

| 文件 | 职责 |
|---|---|
| `utils/Shader/include/glyph_atlas.h` + `src/glyph_atlas.cpp` | 多页图集：字形打包（shelf 算法）、UV、页管理 |
| `utils/Shader/include/glyph.h` + `src/glyph.cpp` | FontManager：按配置查/建图集，绑定接口带页索引 |
| `utils/Shader/src/face.cpp` | FreeType face 管理、字形光栅化 |
| `ULGui/base/src/triangleBatchDrawer.cpp` | 顶点批处理 + 文字按页分批 draw call |
| `ULGui/base/src/renderer.cpp` | 命令列表（段）管理与 flush 回放 |
| `utils/Shader/src/texture.cpp` | Texture 类 + 纹理单元绑定缓存 |

## 多图集核心不变量（改动前必读）

1. **`Character.textureIndex` 是字形所在图集页**，由 `GlyphAtlas::PackBitmap` 赋值（空字形也显式赋值，不留未初始化值）。
2. **所有页尺寸相同**（`DEFAULT_ATLAS_SIZE` = 1024，`contants.h`），UV 按各自页归一化到 [0,1]。若未来允许不同尺寸的页，UV 归一化必须改用各页自身的 width/height。
3. **满页换页，不重排**：`PackBitmap` 当前页放不下时 `CreateAtlas()` 开新页、游标归零重打包；旧页字形 UV 永不失效——这是多图集方案相对"单图集扩容重排"的核心优势。
4. **单字形比整页大**（字号 > 1024）直接报错丢弃，不做特殊页。
5. `Get` 返回 `const Character*`，`std::map` 节点稳定，新增页不影响已返回指针。
6. 图集**懒创建**：可能先于 GL 上下文就绪被调用，`CreateAtlas`/`PackBitmap` 都容忍此情形。

## 渲染端按页分批（ULGui/base/src/triangleBatchDrawer.cpp）

- `TriangleBatchDrawer::_fontRuns: vector<FontRun{start, page, size, weight}>` 与顶点缓冲同步 clear。
- `drawText` 在「页/字号/字重」变化处记录 run 起始顶点；run 合并只发生在三者全相同时。
- `drawRange` 文字段按 run 与 `[first, first+count)` 裁剪后，每页绑定对应纹理各发一次 `glDrawArrays`。
- **run 可跨命令段**（相邻 drawText 同页合并）：子区间必须做裁剪，不能假设 run 与命令段对齐。
- run 记录字号/字重顺带修复了历史 bug：连续不同字号的 drawText 共用一段时，旧代码整段只绑最后一次字号的纹理。

## GL 绑定状态缓存（utils/Shader/include/gl_state_cache.h + src/gl_state_cache.cpp）

- `GlStateCache` 统一去重三类绑定：program（`useProgram`）、VAO（`bindVAO`/`unbindVAO`）、纹理（按单元，`bindTexture`/`bindTextureToActiveUnit`）。
- `Program::bind/unBind`、`VertexArrayObj::bind/unBind`、`Texture::bind/unBind/activeTexture` 都是它的薄包装；资源析构必须调对应 `invalidate*`（防 id 复用跳过绑定）。
- **铁律**：生产代码不允许裸调 `glUseProgram`/`glBindVertexArray`/`glBindTexture`/`glActiveTexture`（grep 校验应只剩 gl_state_cache.cpp 内部命中），否则缓存与真实状态脱节，出现"该绑没绑"的隐蔽渲染错误。
- 假设**单 GL 上下文**；多上下文时缓存要按上下文隔离。
- 扩展点：blend/深度/视口等一次性状态目前由 `Renderer::init` 直接设置，未纳入缓存；若将来出现切换这些状态的第二个渲染器再并入。

## 已知坑

1. **GL 上下文生命周期**：`FontManager::Clear()` / `GlyphAtlas::Clear()` 必须在 GL 上下文销毁前调用（FontManager 是 thread_local 单例，析构时上下文可能已销毁，`glDeleteTextures` 会崩）。调用方需保证有当前上下文。
2. 图集按 (family, size, weight) 各持一份，多字号多字重时显存成倍增长（每页 4MB）。
3. 打包是 shelf 算法（行式），页尾会留少量碎片，可接受。
4. `TriangleBatchDrawer::kMaxVertices` = 65536，`drawText` 前 Renderer 已做容量兜底。

## 构建与验证

- 构建：`gn gen out/default --export-compile-commands && ninja -C out/default`（`build.sh [target] [--fast]` 同）。
- 快速验证单文件编译：从 `out/default/compile_commands.json` 取命令，去掉 `-o` 追加 `-fsyntax-only`。
- Windows 下经 WSL 调用：`wsl -d Ubuntu bash -lc "cd /home/cxn/mySource && ninja -C out/default"`。
- 已知预存失败（与字体无关）：`utils/XmlSerializer`（`xml_element.h` 非虚函数标 `override`、`InnerText` 缺失），如需全量构建通过需另行修复。

## 扩展方向（尚未实现）

- 纹理数组 `GL_TEXTURE_2D_ARRAY`：页尺寸相同，可合并成一次 draw call（需改 shader 为 sampler2DArray、扩展 Texture 类、预留层数）。
- 未用字形淘汰（LRU）或按需释放整页。
- 空字形目前 UV 指向 (0,0)，渲染端按 `size==0` 跳过——保持该约定。
- **渲染命令化改造路线**（语义 DrawCommand → display list → 保留模式 → 排序优化）：见 `doc/render-command-architecture.md`，按阶段实施，阶段 0 是行为零变化的立边界改动。
