// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2023 TheKodeToad <TheKodeToad@proton.me>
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

#include "NewInstanceDialog.h"
#ifdef Q_OS_WIN
#include "StringUtils.h"
#endif
#include "Application.h"
#include "ui/pages/modplatform/ModpackProviderBasePage.h"
#include "ui/pages/modplatform/import_ftb/ImportFTBPage.h"
#include "ui_NewInstanceDialog.h"

#include <BaseVersion.h>
#include <InstanceList.h>
#include <icons/IconList.h>
#include <tasks/Task.h>

#include "IconPickerDialog.h"
#include "VersionSelectDialog.h"
#include "ui/dialogs/CustomMessageBox.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QDirListing>
#include <QFileDialog>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabBar>
#include <QTimer>
#include <QValidator>
#include <QVBoxLayout>
#include <utility>

#include "ui/pages/modplatform/CustomPage.h"
#include "ui/pages/modplatform/ImportPage.h"
#include "ui/pages/modplatform/atlauncher/AtlPage.h"
#include "ui/pages/modplatform/flame/FlamePage.h"
#include "ui/pages/modplatform/ftb/FtbPage.h"
#include "ui/pages/modplatform/legacy_ftb/Page.h"
#include "ui/pages/modplatform/modrinth/ModrinthPage.h"
#include "ui/pages/modplatform/technic/TechnicPage.h"
#include "ui/widgets/PageContainer.h"

namespace {
class CurseForgeSetupPage final : public QWidget, public BasePage {
   public:
    explicit CurseForgeSetupPage(QWidget* parent) : QWidget(parent)
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 20, 16, 20);
        layout->setSpacing(12);
        auto* iconLabel = new QLabel(this);
        iconLabel->setPixmap(icon().pixmap(QSize(36, 36)));
        layout->addWidget(iconLabel, 0, Qt::AlignLeading);
        auto* title = new QLabel(NewInstanceDialog::tr("Connect CurseForge"), this);
        title->setObjectName("detailsHeading");
        layout->addWidget(title);
        auto* description = new QLabel(
            NewInstanceDialog::tr("Add a CurseForge API key in Settings → Connections → Services, then restart Embervale to browse the catalog."),
            this);
        description->setWordWrap(true);
        layout->addWidget(description);
        auto* settings = new QPushButton(NewInstanceDialog::tr("Open Services settings"), this);
        connect(settings, &QPushButton::clicked, this, [this] { APPLICATION->ShowGlobalSettings(this, "apis"); });
        layout->addWidget(settings, 0, Qt::AlignLeading);
        layout->addStretch();
    }

    QString id() const override { return "flame"; }
    QString displayName() const override { return "CurseForge"; }
    QIcon icon() const override { return QIcon(":/icons/multimc/scalable/instances/flame.svg"); }
    QString helpPage() const override { return "Flame-platform"; }
};
}

