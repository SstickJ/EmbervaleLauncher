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

#include "AboutDialog.h"

#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"
#include "Markdown.h"
#include "StringUtils.h"
#include "ui/themes/EmbervaleMotion.h"

AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Embervale information"));
    resize(512, 332);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* header = new QHBoxLayout;
    header->setSpacing(16);
    auto* mark = new QLabel(this);
    mark->setPixmap(APPLICATION->logo().pixmap(56));
    header->addWidget(mark);
    auto* identity = new QVBoxLayout;
    auto* title = new QLabel(BuildConfig.LAUNCHER_DISPLAYNAME, this);
    title->setStyleSheet("font-size: 26px; font-weight: 700;");
    identity->addWidget(title);
    auto* version = new QLabel(tr("Version %1").arg(BuildConfig.printableVersionString()), this);
    identity->addWidget(version);
    header->addLayout(identity, 1);
    layout->addLayout(header);

    QStringList buildDetails;
    if (!BuildConfig.BUILD_PLATFORM.isEmpty()) {
        buildDetails.append(tr("Platform %1").arg(BuildConfig.BUILD_PLATFORM));
    }
    if (!BuildConfig.GIT_COMMIT.isEmpty()) {
        buildDetails.append(tr("Revision %1").arg(BuildConfig.GIT_COMMIT));
    }
    if (!BuildConfig.BUILD_DATE.isEmpty()) {
        buildDetails.append(tr("Built %1").arg(BuildConfig.BUILD_DATE));
    }
    if (!BuildConfig.VERSION_CHANNEL.isEmpty()) {
        buildDetails.append(tr("Channel %1").arg(BuildConfig.VERSION_CHANNEL));
    }
    if (!buildDetails.isEmpty()) {
        auto* details = new QLabel(buildDetails.join(QLatin1Char('\n')), this);
        details->setWordWrap(true);
        details->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
        layout->addWidget(details);
    }

    auto* source = new QLabel(tr("<a href=\"%1\">Source and releases</a>").arg(BuildConfig.LAUNCHER_GIT.toHtmlEscaped()), this);
    source->setOpenExternalLinks(true);
    source->setTextInteractionFlags(Qt::LinksAccessibleByKeyboard | Qt::LinksAccessibleByMouse);
    layout->addWidget(source);

    auto* notices = new QTextBrowser(this);
    notices->setOpenExternalLinks(true);
    notices->setMinimumHeight(160);
    QFile license(":/documents/COPYING.md");
    const auto terms = license.open(QIODevice::ReadOnly) ? StringUtils::htmlListPatch(markdownToHTML(license.readAll())) : QString();
    notices->setHtml(QStringLiteral("<p>%1</p>%2").arg(BuildConfig.LAUNCHER_COPYRIGHT.toHtmlEscaped(), terms));
    notices->hide();
    layout->addWidget(notices, 1);
    layout->addStretch();

    auto* actions = new QHBoxLayout;
    actions->setSpacing(8);
    auto* legal = new QPushButton(tr("Legal information"), this);
    legal->setCheckable(true);
    auto* framework = new QPushButton(tr("Qt information"), this);
    auto* closeButton = new QPushButton(tr("Done"), this);
    for (auto* button : { legal, framework, closeButton }) {
        button->setMinimumHeight(44);
    }
    closeButton->setProperty("embervalePrimary", true);
    closeButton->setDefault(true);
    actions->addWidget(legal);
    actions->addWidget(framework);
    actions->addStretch();
    actions->addWidget(closeButton);
    layout->addLayout(actions);

    connect(legal, &QPushButton::toggled, this, [this, notices](bool open) {
        notices->setVisible(open);
        if (open) {
            resize(width(), qMax(height(), 480));
            EmbervaleMotion::reveal(notices);
        }
    });
    connect(framework, &QPushButton::clicked, APPLICATION, &QApplication::aboutQt);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
}

AboutDialog::~AboutDialog() = default;
