// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "AliceReader.h"
#include "UnitySDK.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#include <chrono>
#include <string>

namespace {

    // 读取周期（毫秒）与单次连接超时（毫秒）
    constexpr int k_read_interval_ms = 250;
    constexpr DWORD k_socket_timeout_ms = 200;

    // Mono 运行时模块名，按优先级尝试
    constexpr const wchar_t* k_mono_modules[] = {L"mono-2.0-bdwgc.dll", L"mono.dll"};

    // 读取端状态；函数局部静态持有，避免全局构造顺序问题
    struct ReaderState {
        bool started = false;
        int port = 0;
        USdkClass cls_pr_noel = nullptr;
        USdkClass cls_attackable = nullptr;
        USdkClass cls_mover_pr = nullptr;
        USdkClass cls_pr = nullptr;
        USdkClass cls_ep_manager = nullptr;
        void* pr_noel = nullptr;
        std::chrono::steady_clock::time_point last_read{};
    };

    /// @brief 取读取端状态
    /// @return 状态引用
    ReaderState& state() {
        static ReaderState value;
        return value;
    }

    /// @brief 追加一个 JSON 数值字段
    /// @param body 正在拼装的 data 对象
    /// @param first 是否为首个字段
    /// @param key 字段键
    /// @param value 字段值
    void append_int(std::string& body, bool& first, const char* key, int value) {
        if (!first) {
            body.push_back(',');
        }
        first = false;
        body += '"';
        body += key;
        body += "\":";
        body += std::to_string(value);
    }

    /// @brief 定位场景中的玩家实例
    /// @param st 读取端状态
    /// @return 找到返回 true
    bool locate_player(ReaderState& st) {
        USdkObjects objects{};
        if (unity_sdk_find_objects(st.cls_pr_noel, &objects) != USDK_OK || objects.count <= 0) {
            unity_sdk_free_objects(&objects);
            return false;
        }
        st.pr_noel = objects.items[0];
        unity_sdk_free_objects(&objects);
        return true;
    }

    /// @brief 读取一个 int 字段
    /// @param st 读取端状态
    /// @param cls 字段声明类的句柄
    /// @param field 字段名
    /// @param out 读出的值
    /// @return 读取成功返回 true
    bool read_int(ReaderState& st, USdkClass cls, const char* field, int* out) {
        USdkValue value{};
        if (unity_sdk_read(cls, st.pr_noel, field, USDK_INT, &value) != USDK_OK) {
            return false;
        }
        *out = value.i;
        return true;
    }

    /// @brief 读取累计高潮次数：PR.EpCon 取引用后调用 EpManager.getOrgasmedTotal()
    /// @param st 读取端状态
    /// @param out 读出的次数
    /// @return 读取成功返回 true
    bool read_orgasm(ReaderState& st, int* out) {
        USdkValue ep_con{};
        if (unity_sdk_read(st.cls_pr, st.pr_noel, "EpCon", USDK_PTR, &ep_con) != USDK_OK || ep_con.p == nullptr) {
            return false;
        }
        USdkValue total{};
        if (unity_sdk_invoke(st.cls_ep_manager, ep_con.p, "getOrgasmedTotal", USDK_INT, nullptr, 0, &total) != USDK_OK) {
            return false;
        }
        *out = total.i;
        return true;
    }

    /// @brief 把 status 信封 POST 到宿主监听端口
    /// @param port 宿主监听端口
    /// @param data_json data 对象文本
    /// @return 写入成功返回 true
    bool post_status(int port, const std::string& data_json) {
        const SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (sock == INVALID_SOCKET) {
            return false;
        }
        const DWORD timeout = k_socket_timeout_ms;
        setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<u_short>(port));
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (connect(sock, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
            closesocket(sock);
            return false;
        }

        const std::string body = "{\"source\":\"aliceincradle\",\"type\":\"status\",\"data\":" + data_json + "}";
        const std::string request = "POST / HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(port) + "\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
        const int sent = send(sock, request.data(), static_cast<int>(request.size()), 0);
        if (sent > 0) {
            char buffer[256];
            recv(sock, buffer, sizeof(buffer), 0);
        }
        closesocket(sock);
        return sent > 0;
    }

} // namespace

extern "C" {

int alice_reader_start(int port) {
    ReaderState& st = state();
    if (st.started) {
        return 1;
    }
    if (port <= 0) {
        return 0;
    }

    HMODULE engine = nullptr;
    for (const wchar_t* name : k_mono_modules) {
        engine = GetModuleHandleW(name);
        if (engine != nullptr) {
            break;
        }
    }
    if (engine == nullptr) {
        return 0;
    }

    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 0;
    }

    if (unity_sdk_init(engine, USDK_MONO, 1) != USDK_OK) {
        WSACleanup();
        return 0;
    }

    // 类名不含命名空间；hp/mp 等字段声明在 M2Attackable，读取时配合 PRNoel 实例
    if (unity_sdk_find_class("Assembly-CSharp.dll", "PRNoel", &st.cls_pr_noel) != USDK_OK || unity_sdk_find_class("unsafeAssem.dll", "M2Attackable", &st.cls_attackable) != USDK_OK || unity_sdk_find_class("unsafeAssem.dll", "M2MoverPr", &st.cls_mover_pr) != USDK_OK || unity_sdk_find_class("Assembly-CSharp.dll", "PR", &st.cls_pr) != USDK_OK || unity_sdk_find_class("Assembly-CSharp.dll", "EpManager", &st.cls_ep_manager) != USDK_OK) {
        unity_sdk_shutdown();
        WSACleanup();
        return 0;
    }

    st.port = port;
    st.pr_noel = nullptr;
    st.last_read = {};
    st.started = true;
    return 1;
}

void alice_reader_tick(void) {
    ReaderState& st = state();
    if (!st.started) {
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    if (st.last_read.time_since_epoch().count() != 0 && now - st.last_read < std::chrono::milliseconds(k_read_interval_ms)) {
        return;
    }
    st.last_read = now;

    if (st.pr_noel == nullptr && !locate_player(st)) {
        return;
    }

    int value = 0;
    if (!read_int(st, st.cls_attackable, "hp", &value)) {
        // 实例失效：下一帧重新 find_objects
        st.pr_noel = nullptr;
        return;
    }

    std::string data = "{";
    bool first = true;
    append_int(data, first, "hp", value);
    if (read_int(st, st.cls_attackable, "maxhp", &value)) append_int(data, first, "maxhp", value);
    if (read_int(st, st.cls_attackable, "mp", &value)) append_int(data, first, "mp", value);
    if (read_int(st, st.cls_attackable, "maxmp", &value)) append_int(data, first, "maxmp", value);
    if (read_int(st, st.cls_mover_pr, "ep", &value)) append_int(data, first, "ep", value);
    if (read_orgasm(st, &value)) append_int(data, first, "orgasm", value);
    data.push_back('}');

    post_status(st.port, data);
}

void alice_reader_stop(void) {
    ReaderState& st = state();
    if (!st.started) {
        return;
    }
    st.started = false;
    st.pr_noel = nullptr;
    unity_sdk_shutdown();
    WSACleanup();
}

} // extern "C"
