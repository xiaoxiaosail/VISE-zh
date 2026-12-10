#pragma once

// ============================================================================
//  VISE Menu - 简体中文本地化层 (UI i18n)
// ----------------------------------------------------------------------------
//  设计原则（务必遵守，否则会破坏启动或存档）：
//    1. 只翻译「显示文本」（label / description / 固定提示），绝不翻译
//       native 名、0xHash、JSON 键、文件名、settings 存档键。
//    2. 采用「英文原文 -> 中文译文」查表映射：查不到就原样返回英文。
//       因此任何遗漏的字符串都只是保持英文，绝不会显示空串或乱码。
//    3. 默认开启中文；设置环境变量 VISE_MENU_LANG=en 可运行时切回英文；
//       编译期定义 VISE_MENU_I18N=0 则完全编译掉翻译层（单元测试用此模式，
//       以免破坏那些断言英文 label 的既有测试）。
//    4. 本头文件不依赖 Dear ImGui，可被纯逻辑代码包含。
// ============================================================================

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#ifndef VISE_MENU_I18N
#define VISE_MENU_I18N 1
#endif

namespace vise_menu {
namespace i18n {

struct Entry {
    const char* en; // 英文原文（与源码中字面量逐字节一致）
    const char* zh; // 简体中文译文（UTF-8）
};

// 翻译表本体（纯数据，见 ui_i18n_table.inc）
inline constexpr Entry kTable[] = {
#include "ui_i18n_table.inc"
};

inline constexpr std::size_t kTableCount = sizeof(kTable) / sizeof(kTable[0]);

// ---------------------------------------------------------------------------
// 消息前缀表：Toast 提示多为「英文前缀 + 动态名字」拼接而成
// （例如 "Teleported to " + 地点名），整句查表必然落空。
// 这里按「最长前缀优先」替换开头，动态部分原样保留。
// ---------------------------------------------------------------------------
struct PrefixEntry {
    const char* en;
    const char* zh;
};

inline constexpr PrefixEntry kPrefixTable[] = {
    {"Teleported to safe sidewalk", "已传送到安全人行道"},
    {"Teleported to nearest road", "已传送到最近道路"},
    {"Teleported to ", "已传送至 "},
    {"Teleported up ", "已向上传送 "},
    {"Teleported forward ", "已向前传送 "},
    {"Teleported ", "已传送 "},
    {"Spawned Vehicle Minimap Blips ON", "载具小地图标记：开"},
    {"Spawned Vehicle Minimap Blips OFF", "载具小地图标记：关"},
    {"Spawned & entered ", "已生成并进入 "},
    {"Spawned prop: ", "已生成道具: "},
    {"Spawned bodyguard: ", "已生成保镖: "},
    {"Spawned ", "已生成 "},
    {"Deleted bookmark: ", "已删除书签: "},
    {"Deleted saved spot: ", "已删除地点: "},
    {"Deleted loadout: ", "已删除配装: "},
    {"Deleted ", "已删除 "},
    {"Equipped: ", "已装备: "},
    {"Equipped ", "已装备 "},
    {"Copied outfit from ", "已复制套装，来源: "},
    {"Morphed into ", "已变身为 "},
    {"Switched protagonist to ", "已切换主角为 "},
    {"Warped into nearest vehicle", "已跃入最近载具"},
    {"Cleared active scenario & tasks", "已清除当前场景与动作"},
    {"Restored original protagonist ped", "已恢复原始主角角色"},
    {"Restored default protagonist outfit", "已恢复主角默认套装"},
    {"Reset Gameplay Camera", "已重置游戏相机"},
    {"Prop spawn refused by engine: ", "引擎拒绝生成道具: "},
    {"Prop spawn failed: ", "道具生成失败: "},
    {"Prop spawn timed out: ", "道具生成超时: "},
    {"Ped spawn failed/timed out: ", "行人生成失败/超时: "},
    {"Engine refused ped spawn: ", "引擎拒绝生成行人: "},
    {"Model morph rejected by engine: ", "引擎拒绝模型变身: "},
    {"Ground snap failed for ", "贴地失败: "},
    {"Spawned prop (handle not captured): ", "已生成道具（未取得句柄）: "},
};
inline constexpr std::size_t kPrefixCount = sizeof(kPrefixTable) / sizeof(kPrefixTable[0]);

namespace detail {

// 渲染层发现系统缺少中文字体时会调用 disable()，
// 让界面整体退回英文，而不是显示满屏豆腐块。
inline bool& runtime_disabled() noexcept {
    static bool flag = false;
    return flag;
}

} // namespace detail

// 永久关闭本地化（运行时调用，仅由字体加载失败触发）
inline void disable() noexcept {
    detail::runtime_disabled() = true;
    // 翻译表在首次查询时会建缓存，这里不影响已生成的字符串，
    // 但之后的 make_* 调用会原样返回英文。
}

// 本地化是否生效。默认开启，VISE_MENU_LANG=en 可关闭。
[[nodiscard]] inline bool enabled() noexcept {
#if !VISE_MENU_I18N
    return false;
#else
    if (detail::runtime_disabled()) {
        return false;
    }
    static const bool on = []() noexcept {
        const char* env = std::getenv("VISE_MENU_LANG");
        if (env != nullptr && (env[0] == 'e' || env[0] == 'E' || env[0] == '0')) {
            return false;
        }
        return true;
    }();
    return on;
#endif
}

namespace detail {

// 首次使用时构建的查表（约 1.2k 项，构建耗时 < 1ms，仅发生一次）
inline const std::unordered_map<std::string_view, std::string_view>& table() {
    static const std::unordered_map<std::string_view, std::string_view> map = [] {
        std::unordered_map<std::string_view, std::string_view> out;
        out.reserve(kTableCount * 2u);
        for (std::size_t i = 0; i < kTableCount; ++i) {
            const Entry& e = kTable[i];
            if (e.en != nullptr && e.zh != nullptr && e.en[0] != '\0') {
                out.emplace(std::string_view(e.en), std::string_view(e.zh));
            }
        }
        return out;
    }();
    return map;
}

// 最小 UTF-8 解码器：把字符串中的码点追加到 out（不校验严格合法性，
// 遇到坏字节直接跳过，绝不抛异常）。
inline void append_codepoints(std::string_view s, std::vector<std::uint32_t>& out) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        std::uint32_t cp = 0;
        std::size_t n = 0;
        if (c < 0x80u) {
            cp = c;
            n = 1;
        } else if ((c & 0xE0u) == 0xC0u) {
            cp = c & 0x1Fu;
            n = 2;
        } else if ((c & 0xF0u) == 0xE0u) {
            cp = c & 0x0Fu;
            n = 3;
        } else if ((c & 0xF8u) == 0xF0u) {
            cp = c & 0x07u;
            n = 4;
        } else {
            ++i;
            continue;
        }
        if (i + n > s.size()) {
            break;
        }
        bool ok = true;
        for (std::size_t k = 1; k < n; ++k) {
            const auto cc = static_cast<unsigned char>(s[i + k]);
            if ((cc & 0xC0u) != 0x80u) {
                ok = false;
                break;
            }
            cp = (cp << 6) | (cc & 0x3Fu);
        }
        i += n;
        if (ok) {
            out.push_back(cp);
        }
    }
}

} // namespace detail

