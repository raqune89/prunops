#pragma once

#include <QMouseEvent>
#include <QObject>
#include <QQuickItem>
#include <QQuickWindow>

namespace prun {

// Clears keyboard focus from any QQuickTextInput / QQuickTextEdit whenever the
// user clicks anywhere outside its bounds, so single-key APEX shortcuts (1-6,
// R, /, N, A, Q) immediately work again after clicking away from a text box.
class OutsideClickUnfocusFilter : public QObject {
public:
    explicit OutsideClickUnfocusFilter(QQuickWindow *window)
        : QObject(window), m_window(window) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (watched == m_window && event->type() == QEvent::MouseButtonPress) {
            if (auto *focused = m_window ? m_window->activeFocusItem() : nullptr) {
                if (focused->inherits("QQuickTextInput") || focused->inherits("QQuickTextEdit")) {
                    const auto *me = static_cast<QMouseEvent *>(event);
                    const QPointF local = focused->mapFromScene(me->scenePosition());
                    if (!focused->contains(local))
                        focused->setFocus(false);
                }
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QQuickWindow *m_window = nullptr;
};

} // namespace prun
