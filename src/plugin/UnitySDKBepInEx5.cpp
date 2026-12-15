// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "UnitySDKBepInEx5.h"
#include "SdkLog.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include <nlohmann/json.hpp>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace {

    namespace fs = std::filesystem;

    constexpr const char* kBridgeDirName = "DglabUnityBridge"; // 游戏内桥接目录名（BepInEx/plugins 下）
    constexpr const char* kPayloadDir = "sdk/unity-bepinex5";  // SDK 同级的载荷目录
    constexpr const char* kShimFile = "DglabUnityBridge.dll";  // 通用 BepInEx 5 插件
#if defined(_WIN32)
    constexpr const char* kReaderFile = "dglab_unity_reader.dll"; // 通用原生读取端
#elif defined(__APPLE__)
    constexpr const char* kReaderFile = "dglab_unity_reader.dylib";
#else
    constexpr const char* kReaderFile = "dglab_unity_reader.so";
#endif
    constexpr const char* kSpecFile = "bridge.json"; // 写入游戏目录的读取描述
    constexpr int kDefaultIntervalMs = 250;

    /// @brief UTF-8 文本转文件系统路径
    /// @param text UTF-8 文本
    /// @return 文件系统路径
    fs::path path_from_utf8(const std::string& text) {
#if defined(__cpp_lib_char8_t)
        return fs::path(std::u8string(text.begin(), text.end()));
#else
        return fs::u8path(text);
#endif
    }

    /// @brief 文件系统路径转 UTF-8 文本
    /// @param path 文件系统路径
    /// @return UTF-8 文本
    std::string to_utf8(const fs::path& path) {
#if defined(__cpp_lib_char8_t)
        const std::u8string text = path.u8string();
        return std::string(text.begin(), text.end());
#else
        return path.u8string();
#endif
    }

    /// @brief 写失败原因
    /// @param reason 输出缓冲，可为空
    /// @param reason_size 缓冲字节数
    /// @param text 原因文本
    void set_reason(char* reason, int reason_size, const std::string& text) {
        if (reason == nullptr || reason_size <= 0) {
            return;
        }
        std::snprintf(reason, static_cast<std::size_t>(reason_size), "%s", text.c_str());
    }

    /// @brief 取本 SDK 动态库所在目录
    /// @return 目录（UTF-8）；取不到时为空串
    std::string sdk_directory() {
#if defined(_WIN32)
        HMODULE module = nullptr;
        if (::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&sdk_directory), &module) == 0) {
            return {};
        }
        wchar_t buffer[MAX_PATH] = {};
        const DWORD length = ::GetModuleFileNameW(module, buffer, MAX_PATH);
        if (length == 0) {
            return {};
        }
        const int size = ::WideCharToMultiByte(CP_UTF8, 0, buffer, static_cast<int>(length), nullptr, 0, nullptr, nullptr);
        if (size <= 0) {
            return {};
        }
        std::string text(static_cast<std::size_t>(size), '\0');
        ::WideCharToMultiByte(CP_UTF8, 0, buffer, static_cast<int>(length), text.data(), size, nullptr, nullptr);
        return to_utf8(path_from_utf8(text).parent_path());
#else
        Dl_info info{};
        if (::dladdr(reinterpret_cast<void*>(&sdk_directory), &info) == 0 || info.dli_fname == nullptr) {
            return {};
        }
        return to_utf8(fs::path(info.dli_fname).parent_path());
#endif
    }

    /// @brief 当前平台（编译期）
    /// @return DGLAB_UNITY_PLATFORM_*
    int current_platform() {
#if defined(_WIN32)
        return DGLAB_UNITY_PLATFORM_WINDOWS;
#elif defined(__APPLE__)
        return DGLAB_UNITY_PLATFORM_MACOS;
#else
        return DGLAB_UNITY_PLATFORM_LINUX;
#endif
    }

    /// @brief 当前进程是否 ARM 架构（BepInEx 5 不支持）
    /// @return ARM 返回 true
    bool host_is_arm() {
#if defined(_M_ARM64) || defined(_M_ARM) || defined(__aarch64__) || defined(__arm__)
        return true;
#else
        return false;
#endif
    }

    /// @brief 检测游戏后端：IL2CPP 标记优先，其后 Mono 标记
    /// @param dir 游戏目录
    /// @return DGLAB_UNITY_BACKEND_*，无法判定时为 0
    int detect_backend(const fs::path& dir) {
        static const char* const il2cpp_markers[] = {
            "GameAssembly.dll",
            "GameAssembly.so",
            "GameAssembly.dylib",
            "libil2cpp.so",
        };
        for (const char* name : il2cpp_markers) {
            std::error_code ec;
            if (fs::is_regular_file(dir / name, ec) && !ec) {
                return DGLAB_UNITY_BACKEND_IL2CPP;
            }
        }
        std::error_code ec;
        if (fs::is_directory(dir / "MonoBleedingEdge", ec) && !ec) {
            return DGLAB_UNITY_BACKEND_MONO;
        }
        return 0;
    }

    /// @brief 读取 JSON 里的字符串字段
    /// @param object JSON 对象
    /// @param key 字段名
    /// @return 字符串；缺失或非字符串时为空串
    std::string json_string(const nlohmann::json& object, const char* key) {
        const auto it = object.find(key);
        if (it == object.end() || !it->is_string()) {
            return {};
        }
        return it->get<std::string>();
    }

} // namespace

