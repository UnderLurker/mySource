# ULGui 渲染命令架构设计

> 本文档是渲染子系统改造的路线图：把"Widget 直接调 Renderer"升级为
> "前端提交语义命令、渲染后端翻译绘制"的命令式架构。
> 按阶段推进，每个阶段结束都保持可编译、可运行、行为等价。
> 阶段 0 是唯一立即推荐的改动，后续阶段按需进入。

相关：字体图集子系统约束见 `.claude/skills/font-atlas/SKILL.md`（改文字渲染前必读）。

---

## 1. 现状与问题

当前数据流：

```
Widget → Renderer::drawRect/drawText/...（即时调用）
          → 顶点批处理（TriangleBatchDrawer / RoundedRectDrawer）
            → _cmds 顶点级命令（kind/first/count/brush）→ flush 回放 → GL
```

已具备的基础（不要推倒重来）：
- 批处理 drawer、顶点级命令回放、`GlStateCache`（program/VAO/纹理绑定去重）
- 字体多页图集 + `FontRun` 按页分批 draw call

存在的问题：
1. **命令是顶点级的**（`_cmds`），语义丢失 → 无法排序、去重、裁剪、复用
2. **前端直接依赖具体 Renderer**，边界没有固化，后端不可替换、不好脱离 GL 测试
3. 特殊路径（文字分页、圆角矩形 instancing）泄漏进 Renderer 的 API 与 flush 逻辑

## 2. 目标架构

```
Widget（前端）──只产──▶ 语义 DrawCommand 列表
                          │
              Renderer（渲染后端，同进程）
                          ├─ 翻译：命令 → 顶点批处理（现有逻辑搬家）
                          ├─ 回放：_cmds → drawer → GL
                          └─ 状态管理：GlStateCache / FontRun / 图集
```

设计原则：
- **同进程的"渲染后端"，不是跨进程服务**。命令列表是天然的未来线程边界，但当前不做多线程。
- **YAGNI**：不做虚拟后端接口、不做完整场景图，直到真正需要。
- **数据与渲染分离**：命令是纯数据（无 GL、无 FreeType），可单测、可重放、可 diff。

## 3. 阶段 0：语义命令层（立边界）✅ 立即做

**目标**：定义 `DrawCommand`，Widget 改走 `submit`，Renderer 内部翻译成现有批处理。**行为零变化**。

**文件改动**：

- [ ] 新建 `ULGui/base/include/draw_command.h` —— 命令结构（纯数据，依赖 brush/border/font，不依赖 GL）：

```cpp
namespace ULGui::base {

struct ClearCmd { RGBA color; };
struct RectCmd  { float x, y, w, h; ULBrush brush; };
struct TriangleCmd { float x0, y0, x1, y1, x2, y2; ULBrush brush; };
struct LineCmd  { float x0, y0, x1, y1, width; ULBrush brush; };
struct CircleCmd{ float cx, cy, r; ULBrush brush; bool fill; float width; };
struct ArcCmd   { float cx, cy, r, startDeg, endDeg, width; ULBrush brush; };
struct RoundedRectFillCmd { float x, y, w, h; BorderRadius radius; ULBrush brush; };
struct BorderCmd{ float x, y, w, h; Border border; }; // 虚线分解在翻译端
struct TextCmd  { float x, y; std::u16string text; uint8_t size; FontWeight weight; };

using DrawCommand = std::variant<ClearCmd, RectCmd, TriangleCmd, LineCmd, CircleCmd,
                                 ArcCmd, RoundedRectFillCmd, BorderCmd, TextCmd>;
} // namespace ULGui::base
```

- [ ] `renderer.h/.cpp`：新增 `submit(const DrawCommand&)` / `submit(DrawCommand&&)`；
      每个命令一个 `translate(const XxxCmd&)`（即现在 `draw*` 的函数体原样搬家）；
      旧 `draw*` 保留为一行糖（`drawRect(...) { submit(RectCmd{...}); }`），Widget 可暂不迁移。
