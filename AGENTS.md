# 内容仓库写作指南

本指南适用于 `tungchiahui_content`。先阅读目标文件、同级目录和相邻章节，沿用作者的语言、术语、文件结构和元数据。

网站的[技术文档写作手册](https://github.com/tungchiahui/tungchiahui_web/blob/main/docs/development/markdown-authoring.md)提供可复制的示例。涉及公式时参阅[数学公式指南](https://github.com/tungchiahui/tungchiahui_web/blob/main/docs/development/markdown-math.md)，排查渲染问题时参阅[扩展维护指南](https://github.com/tungchiahui/tungchiahui_web/blob/main/docs/development/markdown-extensions.md)。渲染能力以网站当前实现为准。

## 目录和链接

- 博文、项目和教程分别位于 `content/posts/`、`content/projects/`、`content/wiki/`。保留现有文件的日期、路径、Frontmatter、可见性和链接。新文件参考同类内容，不把私人对话或凭据写进公开仓库。
- Wiki 沿用所在系列的层级前缀、编号间隔和 `index.md` 约定。先确认编号空闲，新增章节时检查父级学习路线和前后章链接。避免为插入一章重排旧文件。标题锚点取自站点实际输出。
- ros2_control 快速入门（Humble）位于 `content/wiki/2023-12-30-ros2-tutorial/`。入口前缀为 `1500-0050-`，子章按 `0100`、`0200` 等递增。保留同级 `1500-0100-` Humble 与 `1500-0200-` Jazzy 的独立目录。

## 同步教学内容

- 继续这套 ros2_control 教程时，同步当次教学到快速入门章节。优先让聊天和文章共用同一份 Markdown。按原顺序保留讲解、追问、推导、代码、命令、表格、框图、示例和排错过程。只清理聊天寒暄、重复过渡和无关私人信息。把有教学价值的追问放回对应小节。
- 用户要求尽量原样保留时，逐段对照原文。只有摘要时明确说明哪些内容经过复原，不能声称逐字同步。发现技术错误时更正，并在交付中说明影响。
- 从具体问题入手，先解释为什么这样做，再给实现和可观察结果。注明系统、版本、单位、坐标系及示例假设。区分教学片段、完整工程和实际测试记录。预期输出要明确标注，不能当成运行日志。
- 文章有配套源码时，核对仓库中的文件名、参数、接口、构建及运行命令。更新示例时同步对应代码块。不要将模拟控制直接描述成可安全上车的实现。

## 图表与公式

图表紧跟相关段落，先用一句话说明结论。沿用教学中已有的可编辑图表源码。新图按信息类型选择围栏语言。

| 用途 | 语言标识 | 写法 |
| --- | --- | --- |
| 架构、流程、消息时序、状态机、类关系 | `mermaid` | 优先使用 `flowchart TD`、`sequenceDiagram`、`stateDiagram-v2`、`classDiagram`。用简短 ASCII ID 和中文标签，长图按关系拆分 |
| TF 树、依赖图、复杂拓扑 | `dot` 或 `graphviz` | 使用普通文本标签和 dot 布局 |
| 数字信号、寄存器和位域 | `wavedrom` | JSON 或 JSON5 对象，波形用 `signal`，位域用 `reg`，从最低位列出 |
| 实验曲线、延迟分布、算法对比 | `vega-lite` 或 `vegalite` | 严格 JSON，数据内联到 `data.values`。注明轴、单位和数据来源，区分实测和示意数据 |

- 展示图表语法本身时在语言标识后加 `source-only`，例如 `mermaid source-only`。需要显示整个围栏时使用四反引号包裹。正常渲染的图不要加 `source-only`。
- 图表内不嵌入 HTML、脚本、外部资源、链接或回调。Mermaid 不加初始化指令或 YAML 配置。Vega-Lite 不使用 URL、表达式、`transform` 或 `params`。图表内部不做数学或翻译处理，必要说明放在正文。
- 照片、精确几何图等沿用合适的图片。Markdown 图片独占段落，写清替代文字和可选图注。替换旧图时保留仍有引用的资源。
- KaTeX 行内写 `$...$`，独立公式用单独成行的 `$$` 包围，中间不留空行。兼容现有 `\(...\)`、`\[...\]` 和 `math` 围栏。解释符号、单位和推导前提。

## 代码与排版

- 代码围栏注明语言。可以用 `cpp title="main.cpp" {3,5-8} line-numbers fold`。高亮行从代码首行 1 开始。URDF 和 Xacro 可用 `urdf`、`xacro`，ROS 2 的 `msg`、`srv`、`action` 保留纯文本。
- Shiki 支持注释标记 `[!code highlight]`、`[!code focus]`、`[!code ++]`、`[!code --]`、`[!code warning]`、`[!code error]`。增删标记只改变显示，复制仍包含两行。可直接运行的最终代码另列完整版本。
- 提示块首行写 `> [!NOTE]`、`> [!TIP]`、`> [!IMPORTANT]`、`> [!WARNING]` 或 `> [!CAUTION]`，后续内容和内部空行都带 `>`。
- 并列版本可用 `:::tabs`，每个标签以独占一行的 `== Humble` 等开头。同篇需要联动时使用 `:::tabs group=ros`。补充推导或日志可用 `:::details 标题` 或 `:::details-open 标题`。每个容器用单独一行 `:::` 从内向外闭合。
- 对比和参数映射用 GFM 表格。脚注用 `[^id]` 和对应定义。不要直接嵌入原始 HTML、iframe 或脚本。

## 交付前检查

1. 查看差异，确认修改范围、章节顺序、可见性、链接与预期一致。
2. 对照教学原文逐节核对代码块、表格、公式及每张图的数量、位置和含义。检查围栏、容器、脚注闭合及引用。避免同时显示旧图和替代图。
3. 按环境验证语法、图表、示例及命令。能预览站点时检查移动端和深浅主题，确认图表已渲染且未回退为源码。区分本地解析、浏览器渲染、仓库写入和线上验证，说明实际完成的检查及未验证项。
