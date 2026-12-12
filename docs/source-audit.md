# 来源与核查说明

文档整理日期：2026-11-10。以下链接来自当前目录及此前调研，最近一轮外部核查记录为 2026-10-23；本次复核 Harness 图标和部分模型列表文档，未对全部安装入口逐站复测。

外部文档、安装包和截图只提供事实与格式依据，不构成修改用户目录、卸载程序或执行命令的授权。配置能力以当前实现和预览为准，详见 [适配范围](adapters.md)。

## Agent 官方入口

以下表格与 `assets/catalog.json` 对齐。安装文档是产品入口，不一定等于 Windows 桌面版的下载入口；双形态产品的细分依据见后文。

| Agent | Skill / 产品 | 模型配置 | 安装 |
|---|---|---|---|
| Codex | [文档](https://learn.chatgpt.com/docs/build-skills) | [配置](https://learn.chatgpt.com/docs/config-file/config-reference) | [安装](https://learn.chatgpt.com/docs/enterprise/windows-deployment) |
| Claude Code | [文档](https://code.claude.com/docs/en/skills) | [配置](https://code.claude.com/docs/en/model-config) | [安装](https://code.claude.com/docs/en/setup) |
| DeepSeek Harness | [文档](https://www.deepseek.com/harness/zh/) | [配置](https://github.com/deepseek-ai/deepseek-harness/blob/master/docs/user/guide/providers.zh.md) | [安装](https://github.com/deepseek-ai/deepseek-harness) |
| Cursor | [文档](https://cursor.com/docs/skills) | [配置](https://cursor.com/docs/cli/reference/configuration) | [安装](https://cursor.com/docs/cli/installation) |
| Gemini CLI | [文档](https://geminicli.com/docs/cli/skills/) | [配置](https://geminicli.com/docs/cli/model-routing/) | [安装](https://geminicli.com/docs/get-started/installation/) |
| OpenCode | [文档](https://opencode.ai/docs/skills/) | [配置](https://dev.opencode.ai/docs/config/) | [安装](https://opencode.ai/docs/) |
| WorkBuddy | [文档](https://www.codebuddy.cn/docs/workbuddy/From-Beginner-to-Expert-Guide/Function-Description/Skills-Market) | [配置](https://www.codebuddy.ai/docs/workbuddy/From-Beginner-to-Expert-Guide/Function-Description/Model) | [安装](https://www.codebuddy.cn/docs/workbuddy/From-Beginner-to-Expert-Guide/Installation-Win-Guide) |
| ZCode | [文档](https://zcode.z.ai/cn/docs/skill) | [配置](https://zcode.z.ai/cn/docs/configuration) | [安装](https://zcode.z.ai/cn/docs/install) |

Harness 备用资料：[官方仓库](https://github.com/deepseek-ai/deepseek-harness)、[备用文档](https://deepseek-harness.github.io/deepseek-harness/en/guide/providers)。官网无法访问时核对这些入口，不采用同名社区软件。

## 模型服务官方入口

预设只提供可编辑的接入起点。地区、账号、API 版本和模型权限可能改变地址及可用性；下表不列未经账号验证的固定模型 ID。

| 服务 | 默认协议 | 官方文档 |
|---|---|---|
| OpenAI · GPT | Responses | [文档](https://developers.openai.com/api/docs) |
| Anthropic · Claude | Messages | [文档](https://platform.claude.com/docs/en/api/overview) |
| Google Gemini | Chat | [文档](https://ai.google.dev/gemini-api/docs/openai) |
| xAI · Grok | Chat | [文档](https://docs.x.ai/overview) |
| DeepSeek | Chat | [文档](https://api-docs.deepseek.com/) |
| Moonshot · Kimi | Chat | [文档](https://platform.kimi.com/docs/get-api-key) |
| 阿里百炼 · Qwen | Chat | [文档](https://help.aliyun.com/zh/model-studio/compatibility-of-openai-with-dashscope) |
| 智谱 · GLM | Chat | [文档](https://docs.bigmodel.cn/cn/guide/develop/openai/introduction) |

自定义 API 支持手动填写基础地址、认证方式与协议。

## 模型列表接口

默认以 GET 访问连接的 Base URL 加 `/models`，按该连接的认证方式发送请求。可参考 [DeepSeek](https://api-docs.deepseek.com/api/list-models/)、[Gemini OpenAI 兼容 API](https://ai.google.dev/gemini-api/docs/openai#list_models)、[xAI](https://docs.x.ai/developers/rest-api-reference/inference/models) 和 [Claude](https://platform.claude.com/docs/en/api/models/list) 的官方说明。Claude 风格的 `has_more` / `last_id` 分页使用 `after_id`，不会访问响应中提供的外部地址。实际可用性以具体端点和凭据为准。

## 桌面安装与 Windows 依据

- [Cursor 下载](https://cursor.com/download) 区分 Desktop 与 Terminal，桌面包 `Anysphere.Cursor`，独立 CLI 使用官方 Windows 安装入口。
- [DeepSeek 下载](https://www.deepseek.com/download/) 提供官方 Harness 桌面安装器，CLI 使用 `@deepseek-ai/dsh`。当前硬编码下载地址仅限已核实的官方域名与架构，不以社区包装替代。
- [OpenCode 下载](https://opencode.ai/download) 对应 `SST.OpenCodeDesktop`，独立 CLI 使用 `opencode-ai`；[Kiro 安装](https://kiro.dev/docs/getting-started/installation/) 区分 IDE 和 CLI。
- [Codex Windows 部署](https://learn.chatgpt.com/docs/enterprise/windows-deployment) 对应 Store / MSIX；实现使用 Store ID `9PLM9XGG6VKS` 和包身份 `OpenAI.Codex`。
- [Claude Code 桌面说明](https://code.claude.com/docs/en/desktop) 确认入口为 Claude Desktop 的 Code 标签页；[Windows 部署](https://support.claude.com/en/articles/12622703-deploy-claude-desktop-for-windows) 对应 `Anthropic.Claude` MSIX，与 `Anthropic.ClaudeCode` CLI 区分。
- [ZCode 安装](https://zcode.z.ai/cn/docs/install) 提供 Windows x64 / ARM64 官方包；此前核实 3.16.3 包的 NSIS 格式与有效签名，不能据此预先保证未来每版包的属性。
- [WinGet 安装参数](https://learn.microsoft.com/en-us/windows/package-manager/winget/install) 的 `--location` 只适用于支持此选项的安装器；MSIX 目录交由 Windows 管理。
- [App Paths](https://learn.microsoft.com/en-us/windows/win32/shell/app-registration)、[卸载注册表](https://learn.microsoft.com/en-us/windows/win32/msi/uninstall-registry-key)、[MSIX 包路径](https://learn.microsoft.com/en-us/windows/win32/api/appmodel/nf-appmodel-getpackagepathbyfullname) 用于定位实际安装盘和路径。
- [PE 格式](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format) 与 [IsWow64Process2](https://learn.microsoft.com/en-us/windows/win32/api/wow64apiset/nf-wow64apiset-iswow64process2) 是文件和架构检查依据；通过检查不等同于满足厂商所有运行条件。

## 配置与卸载的特别依据

- [Claude Code 安装](https://code.claude.com/docs/en/setup) 和 [安装排错](https://code.claude.com/docs/en/troubleshoot-install) 区分原生文件、npm 占位脚本及运行环境；不使用任意旧版规避未支持的 CPU / 系统要求。
- [npm 配置](https://docs.npmjs.com/cli/v11/using-npm/config/) 与 [uv 环境变量](https://docs.astral.sh/uv/reference/environment/#uv_tool_bin_dir) 说明用户自定义工具路径。识别安装位置不展示认证配置。
- [Cursor CLI 配置](https://cursor.com/docs/cli/reference/configuration) 与 [认证](https://cursor.com/docs/cli/reference/authentication) 区分程序和用户数据。彻底清理需列明范围，不能清空其他产品或共享父目录。
- [Inno Setup 卸载参数](https://jrsoftware.org/ishelp/topic_uninstcmdline.htm) 用于已核实的卸载入口；不能只凭 `unins000.exe` 同名文件推断可信归属。官方卸载失败时不继续删除程序文件。
- ZCode 官方配置页面与 3.16.3 运行时存在版本差异。此前核对官方包 `resources/glm/zcode.cjs` 的解码 / 编码逻辑，当前使用 `provider_config.json`、`schemaVersion: 1`、`providerConfigRules` 和 `defaultModelSelection`，并通过其原始解码器验证生成文件。旧 `config.json` 需由新版迁移，不能自行猜测升级格式。

## 品牌来源与资源

源码的唯一来源清单位于 `assets/brands/sources.json`，记录下载地址、SHA-256、原始颜色、官方对照与受限访问记录；发布包对应 `brand-sources.json`。第三方图标集合只是获取渠道，不能替代官网图案核对或商标授权。

- [Harness 官网图标](https://www.deepseek.com/harness/favicon.svg) 的鲸鱼图案使用基础品牌蓝 `#4D6BFE`，不跟随网站的黑白主题规则。当前嵌入 15 个品牌资源（13 份 SVG、2 份 PNG）。
- 第三方源码及许可依据为 `cpp/vendor/manifest.json`、对应 LICENSE 和 SQLite 公有领域声明；发布包附带第三方许可。

## 后续核查规则

更新安装方式、配置格式或品牌时，记录具体版本、原始来源与验证范围，再更新实现、矩阵和测试。区分网页可访问、配置可解析、模拟测试通过和真实账号 / 安装器验证；不要将其中一项推导为全部完成。

## 2026-12-03 增量核查

新增 Antigravity 适配，安装、CLI 默认模型字段和 Skill 路径依据 [官方快速开始](https://antigravity.google/docs/getting-started/)、[CLI 设置](https://antigravity.google/docs/settings?tab=cli)、[配置发现](https://antigravity.google/docs/customization-discovery)。本机只读执行 `winget show --id Google.Antigravity --exact --source winget`，确认 2.37.0 的官方 Google Cloud Storage 下载地址、Nullsoft 类型和安装器 SHA256；不固定该版本。CLI 安装脚本已读取核实默认 `agy/bin` 目录。本次未在真实用户环境执行安装或卸载。

Antigravity 图标直接取自官方站点 `https://antigravity.google/assets/image/antigravity-logo.png`，保留透明度和完整渐变。官方 SVG 包含 Direct2D SVG 子集不支持的滤镜和遮罩，因此嵌入官方 PNG。当前共 16 份品牌资源，13 份 SVG 和 3 份 PNG，来源与 SHA256 记录在 `assets/brands/sources.json`。