extern "C" {

int dglab_unity_bepinex_check(const char* game_dir, char* reason, int reason_size) {
    set_reason(reason, reason_size, "");
    if (game_dir == nullptr || game_dir[0] == '\0') {
        set_reason(reason, reason_size, "参数无效");
        return DGLAB_UNITY_BEPINEX_ERROR_ARG;
    }
    const fs::path dir = path_from_utf8(game_dir);
    std::error_code ec;
    if (!fs::is_directory(dir, ec) || ec) {
        set_reason(reason, reason_size, "游戏目录不存在");
        return DGLAB_UNITY_BEPINEX_UNSUPPORTED;
    }
    if (host_is_arm()) {
        set_reason(reason, reason_size, "BepInEx 5 不支持 ARM 平台");
        return DGLAB_UNITY_BEPINEX_UNSUPPORTED;
    }
    if (current_platform() == DGLAB_UNITY_PLATFORM_MACOS) {
        const int backend = detect_backend(dir);
        if (backend != DGLAB_UNITY_BACKEND_MONO) {
            set_reason(reason, reason_size, "macOS 上 BepInEx 5 仅支持 Unity Mono");
            return DGLAB_UNITY_BEPINEX_UNSUPPORTED;
        }
    }
    return DGLAB_UNITY_BEPINEX_OK;
}

int dglab_unity_bepinex_installed(const char* game_dir) {
    if (game_dir == nullptr || game_dir[0] == '\0') {
        return DGLAB_UNITY_BEPINEX_ERROR_ARG;
    }
    DglabRequirementResult result{};
    const int code = dglab_check_requirements(game_dir, dglab_bepinex5_requirements(), &result);
    if (code == DGLAB_FIND_FOUND) {
        return 1;
    }
    if (code == DGLAB_FIND_NOT_FOUND) {
        return 0;
    }
    return code;
}

int dglab_unity_bepinex_deploy(const DglabUnityBepInExDeploy* request, char* reason, int reason_size) {
    set_reason(reason, reason_size, "");
    if (request == nullptr || request->game_dir == nullptr || request->game_dir[0] == '\0' || request->plugin_id == nullptr || request->plugin_id[0] == '\0' || request->port <= 0 || request->read_count < 0 || (request->read_count > 0 && request->reads == nullptr)) {
        set_reason(reason, reason_size, "部署参数无效");
        return DGLAB_UNITY_BEPINEX_ERROR_ARG;
    }
    try {
        const int check_code = dglab_unity_bepinex_check(request->game_dir, reason, reason_size);
        if (check_code != DGLAB_UNITY_BEPINEX_OK) {
            return check_code;
        }
        DglabRequirementResult requirement{};
        if (dglab_check_requirements(request->game_dir, dglab_bepinex5_requirements(), &requirement) != DGLAB_FIND_FOUND) {
            set_reason(reason, reason_size,
                requirement.detail[0] != '\0' ? std::string(requirement.detail) : std::string("未检测到 BepInEx 5"));
            return DGLAB_UNITY_BEPINEX_ERROR_REQUIRE;
        }

        // 载荷目录：与 SDK 动态库同级的 sdk/unity-bepinex5/
        const std::string sdk_dir = sdk_directory();
        if (sdk_dir.empty()) {
            set_reason(reason, reason_size, "无法定位 SDK 目录");
            return DGLAB_UNITY_BEPINEX_ERROR_PAYLOAD;
        }
        const fs::path payload = path_from_utf8(sdk_dir) / path_from_utf8(kPayloadDir);
        std::error_code ec;
        if (!fs::is_regular_file(payload / kShimFile, ec) || ec || !fs::is_regular_file(payload / kReaderFile, ec) || ec) {
            set_reason(reason, reason_size, "SDK 缺少 BepInEx 5 桥接载荷（" + to_utf8(payload) + "）");
            return DGLAB_UNITY_BEPINEX_ERROR_PAYLOAD;
        }

        const fs::path target = path_from_utf8(request->game_dir) / "BepInEx" / "plugins" / kBridgeDirName;
        fs::create_directories(target, ec);
        if (ec) {
            set_reason(reason, reason_size, "无法创建桥接目录: " + to_utf8(target));
            return DGLAB_UNITY_BEPINEX_ERROR_IO;
        }
        fs::copy_file(payload / kShimFile, target / kShimFile, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            set_reason(reason, reason_size, "复制桥接插件失败: " + to_utf8(target / kShimFile));
            return DGLAB_UNITY_BEPINEX_ERROR_IO;
        }
        fs::copy_file(payload / kReaderFile, target / kReaderFile, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            set_reason(reason, reason_size, "复制接入读取端失败: " + to_utf8(target / kReaderFile));
            return DGLAB_UNITY_BEPINEX_ERROR_IO;
        }

        // bridge.json 采用 plugins[] 条目承载同游戏的多个插件：读入现有条目（兼容旧单插件格式），
        // 按 plugin_id 替换或追加，避免后部署的插件覆盖先部署插件的读取项与端口
        nlohmann::json spec;
        spec["plugins"] = nlohmann::json::array();
        {
            std::ifstream existing(target / kSpecFile, std::ios::binary);
            if (existing.is_open()) {
                nlohmann::json old = nlohmann::json::parse(existing, nullptr, false);
                if (!old.is_discarded() && old.is_object()) {
                    if (old.contains("plugins") && old["plugins"].is_array()) {
                        for (const auto& item : old["plugins"]) {
                            if (item.is_object() && item.value("plugin_id", std::string()) != request->plugin_id) {
                                spec["plugins"].push_back(item);
                            }
                        }
                    }
                    else if (old.contains("plugin_id")) {
                        if (old.value("plugin_id", std::string()) != request->plugin_id) {
                            spec["plugins"].push_back(old);
                        }
                    }
                }
            }
        }
        nlohmann::json entry;
        entry["plugin_id"] = request->plugin_id;
        entry["port"] = request->port;
        entry["interval_ms"] = request->interval_ms > 0 ? request->interval_ms : kDefaultIntervalMs;
        entry["reads"] = nlohmann::json::array();
        for (int index = 0; index < request->read_count; ++index) {
            const DglabUnityBepInExRead& item = request->reads[index];
            if (item.member == nullptr || item.member[0] == '\0') {
                continue;
            }
            nlohmann::json read_entry;
            read_entry["key"] = item.key != nullptr ? item.key : "";
            read_entry["assembly"] = item.assembly != nullptr ? item.assembly : "";
            read_entry["class"] = item.class_name != nullptr ? item.class_name : "";
            read_entry["member"] = item.member;
            read_entry["instance_assembly"] = item.instance_assembly != nullptr ? item.instance_assembly : "";
            read_entry["instance_class"] = item.instance_class != nullptr ? item.instance_class : "";
            read_entry["from_key"] = item.from_key != nullptr ? item.from_key : "";
            read_entry["kind"] = item.kind == 1 ? "method" : "field";
            static const char* const type_names[] = {"int", "float", "bool", "ptr"};
            const int type_index = std::clamp(item.type, 0, 3);
            read_entry["type"] = type_names[type_index];
            entry["reads"].push_back(std::move(read_entry));
        }
        spec["plugins"].push_back(std::move(entry));
        std::ofstream file(target / kSpecFile, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) {
            set_reason(reason, reason_size, "无法写入读取描述: " + to_utf8(target / kSpecFile));
            return DGLAB_UNITY_BEPINEX_ERROR_IO;
        }
        file << spec.dump(2);
        file.close();
        if (!file) {
            set_reason(reason, reason_size, "写入读取描述失败: " + to_utf8(target / kSpecFile));
            return DGLAB_UNITY_BEPINEX_ERROR_IO;
        }
        const std::string deployed_message = "已部署 BepInEx 5 桥接: " + to_utf8(target);
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_INFO, "dglab_unity_bepinex_deploy", deployed_message.c_str());
        return DGLAB_UNITY_BEPINEX_OK;
    }
    catch (...) {
        set_reason(reason, reason_size, "部署过程中抛出异常");
        return DGLAB_UNITY_BEPINEX_ERROR_IO;
    }
}

int dglab_unity_bepinex_remove(const char* game_dir) {
    if (game_dir == nullptr || game_dir[0] == '\0') {
        return DGLAB_UNITY_BEPINEX_ERROR_ARG;
    }
    const fs::path target = path_from_utf8(game_dir) / "BepInEx" / "plugins" / kBridgeDirName;
    std::error_code ec;
    fs::remove_all(target, ec);
    if (ec) {
        const std::string remove_message = "移除桥接目录失败: " + to_utf8(target);
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "dglab_unity_bepinex_remove", remove_message.c_str());
        return DGLAB_UNITY_BEPINEX_ERROR_IO;
    }
    return DGLAB_UNITY_BEPINEX_OK;
}

} // extern "C"
