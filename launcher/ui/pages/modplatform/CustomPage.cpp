// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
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

#include "CustomPage.h"
#include "ui_CustomPage.h"

#include <QMenu>
#include <QSignalBlocker>
#include <utility>

#include "Application.h"
#include "ui/themes/EmbervaleMotion.h"
#include "Filter.h"
#include "Version.h"
#include "meta/Index.h"
#include "meta/VersionList.h"
#include "minecraft/VanillaInstanceCreationTask.h"
#include "ui/dialogs/NewInstanceDialog.h"

CustomPage::CustomPage(NewInstanceDialog* dialog, QWidget* parent) : QWidget(parent), m_dialog(dialog), m_ui(new Ui::CustomPage)
{
    m_ui->setupUi(this);
    m_ui->pageLayout->setAlignment(Qt::AlignTop);
    m_ui->versionPicker->hide();
    m_ui->loaderOptions->hide();
    m_ui->loaderPicker->hide();

    auto connectPicker = [this](QPushButton* button, QWidget* panel, VersionSelectWidget* versions) {
        button->setIcon(QIcon(":/backgrounds/chevron-down.svg"));
        connect(button, &QPushButton::toggled, this, [button, panel, versions](bool expanded) {
            panel->setVisible(expanded);
            button->setIcon(QIcon(expanded ? ":/backgrounds/chevron-up.svg" : ":/backgrounds/chevron-down.svg"));
            if (expanded) {
                versions->selectSearch();
                EmbervaleMotion::reveal(panel);
            }
        });
        auto closePicker = [button] {
            button->setChecked(false);
            button->setFocus();
        };
        connect(versions->view(), &QTreeView::clicked, this, closePicker);
        connect(versions->view(), &QTreeView::activated, this, closePicker);
    };
    connectPicker(m_ui->minecraftVersionButton, m_ui->versionPicker, m_ui->versionList);
    connectPicker(m_ui->loaderVersionButton, m_ui->loaderPicker, m_ui->loaderVersionList);

    auto* filterMenu = new QMenu(m_ui->versionFilters);
    const QList<QAction*> filters = { m_ui->releaseFilter, m_ui->snapshotFilter, m_ui->betaFilter, m_ui->alphaFilter, m_ui->experimentsFilter };
    filterMenu->addActions(filters);
    m_ui->versionFilters->setMenu(filterMenu);
    m_ui->versionFilters->setToolButtonStyle(Qt::ToolButtonTextOnly);
    for (auto* action : filters) {
        connect(action, &QAction::toggled, this, &CustomPage::filterChanged);
    }

    m_ui->noneFilter->setIcon(QIcon::fromTheme("minecraft"));
    m_ui->fabricFilter->setIcon(QIcon(":/icons/multimc/scalable/instances/fabricmc.svg"));
    m_ui->neoForgeFilter->setIcon(QIcon(":/icons/multimc/scalable/instances/neoforged.svg"));
    m_ui->forgeFilter->setIcon(QIcon(":/icons/multimc/128x128/instances/forge.png"));
    m_ui->quiltFilter->setIcon(QIcon(":/icons/multimc/scalable/instances/quiltmc.svg"));
    m_ui->liteLoaderFilter->setIcon(QIcon(":/icons/multimc/128x128/instances/liteloader.png"));
    for (auto* choice : m_ui->loaderBtnGroup->buttons()) {
        choice->setProperty("loaderChoice", true);
    }
    connect(m_ui->loaderBtnGroup, &QButtonGroup::buttonToggled, this, [this](QAbstractButton*, bool checked) {
        if (checked) {
            m_ui->loaderVersionButton->setChecked(false);
            loaderFilterChanged();
        }
    });

    connect(m_ui->versionList, &VersionSelectWidget::selectedVersionChanged, this, &CustomPage::setSelectedVersion);
    connect(m_ui->refreshBtn, &QPushButton::clicked, this, &CustomPage::refresh);
    connect(m_ui->loaderVersionList, &VersionSelectWidget::selectedVersionChanged, this, &CustomPage::setSelectedLoaderVersion);
    connect(m_ui->loaderRefreshBtn, &QPushButton::clicked, this, &CustomPage::loaderRefresh);
    filterChanged();
    updateVersionLabels();
}

void CustomPage::openedImpl()
{
    if (!m_initialized) {
        auto vlist = APPLICATION->metadataIndex()->get("net.minecraft");
        m_ui->versionList->initialize(vlist.get());
        m_initialized = true;
    } else {
        suggestCurrent();
    }
}

void CustomPage::refresh()
{
    m_ui->versionList->loadList(true);
}

void CustomPage::loaderRefresh()
{
    if (!m_selectedLoader.isEmpty()) {
        m_ui->loaderVersionList->loadList(true);
    }
}