- [ ] 帧生命周期方法（`clear`/`flush`/`setViewport`/`init`/`shutdown`）留在 Renderer，不是命令。
- [ ] Widget 调用点（`abstractAbility` 等）逐步换成 `submit`，旧糖最终删除。

**不改动**：两个 drawer、`_cmds`、`flush` 回放、`GlStateCache`、FontManager/GlyphAtlas。

**验收标准**：
- [ ] 编译通过；运行渲染结果与改造前逐帧一致（截图对比）
- [ ] 所有 `draw*` 调用点可追溯到对应的命令 kind；grep `drawRect(` 只剩糖函数定义
- [ ] `TextCmd` 不携带任何图集/纹理信息（页索引是后端状态）

**独立思考练习**：
1. `std::variant` 每个命令的 sizeof 是多少？TextCmd 的 string 会带来什么拷贝成本？什么时候值得改成按 kind 重载 submit 而不是统一 variant 入口？（提示：看 `ULBrush` 的内部成员再回答）
2. 翻译函数搬进 `translate()` 后，原来的私有成员（`_mainSegStart` 等）的可访问性需要变吗？有没有更贴切的类来持有翻译状态？

---

## 4. 阶段 1：命令缓冲落地（display list）

**目标**：submit 不再即时翻译，而是入队；`flush` 时统一翻译回放。命令列表成为真实存在的数据结构。

**设计要点**：
- Renderer 持有 `std::vector<DrawCommand> _pending`，`submit` 只 `push_back`（TextCmd 用 `std::move`）
- `flush()`：第一遍走 `_pending` 逐条 `translate`，第二遍走现有 `_cmds` 回放路径
- **容量兜底**：现在"顶点放不下先 flush"发生在 submit 途中；命令模式后翻译在 flush 里，溢出时段的关闭逻辑（`closeMainSegment`）要保证在"翻译到一半 flush"时依然正确——这是本阶段最容易错的地方
- 帧缓冲复用：`_pending.clear()` 保留 capacity，避免每帧分配

**验收标准**：
- [ ] 行为零变化（截图对比）
- [ ] 翻译过程与 GL 调用解耦：把"翻译"输出为顶点段描述（数据），"回放"再发 GL——两段可分开测试
- [ ] 命令列表可打印/可 diff（加一个 debug 输出函数）

**独立思考练习**：
1. 翻译与回放拆成两步后，`RoundedRectDrawer` 的 instancing 段和 `FontRun` 的分页 run 在哪个阶段生成？为什么必须在翻译阶段？
2. 如果 flush 中第 500 条命令导致顶点缓冲溢出，你在哪一步 flush、之后怎么继续翻译剩下的命令？（画出状态转换）

---

## 5. 阶段 2：保留模式与脏区重绘

**目标**：命令列表跨帧保留，未变化的命令复用上一帧的翻译结果（tessellation cache），只重译变化部分；配合脏矩形做局部重绘。

**设计要点**（二选一，做完再进下一阶段）：
- 方案 A（帧间 diff）：保留 `_retained` 命令列表，每帧 Widget 重新 submit 到 `_pending`，逐条与 `_retained` 比较（index + 值比较），只重译差异区间，翻译结果（顶点段）按命令 index 缓存
- 方案 B（Widget 脏标记）：Widget 持有自己的命令区间（submit 时记 start/count），标脏时重新提交该区间；Renderer 按区间合并脏列表

**验收标准**：
- [ ] 静态 UI（无输入、无动画）连续 N 帧：翻译执行次数为 0（或只在新帧首次执行），draw call 数不变
- [ ] 拖动/高亮单个 Widget 时，只有该 Widget 的命令被重译
- [ ] 引入帧耗时与 draw call 计数日志，量化优化效果

**独立思考练习**：
1. 方案 A 的 diff 成本与方案 B 的失效 bug 风险，哪个更适合这个项目的规模？你选哪个，为什么？
2. 渐变画刷里 `shared_ptr<Gradient>` 的指针比较（`brush.cpp` 里的 batching 判断）在 diff 比较里意味着什么？值相等但指针不同的画刷会被判为变化吗？这可以接受吗？

---

## 6. 阶段 3：状态排序与批量优化

