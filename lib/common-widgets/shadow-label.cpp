/**
 * Copyright (c) 2020 ~ 2021 KylinSec Co., Ltd.
 * kiran-session-guard is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 *
 * Author:     liuxinhao <liuxinhao@kylinos.com.cn>
 */

#include "shadow-label.h"

#include <QAbstractTextDocumentLayout>
#include <QPaintEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>
#include <QTextDocument>
#include <QTextOption>
#include <QVector>
#include <QtMath>

namespace Kiran
{
namespace SessionGuard
{
ShadowLabel::ShadowLabel(QWidget *parent, Qt::WindowFlags f)
    : QLabel(parent, f),
      m_shadowColor(0, 0, 0, 192),
      m_shadowEnable(true),
      m_shadowBlurPasses(1),
      m_shadowOffsetX(0),
      m_shadowOffsetY(1)
{
}

ShadowLabel::ShadowLabel(const QString &text, QWidget *parent, Qt::WindowFlags f)
    : ShadowLabel(parent, f)
{
    setText(text);
}

QColor ShadowLabel::shadowColor() const
{
    return m_shadowColor;
}

bool ShadowLabel::shadowEnable() const
{
    return m_shadowEnable;
}

int ShadowLabel::shadowBlurPasses() const
{
    return m_shadowBlurPasses;
}

qreal ShadowLabel::shadowOffsetX() const
{
    return m_shadowOffsetX;
}

qreal ShadowLabel::shadowOffsetY() const
{
    return m_shadowOffsetY;
}

void ShadowLabel::setShadowColor(QColor shadowColor)
{
    if (m_shadowColor == shadowColor)
        return;
    m_shadowColor = shadowColor;
    update();
}

void ShadowLabel::setShadowEnable(bool shadowEnable)
{
    if (m_shadowEnable == shadowEnable)
        return;
    m_shadowEnable = shadowEnable;
    updateGeometry();
    update();
}

void ShadowLabel::setShadowBlurPasses(int passes)
{
    passes = qBound(0, passes, 16);
    if (m_shadowBlurPasses == passes)
        return;
    m_shadowBlurPasses = passes;
    updateGeometry();
    update();
}

void ShadowLabel::setShadowOffsetX(qreal offset)
{
    if (!qIsFinite(offset))
        return;
    m_shadowOffsetX = offset;
    updateGeometry();
    update();
}

void ShadowLabel::setShadowOffsetY(qreal offset)
{
    if (!qIsFinite(offset))
        return;
    m_shadowOffsetY = offset;
    updateGeometry();
    update();
}

int ShadowLabel::shadowPadding() const
{
    if (!m_shadowEnable)
        return 0;
    const qreal offset = qMax(qAbs(m_shadowOffsetX), qAbs(m_shadowOffsetY));
    return m_shadowBlurPasses + qCeil(offset) + 1;
}

// 阴影留白计入建议尺寸，避免布局只按文字大小分配后裁掉阴影。
QSize ShadowLabel::sizeHint() const
{
    QSize size = QLabel::sizeHint();
    if (m_shadowEnable)
    {
        const int padding = shadowPadding();
        size.rwidth() += 2 * padding;
        size.rheight() += 2 * padding;
    }
    return size;
}

QSize ShadowLabel::minimumSizeHint() const
{
    QSize size = QLabel::minimumSizeHint();
    if (m_shadowEnable)
    {
        const int padding = shadowPadding();
        size.rwidth() += 2 * padding;
        size.rheight() += 2 * padding;
    }
    return size;
}

void ShadowLabel::paintEvent(QPaintEvent *event)
{
    if (!m_shadowEnable || width() <= 0 || height() <= 0 || text().isEmpty())
    {
        QLabel::paintEvent(event);
        return;
    }

    const int padding = shadowPadding();
    const QRect contentRect = contentsRect().adjusted(padding, padding, -padding, -padding);
    if (contentRect.width() <= 0 || contentRect.height() <= 0)
    {
        QLabel::paintEvent(event);
        return;
    }

    QImage source(size(), QImage::Format_ARGB32_Premultiplied);
    if (source.isNull())
    {
        QLabel::paintEvent(event);
        return;
    }
    source.fill(Qt::transparent);
    {
        QPainter sourcePainter(&source);
        drawLabelContent(sourcePainter, contentRect);
    }

    const QImage shadow = createShadowImage(source);
    QStyleOption option;
    option.initFrom(this);
    QPainter painter(this);
    style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, this);
    if (!shadow.isNull())
    {
        painter.drawImage(QPointF(m_shadowOffsetX, m_shadowOffsetY), shadow);
    }
    drawLabelContent(painter, contentRect);
}

void ShadowLabel::drawLabelContent(QPainter &painter, const QRect &rect) const
{
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setFont(font());
    painter.setPen(palette().color(QPalette::WindowText));

    const bool richText = textFormat() == Qt::RichText ||
                          (textFormat() == Qt::AutoText && Qt::mightBeRichText(text()));
    if (richText)
    {
        QTextDocument document;
        document.setDocumentMargin(0);
        document.setDefaultFont(font());
        QTextOption option;
        option.setAlignment(alignment() & Qt::AlignHorizontal_Mask);
        document.setDefaultTextOption(option);
        document.setHtml(text());
        document.setTextWidth(rect.width());

        qreal top = rect.top();
        const qreal documentHeight = document.size().height();
        if (alignment() & Qt::AlignVCenter)
        {
            top += (rect.height() - documentHeight) / 2;
        }
        else if (alignment() & Qt::AlignBottom)
        {
            top += rect.height() - documentHeight;
        }

        QAbstractTextDocumentLayout::PaintContext context;
        context.palette = palette();
        painter.save();
        painter.translate(rect.left(), top);
        document.documentLayout()->draw(&painter, context);
        painter.restore();
        return;
    }

    int flags = int(alignment());
    if (wordWrap())
    {
        flags |= Qt::TextWordWrap;
    }
    painter.drawText(rect, flags, text());
}

QImage ShadowLabel::createShadowImage(const QImage &source) const
{
    const int width = source.width();
    const int height = source.height();
    QVector<int> alpha(width * height, 0);
    QVector<int> horizontal(width * height, 0);
    for (int y = 0; y < height; ++y)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(source.constScanLine(y));
        for (int x = 0; x < width; ++x)
            alpha[y * width + x] = qAlpha(line[x]) * m_shadowColor.alpha() / 255;
    }

