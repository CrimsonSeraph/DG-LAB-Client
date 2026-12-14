// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Module 的 GMF 头集合唯一来源，只有 include 段
#include "event/DglabEventModelHeaders.hpp"

#include "module/ModuleValue.h"
#include "plugin/IPlugin.h"
#include "plugin/PathFinder.h"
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
