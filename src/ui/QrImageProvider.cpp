// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "DebugLog.h"
#include "QrImageProvider.h"

#include "qrcodegen.hpp"

#include <QColor>
#include <QImage>

#include <algorithm>

QrImageProvider::QrImageProvider()
    : QQuickImageProvider(QQuickImageProvider::Image) {
    LOG_MODULE("QrImageProvider", "QrImageProvider", LOG_DEBUG, "二维码图像提供者已创建: image://dglabqr");
}

void QrImageProvider::set_text(const QString& text) {
    text_ = text;
}

QImage QrImageProvider::requestImage(const QString& id, QSize* size, const QSize& requestedSize) {
    Q_UNUSED(id);

    const int fallback = 256;
    const int target = (requestedSize.isValid() && requestedSize.width() > 0) ? requestedSize.width() : fallback;

    if (text_.isEmpty()) {
        // 未配对时每次页面重建都会走到这里，只记首次
        if (DebugLogUtil::should_log_once("qr:empty-text")) {
            LOG_MODULE("QrImageProvider", "requestImage", LOG_DEBUG, "二维码文本为空，返回透明占位图");
        }
        QImage empty(target, target, QImage::Format_ARGB32);
        empty.fill(Qt::transparent);
        if (size != nullptr) {
            *size = empty.size();
        }
        return empty;
    }

    const qrcodegen::QrCode qr = qrcodegen::QrCode::encodeText(text_.toUtf8().constData(), qrcodegen::QrCode::Ecc::MEDIUM);

    const int modules = qr.getSize();
    const int border = 4;
    const int total_modules = modules + border * 2;
    const int scale = std::max(1, target / total_modules);
    const int image_size = total_modules * scale;

    QImage image(image_size, image_size, QImage::Format_ARGB32);
    image.fill(Qt::white);

    for (int y = 0; y < modules; ++y) {
        for (int x = 0; x < modules; ++x) {
            if (!qr.getModule(x, y)) {
                continue;
            }
            for (int dy = 0; dy < scale; ++dy) {
                for (int dx = 0; dx < scale; ++dx) {
                    image.setPixelColor((x + border) * scale + dx, (y + border) * scale + dy, Qt::black);
                }
            }
        }
    }

    LOG_MODULE("QrImageProvider", "requestImage", LOG_DEBUG,
        "二维码生成完成：" << text_.size() << " 字符，模块 " << modules << "，图像 " << image_size << " px");
    if (size != nullptr) {
        *size = image.size();
    }
    return image;
}
