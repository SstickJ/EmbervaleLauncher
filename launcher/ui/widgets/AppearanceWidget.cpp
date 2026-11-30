// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2025 TheKodeToad <TheKodeToad@proton.me>
 *  Copyright (C) 2022 Tayou <git@tayou.org>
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

#include "AppearanceWidget.h"
#include "ui_AppearanceWidget.h"

#include <DesktopServices.h>
#include <QButtonGroup>
#include <QGraphicsOpacityEffect>
#include <QSignalBlocker>
#include "BuildConfig.h"
#include "ui/themes/ThemeManager.h"
#include "ui/themes/EmbervaleMotion.h"

#include <Application.h>
#include "settings/SettingsObject.h"

AppearanceWidget::AppearanceWidget(QWidget* parent) : QWidget(parent), m_ui(new Ui::AppearanceWidget)
{
    m_ui->setupUi(this);
    setStyleSheet(QStringLiteral(R"(
        QFrame[appearanceSurface="true"] {
            background: palette(base);
            border: 1px solid palette(mid);
            border-radius: 12px;
        }
        QLabel[appearanceHeading="true"] { font-size: 16px; font-weight: 700; }
        QToolButton#appearanceDark, QToolButton#appearanceLight { min-height: 34px; }
        QPushButton#appearanceCustomization { text-align: left; min-height: 32px; }
    )"));
    m_ui->customizationArea->hide();
    m_ui->appearanceDark->setMinimumHeight(44);
    m_ui->appearanceLight->setMinimumHeight(44);
    m_ui->appearanceCustomization->setIcon(QIcon(":/backgrounds/chevron-down.svg"));
    connect(m_ui->appearanceCustomization, &QPushButton::toggled, this, [this](bool expanded) {
        m_ui->customizationArea->setVisible(expanded);
        m_ui->appearanceCustomization->setIcon(QIcon(expanded ? ":/backgrounds/chevron-up.svg" : ":/backgrounds/chevron-down.svg"));
        if (expanded) {
            EmbervaleMotion::reveal(m_ui->customizationArea);
        }
    });
    m_ui->launcherAnimations->setChecked(APPLICATION->settings()->get("LauncherAnimations").toBool());
    connect(m_ui->launcherAnimations, &QCheckBox::toggled, this,
            [](bool enabled) { APPLICATION->settings()->set("LauncherAnimations", enabled); });

    connect(m_ui->enableCatCheckBox, &QCheckBox::toggled, m_ui->catSettingsBox, &QWidget::setEnabled);

    m_ui->catPreview->setGraphicsEffect(new QGraphicsOpacityEffect(this));

    m_defaultFormat = QTextCharFormat(m_ui->consolePreview->currentCharFormat());

    loadSettings();
    m_ui->catSettingsBox->setEnabled(m_ui->enableCatCheckBox->isChecked());
    updateConsolePreview();
    updateCatPreview();

    auto* appearance = new QButtonGroup(this);
    appearance->addButton(m_ui->appearanceDark);
    appearance->addButton(m_ui->appearanceLight);
    connect(m_ui->appearanceDark, &QToolButton::clicked, this, [this] { applyWidgetTheme("embervale"); });
    connect(m_ui->appearanceLight, &QToolButton::clicked, this, [this] { applyWidgetTheme("embervale-light"); });

    connect(m_ui->fontSizeBox, &QSpinBox::valueChanged, this, &AppearanceWidget::updateConsolePreview);
    connect(m_ui->consoleFont, &QFontComboBox::currentFontChanged, this, &AppearanceWidget::updateConsolePreview);

    connect(m_ui->iconsComboBox, &QComboBox::currentIndexChanged, this, &AppearanceWidget::applyIconTheme);
    connect(m_ui->catPackComboBox, &QComboBox::currentIndexChanged, this, &AppearanceWidget::applyCatTheme);
    connect(m_ui->catOpacitySlider, &QAbstractSlider::valueChanged, this, &AppearanceWidget::updateCatPreview);

    connect(m_ui->iconsFolder, &QPushButton::clicked, this,
            [] { DesktopServices::openPath(APPLICATION->themeManager()->getIconThemesFolder().path()); });
    connect(m_ui->catPackFolder, &QPushButton::clicked, this,
            [] { DesktopServices::openPath(APPLICATION->themeManager()->getCatPacksFolder().path()); });
    connect(m_ui->reloadThemesButton, &QPushButton::clicked, this, [this] {
        m_themeSettingsLoaded = false;
        loadThemeSettings();
    });
}

AppearanceWidget::~AppearanceWidget()
{
    delete m_ui;
}

void AppearanceWidget::applySettings()
{
    SettingsObject* settings = APPLICATION->settings();
    QString consoleFontFamily = m_ui->consoleFont->currentFont().family();
    settings->set("ConsoleFont", consoleFontFamily);
    settings->set("ConsoleFontSize", m_ui->fontSizeBox->value());
    const bool catEnabled = m_ui->enableCatCheckBox->isChecked();
    settings->set("EnableCat", catEnabled);
    if (!catEnabled) {
        settings->set("TheCat", false);
    }
    settings->set("CatOpacity", m_ui->catOpacitySlider->value());
    auto catFit = m_ui->catFitComboBox->currentIndex();
    settings->set("CatFit", catFit == 0 ? "fit" : catFit == 1 ? "fill" : "strech");
}

void AppearanceWidget::loadSettings()
{
    SettingsObject* settings = APPLICATION->settings();
    QString fontFamily = settings->get("ConsoleFont").toString();
    QFont consoleFont(fontFamily);
    m_ui->consoleFont->setCurrentFont(consoleFont);

    bool conversionOk = true;
    int fontSize = settings->get("ConsoleFontSize").toInt(&conversionOk);
    if (!conversionOk) {
        fontSize = 11;
    }
    m_ui->fontSizeBox->setValue(fontSize);

    m_ui->enableCatCheckBox->setChecked(settings->get("EnableCat").toBool());
    m_ui->catOpacitySlider->setValue(settings->get("CatOpacity").toInt());

    auto catFit = settings->get("CatFit").toString();
    m_ui->catFitComboBox->setCurrentIndex(catFit == "fit" ? 0 : catFit == "fill" ? 1 : 2);
}

void AppearanceWidget::retranslateUi()
{
    m_ui->retranslateUi(this);
}

void AppearanceWidget::applyIconTheme(int index)
{
    auto settings = APPLICATION->settings();
    auto originalIconTheme = settings->get("IconTheme").toString();
    auto newIconTheme = m_ui->iconsComboBox->itemData(index).toString();
    if (originalIconTheme != newIconTheme) {
        settings->set("IconTheme", newIconTheme);
        APPLICATION->themeManager()->applyCurrentlySelectedTheme();
    }
}

void AppearanceWidget::applyWidgetTheme(const QString& theme)
{
    auto settings = APPLICATION->settings();
    auto originalAppTheme = settings->get("ApplicationTheme").toString();
    if (originalAppTheme != theme) {
        settings->set("ApplicationTheme", theme);
        APPLICATION->themeManager()->applyCurrentlySelectedTheme();
    }

    updateConsolePreview();
}

void AppearanceWidget::applyCatTheme(int index)
{
    auto settings = APPLICATION->settings();
    auto originalCat = settings->get("BackgroundCat").toString();
    auto newCat = m_ui->catPackComboBox->itemData(index).toString();
    if (originalCat != newCat) {
        settings->set("BackgroundCat", newCat);
    }

    APPLICATION->currentCatChanged(index);
    updateCatPreview();
}

void AppearanceWidget::loadThemeSettings()
{
    auto* settings = APPLICATION->settings();
    const bool light = settings->get("ApplicationTheme") == "embervale-light";
    (light ? m_ui->appearanceLight : m_ui->appearanceDark)->setChecked(true);
    updateConsolePreview();

    if (m_themeSettingsLoaded) {
        return;
    }
    m_themeSettingsLoaded = true;

    auto* themes = APPLICATION->themeManager();
    themes->refresh();
    const QSignalBlocker blockIcons(m_ui->iconsComboBox);
    const QSignalBlocker blockPacks(m_ui->catPackComboBox);
    m_ui->iconsComboBox->clear();
    m_ui->catPackComboBox->clear();

    const QString currentIconTheme = settings->get("IconTheme").toString();
    m_ui->iconsComboBox->addItem(tr("Match Embervale appearance"), "embervale");
    for (const auto* theme : themes->getValidIconThemes()) {
        m_ui->iconsComboBox->addItem(theme->name(), theme->id());
    }
    const int selectedIcons = m_ui->iconsComboBox->findData(currentIconTheme);
    m_ui->iconsComboBox->setCurrentIndex(qMax(0, selectedIcons));

    const QString currentCat = settings->get("BackgroundCat").toString();
    for (const auto* cat : themes->getValidCatPacks()) {
        m_ui->catPackComboBox->addItem(QIcon(cat->path()), cat->name(), cat->id());
    }
    const int selectedCat = m_ui->catPackComboBox->findData(currentCat);
    m_ui->catPackComboBox->setCurrentIndex(qMax(0, selectedCat));
}

void AppearanceWidget::updateConsolePreview()
{
    const LogColors& colors = APPLICATION->themeManager()->getLogColors();

    int fontSize = m_ui->fontSizeBox->value();
    QString fontFamily = m_ui->consoleFont->currentFont().family();
    m_ui->consolePreview->clear();
    m_defaultFormat.setFont(QFont(fontFamily, fontSize));

    auto print = [this, colors](const QString& message, MessageLevel level) {
        QTextCharFormat format(m_defaultFormat);

        QColor bg = colors.background.value(level);
        QColor fg = colors.foreground.value(level);

        if (bg.isValid())
            format.setBackground(bg);

        if (fg.isValid())
            format.setForeground(fg);

        // append a paragraph/line
        auto workCursor = m_ui->consolePreview->textCursor();
        workCursor.movePosition(QTextCursor::End);
        workCursor.insertText(message, format);
        workCursor.insertBlock();
    };

    print(QString("%1 version: %2\n").arg(BuildConfig.LAUNCHER_DISPLAYNAME, BuildConfig.printableVersionString()), MessageLevel::Launcher);

    QDate today = QDate::currentDate();

    if (today.month() == 10 && today.day() == 31)
        print(tr("[ERROR] OOoooOOOoooo! A spooky error!"), MessageLevel::Error);
    else
        print(tr("[ERROR] A spooky error!"), MessageLevel::Error);

    print(tr("[INFO] A harmless message..."), MessageLevel::Info);
    print(tr("[WARN] A not so spooky warning."), MessageLevel::Warning);
    print(tr("[DEBUG] A secret debugging message..."), MessageLevel::Debug);
    print(tr("[FATAL] A terrifying fatal error!"), MessageLevel::Fatal);
}

void AppearanceWidget::updateCatPreview()
{
    QIcon catPackIcon(APPLICATION->themeManager()->getCatPack());
    m_ui->catPreview->setIcon(catPackIcon);

    auto effect = dynamic_cast<QGraphicsOpacityEffect*>(m_ui->catPreview->graphicsEffect());
    if (effect)
        effect->setOpacity(m_ui->catOpacitySlider->value() / 100.0);
}