NewInstanceDialog::NewInstanceDialog(const QString& initialGroup,
                                     const QString& url,
                                     const QMap<QString, QString>& extraInfo,
                                     QWidget* parent,
                                     Workflow workflow)
    : QDialog(parent), ui(new Ui::NewInstanceDialog), m_workflow(workflow), m_instIconKey("default")
{
    ui->setupUi(this);

    setModal(false);
    setWindowFlags(Qt::Widget);

    ui->instNameTextBox->installEventFilter(this);

    refreshInstDirBox();

    auto lastUsedDir = APPLICATION->settings()->get("LastUsedInstDirForNewInstance").toString();
    int lastUsedIdx = ui->instDirBox->findData(lastUsedDir);
    ui->instDirBox->setCurrentIndex(lastUsedIdx >= 0 ? lastUsedIdx : 0);

    setWindowIcon(QIcon::fromTheme("new"));

    ui->iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));

    QStringList groups = APPLICATION->instances()->getGroups();
    groups.prepend("");
    auto index = groups.indexOf(initialGroup);
    if (index == -1) {
        index = 1;
        groups.insert(index, initialGroup);
    }
    ui->groupBox->addItems(groups);
    ui->groupBox->setCurrentIndex(index);
    ui->groupBox->lineEdit()->setPlaceholderText(tr("No group"));

    // NOTE: m_buttons must be initialized before PageContainer, because it indirectly accesses m_buttons through setSuggestedPack! Do not
    // move this below.
    m_buttons = new QDialogButtonBox(QDialogButtonBox::Help | QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    m_container = new PageContainer(this, m_workflow == Workflow::Browse ? QStringLiteral("modrinth") : QString(), this);
    m_container->useSidebarStyle(false);
    m_container->setSizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Expanding);
    m_container->layout()->setContentsMargins(0, 0, 0, 0);

    m_copyTemplateDirCheckbox = new QCheckBox(this);
    m_copyTemplateDirCheckbox->setText(tr("Use instance template"));

    QString templateDir = APPLICATION->settings()->get("TemplateDir").toString();
    if (templateDir.isEmpty() || !QDir(templateDir).exists()) {
        m_copyTemplateDirCheckbox->setChecked(false);
        m_copyTemplateDirCheckbox->setEnabled(false);
        m_copyTemplateDirCheckbox->setToolTip(tr("Template directory does not exist."));
    } else {
        m_copyTemplateDirCheckbox->setChecked(true);
        m_copyTemplateDirCheckbox->setEnabled(true);

#ifdef Q_OS_WIN
        // iterate over files in template directory to only show symlink disclamier when symlinks are actually present
        bool containsSymlink = false;
        auto flags = QDirListing::IteratorFlag::Recursive | QDirListing::IteratorFlag::IncludeHidden;
        for (const auto& entry : QDirListing(templateDir, flags)) {
            auto path = entry.absoluteFilePath();
            if (std::filesystem::is_symlink(StringUtils::toStdString(path))) {
                containsSymlink = true;
                break;
            }
        }
        if (containsSymlink) {
            m_copyTemplateDirCheckbox->setIcon(style()->standardIcon(QStyle::SP_VistaShield));
            m_copyTemplateDirCheckbox->setToolTip(tr("On Windows, symbolic links may require admin permission to create."));
        }
#endif
    }

    setupWorkspace();

    connect(m_container, &PageContainer::selectedPageChanged, this, &NewInstanceDialog::selectedPageChanged);

    // Bonk Qt over its stupid head and make sure it understands which button is the default one...
    // See: https://stackoverflow.com/questions/24556831/qbuttonbox-set-default-button
    auto* okButton = m_buttons->button(QDialogButtonBox::Ok);
    okButton->setDefault(true);
    okButton->setAutoDefault(true);
    okButton->setObjectName("workflowPrimary");
    okButton->setText(m_workflow == Workflow::Browse ? tr("Install modpack") : tr("Create instance"));
    connect(okButton, &QPushButton::clicked, this, &NewInstanceDialog::accept);

    auto* cancelButton = m_buttons->button(QDialogButtonBox::Cancel);
    cancelButton->setDefault(false);
    cancelButton->setAutoDefault(false);
    cancelButton->setText(tr("Cancel"));
    connect(cancelButton, &QPushButton::clicked, this, &NewInstanceDialog::reject);

    auto* helpButton = m_buttons->button(QDialogButtonBox::Help);
    helpButton->setDefault(false);
    helpButton->setAutoDefault(false);
    helpButton->setText(tr("Help"));
    connect(helpButton, &QPushButton::clicked, m_container, &PageContainer::help);

    if (!url.isEmpty()) {
        QUrl actualUrl(url);
        const auto packId = extraInfo.value("pack_id");
        if (actualUrl.scheme().compare("modrinth", Qt::CaseInsensitive) == 0 && !packId.isEmpty()) {
            auto* page = dynamic_cast<ModrinthPage*>(m_container->getPage("modrinth"));
            if (page) {
                m_searchTerm = "#" + packId;
                page->setSearchTerm(m_searchTerm);
                selectPage(page->id());
            }
        } else if (m_importPage) {
            selectPage("import");
            m_importPage->setExtraInfo(extraInfo);
            m_importPage->setUrl(url);
        }
    }

    updateDialogState();
}

