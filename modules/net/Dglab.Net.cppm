// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Net：应用内 WebSocket 中转服务与网卡地址选择器，2 个分区（都是 Q_OBJECT）
// 依赖方向：接口级不依赖其它模块，实现单元 import Dglab.Core
module;

#include "net/DglabNetHeaders.hpp"

export module Dglab.Net;

export import :DglabRelayServer;
export import :IpSelector;
