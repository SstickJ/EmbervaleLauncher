/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once

#include <QFrame>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

namespace PreferenceSection {
inline QVBoxLayout* create(QWidget* parent, const QString& title)
{
    auto* card = new QFrame(parent);
    card->setProperty("preferenceSurface", true);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    auto* heading = new QLabel(title, card);
    heading->setObjectName("preferenceSectionTitle");
    heading->setTextFormat(Qt::PlainText);
    heading->setWordWrap(true);
    layout->addWidget(heading);
    return layout;
}

inline QVBoxLayout* add(QVBoxLayout* parent, const QString& title, QWidget** surface = nullptr)
{
    auto* layout = create(parent->parentWidget(), title);
    parent->addWidget(layout->parentWidget());
    if (surface) {
        *surface = layout->parentWidget();
    }
    return layout;
}

inline void wrap(QGroupBox* group)
{
    auto* parent = group->parentWidget();
    auto* card = create(parent, group->title());
    delete parent->layout()->replaceWidget(group, card->parentWidget());
    group->setProperty("preferenceBody", true);
    group->setTitle({});
    group->layout()->setContentsMargins(0, 0, 0, 0);
    card->addWidget(group);
}
}