void NewInstanceDialog::setupWorkspace()
{
    ui->verticalLayout->removeWidget(ui->instanceDetailsPanel);
    ui->detailsLayout->setAlignment(ui->iconButton, Qt::AlignLeading);
    ui->detailsLayout->addSpacing(5);
    ui->detailsLayout->addWidget(m_copyTemplateDirCheckbox);
    ui->detailsLayout->addStretch(1);
    ui->instanceDetailsPanel->setMinimumWidth(200);
    ui->instanceDetailsPanel->setMaximumWidth(290);

    ui->verticalLayout->setContentsMargins(22, 14, 22, 16);
    ui->verticalLayout->setSpacing(14);
    ui->detailsLayout->setContentsMargins(17, 15, 17, 15);

    auto* heading = new QLabel(dialogTitle(), this);
    heading->setObjectName("instanceWorkflowTitle");
    ui->verticalLayout->addWidget(heading);

    m_container->hidePageList();
    m_container->hidePageHeader();

    auto* body = new QHBoxLayout;
    body->setSpacing(15);
    auto* content = new QVBoxLayout;
    content->setSpacing(8);

    m_sourceTabs = new QTabBar(this);
    m_sourceTabs->setObjectName("instanceSourceTabs");
#ifndef QT_NO_ACCESSIBILITY
    m_sourceTabs->setAccessibleName(m_workflow == Workflow::Browse ? tr("Modpack providers") : tr("Instance sources"));
#endif
    m_sourceTabs->setDrawBase(false);
    m_sourceTabs->setExpanding(false);
    m_sourceTabs->setElideMode(Qt::ElideNone);
    m_sourceTabs->setUsesScrollButtons(true);
    m_sourceTabs->setIconSize({ 17, 17 });
    content->addWidget(m_sourceTabs);
    for (auto* page : m_container->getPages()) {
        if (!page->shouldDisplay()) {
            continue;
        }
        const QString id = page->id();
        QString text = page->displayName();
        QIcon icon = page->icon();
        if (id == "vanilla") {
            text = tr("Create");
        } else if (id == "import") {
            text = tr("Import archive");
        } else if (id == "modrinth") {
            icon = QIcon(":/icons/multimc/scalable/instances/modrinth.svg");
        } else if (id == "flame") {
            icon = QIcon(":/icons/multimc/scalable/instances/flame.svg");
        }
        const int tab = m_sourceTabs->addTab(icon, text);
        m_sourceTabs->setTabData(tab, id);
        if (page == m_container->selectedPage()) {
            m_sourceTabs->setCurrentIndex(tab);
        }
    }
    connect(m_sourceTabs, &QTabBar::currentChanged, this, [this](int tab) {
        if (tab >= 0) {
            selectPage(m_sourceTabs->tabData(tab).toString());
        }
    });

    content->addWidget(m_container, 1);
    body->addLayout(content, 4);
    body->addWidget(ui->instanceDetailsPanel, 1);
    ui->verticalLayout->addLayout(body, 1);
    ui->verticalLayout->addWidget(m_buttons);

    setStyleSheet(R"(
        QLabel#instanceWorkflowTitle { font-size: 29px; font-weight: 700; }
        QTabBar#instanceSourceTabs::tab {
            background: palette(alternate-base);
            border: 1px solid palette(mid);
            border-radius: 8px;
            margin-right: 5px;
            padding: 7px 10px;
        }
        QTabBar#instanceSourceTabs::tab:hover { border-color: palette(highlight); }
        QTabBar#instanceSourceTabs::tab:selected {
            background: palette(button);
            border-color: palette(highlight);
            font-weight: 700;
        }
        QWidget#instanceDetailsPanel {
            background: palette(alternate-base);
            border: 1px solid palette(mid);
            border-radius: 12px;
        }
        QWidget#instanceDetailsPanel QLabel { background: transparent; }
        QLabel#detailsHeading { font-size: 15px; font-weight: 700; }
        QWidget#instanceDetailsPanel QLineEdit,
        QWidget#instanceDetailsPanel QComboBox { min-height: 27px; }
        QToolButton#iconButton {
            background: palette(base);
            border: 1px solid palette(mid);
            border-radius: 8px;
            padding: 4px;
        }
        QToolButton#iconButton:hover { border-color: palette(highlight); }
        QDialogButtonBox QPushButton { min-height: 25px; padding: 4px 12px; }
        QPushButton#workflowPrimary {
            background: palette(highlight);
            color: palette(highlighted-text);
            border: 1px solid palette(highlight);
            border-radius: 7px;
            font-weight: 700;
        }
        QPushButton#workflowPrimary:disabled {
            background: palette(button);
            color: palette(placeholder-text);
            border-color: palette(mid);
        }
    )");
}

