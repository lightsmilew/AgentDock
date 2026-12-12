#include "official_install.hpp"
#include "skill_category.hpp"
#include "ui.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace ad {
static std::string s(const J &j, const char *k) {
    return j.value(k, "");
}
static std::string fold(std::string v) {
    for (char &c : v)
        if ((unsigned char)c < 128)
            c = (char)tolower(c);
    return v;
}
static std::string timeText(double when) {
    time_t t = (time_t)when;
    tm local{};
    localtime_s(&local, &t);
    auto two = [](int n) { return (n < 10 ? "0" : "") + std::to_string(n); };
    return two(local.tm_mon + 1) + "月" + two(local.tm_mday) + "日 " + two(local.tm_hour) + "时" +
           two(local.tm_min) + "分";
}
static const char *pages[] = {"工作空间", "Skill 工具库", "Agent 管理", "模型服务", "Skill 生成器", "设置"};
static const char *glyphs[] = {"workspace", "library", "agents", "servers", "wand", "sliders"};
void App::start() {
    SetEnvironmentVariableW(L"AGENTDOCK_TEST_SCOPES", store.setting("ui_fixture") == true ? L"1" : nullptr);
    navigationTrace = env("AGENTDOCK_NAV_TRACE");
    auto options = store.setting("generator_options");
    if (options.is_object())
        generationOptions = options;
    auto gen = store.setting("generator");
    if (gen.is_object()) {
        prompt = gen.value("prompt", "");
        draft = gen.value("draft", "");
        genProvider = gen.value("provider", "");
    }
    agents = adapters.catalog;
    for (auto &a : agents) {
        a["detected"] = false;
        a["status"] = "等待检测";
        a["executable"] = "";
        a["desktop_executable"] = "";
        a["skill_path"] = "";
        a["native_apply"] = adapters.capabilities(a["id"])["configure"];
        a["installation"] = {{"pending", true}};
    }
    backupRows = J::array();
    presets = resource_json(100)["presets"];
    auto sort = store.setting("skill_sort");
    if (sort.is_string() && (sort == "favorites" || sort == "recent" || sort == "name" || sort == "category"))
        skillSort = sort;
    refresh();
    open(store.setting("ui_fixture") == true ? "AgentDock-QA · 测试数据" : "AgentDock · 本地管理器", 1220,
         820);
    requestRefresh();
    cancelJob = [this] {
        models.cancel();
        store.cancel_scan = true;
        adapters.cancel_install = true;
    };
}
void App::refresh() {
    stats = store.stats();
    stats["last_scan"] = store.setting("last_scan");
    auto project = store.setting("project");
    projectPath = project.is_string() ? project.get<std::string>() : "";
    recentRows = store.list("", "managed", "all", 4)["items"];
    if (!globalQuery.empty())
        globalSkills = store.list(globalQuery, "all", "all", 50)["items"];
    providers = models.list();
    auto supported = [this](const J &connection) {
        return std::any_of(presets.begin(), presets.end(), [&](const J &preset) {
            return preset["id"] == connection["vendor"];
        });
    };
    providers.erase(std::remove_if(providers.begin(), providers.end(), [&](const J &p) { return !supported(p); }),
                    providers.end());
    if (!genProvider.empty() && std::none_of(providers.begin(), providers.end(), [&](const J &p) {
            return p["id"] == genProvider;
        }))
        genProvider.clear();
    skillRows = store.list(query,
                           scope == 1   ? "managed"
                           : scope == 2 ? "external"
                           : scope == 3 ? "favorites"
                                        : "all",
                           category, 50, offset, skillSort);
    if (offset > 0 && skillRows["items"].empty()) {
        offset = 0;
        skillRows = store.list(query,
                               scope == 1   ? "managed"
                               : scope == 2 ? "external"
                               : scope == 3 ? "favorites"
                                            : "all",
                               category, 50, 0, skillSort);
    }
    invalidate();
    if (hwnd)
        requestRefresh();
}
void App::navigate(int p) {
    if (!navigationTrace.empty()) {
        QueryPerformanceCounter(&navigationStart);
        navigationPaintPending = true;
    }
    dismissPopup();
    if (globalQuery.empty()) {
        pageScroll[page] = scroll;
        pageSelection[page] = selection;
    }
    if (page == 4) {
        prompt = value(110);
        draft = value(111);
    }
    if (!globalQuery.empty()) {
        globalQuery.clear();
        value(90, "");
    }
    hideEdits();
    page = p;
    scroll = pageScroll[p];
    scrollMax = 0;
    selection = pageSelection[p];
    KillTimer(hwnd, 6);
    value(90, page == 1 ? query : page == 2 ? agentQuery : page == 3 ? modelQuery : "");
    invalidate();
    if (navigationPaintPending) {
        LARGE_INTEGER end{}, frequency{};
        QueryPerformanceCounter(&end);
        QueryPerformanceFrequency(&frequency);
        navigationHandlerMs = (end.QuadPart - navigationStart.QuadPart) * 1000.0 / frequency.QuadPart;
    }
}
void App::draw() {
    caption(true);
    edit(90, box(228, 11, std::min(390.f, width - 420), 34), "", false, false, false,
         page == 1 ? "搜索 Skill" : page == 2 ? "搜索 Agent" : page == 3 ? "搜索连接或模型" : "搜索 Skill Agent 模型", true);
    if (!trim(value(90)).empty())
        button(
            "", box(228 + std::min(390.f, width - 420) + 6, 13, 30, 30),
            [this] {
                value(90, "");
                changed(-2);
                SetFocus(edits[90]);
            },
            3, "close");
    rect(box(0, 56, 200, height - 56), NAV);
    line(199.5f, 56, 199.5f, height, LINE, 1);
    for (int i = 0; i < 6; ++i) {
        float y = i == 5 ? height - 77 : 80 + i * 47;
        Rect r = box(10, y, 180, 39);
        if (page == i) {
            rect(box(10, y, 180, 39), WHITE, 6);
            rect(box(0, y + 10, 3, 19), BLUE, 1);
        }
        icon(glyphs[i], 27, y + 8, 23, page == i ? BLUE : BODY);
        text(pages[i], box(62, y, 120, 39), 13, page == i ? BLUE : BODY, page == i);
        hit(r, [this, i] { navigate(i); });
    }
    text("AgentDock", box(29, height - 31, 150, 19), 10, MUTED);
    float x = 228, y = 76, w = width - x - 28;
    if (!globalQuery.empty()) {
        searchResults(x, y, w);
        return;
    }
    if (page == 0) {
        button("新建 Skill", box(x, y, 112, 36), [this] { skillDialog(); }, 1, "add");
        button("扫描本机", box(x + 124, y, 112, 36), [this] { scan(); }, 0, "scan", !busy());
        button("导入 Skill", box(x + 248, y, 112, 36), [this] { importDialog(); }, 0, "folder");
        button("生成 Skill", box(x + 372, y, 112, 36), [this] { navigate(4); }, 0, "generate");
        overview(x, y + 52, w);
    } else if (page == 1) {
        button("部署记录", box(x + 222, y, 112, 36), [this] { deploymentDialog(); }, 0);
        button("导入", box(x + 122, y, 88, 36), [this] { importDialog(); }, 0, "folder");
        button("新建 Skill", box(x, y, 106, 36), [this] { skillDialog(); }, 1, "add");
        skills(x, y, w);
    } else if (page == 2) {
        button(
            searchingDisks ? "搜索中…" : "重新检测", box(width - 145, y, 111, 36),
            [this] { detectionMenu(); }, 0, "scan");
        agentsPage(x, y, w);
    } else if (page == 3) {
        auto addConnection = box(width - 145, y, 111, 36);
        button("自定义 API", box(width - 270, y, 113, 36), [this] { providerDialog("custom"); }, 0);
        button("添加连接", addConnection, [this, addConnection] {
            std::vector<Choice> choices;
            for (auto &preset : presets)
                if (preset["id"] != "custom")
                    choices.push_back({preset["id"], preset["name"], preset["protocol"], preset["id"]});
            popup(std::move(choices), [this](std::string vendor) { providerDialog(vendor); }, addConnection);
        }, 1, "add");
        modelsPage(x, y, w);
    } else if (page == 4)
        generatePage(x, 76, w);
    else
        settings(x, 76, w);
}