void CustomPage::filterChanged()
{
    QStringList out;
    if (m_ui->alphaFilter->isChecked()) {
        out << "(alpha)";
    }
    if (m_ui->betaFilter->isChecked()) {
        out << "(beta)";
    }
    if (m_ui->snapshotFilter->isChecked()) {
        out << "(snapshot)";
    }
    if (m_ui->releaseFilter->isChecked()) {
        out << "(release)";
    }
    if (m_ui->experimentsFilter->isChecked()) {
        out << "(experiment)";
    }
    auto acceptedTypes = out.isEmpty() ? QStringLiteral("(?!)") : out.join('|');
    m_ui->versionList->setFilter(BaseVersionList::TypeRole, Filters::regexp(QRegularExpression(acceptedTypes)));
    if (!m_ui->versionList->selectedVersion()) {
        m_ui->versionList->selectRecommended();
    }
    setSelectedVersion(m_ui->versionList->selectedVersion());
}

void CustomPage::loaderFilterChanged()
{
    m_selectedLoader.clear();
    const bool showLoaderOptions = m_selectedVersion && !m_ui->noneFilter->isChecked();
    m_ui->loaderOptions->setVisible(showLoaderOptions);
    if (!showLoaderOptions) {
        m_ui->loaderVersionButton->setChecked(false);
        setSelectedLoaderVersion(nullptr);
        return;
    }

    const auto minecraftVersion = m_selectedVersion->descriptor();
    QString parentVersion = minecraftVersion;
    if (m_ui->neoForgeFilter->isChecked()) {
        m_selectedLoader = "net.neoforged";
    } else if (m_ui->forgeFilter->isChecked()) {
        m_selectedLoader = "net.minecraftforge";
    } else if (m_ui->fabricFilter->isChecked()) {
        m_selectedLoader = "net.fabricmc.fabric-loader";
    } else if (m_ui->quiltFilter->isChecked()) {
        m_selectedLoader = "org.quiltmc.quilt-loader";
    } else if (m_ui->liteLoaderFilter->isChecked()) {
        m_selectedLoader = "com.mumfrey.liteloader";
    }
    if (m_ui->fabricFilter->isChecked() || m_ui->quiltFilter->isChecked()) {
        // Fabric and Quilt lack exact Minecraft dependencies in metadata.
        parentVersion = Version(minecraftVersion) >= Version("1.14") ? QString() : QStringLiteral("unsupported");
    }

    auto* versions = m_ui->loaderVersionList;
    const QSignalBlocker blockSelection(versions);
    versions->setEmptyString(tr("No versions are currently available for Minecraft %1").arg(minecraftVersion));
    versions->setExactFilter(BaseVersionList::ParentVersionRole, parentVersion);
    auto vlist = APPLICATION->metadataIndex()->get(m_selectedLoader);
    versions->initialize(vlist.get());
    versions->selectRecommended();
    setSelectedLoaderVersion(versions->selectedVersion());
}

CustomPage::~CustomPage()
{
    delete m_ui;
}

bool CustomPage::shouldDisplay() const
{
    return true;
}

void CustomPage::retranslate()
{
    m_ui->retranslateUi(this);
    updateVersionLabels();
}

BaseVersion::Ptr CustomPage::selectedVersion() const
{
    return m_selectedVersion;
}

BaseVersion::Ptr CustomPage::selectedLoaderVersion() const
{
    return m_selectedLoaderVersion;
}

QString CustomPage::selectedLoader() const
{
    return m_selectedLoader;
}

QString CustomPage::selectedLoaderName() const
{
    auto* choice = m_ui->loaderBtnGroup->checkedButton();
    return choice && choice != m_ui->noneFilter ? choice->text() : QString();
}

void CustomPage::updateVersionLabels()
{
    m_ui->minecraftVersionButton->setText(m_selectedVersion ? m_selectedVersion->descriptor() : tr("Choose version"));
    m_ui->loaderVersionButton->setText(m_selectedLoaderVersion ? m_selectedLoaderVersion->descriptor() : tr("Choose version"));
}

void CustomPage::suggestCurrent()
{
    if (!isOpened) {
        return;
    }

    if (!m_selectedVersion) {
        m_dialog->setSuggestedPack();
        return;
    }

    const auto minecraftVersion = m_selectedVersion->descriptor();
    if (m_ui->noneFilter->isChecked()) {
        m_dialog->setSuggestedPack(minecraftVersion, new VanillaCreationTask(m_selectedVersion));
    } else {
        const auto suggestedName = QString("%1 %2").arg(minecraftVersion, selectedLoaderName());
        if (m_selectedLoaderVersion) {
            m_dialog->setSuggestedPack(suggestedName, new VanillaCreationTask(m_selectedVersion, m_selectedLoader, m_selectedLoaderVersion));
        } else {
            m_dialog->setSuggestedPack(suggestedName);
        }
    }
    m_dialog->setSuggestedIcon("default");
}

void CustomPage::setSelectedVersion(BaseVersion::Ptr version)
{
    if (m_selectedVersion == version) {
        return;
    }
    m_selectedVersion = std::move(version);
    loaderFilterChanged();
}

void CustomPage::setSelectedLoaderVersion(BaseVersion::Ptr version)
{
    m_selectedLoaderVersion = std::move(version);
    updateVersionLabels();
    suggestCurrent();
}
