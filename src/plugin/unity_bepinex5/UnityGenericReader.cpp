// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// UnitySDK.BepInEx5 扩展的通用游戏内读取端：按 bridge.json 描述的读取项采样并经回环 HTTP 回传宿主

#include "UnitySDK.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <dlfcn.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

#if defined(_WIN32)
#define DGLAB_BRIDGE_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define DGLAB_BRIDGE_EXPORT __attribute__((visibility("default")))
#else
#define DGLAB_BRIDGE_EXPORT
#endif

namespace {

    constexpr int kDefaultIntervalMs = 250;
    constexpr int kSocketTimeoutMs = 200;

    // 单条读取项（与 bridge.json 的 reads[] 对应）
    struct ReadItem {
        std::string key;
        std::string assembly;
        std::string class_name;
        std::string member;
        std::string instance_assembly;
        std::string instance_class;
        std::string from_key;
        bool is_method = false;
        USdkType type = USDK_INT;
    };

    // 单条通道：bridge.json 的 plugins[] 一项（对应一个插件一套读取项与回传端口）
    struct ChannelState {
        std::string plugin_id;
        int port = 0;
        int interval_ms = kDefaultIntervalMs;
        std::vector<ReadItem> items;
        std::vector<USdkClass> member_classes;
        std::vector<USdkClass> instance_classes;
        std::vector<void*> instances;
        std::unordered_map<std::string, void*> objects;
        std::chrono::steady_clock::time_point last_tick{};
    };

    // 读取端状态
    struct ReaderState {
        bool started = false;
        std::vector<ChannelState> channels;
    };

    /// @brief 取读取端状态
    ReaderState& state() {
        static ReaderState value;
        return value;
    }

    /// @brief 取 JSON 字符串字段
    /// @param object JSON 对象
    /// @param key 字段名
    /// @return 字符串；缺失或非字符串时为空串
    std::string json_string(const nlohmann::json& object, const char* key) {
        const auto it = object.find(key);
        return (it != object.end() && it->is_string()) ? it->get<std::string>() : std::string();
    }

    /// @brief 类型名转 USdkType
    /// @param name 类型名（int / float / bool / ptr）
    /// @return USdkType
    USdkType parse_type(const std::string& name) {
        if (name == "float") return USDK_FLOAT;
        if (name == "bool") return USDK_BOOL;
        if (name == "ptr") return USDK_PTR;
        return USDK_INT;
    }

    /// @brief 查找游戏中已加载的引擎模块
    /// @param is_il2cpp 输出是否 IL2CPP 后端
    /// @return 模块句柄；未找到时为 nullptr
    void* find_engine_module(bool* is_il2cpp) {
#if defined(_WIN32)
        const wchar_t* mono_names[] = {L"mono-2.0-bdwgc.dll", L"mono.dll"};
        for (const wchar_t* name : mono_names) {
            if (HMODULE module = ::GetModuleHandleW(name); module != nullptr) {
                *is_il2cpp = false;
                return module;
            }
        }
        if (HMODULE module = ::GetModuleHandleW(L"GameAssembly.dll"); module != nullptr) {
            *is_il2cpp = true;
            return module;
        }
#else
        const char* mono_names[] = {"libmono-2.0-bdwgc.dylib", "libmono-2.0-bdwgc.so", "libmono.dylib", "libmono.so"};
        for (const char* name : mono_names) {
            if (void* handle = ::dlopen(name, RTLD_LAZY | RTLD_NOLOAD); handle != nullptr) {
                *is_il2cpp = false;
                return handle;
            }
        }
        const char* il2cpp_names[] = {"GameAssembly.so", "GameAssembly.dylib", "libil2cpp.so"};
        for (const char* name : il2cpp_names) {
            if (void* handle = ::dlopen(name, RTLD_LAZY | RTLD_NOLOAD); handle != nullptr) {
                *is_il2cpp = true;
                return handle;
            }
        }
#endif
        return nullptr;
    }

