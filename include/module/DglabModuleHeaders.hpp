// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Module 的 GMF 头集合唯一来源，只有 include 段
// 分区 import 了 Dglab.EventModel，所以带上 event/DglabEventModelHeaders.hpp
// ModuleValue.h / IPlugin.h / PluginHost.h 仍是普通头，一并带上
// 约定见 docs/architecture.md 的「模块与分区」
#include "event/DglabEventModelHeaders.hpp"

#include "module/ModuleValue.h"
#include "plugin/IPlugin.h"
#include "plugin/PluginHost.h"

#include <QFile>
#include <QFutureWatcher>
#include <QJsonObject>
#include <QLibrary>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTimer>
#include <QUdpSocket>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>
