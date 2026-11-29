// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QFile>
#include <QObject>

#include "DarkTheme.h"

class EmbervaleTheme final : public DarkTheme {
   public:
    QString id() override { return "embervale"; }
    QString name() override { return QObject::tr("Embervale"); }
    bool hasStyleSheet() override { return true; }

    QString appStyleSheet() override
    {
        QFile file(":/backgrounds/embervale.qss");
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

    QPalette colorScheme() override
    {
        QPalette palette = DarkTheme::colorScheme();
        palette.setColor(QPalette::Window, QColor("#19161e"));
        palette.setColor(QPalette::WindowText, QColor("#f5eff7"));
        palette.setColor(QPalette::Base, QColor("#211c28"));
        palette.setColor(QPalette::AlternateBase, QColor("#28212f"));
        palette.setColor(QPalette::Text, QColor("#f5eff7"));
        palette.setColor(QPalette::Button, QColor("#2d2535"));
        palette.setColor(QPalette::ButtonText, QColor("#f5eff7"));
        palette.setColor(QPalette::ToolTipBase, QColor("#332839"));
        palette.setColor(QPalette::ToolTipText, QColor("#f5eff7"));
        palette.setColor(QPalette::PlaceholderText, QColor("#b7a9c1"));
        palette.setColor(QPalette::Link, QColor("#ffb28c"));
        palette.setColor(QPalette::Highlight, QColor("#ffa67b"));
        palette.setColor(QPalette::HighlightedText, QColor("#24151b"));
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#9b8ca5"));
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#9b8ca5"));
        palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#9b8ca5"));
        return palette;
    }
};
