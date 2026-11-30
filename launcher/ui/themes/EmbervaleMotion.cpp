// SPDX-License-Identifier: GPL-3.0-only
#include "EmbervaleMotion.h"

#include <QGraphicsOpacityEffect>
#include <cmath>
#include <QPointer>
#include <QPropertyAnimation>
#include <QTimer>
#include <QWidget>

#include "Application.h"
#include "settings/SettingsObject.h"

void EmbervaleMotion::reveal(QWidget* widget)
{
    if (!widget || !widget->isVisible() || widget->graphicsEffect() ||
        !APPLICATION->settings()->get("LauncherAnimations").toBool()) {
        return;
    }

    if (!widget->isWindow()) {
        for (auto* ancestor = widget->parentWidget(); ancestor; ancestor = ancestor->parentWidget()) {
            if (ancestor->graphicsEffect()) {
                return;
            }
        }
    }

    auto* effect = new QGraphicsOpacityEffect;
    effect->setOpacity(0.70);
    widget->setGraphicsEffect(effect);

    auto* animation = new QPropertyAnimation(effect, "opacity", effect);
    animation->setDuration(180);
    animation->setEndValue(1.0);
    QEasingCurve settling;
    settling.setCustomType([](qreal t) -> qreal {
        constexpr qreal stiffness = 8;
        const auto response = [](qreal x) { return 1 - (1 + stiffness * x) * std::exp(-stiffness * x); };
        return response(t) / response(1);
    });
    animation->setEasingCurve(settling);
    QObject::connect(animation, &QPropertyAnimation::finished, widget, [widget, effect = QPointer(effect)] {
        QTimer::singleShot(0, widget, [widget, effect] {
            if (effect && widget->graphicsEffect() == effect) {
                widget->setGraphicsEffect(nullptr);
            }
        });
    });
    animation->start();
}
