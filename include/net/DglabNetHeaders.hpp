// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Net 的 GMF 头集合（唯一来源）。两个分区：DglabRelayServer、IpSelector。
//
// Qt WebSockets 的类型**出现在 DglabRelayServer 的声明里**（QWebSocket* / QWebSocketServer* 成员与
// 私有方法参数），所以必须进这份集合，dglab_modules 的 Qt::WebSockets 也必须是 PUBLIC。
// IpSelector 的声明里有 QNetworkInterface（Qt::Network 已是 PUBLIC）。
// 本层接口级零外部模块依赖，实现单元 import Dglab.Core。
#include <QtWebSockets/QWebSocket>
#include <QtWebSockets/QWebSocketProtocol>
#include <QtWebSockets/QWebSocketServer>

#include <QJsonObject>
#include <QNetworkInterface>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

#include <map>
#include <memory>