    // 每轮包含一次水平和一次垂直 1-2-1 平滑。
    for (int pass = 0; pass < m_shadowBlurPasses; ++pass)
    {
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                const int left = qMax(0, x - 1);
                const int right = qMin(width - 1, x + 1);
                horizontal[y * width + x] =
                    (alpha[y * width + left] + 2 * alpha[y * width + x] + alpha[y * width + right] + 2) / 4;
            }
        }
        for (int y = 0; y < height; ++y)
        {
            const int above = qMax(0, y - 1);
            const int below = qMin(height - 1, y + 1);
            for (int x = 0; x < width; ++x)
                alpha[y * width + x] =
                    (horizontal[above * width + x] + 2 * horizontal[y * width + x] + horizontal[below * width + x] + 2) / 4;
        }
    }

    QImage shadow(width, height, QImage::Format_ARGB32_Premultiplied);
    if (shadow.isNull())
        return QImage();
    for (int y = 0; y < height; ++y)
    {
        QRgb *line = reinterpret_cast<QRgb *>(shadow.scanLine(y));
        for (int x = 0; x < width; ++x)
            line[x] = qPremultiply(qRgba(m_shadowColor.red(), m_shadowColor.green(), m_shadowColor.blue(), alpha[y * width + x]));
    }
    return shadow;
}
}  // namespace SessionGuard
}  // namespace Kiran
