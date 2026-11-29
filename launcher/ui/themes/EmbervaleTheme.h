// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QFile>
#include <QObject>

#include "FusionTheme.h"

class EmbervaleTheme final : public FusionTheme {
   public:
    explicit EmbervaleTheme(bool light = false) : m_light(light) {}

    QString id() override { return m_light ? "embervale-light" : "embervale"; }
    QString name() override { return m_light ? QObject::tr("Embervale Light") : QObject::tr("Embervale Dark"); }
    QString tooltip() override { return {}; }
    bool hasStyleSheet() override { return true; }
    QColor fadeColor() override { return m_light ? QColor("#faf7f4") : QColor("#19161e"); }
    double fadeAmount() override { return 0.5; }

    QString appStyleSheet() override
    {
        QFile file(":/backgrounds/embervale.qss");
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

    QPalette colorScheme() override
    {
        QPalette palette;
        const auto set = [this, &palette](QPalette::ColorRole role, const char* dark, const char* light) {
            palette.setColor(role, QColor(QString::fromLatin1(m_light ? light : dark)));
        };

        set(QPalette::Window, "#19161e", "#faf7f4");
        set(QPalette::Base, "#221d28", "#ffffff");
        set(QPalette::AlternateBase, "#2a2331", "#f5eeea");
        set(QPalette::Button, "#2d2534", "#f1e8e3");
        set(QPalette::Light, "#48394d", "#ffffff");
        set(QPalette::Midlight, "#382d40", "#ebded7");
        set(QPalette::Mid, "#493c50", "#cebbb1");
        set(QPalette::Dark, "#151219", "#b7a297");
        set(QPalette::Shadow, "#100e13", "#69535b");

        set(QPalette::WindowText, "#f5eff7", "#30232e");
        set(QPalette::Text, "#f5eff7", "#30232e");
        set(QPalette::ButtonText, "#f5eff7", "#30232e");
        set(QPalette::BrightText, "#ff9399", "#942533");
        set(QPalette::PlaceholderText, "#c0aec9", "#69555f");
        set(QPalette::Link, "#ffc1a5", "#8b3c27");
        set(QPalette::LinkVisited, "#e2a9d2", "#78376f");

        set(QPalette::Highlight, "#ffb28d", "#a2452c");
        set(QPalette::HighlightedText, "#271820", "#ffffff");
        set(QPalette::Accent, "#ffb28d", "#a2452c");
        set(QPalette::ToolTipBase, "#322838", "#fff6ed");
        set(QPalette::ToolTipText, "#f5eff7", "#30232e");

        const QColor disabledText(m_light ? "#827379" : "#8a7e90");
        palette.setColor(QPalette::Disabled, QPalette::Mid, QColor(m_light ? "#ded4ce" : "#322a36"));
        for (const auto role : { QPalette::Text, QPalette::WindowText, QPalette::ButtonText, QPalette::PlaceholderText }) {
            palette.setColor(QPalette::Disabled, role, disabledText);
        }
        return palette;
    }

   private:
    const bool m_light;
};
