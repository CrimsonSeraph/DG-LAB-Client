// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#if defined(_WIN32)
#define ALICE_READER_EXPORT __declspec(dllexport)
#else
#define ALICE_READER_EXPORT __attribute__((visibility("default")))
#endif

extern "C" {

/// @brief 初始化 UnitySDK 与读取端状态
/// @param port 宿主监听端口
/// @return 成功返回 1，失败返回 0
ALICE_READER_EXPORT int alice_reader_start(int port);

/// @brief 游戏主线程逐帧调用：按 250 ms 周期读取数值并上报宿主
ALICE_READER_EXPORT void alice_reader_tick(void);

/// @brief 关闭 UnitySDK 并释放读取端状态
ALICE_READER_EXPORT void alice_reader_stop(void);

} // extern "C"
