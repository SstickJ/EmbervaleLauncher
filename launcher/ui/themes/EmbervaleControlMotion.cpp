// SPDX-License-Identifier: GPL-3.0-only
#include "EmbervaleControlMotion.h"
#include "EmbervaleMotion.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCursor>
#include <QHoverEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QTabBar>
#include <QTextEdit>
#include <QTimer>
#include <QVariantAnimation>

namespace {
QWidget* interactionSurface(QWidget* widget)
{
    auto* parent = widget->parentWidget();
    if (auto* view = qobject_cast<QAbstractItemView*>(widget)) {
        return view->viewport();
    }
    if (auto* view = qobject_cast<QAbstractItemView*>(parent); view && view->viewport() == widget) {
        return widget;
    }
    if (qobject_cast<QLineEdit*>(widget)) {
        if (qobject_cast<QComboBox*>(parent) || qobject_cast<QAbstractSpinBox*>(parent)) {
            return parent;
        }
        return widget;
    }
    if (qobject_cast<QAbstractButton*>(widget) || qobject_cast<QComboBox*>(widget) || qobject_cast<QAbstractSpinBox*>(widget) ||
        qobject_cast<QAbstractSlider*>(widget) || qobject_cast<QTabBar*>(widget) || qobject_cast<QMenu*>(widget) ||
        qobject_cast<QMenuBar*>(widget) || qobject_cast<QTextEdit*>(widget) || qobject_cast<QPlainTextEdit*>(widget) ||
        qobject_cast<QProgressBar*>(widget)) {
        return widget;
    }
    return nullptr;
}

QRect interactionBounds(QWidget* widget, const QPoint* position = nullptr)
{
    if (auto* tabs = qobject_cast<QTabBar*>(widget)) {
        const int index = position ? tabs->tabAt(*position) : tabs->currentIndex();
        return index >= 0 && tabs->isTabEnabled(index) ? tabs->tabRect(index) : QRect();
    }
    if (auto* menu = qobject_cast<QMenu*>(widget)) {
        auto* action = position ? menu->actionAt(*position) : menu->activeAction();
        return action && action->isEnabled() && !action->isSeparator() ? menu->actionGeometry(action) : QRect();
    }
    if (auto* menu = qobject_cast<QMenuBar*>(widget)) {
        auto* action = position ? menu->actionAt(*position) : menu->activeAction();
        return action && action->isEnabled() ? menu->actionGeometry(action) : QRect();
    }
    if (auto* view = qobject_cast<QAbstractItemView*>(widget->parentWidget()); view && view->viewport() == widget) {
        const auto index = position ? view->indexAt(*position) : view->currentIndex();
        return index.isValid() && index.flags().testFlag(Qt::ItemIsEnabled) ? view->visualRect(index) : QRect();
    }
    return widget->rect();
}

bool acceptsLargeAreaFeedback(const QRect& bounds)
{
    return bounds.height() <= 105;
}

bool isPopup(QWidget* widget)
{
    return widget->windowType() == Qt::Popup &&
           (qobject_cast<QMenu*>(widget) || qobject_cast<QComboBox*>(widget->parentWidget()));
}

bool usesActivationKey(int key)
{
    return key == Qt::Key_Space || key == Qt::Key_Return || key == Qt::Key_Enter;
}
}  // namespace