void NewInstanceDialog::selectPage(const QString& pageId)
{
    if (m_container->selectPage(pageId)) {
        const QSignalBlocker blocker(m_sourceTabs);
        for (int tab = 0; tab < m_sourceTabs->count(); ++tab) {
            if (m_sourceTabs->tabData(tab).toString() == pageId) {
                m_sourceTabs->setCurrentIndex(tab);
                break;
            }
        }
    }
}

void NewInstanceDialog::reject()
{
    // This is just so that the pages get the close() call and can react to it, if needed.
    m_container->prepareToClose();

    QDialog::reject();
}

void NewInstanceDialog::accept()
{
    if (!m_creationTask || instName().isEmpty()) {
        return;
    }

    auto chosenDir = instDir();
    if (!QDir(chosenDir).exists()) {
        CustomMessageBox::selectable(
            this, tr("Directory unavailable"),
            tr("The instance directory \"%1\" is no longer accessible. Please choose another location.").arg(chosenDir),
            QMessageBox::Warning)
            ->exec();
        refreshInstDirBox();
        return;
    }

    // This is just so that the pages get the close() call and can react to it, if needed.
    if (!m_container->prepareToClose()) {
        return;
    }
    importIconNow();

    QDialog::accept();
}

QList<BasePage*> NewInstanceDialog::getPages()
{
    QList<BasePage*> pages;

    if (m_workflow == Workflow::Create) {
        pages.append(new CustomPage(this));
        m_importPage = new ImportPage(this);
        pages.append(m_importPage);
        pages.append(new FTBImportAPP::ImportFTBPage(this));
        return pages;
    }
    pages.append(new ModrinthPage(this));
    if (APPLICATION->capabilities() & Application::SupportsFlame) {
        pages.append(new FlamePage(this));
    } else {
        pages.append(new CurseForgeSetupPage(this));
    }
    pages.append(new AtlPage(this));
    pages.append(new FtbPage(this));
    pages.append(new LegacyFTB::Page(this));
    pages.append(new TechnicPage(this));

    return pages;
}

QString NewInstanceDialog::dialogTitle()
{
    return m_workflow == Workflow::Browse ? tr("Browse modpacks") : tr("New instance");
}

NewInstanceDialog::~NewInstanceDialog()
{
    delete ui;
}

void NewInstanceDialog::refreshInstDirBox()
{
    QString previouslySelected = ui->instDirBox->currentData().toString();
    ui->instDirBox->clear();

    auto addAccessibleDir = [this](const QString& dir, const QString& label) {
        if (dir.isEmpty())
            return;
        QString canonical = QDir(dir).canonicalPath();
        if (canonical.isEmpty())
            return;
        ui->instDirBox->addItem(label.isEmpty() ? canonical : label, canonical);
    };

    auto instDir = APPLICATION->settings()->get("InstanceDir").toString();
    addAccessibleDir(instDir, tr("Default (%1)").arg(instDir));
    for (const auto& dir : APPLICATION->settings()->get("AdditionalInstanceDirs").toStringList()) {
        addAccessibleDir(dir, {});
    }

    int idx = ui->instDirBox->findData(previouslySelected);
    ui->instDirBox->setCurrentIndex(idx >= 0 ? idx : 0);
}

void NewInstanceDialog::setSuggestedPack(const QString& name, InstanceTask* task)
{
    m_creationTask.reset(task);

    m_suggestedName = name;

    if (!m_nameFieldEditedByUser) {
        ui->instNameTextBox->blockSignals(true);
        ui->instNameTextBox->setText(name);
        updateDialogState();
        ui->instNameTextBox->blockSignals(false);
        m_nameFieldSelectedOnce = false;
    }
    m_importVersion.clear();

    if (!task) {
        ui->iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
        m_importIcon = false;
    }

    auto allowOK = task != nullptr && !instName().isEmpty();
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(allowOK);
}

void NewInstanceDialog::setSuggestedPack(const QString& name, QString version, InstanceTask* task)
{
    m_creationTask.reset(task);

    m_suggestedName = name;

    if (!m_nameFieldEditedByUser) {
        ui->instNameTextBox->blockSignals(true);
        ui->instNameTextBox->setText(name);
        updateDialogState();
        ui->instNameTextBox->blockSignals(false);
        m_nameFieldSelectedOnce = false;
    }
    m_importVersion = std::move(version);

    if (!task) {
        ui->iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
        m_importIcon = false;
    }

    auto allowOK = task != nullptr && !instName().isEmpty();
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(allowOK);
}

