// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Module 的 GMF 头集合（唯一来源）：模块单元、门面头，以及任何 import Dglab.Module
// 的编译单元都只 include 这一份，顺序是「先它，再 import」。
//
// 两份「别的头集合」也被带上，因为它们对应的模块会被本模块的分区 import：
//   event/DglabEventModelHeaders.hpp —— PluginMeta 分区 import Dglab.EventModel（事件 schema）
//   module/ModuleValue.h             —— ModuleValue 是永久桥接（普通头 + 常规 TU，见迁移遗留清单）
// PluginHost.h / IPlugin.h 同理仍是普通头（插件契约侧未迁移）。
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