void App::overview(float x, float start, float w) {
    beginScroll(box(x, start, w, height - start - 18));
    float y = start - scroll;
    int detected = 0;
    for (auto &a : agents)
        if (a.value("detected", false))
            ++detected;
    rect(box(x, y, w, 78), 0xF6F9FD);
    const std::string labels[] = {"Skill 总数", "已发现 Agent", "模型连接", "本地数据"};
    const std::string values[] = {std::to_string(stats["total"].get<int>()),
                                  std::to_string(detected) + " 个",
                                  std::to_string(providers.size()),
                                  stats.value("storage_ready", false) ? ui_bytes(stats["data_bytes"]) : "统计中"};
    for (int i = 0; i < 4; ++i) {
        float xx = x + i * w / 4;
        if (i)
            line(xx, y + 12, xx, y + 65, LINE, 1);
        text(labels[i], box(xx + 14, y + 7, w / 4 - 28, 24), 11, MUTED);
        text(values[i], box(xx + 14, y + 32, w / 4 - 28, 36), 25, i % 2 == 0 ? BLUE : TEAL, true);
        if (i == 3) hit(box(xx, y, w / 4, 76), [this] { storageDialog(); });
    }
    y += 88;
    line(x, y, x + w, y, LINE, 1);
    y += 18;
    float left = w * .53f, right = x + left + 24, rw = w - left - 24;
    line(x + left + 8, y, x + left + 8, y + 470, LINE, 1);
    text("Agent", box(x + 8, y, 180, 28), 14, INK, true);
    button("查看全部", box(x + left - 84, y, 78, 28), [this] { navigate(2); }, 3);
    float listY = y + 38;
    for (auto &a : agents) {
        brand(a["id"], box(x + 8, listY + 9, 29, 29));
        text(a["name"], box(x + 50, listY + 2, left - 160, 43), 12, INK, true);
        bool ready = a.value("detected", false);
        rect(box(x + left - 94, listY + 21, 5, 5), ready ? GREEN : 0xBCC9D8, 2);
        text(ready ? "已发现" : "未安装", box(x + left - 80, listY + 4, 72, 40), 11,
             ready ? GREEN : MUTED);
        hit(box(x, listY, left, 49), [this, a] { agentDialog(a["id"]); });
        listY += 50;
        line(x + 8, listY, x + left, listY, LINE, 1);
    }
    text("最近 Skill", box(right, y, rw - 80, 28), 14, INK, true);
    button("查看全部", box(right + rw - 78, y, 78, 28), [this] { navigate(1); }, 3);
    float recentY = y + 38;
    for (auto &sk : recentRows) {
        auto visual = skill_visual(s(sk, "category"));
        icon(visual.icon, right + 2, recentY + 10, 21, visual.ink);
        text(sk["title"], box(right + 34, recentY, rw - 40, 28), 12, INK, true);
        text(sk["description"], box(right + 34, recentY + 26, rw - 40, 22), 11, MUTED);
        hit(box(right, recentY, rw, 56), [this, sk] { skillDialog(sk["id"]); });
        recentY += 59;
        line(right, recentY, right + rw, recentY, LINE, 1);
    }
    recentY += 20;
    text("最近动态", box(right, recentY, rw, 28), 13, INK, true);
    recentY += 32;
    int count = 0;
    for (auto &event : stats["events"]) {
        if (++count > 3)
            break;
        text(event["title"], box(right, recentY, rw - 112, 26), 11, BODY);
        text(timeText(event["created"]), box(right + rw - 112, recentY, 112, 26), 10, MUTED, false, false, 2);
        recentY += 34;
    }
    if (!count)
        text("暂无操作记录", box(right, recentY, rw, 28), 12, MUTED);
    float bottom = std::max(listY + 22, recentY + 20);
    endScroll(bottom - (start - scroll));
}
void App::skills(float x, float start, float w) {
    const char *tabs[] = {"全部", "工具库", "已发现", "收藏"};
    for (int i = 0; i < 4; ++i)
        button(
            tabs[i], box(x + i * 68, start + 48, 62, 32),
            [this, i] {
                scope = i;
                offset = 0;
                scroll = 0;
                selection.clear();
                refresh();
            },
            scope == i ? 2 : 3);
    button(
        category == "all" ? "全部分类" : category, box(x + 288, start + 48, 150, 32),
        [this] {
            std::vector<Choice> items = {{"all", "全部分类", "", ""}};
            for (auto &c : skillRows["categories"])
                items.push_back(
                    {c["category"], c["category"], std::to_string(c["count"].get<int>()) + " 个 Skill", ""});
            picker("选择分类", items, [this](std::string v) {
                category = v;
                offset = 0;
                scroll = 0;
                refresh();
            });
        },
        5, "down");
    const std::map<std::string, std::string> sortNames = {{"favorites", "收藏优先"}, {"recent", "最近更新"},
                                                        {"name", "按名称排序"}, {"category", "按分类排序"}};
    auto sortAnchor = box(x + w - 168, start + 48, 168, 32);
    button(sortNames.at(skillSort), sortAnchor, [this, sortAnchor] {
        popup({{"favorites", "收藏优先", "", ""}, {"recent", "最近更新", "", ""},
               {"name", "按名称排序", "", ""}, {"category", "按分类排序", "", ""}},
              [this](std::string sort) {
                  skillSort = sort;
                  store.setting("skill_sort", sort);
                  offset = 0;
                  scroll = 0;
                  selection.clear();
                  refresh();
              }, sortAnchor);
    }, 5, "down");
    float top = start + 94;
    line(x, top, x + w, top, LINE, 1);
    beginScroll(box(x, top, w, height - top - 86));
    float y = top - scroll;
    for (auto &sk : skillRows["items"]) {
        bool selected = selection == s(sk, "id");
        if (selected) {
            rect(box(x, y, w, 74), 0xEDF4FF);
            rect(box(x, y + 12, 3, 50), BLUE, 1);
        }
        auto visual = skill_visual(s(sk, "category"));
        icon(visual.icon, x + 16, y + 24, 24, visual.ink);
        text(sk["title"], box(x + 60, y + 10, w - 352, 28), 14, INK, true);
        text(sk["description"], box(x + 60, y + 38, w - 352, 24), 12, MUTED);
        text(s(sk, "category") + " · " + (sk["managed"] != 0 ? "工具库" : "外部只读") +
                 (sk["enabled"] == 0 ? " · 已停用" : ""),
             box(x + w - 275, y + 26, 150, 24), 11, MUTED);
        hit(box(x, y, w - 112, 74), [this, sk] {
            selection = sk["id"];
            invalidate();
        });
        button(
            "", box(x + w - 104, y + 25, 32, 32),
            [this, sk] {
                store.toggle(sk["id"], "favorite", sk["favorite"] == 0);
                refresh();
            },
            sk["favorite"] != 0 ? 2 : 3, sk["favorite"] != 0 ? "star-fill" : "star");
        button("打开", box(x + w - 65, y + 25, 50, 32), [this, sk] { skillDialog(sk["id"]); }, 3);
        y += 74;
        line(x + 12, y, x + w, y, LINE, 1);
    }
    if (skillRows["items"].empty()) {
        icon("skills", x + w / 2 - 15, top + 41, 30, MUTED);
        text("没有匹配的 Skill", box(x + 20, top + 89, w - 40, 30), 16, INK, true, false, 1);
        text("尝试扫描本机、导入文件夹，或创建新 Skill。", box(x + 20, top + 124, w - 40, 30), 12, MUTED,
             false, false, 1);
    }
    endScroll(y - (top - scroll));
    float fy = height - 68;
    int total = skillRows["total"];
    line(x, fy - 12, x + w, fy - 12, LINE, 1);
    text("共 " + std::to_string(total) + " 项  第 " + std::to_string(offset / 50 + 1) + " 页  共 " +
             std::to_string(std::max(1, (total + 49) / 50)) + " 页",
         box(x, fy, 200, 34), 11, MUTED);
    button(
        "", box(x + 206, fy, 32, 32),
        [this] {
            offset = std::max(0, offset - 50);
            scroll = 0;
            selection.clear();
            refresh();
        },
        0, "prev", offset > 0);
    button(
        "", box(x + 246, fy, 32, 32),
        [this] {
            offset += 50;
            scroll = 0;
            selection.clear();
            refresh();
        },
        0, "next", offset + 50 < total);
    button(
        "导出", box(x + w - 280, fy, 80, 34), [this] { exportSkill(selection); }, 0, "", !selection.empty());
    button(
        "部署", box(x + w - 188, fy, 80, 34), [this] { deployDialog(selection); }, 0, "", !selection.empty());
    button(
        "编辑", box(x + w - 96, fy, 96, 34), [this] { skillDialog(selection); }, 1, "", !selection.empty());
}
void App::agentsPage(float x, float start, float w) {
    button(
        detectedOnly ? "仅显示已检测" : "显示全部", box(x, start, 130, 36),
        [this] {
            detectedOnly = !detectedOnly;
            scroll = 0;
            invalidate();
        },
        detectedOnly ? 2 : 0);
    text(std::to_string(agents.size()) + " 个适配器", box(x + 146, start, 160, 36), 12, MUTED);
    float top = start + 52, y = top - scroll;
    line(x, top, x + w, top, LINE, 1);
    beginScroll(box(x, top, w, height - top - 24));
    int n = 0;
    for (auto &a : agents) {
        if (detectedOnly && !a["detected"].get<bool>())
            continue;
        if (!agentQuery.empty() &&
            fold(s(a, "name") + s(a, "vendor")).find(fold(agentQuery)) == std::string::npos)
            continue;
        if (expandedAgent == a["id"].get<std::string>())
            rect(box(x, y, w, 88), 0xF5F8FC);
        brand(a["id"], box(x + 12, y + 24, 32, 32));
        auto health = a["installation"].value("compatibility", J::object());
        text(a["name"], box(x + 60, y + 13, 230, 28), 14, INK, true);
        text(a["status"], box(x + 60, y + 43, 230, 23), 11,
             !health.value("message", "").empty() ? RED
             : a["detected"].get<bool>()          ? GREEN
                                                  : MUTED);
        bool retainedOnly = !a["detected"].get<bool>() && a.value("retained_data", false);
        text(retainedOnly                    ? "已保留本地数据"
             : a["native_apply"].get<bool>() ? "配置预览 · 备份 · 应用"
             : s(a, "skills").empty()        ? "官方导入 / 设置"
                                             : "原生 Skill 目录",
             box(x + 300, y + 15, w - 580, 24), 11, BODY);
        text(!health.value("message", "").empty() ? health.value("message", "")
             : retainedOnly                       ? "用户配置与 Skill 可在重新安装后继续使用"
             : s(a, "skill_path").empty()         ? s(a, "note")
                                                  : s(a, "skill_path"),
             box(x + 300, y + 44, w - 580, 25), 11, MUTED, false, false, 0,
             health.value("message", "").empty() && !s(a, "skill_path").empty());
        button(
            expandedAgent == a["id"].get<std::string>() ? "收起" : "管理", box(x + w - 94, y + 27, 72, 42),
            [this, a] { agentDialog(a["id"]); }, 0);
        auto install = a["installation"];
        bool installing = installingAgent == a["id"].get<std::string>() && busy();
        button(
            installing ? (cancellingInstall ? "取消中" : "取消") : "安装", box(x + w - 246, y + 27, 64, 42),
            [this, a] { installationAction(a["id"]); }, 2, "",
            installing ? !cancellingInstall
                       : !busy() && !install.value("pending", false) &&
                             (install.value("repairable", false) || install.value("can_add_variant", false)));
        button(
            !install.value("installed", false) && install.value("user_data_removable", false) ? "清理"
                                                                                              : "卸载",
            box(x + w - 170, y + 27, 64, 42), [this, a] { installationAction(a["id"], true); }, 0, "",
            !busy() && install.value("can_uninstall", false));
        y += 88;
        if (expandedAgent == a["id"].get<std::string>())
            y += agentPanel(x, y, w);
        line(x, y, x + w, y, LINE, 1);
        ++n;
    }
    if (!n)
        text("没有匹配的 Agent", box(x, top + 40, w, 50), 14, MUTED, false, false, 1);
    endScroll(y - (top - scroll));
}
float App::agentPanel(float x, float start, float w) {
    auto a = adapters.item(expandedAgent);
    J installed = J::object();
    for (auto &agent : agents)
        if (agent["id"] == expandedAgent) {
            a = agent;
            installed = agent["installation"];
            break;
        }
    auto capability = adapters.capabilities(expandedAgent);
    auto configured = agentState.value("models", J::array());
    agentConfiguredOffset =
        std::clamp(agentConfiguredOffset, 0, std::max(0, ((int)configured.size() - 1) / 6 * 6));
    struct ProgramRow {
        std::string label, value, kind;
    };
    std::vector<ProgramRow> paths;
    if (expandedAgent == "roo") {
        paths.push_back({"宿主编辑器", installed.value("host_executable", ""), "host"});
        paths.push_back({"Roo Code 扩展", installed.value("extension", ""), "extension"});
    } else {
        for (auto &choice : installed.value("install_choices", J::array())) {
            if (choice["id"] == "cli")
                paths.push_back({"CLI 命令行", a.value("executable", ""), "cli"});
            if (choice["id"] == "desktop")
                paths.push_back({"桌面程序", a.value("desktop_executable", ""), "desktop"});
        }
    }
    auto health = installed.value("compatibility", J::object());
    auto desktopHealth = installed.value("desktop_compatibility", J::object());
    if (health.value("message", "").empty() && !desktopHealth.value("message", "").empty())
        health = desktopHealth;
    bool unhealthy = !health.value("message", "").empty();
    line(x, start, x + w, start, LINE, 1);
    for (int i = 0; i < 2; ++i) {
        auto r = box(x + 20 + i * 116.f, start + 10, 104, 34);
        button(i == 0 ? "模型配置" : "程序位置", r, [this, i] {
            agentPrograms = i == 1;
            agentPreview = J();
            invalidate();
        }, 3);
        if (agentPrograms == (i == 1))
            line(r.left + 12, r.bottom + 2, r.right - 12, r.bottom + 2, BLUE, 2);
    }
    auto docs = a["docs"].get<std::string>();
    button("官方文档", box(x + w - 118, start + 10, 98, 34), [this, docs] { browse(docs); }, 3);
    float y = start + 60;
    if (agentPrograms) {
    for (auto &row : paths) {
        text(row.label, box(x + 20, y, w - 250, 20), 11, MUTED);
        auto missing = row.kind == "extension" ? "尚未安装扩展"
                       : row.kind == "host"    ? "未找到 VS Code 命令"
                                               : "尚未安装";
        text(row.value.empty() ? missing : row.value, box(x + 20, y + 22, w - 255, 24), 12,
             row.value.empty() ? MUTED : BODY, false, false, 0, !row.value.empty());
        if (row.kind == "cli") {
            if (!row.value.empty())
                button(
                    "启动 CLI", box(x + w - 220, y + 5, 92, 38),
                    [this] { notice(adapters.launch(expandedAgent)); }, 2, "",
                    health.value("compatible", false));
        } else if (row.kind != "host" && !row.value.empty())
            button(
                row.kind == "extension" ? "打开目录" : "打开应用", box(x + w - 220, y + 5, 92, 38),
                [this, row] {
                    if (row.kind == "desktop") {
                        auto executable = path(row.value);
                        if (!allowed_agent_path(executable))
                            throw std::runtime_error("检测到测试文件，请重新检测并安装正式版本");
                        auto compatibility = binary_compatibility(executable, windows_platform());
                        if (!compatibility.value("compatible", false))
                            throw std::runtime_error(compatibility.value("message", "桌面启动文件不兼容"));
                    }
                    browse(row.value);
                },
                2);
        if (row.kind != "host")
            button(
                row.kind == "extension" ? "定位扩展" : "定位程序", box(x + w - 116, y + 5, 96, 38),
                [this] { locateAgent(expandedAgent); }, 0);
        y += 60;
    }
    if (unhealthy) {
        text(health.value("message", ""), box(x + 20, y, w - 40, 48), 11, RED, false, true);
        y += 56;
    }
    auto skillPath = a.value("skill_path", "");
    if (!skillPath.empty()) {
        text("Skill 目录", box(x + 20, y, w - 150, 22), 11, MUTED);
        text(skillPath, box(x + 20, y + 24, w - 150, 26), 12, BODY, false, false, 0, true);
        button("打开目录", box(x + w - 120, y + 10, 100, 36), [this, skillPath] { browse(skillPath); }, 0);
        y += 62;
    }
    auto sources = agentState.value("sources", J::array());
    for (auto &source : sources) {
        text("模型配置文件", box(x + 20, y, w - 160, 22), 11, MUTED);
        text(source, box(x + 20, y + 22, w - 160, 26), 11, BODY, false, false, 0, true);
        button("打开目录", box(x + w - 120, y + 8, 100, 36), [this, source] { browse(display_path(path(source).parent_path())); }, 0);
        y += 58;
    }
    return y + 12 - start;
    }
    auto warnings = agentState.value("warnings", J::array());
    int last = std::min((int)configured.size(), agentConfiguredOffset + 6);
    bool editable = capability.value("configure", false) || capability.value("default", false);
    button("刷新配置", box(x + w - 120, y, 100, 34), [this] { loadAgentState(expandedAgent); }, 0, "scan");
    text(capability.value("note", ""), box(x + 20, y, w - 160, 44), 11, MUTED, false, true);
    y += 56;
    if (!configured.empty()) {
        rect(box(x + 20, y, w - 40, 30), 0xF4F7FB);
        text("模型", box(x + 32, y, w - 400, 30), 11, MUTED);
        text("用途与服务", box(x + w - 340, y, 200, 30), 11, MUTED);
        y += 30;
    }
    if (configured.empty() && editable) {
        text(agentState.value("loading", false) ? "正在读取配置…" : "尚无已配置的模型",
             box(x + 20, y, w - 40, 30), 12, MUTED);
        y += 40;
    }
    for (int i = agentConfiguredOffset; i < last; ++i) {
        auto row = configured[i];
        line(x + 20, y, x + w - 20, y, LINE, 1);
        text(row["id"], box(x + 32, y + 9, w - 380, 28), 13, INK, true, false, 0, true);
        text(row["role"].get<std::string>() + " · " + row["provider"].get<std::string>(),
             box(x + w - 340, y + 10, 200, 26), 10, BLUE, false, false, 2);
        if (capability.value("default", false))
            button(
                "设为默认", box(x + w - 122, y + 8, 102, 34),
                [this, row] {
                    agentPreview = adapters.preview_default(
                        expandedAgent, row.value("selection", row["id"].get<std::string>()));
                    invalidate();
                },
                0);
        y += 46;
    }
    if (configured.size() > 6) {
        button(
            "上一页", box(x + 20, y, 82, 32),
            [this] {
                agentConfiguredOffset -= 6;
                invalidate();
            },
            0, "", agentConfiguredOffset > 0);
        button(
            "下一页", box(x + 112, y, 82, 32),
            [this] {
                agentConfiguredOffset += 6;
                invalidate();
            },
            0, "", last < (int)configured.size());
        y += 40;
    }
    for (auto &warning : warnings) {
        text(warning, box(x + 20, y, w - 40, 38), 11, BODY, false, true);
        y += 44;
    }
    if (editable) {
        line(x + 20, y, x + w - 20, y, LINE, 1);
        y += 16;
    }
    if (capability.value("configure", false)) {
        std::vector<Choice> candidates;
        std::string selectedName = "选择连接与默认模型";
        J selected;
        for (auto &p : providers) {
            auto protocols = a["protocols"];
            if (!protocols.empty() &&
                std::find(protocols.begin(), protocols.end(), p["protocol"]) == protocols.end())
                continue;
            for (auto &model : p.value("models", J::array())) {
                auto value = J::array({p["id"], model}).dump();
                candidates.push_back({value, model,
                                      p["name"].get<std::string>() + " · " + p["protocol"].get<std::string>(),
                                      p["vendor"], true});
                if (p["id"] == agentProvider && model == agentModel)
                    selectedName = p["name"].get<std::string>() + " · " + model.get<std::string>();
            }
        }
        if (candidates.empty()) {
            text("尚未添加兼容的模型连接", box(x + 20, y, w - 165, 40), 12, MUTED);
            button("添加连接", box(x + w - 124, y, 104, 40), [this] { navigate(3); }, 2);
        } else {
            button(
                selectedName, box(x + 20, y, w - 160, 40),
                [this, candidates] {
                    picker("模型连接", candidates, [this](std::string value) {
                        auto choice = J::parse(value);
                        agentProvider = choice[0];
                        agentModel = choice[1];
                        agentPreview = J();
                        invalidate();
                    });
                },
                5, "down");
            button(
                "预览配置", box(x + w - 128, y, 108, 40),
                [this] {
                    agentPreview = adapters.preview(expandedAgent, agentProvider, agentModel);
                    invalidate();
                },
                1, "", !agentProvider.empty());
        }
        y += 52;
    } else if (capability.value("default", false)) {
        edit(102, box(x + 20, y, w - 160, 40), agentDefaultInput, false, false, false,
             "输入原工具支持的模型 ID");
        button(
            "预览默认项", box(x + w - 128, y, 108, 40),
            [this] {
                agentPreview = adapters.preview_default(expandedAgent, value(102));
                invalidate();
            },
            1);
        y += 52;
    }
    if (agentPreview.is_object() && agentPreview.contains("content")) {
        text(agentPreview["note"], box(x + 20, y, w - 40, 62), 11, BODY, false, true);
        y += 72;
        text(agentPreview["path"], box(x + 20, y, w - 40, 24), 11, MUTED, false, false, 0, true);
        y += 34;
        auto textContent = wide(agentPreview["content"]);
        if (textContent.size() > 2400) {
            textContent.resize(2400);
            textContent += L"\n…复制参数可查看完整内容";
        }
        rect(box(x + 20, y, w - 40, 220), WHITE, 10, LINE);
        text(utf8(textContent), box(x + 34, y + 10, w - 68, 200), 11, BODY, false, true);
        y += 232;
        button("复制参数", box(x + 20, y, 112, 34), [this] { clipboard(agentPreview["content"]); }, 0);
        if (agentPreview["can_apply"].get<bool>())
            button(
                "备份并应用", box(x + 144, y, 128, 34),
                [this] {
                    adapters.apply(agentPreview["ticket"]);
                    agentPreview = J();
                    loadAgentState(expandedAgent);
                    refresh();
                    notice("配置已备份并应用");
                },
                1);
        y += 48;
    }
    return y + 12 - start;
}

