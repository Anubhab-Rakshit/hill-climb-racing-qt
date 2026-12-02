#include "InputController.h"
#include "UITheme.h"
#include <algorithm>

namespace Core {

namespace {

bool inRect(const QPointF& p, int x, int y, int w, int h) {
    return p.x() >= static_cast<qreal>(x) && p.x() <= static_cast<qreal>(x + w) &&
           p.y() >= static_cast<qreal>(y) && p.y() <= static_cast<qreal>(y + h);
}

QPointF mapTouchCoords(const QPointF& raw, int virtW, int virtH, int widgetW, int widgetH) {
    if (widgetW <= 0 || widgetH <= 0) return raw;
    const float scaleX = static_cast<float>(widgetW) / virtW;
    const float scaleY = static_cast<float>(widgetH) / virtH;
    float scale = std::min(scaleX, scaleY);
#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
    scale = std::min(scale, UI::Theme::MAX_MOBILE_SCALE);
#endif
    if (scale <= 0.0001f) scale = 1.0f;
    const int viewportW = static_cast<int>(virtW * scale);
    const int viewportH = static_cast<int>(virtH * scale);
    const int offsetX = (widgetW - viewportW) / 2;
    const int offsetY = (widgetH - viewportH) / 2;
    return QPointF((raw.x() - offsetX) / scale, (raw.y() - offsetY) / scale);
}

}

InputController::InputController() = default;

void InputController::resetTransientActions() {
    m_state.pause = false;
    m_state.restart = false;
    m_state.enter = false;
    m_state.multiplayer = false;
    m_state.onlineMultiplayer = false;
    m_state.mouseJustPressed = false;
    m_state.mouseJustReleased = false;
    m_state.mouseMoved = false;
}

void InputController::updateCombinedInputs() {
    m_state.p1.gas = m_keyP1.gas || m_touchControls.gas;
    m_state.p1.brake = m_keyP1.brake || m_touchControls.brake;
    m_state.p1.reverse = m_keyP1.reverse || m_touchControls.reverse;
    m_state.p1.tiltLeft = m_keyP1.tiltLeft || m_touchControls.tiltLeft;
    m_state.p1.tiltRight = m_keyP1.tiltRight || m_touchControls.tiltRight;
    m_state.p1.boost = m_keyP1.boost || m_touchControls.boost;

    m_state.p2 = m_keyP2;

    m_state.gas = m_state.p1.gas || m_state.p2.gas;
    m_state.brake = m_state.p1.brake || m_state.p2.brake;
    m_state.reverse = m_state.p1.reverse || m_state.p2.reverse;
    m_state.boost = m_state.p1.boost || m_state.p2.boost;
}

void InputController::updateTouchControls() {
    m_touchControls = PlayerControls();
    for (const auto& entry : m_touchPoints) {
        const QPointF& p = entry.second;
        if (inRect(p, 24, 445, 115, 80)) m_touchControls.brake = true;
        if (inRect(p, 148, 445, 115, 80)) m_touchControls.reverse = true;
        if (inRect(p, 821, 445, 115, 80)) m_touchControls.gas = true;
        if (inRect(p, 821, 385, 115, 54)) m_touchControls.boost = true;
        if (inRect(p, 24, 385, 115, 54)) m_touchControls.tiltLeft = true;
        if (inRect(p, 148, 385, 115, 54)) m_touchControls.tiltRight = true;
    }
    updateCombinedInputs();
}

void InputController::onKeyPress(QKeyEvent* event) {
    if (m_keyTypedCallback) {
        m_keyTypedCallback(event->key(), event->text().toStdString());
    }

    if (event->isAutoRepeat()) return;

    const int k = event->key();

    if (k == Qt::Key_W) {
        m_keyP1.gas = true;
    } else if (k == Qt::Key_S) {
        m_keyP1.brake = true;
        m_keyP1.reverse = true;
    } else if (k == Qt::Key_A) {
        m_keyP1.tiltLeft = true;
    } else if (k == Qt::Key_D) {
        m_keyP1.tiltRight = true;
    } else if (k == Qt::Key_Shift) {
        m_keyP1.boost = true;
    }

    if (k == Qt::Key_Up) {
        m_keyP2.gas = true;
    } else if (k == Qt::Key_Down) {
        m_keyP2.brake = true;
        m_keyP2.reverse = true;
    } else if (k == Qt::Key_Left) {
        m_keyP2.tiltLeft = true;
    } else if (k == Qt::Key_Right) {
        m_keyP2.tiltRight = true;
    } else if (k == Qt::Key_Control || k == Qt::Key_0 || k == Qt::Key_ParenRight) {
        m_keyP2.boost = true;
    }

    if (k == Qt::Key_Escape || k == Qt::Key_P) {
        m_state.pause = true;
    } else if (k == Qt::Key_R) {
        m_state.restart = true;
    } else if (k == Qt::Key_Return || k == Qt::Key_Enter || k == Qt::Key_Space) {
        m_state.enter = true;
    } else if (k == Qt::Key_M) {
        m_state.multiplayer = true;
    } else if (k == Qt::Key_N) {
        m_state.onlineMultiplayer = true;
    }

    updateCombinedInputs();
}

void InputController::onKeyRelease(QKeyEvent* event) {
    if (event->isAutoRepeat()) return;

    const int k = event->key();

    if (k == Qt::Key_W) {
        m_keyP1.gas = false;
    } else if (k == Qt::Key_S) {
        m_keyP1.brake = false;
        m_keyP1.reverse = false;
    } else if (k == Qt::Key_A) {
        m_keyP1.tiltLeft = false;
    } else if (k == Qt::Key_D) {
        m_keyP1.tiltRight = false;
    } else if (k == Qt::Key_Shift) {
        m_keyP1.boost = false;
    }

    if (k == Qt::Key_Up) {
        m_keyP2.gas = false;
    } else if (k == Qt::Key_Down) {
        m_keyP2.brake = false;
        m_keyP2.reverse = false;
    } else if (k == Qt::Key_Left) {
        m_keyP2.tiltLeft = false;
    } else if (k == Qt::Key_Right) {
        m_keyP2.tiltRight = false;
    } else if (k == Qt::Key_Control || k == Qt::Key_0 || k == Qt::Key_ParenRight) {
        m_keyP2.boost = false;
    }

    updateCombinedInputs();
}

static void mapMouseCoords(int rawX, int rawY, int virtW, int virtH, int widW, int widH, int& outX, int& outY) {
    const QPointF mapped = mapTouchCoords(QPointF(rawX, rawY), virtW, virtH, widW, widH);
    outX = static_cast<int>(mapped.x());
    outY = static_cast<int>(mapped.y());
}

void InputController::onMouseMove(QMouseEvent* event, int virtualW, int virtualH, int widgetW, int widgetH) {
    m_state.mouseMoved = true;
    mapMouseCoords(event->pos().x(), event->pos().y(), virtualW, virtualH, widgetW, widgetH, m_state.mouseX, m_state.mouseY);
}

void InputController::onMousePress(QMouseEvent* event, int virtualW, int virtualH, int widgetW, int widgetH) {
    if (event->button() == Qt::LeftButton) {
        m_state.mouseDown = true;
        m_state.mouseJustPressed = true;
        mapMouseCoords(event->pos().x(), event->pos().y(), virtualW, virtualH, widgetW, widgetH, m_state.mouseX, m_state.mouseY);
    }
}

void InputController::onMouseRelease(QMouseEvent* event, int virtualW, int virtualH, int widgetW, int widgetH) {
    if (event->button() == Qt::LeftButton) {
        m_state.mouseDown = false;
        m_state.mouseJustReleased = true;
        mapMouseCoords(event->pos().x(), event->pos().y(), virtualW, virtualH, widgetW, widgetH, m_state.mouseX, m_state.mouseY);
    }
}

void InputController::onTouchEvent(QTouchEvent* event, int virtualW, int virtualH, int widgetW, int widgetH) {
    const auto& points = event->points();
    bool hasTap = false;
    QPointF tapPoint;

    for (const auto& point : points) {
        const int id = point.id();
        const QPointF mapped = mapTouchCoords(point.position(), virtualW, virtualH, widgetW, widgetH);

        if (point.state() == QEventPoint::Pressed) {
            m_touchPoints[id] = mapped;
            m_touchStartPoints[id] = mapped;
            if (inRect(mapped, 902, 12, 42, 36)) {
                m_state.pause = true;
            }
        } else if (point.state() == QEventPoint::Released) {
            const auto startIt = m_touchStartPoints.find(id);
            if (startIt != m_touchStartPoints.end() && (mapped - startIt->second).manhattanLength() <= 24) {
                hasTap = true;
                tapPoint = mapped;
            }
            m_touchPoints.erase(id);
            m_touchStartPoints.erase(id);
        } else {
            m_touchPoints[id] = mapped;
        }
    }

    if (event->type() == QEvent::TouchCancel) {
        m_touchPoints.clear();
        m_touchStartPoints.clear();
    }

    if (!m_touchPoints.empty()) {
        const QPointF primary = m_touchPoints.begin()->second;
        m_state.mouseX = static_cast<int>(primary.x());
        m_state.mouseY = static_cast<int>(primary.y());
        m_state.mouseDown = true;
    } else {
        m_state.mouseDown = false;
    }

    if (event->type() == QEvent::TouchBegin) {
        m_state.mouseJustPressed = true;
    } else if (event->type() == QEvent::TouchEnd || event->type() == QEvent::TouchCancel) {
        m_state.mouseJustReleased = true;
    }
    m_state.mouseMoved = event->type() == QEvent::TouchUpdate;

    if (hasTap) {
        m_state.mouseX = static_cast<int>(tapPoint.x());
        m_state.mouseY = static_cast<int>(tapPoint.y());
        m_state.mouseJustPressed = true;
        m_state.mouseJustReleased = true;
    }

    updateTouchControls();
}

} // namespace Core
