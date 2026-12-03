// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <QQuickImageProvider>
#include <QString>

// QrImageProvider - 应用内二维码图像提供者
class QrImageProvider : public QQuickImageProvider {
public:
    /// @brief 构造二维码图像提供者
    QrImageProvider();

    /// @brief 更新待编码文本（配对链接）
    /// @param text 待编码文本（配对链接，空串时生成空图）
    void set_text(const QString& text);

    /// @brief 按当前文本生成二维码图像
    /// @param id 图像标识（本提供者不区分，恒按当前文本编码）
    /// @param size 输出图像尺寸，回调返回前写入
    /// @param requestedSize 请求尺寸（不参与缩放）
    /// @return 生成的二维码图像
    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;

private:
    QString text_;
};