class EmbervaleControlHighlight final : public QWidget {
   public:
    explicit EmbervaleControlHighlight(QWidget* parent) : QWidget(parent)
    {
        setObjectName(QStringLiteral("embervaleControlHighlight"));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        setGeometry(parent->rect());

        bind(m_hover, m_hoverMotion);
        bind(m_focus, m_focusMotion);
        bind(m_press, m_pressMotion);
        m_boundsMotion.setDuration(130);
        m_boundsMotion.setEasingCurve(QEasingCurve::OutCubic);
        connect(&m_boundsMotion, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
            m_visibleHoverBounds = value.toRectF();
            update();
        });
    }

    void hover(const QRect& bounds)
    {
        if (bounds.isValid() && acceptsLargeAreaFeedback(bounds) && isEnabled()) {
            if (bounds != m_hoverBounds) {
                m_boundsMotion.stop();
                m_hoverBounds = bounds;
                if (m_visibleHoverBounds.isValid() && m_hover > 0.15 && m_visibleHoverBounds.intersects(QRectF(rect()))) {
                    m_boundsMotion.setStartValue(m_visibleHoverBounds);
                    m_boundsMotion.setEndValue(QRectF(bounds));
                    m_boundsMotion.start();
                } else {
                    m_visibleHoverBounds = bounds;
                }
            }
            animate(m_hoverMotion, m_hover, 1, 150);
        } else {
            animate(m_hoverMotion, m_hover, 0, 175);
        }
    }

    void focus(const QRect& bounds)
    {
        if (bounds.isValid()) {
            m_focusBounds = bounds;
        }
        animate(m_focusMotion, m_focus, bounds.isValid() ? 1 : 0, 165);
    }

    void press(const QRect& bounds, const QPoint& origin)
    {
        if (bounds.isValid() && acceptsLargeAreaFeedback(bounds)) {
            m_pressBounds = bounds;
            m_origin = origin;
            m_press = 0.16;
            animate(m_pressMotion, m_press, 1, 155, true);
        }
    }

    void release()
    {
        animate(m_pressMotion, m_press, 0, 195);
    }

    void hideFeedback()
    {
        m_hoverMotion.stop();
        m_focusMotion.stop();
        m_pressMotion.stop();
        m_boundsMotion.stop();
        m_hover = m_focus = m_press = 0;
        m_hoverBounds = {};
        m_visibleHoverBounds = {};
        hide();
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto accent = palette().color(QPalette::Accent);

        if (m_hover > 0) {
            auto color = accent;
            color.setAlphaF(0.105 * m_hover);
            painter.setBrush(color);
            painter.setPen(Qt::NoPen);
            painter.drawRoundedRect(m_visibleHoverBounds.adjusted(1.0, 1.0, -1.0, -1.0), 6, 6);
        }
        if (m_press > 0) {
            QPainterPath clip;
            clip.addRoundedRect(m_pressBounds.adjusted(1.0, 1.0, -1.0, -1.0), 6, 6);
            painter.setClipPath(clip);
            auto color = palette().color(QPalette::WindowText);
            color.setAlphaF(0.09 * m_press);
            painter.setBrush(color);
            painter.setPen(Qt::NoPen);
            const qreal radius = 11 + 42 * m_press;
            painter.drawEllipse(QPointF(m_origin), radius, radius);
            painter.setClipping(false);
        }
        if (m_focus > 0) {
            auto color = accent;
            color.setAlphaF(0.48 * m_focus);
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(color, 1.3));
            painter.drawRoundedRect(m_focusBounds.adjusted(1.6, 1.6, -1.6, -1.6), 6, 6);
        }
    }

   private:
    void bind(qreal& opacity, QVariantAnimation& motion)
    {
        motion.setEasingCurve(QEasingCurve::OutCubic);
        connect(&motion, &QVariantAnimation::valueChanged, this, [this, &opacity](const QVariant& value) {
            opacity = value.toReal();
            update();
        });
        connect(&motion, &QVariantAnimation::finished, this, [this] {
            if (m_hover + m_focus + m_press <= 0) {
                hide();
            }
        });
    }

    void animate(QVariantAnimation& motion, qreal current, qreal end, int duration, bool force = false)
    {
        if (!force && (motion.state() == QAbstractAnimation::Running ? motion.endValue().toReal() == end : current == end)) {
            return;
        }
        motion.stop();
        motion.setDuration(duration);
        motion.setStartValue(current);
        motion.setEndValue(end);
        if (end > 0) {
            setGeometry(parentWidget()->rect());
            raise();
            show();
        }
        motion.start();
    }

    QVariantAnimation m_hoverMotion;
    QVariantAnimation m_focusMotion;
    QVariantAnimation m_pressMotion;
    QVariantAnimation m_boundsMotion;
    qreal m_hover = 0;
    qreal m_focus = 0;
    qreal m_press = 0;
    QRect m_hoverBounds;
    QRectF m_visibleHoverBounds;
    QRectF m_pressBounds;
    QRectF m_focusBounds;
    QPoint m_origin;
};

EmbervaleControlMotion::EmbervaleControlMotion(QApplication* application) : QObject(application)
{
    application->installEventFilter(this);
}

void EmbervaleControlMotion::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    if (!enabled) {
        for (auto* highlight : m_highlights) {
            highlight->hideFeedback();
        }
    }
}

EmbervaleControlHighlight* EmbervaleControlMotion::highlightFor(QWidget* target)
{
    auto& highlight = m_highlights[target];
    if (!highlight) {
        highlight = new EmbervaleControlHighlight(target);
        connect(highlight, &QObject::destroyed, this, [this, target] { m_highlights.remove(target); });
    }
    return highlight;
}

