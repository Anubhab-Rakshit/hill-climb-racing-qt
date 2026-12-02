#include "PixelCanvas.h"
#include "UITheme.h"
#include <QPainter>
#include <algorithm>

namespace Graphics {

PixelCanvas::PixelCanvas(Framebuffer& framebuffer, Core::InputController& inputController,
                         std::mutex& uiBufferMutex, QWidget* parent)
    : QWidget(parent)
    , m_framebuffer(framebuffer)
    , m_input(inputController)
    , m_uiBufferMutex(uiBufferMutex)
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_AcceptTouchEvents);
}

void PixelCanvas::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false); // Keep pixel-art crisp!

    int widgetW = width();
    int widgetH = height();
    int virtW = m_framebuffer.width();
    int virtH = m_framebuffer.height();

    // Aspect-ratio letterbox calculation
    float scaleX = static_cast<float>(widgetW) / virtW;
    float scaleY = static_cast<float>(widgetH) / virtH;
    float scale = std::min(scaleX, scaleY);
#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
    scale = std::min(scale, UI::Theme::MAX_MOBILE_SCALE);
#endif

    int destW = static_cast<int>(virtW * scale);
    int destH = static_cast<int>(virtH * scale);
    int destX = (widgetW - destW) / 2;
    int destY = (widgetH - destH) / 2;

    // Fill black letterbox bars if window aspect ratio doesn't match 16:9
    if (destX > 0 || destY > 0) {
        painter.fillRect(rect(), Qt::black);
    }

    // Blit internal software framebuffer: direct point blit when 1:1, scaled rect otherwise
    std::lock_guard<std::mutex> lock(m_uiBufferMutex);
    if (destW == virtW && destH == virtH) {
        painter.drawImage(destX, destY, m_framebuffer.getImage());
    } else {
        painter.drawImage(QRect(destX, destY, destW, destH), m_framebuffer.getImage());
    }
}

void PixelCanvas::keyPressEvent(QKeyEvent* event) {
    m_input.onKeyPress(event);
}

void PixelCanvas::keyReleaseEvent(QKeyEvent* event) {
    m_input.onKeyRelease(event);
}

void PixelCanvas::mouseMoveEvent(QMouseEvent* event) {
    m_input.onMouseMove(event, m_framebuffer.width(), m_framebuffer.height(), width(), height());
}

void PixelCanvas::mousePressEvent(QMouseEvent* event) {
    m_input.onMousePress(event, m_framebuffer.width(), m_framebuffer.height(), width(), height());
}

void PixelCanvas::mouseReleaseEvent(QMouseEvent* event) {
    m_input.onMouseRelease(event, m_framebuffer.width(), m_framebuffer.height(), width(), height());
}

bool PixelCanvas::event(QEvent* event) {
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
        m_input.onTouchEvent(static_cast<QTouchEvent*>(event), m_framebuffer.width(), m_framebuffer.height(), width(), height());
        event->accept();
        return true;
    default:
        return QWidget::event(event);
    }
}

} // namespace Graphics