**目标**：在保证渲染正确的前提下减少状态切换与 draw call。

**⚠️ 核心陷阱（先想清楚再动手）**：UI 渲染几乎全部是半透明混合，**画家算法**要求按提交顺序（= z-order）绘制。按 program/纹理全局排序会改变半透明合成的结果。因此本阶段的优化手段按安全度排序：

1. **相邻同态段合并**（安全）：翻译后，相邻且 (program, VAO, 纹理, 混合态) 完全相同的段合并为一段——只合并、不重排
2. **不透明命令重排**（需要命令带 opaque 标记）：不透明矩形可以先按深度排序绘制（可加入遮挡剔除：被完全盖住的命令直接跳过）
3. **文字跨 Widget 合并**：相邻 TextCmd 同 (字号, 字重, 图集页) 的 run 合并（阶段 0/1 已支持 run 跨段，检查是否真的合并了）
4. **矩形 instancing**：把 `RectCmd` 类命令迁移到类似 `RoundedRectDrawer` 的 instancing 路径，减少顶点与 draw call

**验收标准**：
- [ ] 半透明 UI 截图与阶段 2 逐像素一致（引入 golden image 对比）
- [ ] draw call 数量下降，有日志数据对比
- [ ] 每种优化都说明"为什么它不破坏混合顺序"

---

## 7. 阶段 4（远景）：渲染线程与后端抽象

**只有遇到真实瓶颈才做**。届时命令列表就是现成的线程边界。

- **渲染线程**：UI 线程产命令 → SPSC 队列（`utils/Util` 里已有 `SPSCDeque`）→ 渲染线程消费 + 发 GL。
  GL 上下文归属渲染线程；`FontManager`/`GlyphAtlas` 的纹理创建天然要移到渲染线程，
  字形请求走一条"请求→结果"通道（异步字形加载是真实世界 UI 框架的常见设计）。
- **后端抽象**：出现第二个后端（Vulkan/软件渲染）时才定义 `IRenderBackend` 接口
  （`submit(CommandBatch)`、纹理创建/上传、buffer 管理）。在此之前不预建抽象。

---

## 8. 贯穿全程的原则

1. **每阶段可编译、可运行、行为等价**——用截图对比做回归门槛
2. **先立边界，再谈优化**——阶段 0 不改任何行为，但让后面所有阶段免费获得接口
3. **度量驱动**——每个阶段先加计数器（draw call 数、翻译次数、帧耗时），用数据决定进不进下一阶段
4. **GL 状态铁律**——任何绑定走 `GlStateCache`/包装类，新增裸调 = 埋雷（见 skill 文档）
5. **自己实现**——本文档给结构与验收标准，代码、单测、调试全部自己写；练习题的答案不要问 AI，先画状态图再写码

## 9. 陷阱清单（实现时对照）

| 陷阱 | 位置 | 说明 |
|---|---|---|
| 半透明排序破坏合成 | 阶段 3 | 全局按状态排序会错画，只做相邻合并/不透明重排 |
| flush 中途溢出 | 阶段 1 | 翻译到一半顶点缓冲满：关段→回放→继续翻译的边界状态 |
| TextCmd 字符串拷贝 | 阶段 0 | variant 按值入队，string 的每次拷贝都是分配 |
| FontRun 跨段假设 | 阶段 1 | run 与命令段的裁剪逻辑（已有实现），翻译重排时别破坏 |
| 画刷指针比较 vs 值比较 | 阶段 2 | diff 判定变化时，指针相同但内容变的渐变不会被发现 |
| GL 上下文归属 | 阶段 4 | 纹理创建/删除必须发生在持有上下文的线程 |
| id 复用跳过绑定 | 全局 | 删除资源必须调 `GlStateCache::invalidate*` |

## 10. 相关文档

- `.claude/skills/font-atlas/SKILL.md` —— 字体图集/文字渲染约束（多页、按页分批、GlStateCache）
- 现有代码参考：`ULGui/base/src/renderer.cpp`（命令回放与分段）、`triangleBatchDrawer.cpp`（FontRun）
