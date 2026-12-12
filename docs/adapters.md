# Agent 适配范围

当前版本提供 9 个 Agent 适配器和 8 个模型服务预设。矩阵按程序目录、安装入口和配置能力整理。

## 模型配置与安装形态

“原生”表示按核实格式合并配置；“启动档案”仅在从管理器启动 CLI 时应用；“原工具”表示模型与 API 由其官方设置或账号管理。协议列为当前适配的自定义连接协议，不是对厂商全部能力的概括。具体配置仍须通过预览校验。

| Agent | 当前安装入口 | 模型配置 | 自定义协议 | 默认模型 |
|---|---|---|---|---|
| Codex | 桌面版 / CLI | 原生 | Responses | 支持 |
| Claude Code | 桌面版 / CLI | 原生 | Messages | 支持 |
| DeepSeek Harness | 桌面版 / CLI | 原生 | Chat / Responses / Messages | 支持 |
| Cursor | 桌面版 / CLI | CLI 模型启动档案 | — | 支持 |
| Gemini CLI | CLI | 原工具 | — | 支持 |
| OpenCode | 桌面版 / CLI | 原生 | Chat | 支持 |
| WorkBuddy | 桌面版 | 原生 | Chat / Responses | 原工具选择 |
| ZCode | 桌面版 | 原生 | Chat / Responses / Messages | 支持 |
| Antigravity | 桌面版 App / CLI | CLI 官方默认模型配置 | 原生 Gemini API 由原工具认证 | CLI 支持 |

## Skill 目录

用户路径以当前用户主目录为基准，项目路径以设置页所选项目为基准。这里只列标准目标；环境变量覆盖和历史兼容扫描另述。

| Agent | 用户级目录 | 项目级目录 |
|---|---|---|
| Codex | `~/.agents/skills` | `.agents/skills` |
| Claude Code | `~/.claude/skills` | `.claude/skills` |
| DeepSeek Harness | `~/.dsh/skills` | `.dsh/skills` |
| Cursor | `~/.cursor/skills` | `.cursor/skills` |
| Gemini CLI | `~/.gemini/skills` | `.gemini/skills` |
| OpenCode | `~/.config/opencode/skills` | `.opencode/skills` |
| WorkBuddy | 未提供直接部署 | 未提供直接部署 |
| ZCode | `~/.zcode/skills` | `.zcode/skills` |
| Antigravity | `~/.gemini/config/skills` | `.agents/skills` |

## 必须区分的能力边界

- **Codex / Claude Code / Cursor**：桌面版和独立 CLI 合并在同一列表项，分别识别和启动。Claude 桌面入口是 Claude Desktop 的 Code 标签页。MSIX 的 Codex、Claude 桌面安装目录由 Windows 管理。
- **Cursor**：默认项与备选模型 ID 保存为 CLI 启动档案，使用 `agent --model`；不以该档案改写桌面账号可用模型。
- **DeepSeek Harness**：合并 Web profile 的 `llm-pi-ai` 与 `agent-default-model`，支持三协议。默认文件为 `~/.dsh/profiles/web/cordis.patch.yml`；已运行会话可能保留原模型。
- **WorkBuddy**：自定义模型列表可合并，默认项在原工具中选择。WorkBuddy 通过官方技能页面导入 ZIP，不将 `.codebuddy/skills` 当作其已核实的原生 Skill 目录。
- **Gemini CLI**：支持已核实的默认模型选择，模型可用性由原工具或账号决定，不提供未经核实的通用 API 列表写入。
- **ZCode**：当前针对 3.16 的 `~/.zcode/v2/provider_config.json`、`schemaVersion: 1`，支持供应商、模型列表及默认项。旧 `config.json` 保留，要求先由新版迁移。

## 路径覆盖与生效范围

配置读取识别已实现的覆盖，例如 `CODEX_HOME`、`CLAUDE_CONFIG_DIR`、`DSH_HOME`、`CURSOR_CONFIG_DIR`、`OPENCODE_CONFIG`、`XDG_CONFIG_HOME`。ZCode 模型路径识别 `ZCODE_DATA_BASE_DIR` 与 `ZCODE_PERSONAL_PROVIDER_CONFIG_FILE`。这些变量的作用范围不同，不能假定它们都会同时改变 Skill 和配置路径。

Qwen 和 Kimi 作为模型服务保留，不提供对应 CLI 管理入口。项目配置、会话参数、账号权限和策略可能优先；界面列出的“当前配置模型”只来自已读取的配置与启动档案，不代表运行会话的实时模型全集。

所有官方资料入口见 [来源与核查说明](source-audit.md)，日常操作见 [使用指南](user-guide.md)。

## Antigravity

按 2026-12-03 的官方文档核实。CLI 命令为 `agy`，Windows 安装使用 `https://antigravity.google/cli/install.ps1`，标准二进制目录为 `%LOCALAPPDATA%\agy\bin`。桌面安装通过 winget 的 `Google.Antigravity` 获取官方 App 安装包，由 winget 选择系统架构并校验哈希，安装时可指定独立目录。已有 Antigravity IDE 也作为该适配器的桌面形态检测。

CLI 配置读取 `~/.gemini/antigravity-cli/settings.json`，默认项修改官方 `model` 字段，保留其他设置和自定义模型。`customModelsConfig.customModels` 中的模型标签可以读取显示；可用名称应通过 `agy models` 核实。App 和 IDE 的账号模型在原工具选择，不将 CLI 默认项描述为桌面默认项，不套用 OpenAI 或 Anthropic 配置。

共用用户 Skill 目录为 `~/.gemini/config/skills`，项目目录为 `.agents/skills`。CLI 额外读取自身技能目录；旧 IDE 兼容 `.agent/skills`。管理器部署使用当前推荐目录。卸载使用精确匹配桌面程序的官方记录及已确认 CLI 文件；彻底清理只覆盖 Antigravity 专属目录，保留共用 Gemini 配置、共享 Skill 和项目。操作系统钥匙串登录态需在原工具执行 `/logout`，不会将删除目录描述为清除系统凭据。

参考 [快速开始](https://antigravity.google/docs/getting-started/) [CLI 设置](https://antigravity.google/docs/settings?tab=cli) [配置发现](https://antigravity.google/docs/customization-discovery) [认证](https://antigravity.google/docs/install)。