// 查表翻译：未命中返回英文原文（保证任何调用都安全）。
[[nodiscard]] inline std::string_view lookup(std::string_view en) noexcept {
    if (!enabled() || en.empty()) {
        return en;
    }
    const auto& map = detail::table();
    const auto it = map.find(en);
    return it != map.end() ? it->second : en;
}

// std::string 版本：命中则返回译文，否则原样返回（可能复用入参缓冲）。
[[nodiscard]] inline std::string tr(std::string s) {
    if (!enabled() || s.empty()) {
        return s;
    }
    const auto& map = detail::table();
    const auto it = map.find(std::string_view(s));
    if (it == map.end()) {
        return s;
    }
    return std::string(it->second);
}

// 只翻译非空字符串（用于 description 这类可能为空的字段）
[[nodiscard]] inline std::string tr_opt(std::string s) {
    return s.empty() ? s : tr(std::move(s));
}

// 用于 Toast / 状态消息：先整句查表，再按「最长前缀优先」替换开头，
// 动态部分（地点名、载具名）保持原样。
[[nodiscard]] inline std::string tr_message(std::string s) {
    if (!enabled() || s.empty()) {
        return s;
    }
    const std::string_view exact = lookup(std::string_view(s));
    if (exact.data() != s.data() || exact.size() != s.size()) {
        return std::string(exact);
    }
    for (std::size_t i = 0; i < kPrefixCount; ++i) {
        const char* en = kPrefixTable[i].en;
        const std::size_t len = std::strlen(en);
        if (s.size() >= len && s.compare(0u, len, en) == 0) {
            return std::string(kPrefixTable[i].zh) + s.substr(len);
        }
    }
    return s;
}

// 供字体图集使用：收集所有译文里实际出现的码点（去重升序）。
// 这样只栅格化真正用到的汉字，图集远小于整段 CJK 区间，
// 首帧字体构建开销可忽略，不影响游戏启动。
inline void collect_used_codepoints(std::vector<std::uint32_t>& out) {
    out.clear();
#if VISE_MENU_I18N
    out.reserve(2048u);
    for (std::size_t i = 0; i < kTableCount; ++i) {
        if (kTable[i].zh != nullptr) {
            detail::append_codepoints(std::string_view(kTable[i].zh), out);
        }
    }
    for (std::size_t i = 0; i < kPrefixCount; ++i) {
        if (kPrefixTable[i].zh != nullptr) {
            detail::append_codepoints(std::string_view(kPrefixTable[i].zh), out);
        }
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
#endif
}

} // namespace i18n
} // namespace vise_menu
