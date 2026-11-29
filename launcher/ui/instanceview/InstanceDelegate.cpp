// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceDelegate.h"

#include <QFontMetrics>
#include <QIcon>
#include <QKeyEvent>
#include <QPainter>
#include <QTextEdit>

#include "InstanceList.h"
#include "InstanceView.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"

namespace {
constexpr int CardHeight = 78;

QRect cardTextArea(const QStyleOptionViewItem& option)
{
    return QStyle::visualRect(option.direction, option.rect, option.rect.adjusted(66, 0, -11, 0));
}

QString minecraftVersion(const MinecraftInstance* instance)
{
    const auto* profile = instance ? instance->getPackProfile() : nullptr;
    return profile ? profile->getComponentVersion("net.minecraft") : QString();
}
}  // namespace

ListViewDelegate::ListViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

void ListViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    const bool enabled = opt.state.testFlag(QStyle::State_Enabled);
    const bool selected = opt.state.testFlag(QStyle::State_Selected);
    const bool focused = opt.state.testFlag(QStyle::State_HasFocus);
    const auto group = enabled ? opt.palette.currentColorGroup() : QPalette::Disabled;
    const auto accent = opt.palette.color(group, QPalette::Highlight);
    const auto text = opt.palette.color(group, QPalette::Text);

    painter->save();
    painter->setClipRect(opt.rect);
    painter->setRenderHint(QPainter::Antialiasing);

    const QRectF surface = QRectF(opt.rect).adjusted(1, 1, -1, -1);
    painter->setPen(Qt::NoPen);
    painter->setBrush(opt.palette.color(group, QPalette::AlternateBase));
    painter->drawRoundedRect(surface, 10, 10);
    if (selected) {
        QColor tint = accent;
        tint.setAlpha(30);
        painter->setBrush(tint);
        painter->drawRoundedRect(surface, 10, 10);
    }
    QColor border = text;
    border.setAlpha(42);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(selected || focused ? accent : border, focused ? 1.5 : 1));
    painter->drawRoundedRect(surface, 10, 10);

    const QRect iconWell = QStyle::visualRect(opt.direction, opt.rect, QRect(opt.rect.x() + 11, opt.rect.y() + 15, 48, 48));
    painter->setBrush(opt.palette.color(group, QPalette::Base));
    painter->setPen(Qt::NoPen);
    painter->drawRoundedRect(iconWell, 8, 8);
    const auto iconMode = enabled ? QIcon::Normal : QIcon::Disabled;
    const auto iconState = opt.state.testFlag(QStyle::State_Open) ? QIcon::On : QIcon::Off;
    opt.icon.paint(painter, iconWell.adjusted(6, 6, -6, -6), Qt::AlignCenter, iconMode, iconState);

    const auto* instance = static_cast<MinecraftInstance*>(index.data(InstanceList::InstancePointerRole).value<void*>());
    if (instance) {
        const bool running = instance->isRunning();
        if (running || instance->hasCrashed() || instance->hasVersionBroken()) {
            const auto badge = QIcon::fromTheme(running ? "status-running" : "status-bad");
            const QRect badgeArea(iconWell.right() - 12, iconWell.bottom() - 12, 16, 16);
            painter->setBrush(opt.palette.color(group, QPalette::AlternateBase));
            painter->drawEllipse(badgeArea);
            badge.paint(painter, badgeArea.adjusted(1, 1, -1, -1), Qt::AlignCenter, iconMode, iconState);
        }
    }

    const auto version = minecraftVersion(instance);
    const QRect textArea = cardTextArea(opt);
    const auto alignment = QStyle::visualAlignment(opt.direction, Qt::AlignLeading | Qt::AlignVCenter);
    QFont nameFont = opt.font;
    nameFont.setBold(true);
    painter->setFont(nameFont);
    painter->setPen(text);
    QRect nameArea = textArea;
    if (!version.isEmpty()) {
        nameArea.setBottom(textArea.center().y() + 1);
        nameArea.setTop(textArea.y() + 12);
    }
    painter->drawText(nameArea, alignment, QFontMetrics(nameFont).elidedText(opt.text, Qt::ElideRight, nameArea.width()));

    if (!version.isEmpty()) {
        const QRect versionArea = textArea.adjusted(0, textArea.height() / 2, 0, -12);
        painter->setFont(opt.font);
        painter->setPen(opt.palette.color(group, QPalette::PlaceholderText));
        painter->drawText(versionArea, alignment,
                          QFontMetrics(opt.font).elidedText(tr("Minecraft %1").arg(version), Qt::ElideRight, versionArea.width()));
    }
    painter->restore();
}

QSize ListViewDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const
{
    return { InstanceView::CardWidth, CardHeight };
}

class NoReturnTextEdit : public QTextEdit {
    Q_OBJECT
   public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) && eventType == QEvent::KeyPress) {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab) {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
   signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option, const QModelIndex&) const
{
    editor->setGeometry(cardTextArea(option).adjusted(0, 12, 0, -12));
}

void ListViewDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    realEditor->setPlainText(text);
    realEditor->selectAll();
    realEditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realEditor->toPlainText();
    const auto before = model->data(index).toString();
    if (model->setData(index, text)) {
        emit textChanged(before, model->data(index).toString());
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        [[maybe_unused]] const QStyleOptionViewItem& option,
                                        [[maybe_unused]] const QModelIndex& index) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this, &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"