void NewInstanceDialog::setSuggestedIconFromFile(const QString& path, const QString& name)
{
    m_importIcon = true;
    m_importIconPath = path;
    m_importIconName = name;

    // Hmm, for some reason they can be to small
    ui->iconButton->setIcon(QIcon(path));
}

void NewInstanceDialog::setSuggestedIcon(const QString& key)
{
    m_importIcon = false;

    if (key == "default") {
        ui->iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
        return;
    }

    auto icon = APPLICATION->icons()->getIcon(key);

    ui->iconButton->setIcon(icon);
}

InstanceTask* NewInstanceDialog::extractTask()
{
    InstanceTask* extracted = m_creationTask.release();
    if (!extracted) {
        return nullptr;
    }

    extracted->setName(instName());
    extracted->setOriginalName(m_suggestedName.trimmed(), m_importVersion);

    extracted->setGroup(instGroup());
    extracted->setIcon(iconKey());
    extracted->setTargetDir(instDir());
    extracted->setCopyTemplateDir(copyTemplateDir());
    return extracted;
}

void NewInstanceDialog::updateDialogState()
{
    auto allowOK = m_creationTask && !instName().isEmpty();
    auto* okButton = m_buttons->button(QDialogButtonBox::Ok);
    if (okButton->isEnabled() != allowOK) {
        okButton->setEnabled(allowOK);
    }
}

QString NewInstanceDialog::instName() const
{
    auto result = ui->instNameTextBox->text().trimmed();
    if (!result.isEmpty()) {
        return result;
    }
    result = m_suggestedName.trimmed();
    if (!result.isEmpty()) {
        return result;
    }
    return QString();
}

bool NewInstanceDialog::copyTemplateDir() const
{
    return m_copyTemplateDirCheckbox->isChecked();
}

QString NewInstanceDialog::instGroup() const
{
    return ui->groupBox->currentText();
}
QString NewInstanceDialog::iconKey() const
{
    return m_instIconKey;
}

QString NewInstanceDialog::instDir() const
{
    return ui->instDirBox->currentData().toString();
}

void NewInstanceDialog::on_iconButton_clicked()
{
    importIconNow();  // so the user can switch back
    IconPickerDialog dlg(this);
    dlg.execWithSelection(m_instIconKey);

    if (dlg.result() == QDialog::Accepted) {
        m_instIconKey = dlg.selectedIconKey;
        ui->iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
        m_importIcon = false;
    }
}

void NewInstanceDialog::on_instNameTextBox_textChanged([[maybe_unused]] const QString& arg1)
{
    m_nameFieldEditedByUser = true;
    updateDialogState();
}

void NewInstanceDialog::importIconNow()
{
    if (m_importIcon) {
        APPLICATION->icons()->installIcon(m_importIconPath, m_importIconName);
        m_instIconKey = m_importIconName.mid(0, m_importIconName.lastIndexOf('.'));
        m_importIcon = false;
    }
}

bool NewInstanceDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == ui->instNameTextBox && event->type() == QEvent::FocusIn && !m_nameFieldSelectedOnce) {
        m_nameFieldSelectedOnce = true;
        QTimer::singleShot(0, ui->instNameTextBox, &QLineEdit::selectAll);
    }
    return QDialog::eventFilter(watched, event);
}

void NewInstanceDialog::selectedPageChanged(BasePage* previous, BasePage* selected)
{
    setSuggestedPack();
    if (m_workflow == Workflow::Create) {
        m_buttons->button(QDialogButtonBox::Ok)->setText(selected->id() == "vanilla" ? tr("Create instance") : tr("Import instance"));
    }
    auto* prevPage = dynamic_cast<ModpackProviderBasePage*>(previous);
    if (prevPage) {
        m_searchTerm = prevPage->getSerachTerm();
    }

    auto* nextPage = dynamic_cast<ModpackProviderBasePage*>(selected);
    if (nextPage) {
        nextPage->setSearchTerm(m_searchTerm);
    }
}
