// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Net 的 GMF 头集合唯一来源，只有 include 段，两个分区：DglabRelayServer、IpSelector
// 声明里出现 QWebSocket / QWebSocketServer 与 QNetworkInterface，Qt::WebSockets 必须 PUBLIC
#include <QJsonObject>
#include <QNetworkInterface>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QtWebSockets/QWebSocket>
#include <QtWebSockets/QWebSocketProtocol>
#include <QtWebSockets/QWebSocketServer>

#include <map>
#include <memory>