void App::modelsPage(float x, float start, float w) {
    text(std::to_string(providers.size()) + " 个连接", box(x, start, 180, 36), 12, MUTED);
    float top = start + 52, y = top - scroll;
    beginScroll(box(x, top, w, height - top - 18));
    text("我的连接", box(x + 8, y + 2, 180, 30), 13, INK, true);
    text("点击默认模型即可切换", box(x + 210, y + 2, w - 220, 30), 11, MUTED, false, false, 2);
    y += 38;
    line(x, y, x + w, y, LINE, 1);
    int count = 0;
    for (auto &p : providers) {
        if (!modelQuery.empty() &&
            fold(s(p, "name") + s(p, "vendor") + p.value("models", J::array()).dump())
                    .find(fold(modelQuery)) == std::string::npos)
            continue;
        brand(p["vendor"], box(x + 8, y + 24, 30, 30));
        float labelWidth = std::min(245.f, w - 580);
        text(p["name"], box(x + 52, y + 10, labelWidth, 26), 13, INK, true);
        text(p.value("model", "").empty() ? "选择默认模型" : p["model"].get<std::string>(),
             box(x + 52, y + 38, labelWidth - 24, 26), 11, BLUE, false, false, 0, true);
        icon("down", x + 52 + labelWidth - 18, y + 44, 13, BLUE);
        auto anchor = box(x + 48, y + 37, labelWidth + 8, 28);
        hit(anchor, [this, p, anchor] {
            std::vector<Choice> items;
            for (auto &id : p.value("models", J::array()))
                items.push_back({id, id, id == p["model"] ? "当前默认模型" : "设为连接默认模型", "", true});
            if (items.empty()) {
                providerDialog(p["vendor"], p["id"]);
                return;
            }
            popup(std::move(items), [this, p](std::string id) {
                models.select_default(p["id"], id);
                refresh();
                notice("连接默认模型已切换  已有 Agent 配置保持不变");
            }, anchor);
        }, !busy());
        float meta = x + labelWidth + 72;
        text(s(p, "protocol") + "  " + std::to_string(p.value("models", J::array()).size()) + " 个模型",
             box(meta, y + 12, w - labelWidth - 400, 24), 11, MUTED);
        text(s(p, "status") == "connected" ? "可用 " + std::to_string(p.value("latency", 0)) + " ms" : "未测试",
             box(meta, y + 39, w - labelWidth - 400, 24), 11,
             s(p, "status") == "connected" ? GREEN : MUTED);
        button("测试", box(x + w - 274, y + 24, 58, 34), [this, p] {
            job([this, p] { return models.test(p["id"]); }, [this](J result) {
                refresh();
                notice("连接成功 " + std::to_string(result["latency"].get<int>()) + " ms");
            }, "测试模型连接");
        }, 2, "", !busy());
        button("复制", box(x + w - 208, y + 24, 58, 34), [this, p] {
            auto copy = models.duplicate(p["id"]);
            refresh();
            providerDialog(copy["vendor"], copy["id"]);
            notice("已复制连接配置  请为副本设置凭据");
        }, 3);
        button("编辑", box(x + w - 142, y + 24, 58, 34), [this, p] {
            providerDialog(p["vendor"], p["id"]);
        }, 0);
        button("删除", box(x + w - 76, y + 24, 58, 34), [this, p] {
            if (confirm("删除模型连接", "删除此连接和本工具保存的密钥  已有 Agent 配置不会自动更改")) {
                models.remove(p["id"]);
                refresh();
            }
        }, 4);
        y += 82;
        line(x, y, x + w, y, LINE, 1);
        ++count;
    }
    if (!count) {
        text("添加连接后即可生成 Skill 和配置 Agent", box(x + 8, y + 8, w - 16, 50), 12, MUTED);
        y += 64;
    }
    y += 24;
    text("服务商", box(x + 8, y, w, 30), 13, INK, true);
    y += 38;
    float rowStart = y, half = w / 2;
    int index = 0;
    for (auto &p : presets) {
        if (p["id"] == "custom" || (!modelQuery.empty() &&
            fold(s(p, "name") + s(p, "id")).find(fold(modelQuery)) == std::string::npos))
            continue;
        float xx = x + index % 2 * half, yy = rowStart + index / 2 * 58;
        brand(p["id"], box(xx + 8, yy + 15, 28, 28));
        text(p["name"], box(xx + 50, yy + 7, half - 120, 27), 12, INK, true);
        text(p["protocol"], box(xx + 50, yy + 30, half - 90, 20), 10, MUTED);
        icon("add", xx + half - 30, yy + 20, 17, BLUE);
        line(xx, yy + 58, xx + half, yy + 58, LINE, 1);
        hit(box(xx, yy, half, 58), [this, p] { providerDialog(p["id"]); });
        ++index;
    }
    float rowsHeight = ((index + 1) / 2) * 58.f;
    if (index > 1)
        line(x + half, rowStart, x + half, rowStart + rowsHeight, LINE, 1);
    y += rowsHeight + 18;
    endScroll(y - (top - scroll));
}
void App::generationMenu() {
    popup({{"improve", "完善当前草稿", "补充步骤、输出、验证和示例", ""},
           {"quality", "质量检查", "不调用模型", ""},
           {"options", "生成设置", "语言、深度与补充要求", ""},
           {"restore", "恢复上一版", "保留当前内容以便切回", ""}},
          [this](std::string action) {
              if (action == "improve")
                  runGenerate(true);
              else if (action == "quality")
                  qualityDialog();
              else if (action == "options")
                  generationSettings();
              else {
                  auto previous = store.setting("generator_previous");
                  if (!previous.is_string() || previous.get<std::string>().empty())
                      throw std::runtime_error("还没有上一版草稿");
                  auto current = value(111);
                  draft = previous;
                  store.setting("generator_previous", current);
                  value(111, draft);
                  changed(111);
                  notice("已恢复上一版草稿");
              }
          });
}
void App::generatePage(float x, float start, float w) {
    float left = std::max(310.f, w * .39f), gap = 0, right = x + left;
    line(right, start, right, height - 24, LINE, 1);
    line(x, height - 82, x + w, height - 82, LINE, 1);
    std::string name = "选择模型连接";
    for (auto &p : providers)
        if (p["id"] == genProvider)
            name = s(p, "name") + " · " + s(p, "model");
    button(
        name, box(x + 18, start + 18, left - 36, 36),
        [this] {
            std::vector<Choice> options;
            for (auto &p : providers)
                options.push_back({p["id"], p["name"], p["model"], p["vendor"]});
            if (options.empty()) {
                navigate(3);
                notice("请先添加模型连接");
                return;
            }
            popup(std::move(options), [this](std::string id) {
                genProvider = id;
                changed(110);
                invalidate();
            });
        },
        5, "down", !busy());
    edit(110, box(x + 18, start + 70, left - 36, height - start - 158), prompt, true, false, false,
         "描述这个 Skill 要完成什么、需要哪些输入、期望怎样的输出。");
    button(
        "生成 Skill", box(x + 18, height - 70, left - 36, 38), [this] { runGenerate(); }, 1, "generate",
        !busy() && !genProvider.empty());
    text("Skill 草稿", box(right + 18, start + 14, w - left - gap - 130, 32), 14, INK, true);
    button("更多", box(x + w - 90, start + 16, 72, 29), [this] { generationMenu(); }, 3, "", !busy());
    Rect preview = box(right + 18, start + 58, w - left - gap - 36, height - start - 146);
    if (busy()) {
        if (edits.count(111))
            ShowWindow(edits[111], SW_HIDE);
        activity(preview);
    } else
        edit(111, preview, draft, true);
    button(
        "保存 Skill", box(x + w - 146, height - 70, 128, 38),
        [this] {
            draft = value(111);
            store.save({{"content", draft}, {"source", "LLM 生成"}});
            refresh();
            notice("Skill 已保存，可直接部署");
        },
        1, "", !busy());
}
void App::settings(float x, float start, float w) {
    beginScroll(box(x, start, w, height - start - 24));
    float y = start - scroll;
    const float labelX = x + 12, valueX = x + 140;
    auto section = [&](const std::string &name) {
        text(name, box(labelX, y, w - 24, 28), 13, INK, true);
        y += 30;
        line(x, y, x + w, y, LINE, 1);
    };
    section("工作与部署");
    text("项目目录", box(labelX, y + 15, 112, 26), 12, BODY);
    text(projectPath.empty() ? "未选择项目" : projectPath,
         box(valueX, y + 10, w - 428, 38), 12, projectPath.empty() ? MUTED : INK,
         false, true, 0, !projectPath.empty());
    text(projectPath.empty() ? "当前使用用户级工作范围" : "项目 Skill 扫描与部署使用此目录",
         box(valueX, y + 48, w - 428, 22), 11, MUTED);
    button("选择项目", box(x + w - 274, y + 19, 98, 36), [this] {
        auto dir = choose(true);
        if (!dir.empty()) {
            store.setting("project", pathstr(dir));
            refresh();
            notice("项目目录已保存");
        }
    }, 2, "folder");
    button("打开", box(x + w - 166, y + 19, 70, 36), [this] { browse(projectPath); },
           0, "", !projectPath.empty());
    button("清除", box(x + w - 86, y + 19, 74, 36), [this] {
        store.setting("project", "");
        store.setting("deploy_scope", "user");
        refresh();
        notice("已切换到用户级工作范围");
    }, 3, "", !projectPath.empty());
    y += 76;
    line(valueX, y, x + w, y, LINE, 1);

    auto aid = store.setting("deploy_agent");
    std::string name = "Codex";
    if (aid.is_string() && !aid.get<std::string>().empty()) {
        try { name = adapters.item(aid)["name"]; } catch (...) { name = "选择 Agent"; }
    }
    auto scope = store.setting("deploy_scope");
    bool projectScope = scope.is_string() ? scope == "project" && !projectPath.empty() : !projectPath.empty();
    text("部署偏好", box(labelX, y + 16, 112, 26), 12, BODY);
    float agentWidth = std::min(240.f, w - 430);
    auto agentAnchor = box(valueX, y + 14, agentWidth, 36);
    button(name, agentAnchor, [this, agentAnchor] {
        std::vector<Choice> options;
        for (auto &agent : agents)
            options.push_back({agent["id"], agent["name"], "", agent["id"]});
        popup(std::move(options), [this](std::string id) {
            store.setting("deploy_agent", id);
            invalidate();
            notice("部署 Agent 偏好已保存");
        }, agentAnchor);
    }, 5, "down");
    auto scopeAnchor = box(valueX + agentWidth + 12, y + 14, 128, 36);
    button(projectScope ? "项目级" : "用户级", scopeAnchor, [this, scopeAnchor] {
        popup({{"user", "用户级", "所有项目可用", ""},
               {"project", "项目级", "仅当前项目使用", ""}}, [this](std::string scope) {
            store.setting("deploy_scope", scope);
            invalidate();
            notice("部署范围偏好已保存");
        }, scopeAnchor);
    }, 5, "down", !projectPath.empty());
    button("重置", box(x + w - 86, y + 14, 74, 36), [this] {
        store.setting("deploy_agent", "codex");
        store.setting("deploy_scope", "user");
        invalidate();
        notice("部署偏好已重置为 Codex 用户级");
    }, 3);
    text("仅作为下次部署的初始选择", box(valueX, y + 53, w - 164, 22), 11, MUTED);
    y += 82;

    section("本地数据");
    text("存储位置", box(labelX, y + 14, 112, 26), 12, BODY);
    text(display_path(store.root), box(valueX, y + 10, w - 360, 46), 12, INK, false, true, 0, true);
    button("打开目录", box(x + w - 196, y + 15, 100, 36), [this] { browse(pathstr(store.root)); }, 0, "folder");
    button("复制", box(x + w - 86, y + 15, 74, 36), [this] { clipboard(display_path(store.root)); }, 3);
    y += 64;
    line(valueX, y, x + w, y, LINE, 1);
    text("数据状态", box(labelX, y + 14, 112, 26), 12, BODY);
    text("占用 " + ui_bytes(stats["data_bytes"]) + "    去重节省 " + ui_bytes(stats["saved_bytes"]),
         box(valueX, y + 10, 290, 28), 12, INK);
    text(stats["last_scan"].is_number() ? "最近扫描 " + timeText(stats["last_scan"]) : "尚未扫描本机 Skill",
         box(valueX + 300, y + 10, w - 452, 28), 11, MUTED, false, false, 2);
    text("密钥由当前 Windows 用户加密保存", box(valueX, y + 40, w - 430, 22), 11, MUTED);
    button("占用明细", box(x + w - 212, y + 36, 96, 32), [this] { storageDialog(); }, 3);
    button("整理空间", box(x + w - 108, y + 36, 96, 32), [this] {
        cancelJob = {};
        job([this] { return store.compact(); }, [this](J result) {
            refresh();
            notice(result.value("checkpointed", false) ? "空间已整理  回收 " + ui_bytes(result["reclaimed"])
                                                     : "已整理数据库  日志正被其他窗口使用稍后自动回收");
        }, "整理本地空间");
    }, 2, "", !busy());
    y += 72;

    text("配置备份", box(labelX, y, 130, 28), 13, INK, true);
    text("最近 " + std::to_string(backupRows.size()) + " 份", box(x + w - 130, y, 118, 28), 11, MUTED, false, false, 2);
    y += 28;
    text("应用配置前自动备份  恢复时检查外部修改", box(labelX, y, w - 24, 24), 11, MUTED);
    y += 28;
    line(x, y, x + w, y, LINE, 1);
    if (backupRows.empty()) {
        icon("folder", labelX + 2, y + 14, 20, MUTED);
        text("暂无备份", box(labelX + 32, y + 5, 110, 28), 12, BODY);
        text("应用 Agent 模型配置后会自动保存在这里", box(labelX + 142, y + 5, w - 166, 28), 11, MUTED);
        y += 48;
    }
    for (auto &b : backupRows) {
        std::string when = "";
        try {
            auto id = b["id"].get<std::string>();
            auto at = id.find('-');
            if (at != std::string::npos)
                when = timeText(std::stoull(id.substr(0, at)) / 1000000.0);
        } catch (...) {}
        text(display_path(path(b["path"]).filename()), box(labelX, y + 5, w - 310, 26), 12, INK, true, false, 0, true);
        text(b["path"], box(labelX, y + 30, w - 128, 23), 11, MUTED, false, false, 0, true);
        text(when, box(x + w - 284, y + 5, 180, 26), 11, MUTED, false, false, 2);
        button("恢复", box(x + w - 86, y + 11, 74, 34), [this, b] {
            if (confirm("恢复配置", "恢复备份中的配置 若应用后存在外部修改将停止恢复")) {
                adapters.restore(b["id"]);
                refresh();
                notice("已恢复原配置");
            }
        }, 0);
        y += 62;
        line(x, y, x + w, y, LINE, 1);
    }
    y += 16;
    text("快捷键", box(labelX, y, 112, 26), 11, MUTED);
    text("Ctrl K 或 Ctrl F  搜索    Ctrl 1 到 6  切换页面    F5  刷新",
         box(valueX, y, w - 164, 26), 11, MUTED);
    y += 36;
    endScroll(y - (start - scroll));
}
void App::changed(int id) {
    if (id == 102) {
        agentDefaultInput = value(102);
        return;
    }
    if (id == 110 || id == 111) {
        SetTimer(hwnd, 7, 800, nullptr);
        return;
    }
    if (id == -3) {
        prompt = value(110);
        draft = value(111);
        store.setting("generator", {{"prompt", prompt}, {"draft", draft}, {"provider", genProvider}});
        return;
    }
    if (id == 90) {
        SetTimer(hwnd, 6, 120, nullptr);
        return;
    }
    if (id == -2) {
        if (page >= 1 && page <= 3) {
            auto next = trim(value(90));
            if (page == 1) {
                query = next;
                offset = 0;
                selection.clear();
                skillRows = store.list(query, scope == 1 ? "managed" : scope == 2 ? "external" :
                                              scope == 3 ? "favorites" : "all", category, 50, 0, skillSort);
            } else if (page == 2)
                agentQuery = next;
            else
                modelQuery = next;
            scroll = 0;
            invalidate();
            return;
        }
        auto next = trim(value(90));
        if (globalQuery.empty() && !next.empty() && page == 4) {
            prompt = value(110);
            draft = value(111);
        }
        globalQuery = next;
        scroll = 0;
        if (!globalQuery.empty()) {
            for (auto &[key, control] : edits)
                if (key != 90)
                    ShowWindow(control, SW_HIDE);
            globalSkills = store.list(globalQuery, "all", "all", 50)["items"];
        }
        invalidate();
        return;
    }

    if (id == 100) {
        SetTimer(hwnd, 4, 160, nullptr);
        return;
    }
    if (id == -1) {
        auto v = value(100);
        if (page == 1) {
            query = v;
            offset = 0;
            selection.clear();
            skillRows = store.list(query,
                                   scope == 1   ? "managed"
                                   : scope == 2 ? "external"
                                   : scope == 3 ? "favorites"
                                                : "all",
                                   category, 50, offset);
        } else if (page == 2)
            agentQuery = v;
        else if (page == 3)
            modelQuery = v;
        scroll = 0;
        invalidate();
    }
}
void App::key(WPARAM w) {
    if (w == VK_ESCAPE && (!globalQuery.empty() || !trim(value(90)).empty())) {
        value(90, "");
        changed(-2);
        return;
    }
    if (w == VK_RETURN && GetFocus() == edits[90] && trim(value(90)) != globalQuery) {
        changed(-2);
        UpdateWindow(hwnd);
    }
    if (w == VK_RETURN && !globalQuery.empty() && firstSearchResult) {
        auto action = firstSearchResult;
        action();
        return;
    }

    if ((GetKeyState(VK_CONTROL) & 0x8000) && w >= '1' && w <= '6') {
        navigate(int(w - '1'));
        return;
    }
    if ((GetKeyState(VK_CONTROL) & 0x8000) && w == 'K')
        commandPalette();
    else if ((GetKeyState(VK_CONTROL) & 0x8000) && w == 'F') {
        if (edits.count(90))
            SetFocus(edits[90]);
    } else if (w == VK_F5)
        guard([this] {
            refresh();
            notice("正在后台刷新");
        });
}
bool App::beforeClose() {
    if (page == 4) {
        prompt = value(110);
        draft = value(111);
    }
    store.setting("generator", {{"prompt", prompt}, {"draft", draft}, {"provider", genProvider}});
    for (auto &d : dialogs)
        if (d->hwnd) {
            d->close();
            if (d->hwnd && !d->closing)
                return false;
        }
    return true;
}
void App::collect() {
    for (auto &dialog : dialogs) {
        auto &c = dialog->children;
        c.erase(std::remove_if(c.begin(), c.end(), [](auto &p) { return !p->hwnd; }), c.end());
    }
    dialogs.erase(std::remove_if(dialogs.begin(), dialogs.end(), [](auto &p) { return !p->hwnd; }),
                  dialogs.end());
}
void App::scan() {
    cancelJob = [this] {
        models.cancel();
        store.cancel_scan = true;
    };
    job([this] { return store.scan(adapters.roots()); },
        [this](J r) {
            refresh();
            std::ostringstream message;
            message << "扫描完成  更新 " << r["changed"] << "  未变化 " << r.value("unchanged", 0)
                    << "  移除失效索引 " << r.value("removed", 0) << "  用时 "
                    << (int)r["ms"].get<double>() << " ms";
            notice(message.str());
            if (!r["warnings"].empty()) {
                std::string details;
                for (auto &warning : r["warnings"])
                    details += warning.get<std::string>() + "\n";
                auto &f =
                    form("扫描提示", 720, 530, {{"detail", "跳过的文件", details, "", true, false, true}});
                f.actions = {{"关闭", [](Form &f) { f.close(); }, 0}};
            }
        },
        "扫描本地 Skills");
}
Form &App::form(const std::string &title, int w, int h, std::vector<Field> fields, HWND parent) {
    auto f = std::make_unique<Form>();
    f->fields = std::move(fields);
    f->cancelJob = [this] {
        models.cancel();
        store.cancel_scan = true;
    };
    auto &ref = *f;
    dialogs.push_back(std::move(f));
    ref.open(title, w, h, parent ? parent : (GetActiveWindow() ? GetActiveWindow() : hwnd), true);
    return ref;
}
void App::picker(const std::string &title, std::vector<Choice> items,
                 std::function<void(std::string)> selected, HWND parent) {
    Window *target = this;
    if (parent && parent != hwnd) {
        for (auto &dialog : dialogs)
            if (dialog->hwnd == parent) {
                target = dialog.get();
                break;
            }
    }
    target->popup(std::move(items), std::move(selected));
}
void App::commandPalette() {
    if (edits.count(90)) {
        SetFocus(edits[90]);
        SendMessageW(edits[90], EM_SETSEL, 0, -1);
    }
}
void App::searchResults(float x, float start, float w) {
    text("搜索结果", box(x, start, w, 36), 25, INK, true);
    float top = start + 58, y = top - scroll;
    firstSearchResult = {};
    beginScroll(box(x, top, w, height - top - 24));
    int count = 0;
    auto heading = [&](const std::string &label) {
        text(label, box(x, y, w, 28), 14, INK, true);
        y += 39;
    };
    auto row = [&](const std::string &name, const std::string &note, const std::string &brandName,
                   std::function<void()> action, std::function<void()> deploy = {},
                   const std::string &categoryName = "") {
        if (!firstSearchResult)
            firstSearchResult = action;
        line(x, y, x + w, y, LINE, 1);
        if (brandName.empty()) {
            auto visual = skill_visual(categoryName);
            icon(visual.icon, x + 20, y + 27, 24, visual.ink);
        } else
            brand(brandName, box(x + 15, y + 20, 37, 37));
        text(name, box(x + 68, y + 10, w - 280, 27), 14, INK, true);
        text(note, box(x + 68, y + 39, w - 280, 24), 11, MUTED);
        hit(box(x, y, w - 200, 78), action);
        button("打开", box(x + w - 92, y + 23, 72, 32), action, 0);
        if (deploy)
            button("部署", box(x + w - 177, y + 23, 72, 32), deploy, 2);
        y += 78;
        ++count;
    };
    if (!globalSkills.empty()) {
        heading("Skills · " + std::to_string(globalSkills.size()));
        for (auto &sk : globalSkills) {
            auto id = sk["id"].get<std::string>();
            row(
                sk["title"], sk["description"], "", [this, id] { skillDialog(id); },
                [this, id] { deployDialog(id); }, s(sk, "category"));
        }
    }
    auto q = fold(globalQuery);
    bool group = false;
    for (auto &a : agents) {
        if (fold(s(a, "name") + " " + s(a, "id") + " " + s(a, "vendor") + " " + s(a, "note")).find(q) ==
            std::string::npos)
            continue;
        if (!group) {
            heading("Agent");
            group = true;
        }
        auto id = s(a, "id");
        row(a["name"], a["note"], id, [this, id] { agentDialog(id); });
    }
    group = false;
    for (auto &p : providers) {
        if (fold(s(p, "name") + " " + s(p, "model") + " " + s(p, "vendor") +
                 p.value("models", J::array()).dump())
                .find(q) == std::string::npos)
            continue;
        if (!group) {
            heading("已保存的模型连接");
            group = true;
        }
        auto id = s(p, "id"), vendor = s(p, "vendor");
        row(p["name"], p["model"], vendor, [this, id, vendor] { providerDialog(vendor, id); });
    }
    group = false;
    for (auto &p : presets) {
        if (fold(s(p, "name") + " " + s(p, "id")).find(q) == std::string::npos)
            continue;
        if (!group) {
            heading("添加模型服务");
            group = true;
        }
        auto id = s(p, "id");
        row(p["name"], s(p, "base_url"), id, [this, id] { providerDialog(id); });
    }
    if (!count) {
        text("没有匹配结果", box(x, y + 30, w, 36), 17, INK, true, false, 1);
        text("尝试名称的一部分、英文名称或中文关键词。", box(x, y + 73, w, 30), 12, MUTED, false, false, 1);
        y += 165;
    }
    endScroll(y - (top - scroll));
}
void App::runGenerate(bool improve) {
    prompt = value(110);
    draft = value(111);
    if (genProvider.empty())
        throw std::runtime_error("请先选择模型连接");
    auto provider = genProvider, description = prompt;
    auto options = generationOptions;
    if (improve) {
        if (trim(draft).empty())
            throw std::runtime_error("请先生成或粘贴需要完善的草稿");
        options["existing"] = draft;
        if (trim(description).size() < 5)
            description = "保留原始用途，完善描述、工作流程、输出要求、验证和示例。";
    }
    store.setting("generator_previous", draft);
    store.setting("generator", {{"prompt", prompt}, {"draft", draft}, {"provider", genProvider}});
    job([this, provider, description, options] { return models.generate(provider, description, options); },
        [this](J r) {
            draft = r["content"];
            if (edits.count(111))
                value(111, draft);
            store.setting("generator", {{"prompt", prompt}, {"draft", draft}, {"provider", genProvider}});
            if (!r["valid"].get<bool>())
                notice("已保留草稿，格式需修正：" + s(r, "error"));
            else if (r["quality"]["suggestions"].empty())
                notice("草稿已生成，请检查内容后保存；格式与基础结构检查通过");
            else
                notice("草稿已生成 · " + std::to_string(r["quality"]["suggestions"].size()) +
                       " 项改进建议，点击“质量检查”查看");
        },
        improve ? "完善 Skill 草稿" : "生成 Skill 草稿");
}
} // namespace ad