    /// @brief 把 status 信封 POST 到宿主回环端口
    /// @param port 宿主端口
    /// @param payload JSON 文本
    /// @return 发送成功返回 true
    bool post_status(int port, const std::string& payload) {
#if defined(_WIN32)
        const SOCKET sock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (sock == INVALID_SOCKET) return false;
        DWORD timeout = kSocketTimeoutMs;
        ::setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        ::setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
#else
        const int sock = ::socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) return false;
        timeval timeout{};
        timeout.tv_sec = kSocketTimeoutMs / 1000;
        timeout.tv_usec = (kSocketTimeoutMs % 1000) * 1000;
        ::setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
        ::setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
#endif
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<unsigned short>(port));
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (::connect(sock, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
#if defined(_WIN32)
            ::closesocket(sock);
#else
            ::close(sock);
#endif
            return false;
        }
        const std::string request = "POST / HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(port) + "\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(payload.size()) + "\r\nConnection: close\r\n\r\n" + payload;
        const auto sent = ::send(sock, request.data(), static_cast<int>(request.size()), 0);
        if (sent > 0) {
            char buffer[256];
            ::recv(sock, buffer, sizeof(buffer), 0);
        }
#if defined(_WIN32)
        ::closesocket(sock);
#else
        ::close(sock);
#endif
        return sent > 0;
    }

    /// @brief 解析单个通道对象（plugin_id / port / interval_ms / reads）
    /// @param spec 通道 JSON 对象
    /// @param channel 输出的通道状态
    /// @return 解析成功返回 true
    bool parse_channel(const nlohmann::json& spec, ChannelState& channel) {
        if (!spec.is_object()) return false;
        channel.plugin_id = json_string(spec, "plugin_id");
        channel.port = spec.value("port", 0);
        channel.interval_ms = spec.value("interval_ms", kDefaultIntervalMs);
        if (channel.port <= 0) return false;
        if (channel.interval_ms <= 0) channel.interval_ms = kDefaultIntervalMs;
        const auto reads = spec.find("reads");
        if (reads == spec.end() || !reads->is_array()) return true;
        for (const auto& entry : *reads) {
            if (!entry.is_object()) continue;
            ReadItem item;
            item.key = json_string(entry, "key");
            item.assembly = json_string(entry, "assembly");
            item.class_name = json_string(entry, "class");
            item.member = json_string(entry, "member");
            item.instance_assembly = json_string(entry, "instance_assembly");
            item.instance_class = json_string(entry, "instance_class");
            item.from_key = json_string(entry, "from_key");
            item.is_method = json_string(entry, "kind") == "method";
            item.type = parse_type(json_string(entry, "type"));
            if (item.member.empty() || item.class_name.empty()) continue;
            channel.items.push_back(std::move(item));
        }
        return true;
    }

    /// @brief 解析 bridge.json 到状态：plugins[] 多插件条目，兼容旧顶层单插件格式
    /// @param file JSON 文本文件
    /// @param st 读取端状态
    /// @return 解析成功返回 true
    bool parse_spec(std::ifstream& file, ReaderState& st) {
        nlohmann::json spec;
        try {
            file >> spec;
        }
        catch (...) {
            return false;
        }
        if (!spec.is_object()) return false;
        st.channels.clear();
        const auto plugins = spec.find("plugins");
        if (plugins != spec.end() && plugins->is_array()) {
            for (const auto& entry : *plugins) {
                ChannelState channel;
                if (parse_channel(entry, channel)) {
                    st.channels.push_back(std::move(channel));
                }
            }
            return !st.channels.empty();
        }
        ChannelState channel;
        if (!parse_channel(spec, channel)) return false;
        st.channels.push_back(std::move(channel));
        return true;
    }

} // namespace

