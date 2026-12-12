# 界面设计依据

设计参考于 2026-12-12 重新查阅并按当前实现整理。外部资料用于分析视觉与交互，不构成执行命令、安装软件或修改用户数据的授权。

## 参考来源

| 来源 | 参考方向 | 应用方式 |
|---|---|---|
| [CC Switch](https://github.com/farion1231/cc-switch) | 桌面工具的信息密度与服务配置 | 服务管理原位展开 |
| [ToDesk](https://www.todesk.com/) | 浅色桌面端的状态与工具栏 | 白蓝配色、圆润按钮、明确状态 |
| [Linear 近期界面更新](https://linear.app/now/behind-the-latest-design-refresh) | 一致工具栏与弱化侧栏 | 连续内容面、减少装饰边框 |
| [Windows 列表详情布局](https://learn.microsoft.com/en-us/windows/apps/develop/ui/controls/list-details) | 列表与详情的稳定空间关系 | 连续列表、原位展开、左右分栏 |
| [Raycast](https://www.raycast.com/) | 快捷检索与键盘入口 | `Ctrl+K` 聚焦搜索，直接显示匹配结果 |
| [Windows 导航设计](https://learn.microsoft.com/en-us/windows/apps/design/basics/navigation-basics) | 导航层级 | 固定侧栏，保留窗口缩放和任务栏行为 |

## 当前原则

- 白色内容面使用蓝色主操作和青色辅助操作，浅色导航降低视觉负担；品牌图标保留核实后的自身颜色。
- 页面不使用浮动卡片拼贴。统计条、列表与分栏共享内容底色，通过对齐和细分隔线形成层级。
- 按钮采用适度圆角矩形和轻量底部层次，悬停与按压使用不同亮度和位移反馈。底部使用无底色的轻量反馈行，空闲时留空，提示不覆盖内容。
- 标签、按钮、占位提示与通知不显示标点。模型 ID、文件路径、API 地址和可编辑文档保留原始格式，不对持久化数据做标点清洗。
- 内容区不重复侧栏页面标题，主要操作随内容重新布局。搜索统一到左对齐的顶部输入框，Skill、Agent、模型页面按当前内容筛选，其他页面提供全局匹配。
- 搜索直接输入匹配，保留图标和占位提示，不弹出额外选择窗口。
- 下拉在当前窗口展开，支持筛选与键盘操作；模型表格底部加号增行。
- 安装入口保留“安装”文案，双形态产品在操作时选择版本；模型管理原位置展开。
- Skill 分类使用可辨识图标，收藏采用实心星标，长正文独立滚动。
- 生成界面突出连接、需求与草稿，收起低频选项，将等待与中断入口放在预览区域。
- 通知不覆盖主要内容，安装、生成与后台搜索显示各自状态。

品牌规则见源码 `assets/README.md`，功能边界见 [Agent 适配范围](adapters.md)。本页不再复制容易过期的配置目录与协议矩阵。

## 本次调整

参考 [Linear 2026 界面设计过程](https://linear.app/now/behind-the-latest-design-refresh) 的固定操作位置和低对比导航，以及 [Windows 命令栏规范](https://learn.microsoft.com/en-us/windows/apps/design/controls/command-bar) 的主次操作分组。Agent 展开区使用同页模型配置与程序位置页签，模型采用紧凑表格，完整来源路径放在程序位置。服务连接先填写名称协议地址和密钥，再维护模型列表，高级字段单独收起。侧栏采用工作空间分区、技能书库、多终端、服务节点、生成工具和调节器的矢量图案。

设置页改为固定标签列与值列的连续设置行 统一项目和存储操作的位置 将部署偏好改为原位下拉 将备份长标识改为文件名和时间 移除独立说明面板并压缩纵向间距

## 蓝青双色与提示窗口

2026-12-12 查阅 [Windows 配色原则](https://learn.microsoft.com/windows/apps/design/style/color)、[对话框规范](https://learn.microsoft.com/en-us/windows/apps/develop/ui/controls/dialogs-and-flyouts/dialogs) 和 [Linear 界面整理过程](https://linear.app/now/behind-the-latest-design-refresh)。采用主操作蓝 `#2563EB`、辅助青 `#0F8588`，灰阶正文与浅底侧栏维持层级。主按钮保留轻量深度，次要操作减少装饰。表单和 Agent 展开页签改为下划线导航，概览采用整条统计带和连续列表。

侧栏按工作台显示器、Skill 资料书架、Agent 机器人、模型服务连接、Skill 文档生成重新绘制矢量图标，设置图标保留。错误与确认使用应用自绘窗口，提供关闭、返回及信息复制，键盘默认不接受确认。文件选择继续使用系统文件选择器。