bool EmbervaleControlMotion::eventFilter(QObject* watched, QEvent* event)
{
    if (!m_enabled) {
        return false;
    }
    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::Leave:
        case QEvent::HoverMove:
        case QEvent::MouseMove:
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::Resize:
        case QEvent::Hide:
        case QEvent::EnabledChange:
        case QEvent::Show:
            break;
        default:
            return false;
    }

    auto* widget = qobject_cast<QWidget*>(watched);
    if (!widget) {
        return false;
    }
    if (event->type() == QEvent::Show && isPopup(widget)) {
        QTimer::singleShot(0, widget, [self = QPointer(this), widget] {
            if (self && self->m_enabled && widget->isVisible()) {
                EmbervaleMotion::reveal(widget);
            }
        });
    }

    auto* target = interactionSurface(widget);
    if (!target) {
        return false;
    }

    auto* highlight = m_highlights.value(target);
    if (event->type() == QEvent::Hide || !target->isEnabled()) {
        if (highlight) {
            highlight->hideFeedback();
        }
        return false;
    }
    if (!target->isVisible()) {
        return false;
    }

    switch (event->type()) {
        case QEvent::Enter:
        case QEvent::MouseMove:
        case QEvent::HoverMove: {
            auto globalPosition = QCursor::pos();
            if (event->type() == QEvent::MouseMove) {
                globalPosition = static_cast<QMouseEvent*>(event)->globalPosition().toPoint();
            } else if (event->type() == QEvent::HoverMove) {
                globalPosition = widget->mapToGlobal(static_cast<QHoverEvent*>(event)->position().toPoint());
            }
            const auto position = target->mapFromGlobal(globalPosition);
            const auto bounds = interactionBounds(target, &position);
            if (bounds.isValid() && acceptsLargeAreaFeedback(bounds)) {
                highlightFor(target)->hover(bounds);
            } else if (highlight) {
                highlight->hover({});
            }
            break;
        }
        case QEvent::Leave:
            if (highlight) {
                highlight->hover({});
                highlight->release();
            }
            break;
        case QEvent::FocusOut:
            if (highlight) {
                highlight->focus({});
                highlight->release();
            }
            break;
        case QEvent::FocusIn:
            if (auto bounds = interactionBounds(target); bounds.isValid()) {
                highlightFor(target)->focus(bounds);
            }
            break;
        case QEvent::MouseButtonPress: {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton) {
                const auto position = target->mapFromGlobal(mouse->globalPosition().toPoint());
                const auto bounds = interactionBounds(target, &position);
                if (bounds.isValid() && acceptsLargeAreaFeedback(bounds)) {
                    highlightFor(target)->press(bounds, position);
                }
            }
            break;
        }
        case QEvent::MouseButtonRelease:
            if (highlight) {
                highlight->release();
            }
            break;
        case QEvent::KeyPress: {
            const auto* key = static_cast<QKeyEvent*>(event);
            if (key->isAutoRepeat()) {
                break;
            }
            if (usesActivationKey(key->key()) && (qobject_cast<QAbstractButton*>(target) || qobject_cast<QComboBox*>(target))) {
                const auto bounds = interactionBounds(target);
                highlightFor(target)->press(bounds, bounds.center());
            } else if (key->key() == Qt::Key_Down || key->key() == Qt::Key_Up || key->key() == Qt::Key_Left ||
                       key->key() == Qt::Key_Right || key->key() == Qt::Key_Home || key->key() == Qt::Key_End) {
                QTimer::singleShot(0, target, [self = QPointer(this), target] {
                    auto* focused = QApplication::focusWidget();
                    if (self && self->m_enabled && target->isVisible() && target->isEnabled() &&
                        (focused == target || focused == target->parentWidget() || target->isAncestorOf(focused))) {
                        if (auto bounds = interactionBounds(target); bounds.isValid()) {
                            self->highlightFor(target)->focus(bounds);
                        }
                    }
                });
            }
            break;
        }
        case QEvent::KeyRelease:
            if (highlight && usesActivationKey(static_cast<QKeyEvent*>(event)->key())) {
                highlight->release();
            }
            break;
        case QEvent::Resize:
            if (highlight && widget == target) {
                highlight->setGeometry(target->rect());
                if (target->hasFocus()) {
                    highlight->focus(interactionBounds(target));
                }
            }
            break;
        case QEvent::Show:
            if (qobject_cast<QProgressBar*>(target)) {
                const auto bounds = target->rect();
                auto* progressHighlight = highlightFor(target);
                progressHighlight->press(bounds, bounds.center());
                QTimer::singleShot(165, progressHighlight, &EmbervaleControlHighlight::release);
            }
            break;
        default:
            break;
    }

    return false;
}