extern "C" {

/// @brief 启动通用读取端
/// @param spec_path bridge.json 路径
/// @return 1 成功 / 0 失败
DGLAB_BRIDGE_EXPORT int dglab_unity_bridge_start(const char* spec_path) {
    ReaderState& st = state();
    if (st.started) return 1;
    if (spec_path == nullptr || spec_path[0] == '\0') return 0;
    std::ifstream file(spec_path, std::ios::binary);
    if (!file.is_open()) return 0;
    if (!parse_spec(file, st)) return 0;

#if defined(_WIN32)
    WSADATA wsa{};
    if (::WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 0;
#endif
    bool is_il2cpp = false;
    void* module = find_engine_module(&is_il2cpp);
    if (module == nullptr || unity_sdk_init(module, is_il2cpp ? USDK_IL2CPP : USDK_MONO, 1) != USDK_OK) {
#if defined(_WIN32)
        ::WSACleanup();
#endif
        return 0;
    }

    for (ChannelState& ch : st.channels) {
        ch.member_classes.assign(ch.items.size(), nullptr);
        ch.instance_classes.assign(ch.items.size(), nullptr);
        ch.instances.assign(ch.items.size(), nullptr);
        ch.objects.clear();
        ch.last_tick = {};
        for (std::size_t index = 0; index < ch.items.size(); ++index) {
            const ReadItem& item = ch.items[index];
            USdkClass cls = nullptr;
            if (unity_sdk_find_class(item.assembly.c_str(), item.class_name.c_str(), &cls) == USDK_OK) {
                ch.member_classes[index] = cls;
            }
            const std::string& inst_assembly = item.instance_assembly.empty() ? item.assembly : item.instance_assembly;
            const std::string& inst_class = item.instance_class.empty() ? item.class_name : item.instance_class;
            USdkClass inst_cls = nullptr;
            if (unity_sdk_find_class(inst_assembly.c_str(), inst_class.c_str(), &inst_cls) == USDK_OK) {
                ch.instance_classes[index] = inst_cls;
            }
        }
    }
    st.started = true;
    return 1;
}

/// @brief 推进一帧读取：各通道按各自周期采样并回传宿主
DGLAB_BRIDGE_EXPORT void dglab_unity_bridge_tick(void) {
    ReaderState& st = state();
    if (!st.started) return;
    const auto now = std::chrono::steady_clock::now();
    for (ChannelState& ch : st.channels) {
        if (ch.last_tick.time_since_epoch().count() != 0 && now - ch.last_tick < std::chrono::milliseconds(ch.interval_ms)) {
            continue;
        }
        ch.last_tick = now;

        nlohmann::json data = nlohmann::json::object();
        for (std::size_t index = 0; index < ch.items.size(); ++index) {
            const ReadItem& item = ch.items[index];
            if (ch.member_classes[index] == nullptr) {
                USdkClass cls = nullptr;
                if (unity_sdk_find_class(item.assembly.c_str(), item.class_name.c_str(), &cls) != USDK_OK || cls == nullptr) {
                    continue;
                }
                ch.member_classes[index] = cls;
            }
            void* obj = nullptr;
            if (!item.from_key.empty()) {
                const auto found = ch.objects.find(item.from_key);
                if (found == ch.objects.end() || found->second == nullptr) continue;
                obj = found->second;
            }
            else {
                if (ch.instances[index] == nullptr) {
                    if (ch.instance_classes[index] == nullptr) {
                        const std::string& inst_assembly = item.instance_assembly.empty() ? item.assembly : item.instance_assembly;
                        const std::string& inst_class = item.instance_class.empty() ? item.class_name : item.instance_class;
                        USdkClass inst_cls = nullptr;
                        if (unity_sdk_find_class(inst_assembly.c_str(), inst_class.c_str(), &inst_cls) == USDK_OK) {
                            ch.instance_classes[index] = inst_cls;
                        }
                    }
                    USdkObjects objects{};
                    if (ch.instance_classes[index] != nullptr && unity_sdk_find_objects(ch.instance_classes[index], &objects) == USDK_OK && objects.count > 0) {
                        ch.instances[index] = objects.items[0];
                    }
                    unity_sdk_free_objects(&objects);
                }
                obj = ch.instances[index];
                if (obj == nullptr) continue;
            }

            USdkValue value{};
            const int code = item.is_method
                                 ? unity_sdk_invoke(ch.member_classes[index], obj, item.member.c_str(), item.type, nullptr, 0, &value)
                                 : unity_sdk_read(ch.member_classes[index], obj, item.member.c_str(), item.type, &value);
            if (code != USDK_OK) {
                if (item.type == USDK_PTR && !item.key.empty()) {
                    ch.objects.erase(item.key);
                }
                if (item.from_key.empty()) {
                    ch.instances[index] = nullptr; // 实例失效：下一帧重找
                }
                continue;
            }
            if (item.type == USDK_PTR) {
                if (!item.key.empty()) {
                    ch.objects[item.key] = value.p;
                }
                continue;
            }
            if (item.key.empty()) continue;
            if (item.type == USDK_FLOAT)
                data[item.key] = value.f;
            else if (item.type == USDK_BOOL)
                data[item.key] = value.b != 0;
            else
                data[item.key] = value.i;
        }
        if (data.empty()) continue;
        nlohmann::json envelope;
        envelope["source"] = ch.plugin_id;
        envelope["type"] = "status";
        envelope["data"] = std::move(data);
        post_status(ch.port, envelope.dump());
    }
}

/// @brief 停止读取端
DGLAB_BRIDGE_EXPORT void dglab_unity_bridge_stop(void) {
    ReaderState& st = state();
    if (!st.started) return;
    st.started = false;
    st.channels.clear();
    unity_sdk_shutdown();
#if defined(_WIN32)
    ::WSACleanup();
#endif
}

} // extern "C"
