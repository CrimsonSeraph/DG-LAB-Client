// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Net：应用内 WebSocket 中转服务与网卡地址选择器，2 个分区（都是 Q_OBJECT）
module;

#include "net/DglabNetHeaders.hpp"

export module Dglab.Net;

export import :DglabRelayServer;
export import :IpSelector;
