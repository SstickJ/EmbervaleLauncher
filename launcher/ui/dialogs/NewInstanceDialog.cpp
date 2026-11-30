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
#include "DesktopServices.h"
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

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QDirListing>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListView>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QTabBar>
#include <QTextBrowser>
#include <QTextLayout>
#include <QTimer>
#include <QUrlQuery>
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
#include "ui/themes/EmbervaleMotion.h"
#include "ui/widgets/PageContainer.h"
#include "ui/widgets/ProjectItem.h"

namespace {
QString catalogTitle(const QModelIndex& index)
{
    const QString title = index.data(UserDataTypes::TITLE).toString();
    return title.isEmpty() ? index.data(Qt::DisplayRole).toString() : title;
}

class CatalogCardDelegate final : public QStyledItemDelegate {
   public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override { return { 222, 100 }; }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QStyleOptionViewItem item(option);
        initStyleOption(&item, index);
        const bool selected = item.state.testFlag(QStyle::State_Selected);
        const bool focused = item.state.testFlag(QStyle::State_HasFocus);
        const bool hovered = item.state.testFlag(QStyle::State_MouseOver);
        const QRect card = item.rect.adjusted(3, 3, -3, -3);

        painter->save();
        painter->setClipRect(card);
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(item.palette.color(selected || focused ? QPalette::Highlight : QPalette::Mid));
        painter->setBrush(item.palette.color(selected || hovered ? QPalette::Button : QPalette::AlternateBase));
        painter->drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);

        const QRect icon(card.left() + 12, card.top() + 12, 34, 34);
        item.icon.paint(painter, icon);
        const QRect titleRect(icon.right() + 9, icon.top(), qMax(0, card.right() - icon.right() - 20), icon.height());
        auto titleFont = item.font;
        titleFont.setBold(true);
        const QFontMetrics titleMetrics(titleFont);
        painter->setFont(titleFont);
        painter->setPen(item.palette.color(selected ? QPalette::Link : QPalette::WindowText));
        painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter,
                          titleMetrics.elidedText(catalogTitle(index), Qt::ElideRight, titleRect.width()));

        QString description = index.data(UserDataTypes::DESCRIPTION).toString();
        if (description.isEmpty()) {
            description = index.data(Qt::ToolTipRole).toString();
        }
        const auto descriptionRect = card.adjusted(12, 52, -12, -9);
        painter->setFont(item.font);
        painter->setPen(item.palette.color(QPalette::PlaceholderText));
        const auto summary = description.simplified();
        const QFontMetrics descriptionMetrics(item.font);
        QTextLayout text(summary, item.font);
        text.beginLayout();
        if (auto firstLine = text.createLine(); firstLine.isValid()) {
            firstLine.setLineWidth(descriptionRect.width());
            const auto firstLength = firstLine.textLength();
            if (descriptionRect.height() >= 2 * descriptionMetrics.lineSpacing() && firstLength < summary.size()) {
                painter->drawText(descriptionRect, Qt::AlignTop | Qt::AlignLeading, summary.left(firstLength).trimmed());
                painter->drawText(descriptionRect.translated(0, descriptionMetrics.lineSpacing()), Qt::AlignTop | Qt::AlignLeading,
                                  descriptionMetrics.elidedText(summary.mid(firstLength).trimmed(), Qt::ElideRight, descriptionRect.width()));
            } else {
                painter->drawText(descriptionRect, Qt::AlignTop | Qt::AlignLeading,
                                  descriptionMetrics.elidedText(summary, Qt::ElideRight, descriptionRect.width()));
            }
        }
        text.endLayout();
        painter->restore();
    }
};

void styleCatalogResults(QAbstractItemView* results)
{
    results->setProperty("embervaleCatalogResults", true);
    results->setMouseTracking(true);
    results->setAlternatingRowColors(false);
    results->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    results->setItemDelegate(new CatalogCardDelegate(results));
    if (auto* list = qobject_cast<QListView*>(results)) {
        list->setViewMode(QListView::IconMode);
        list->setFlow(QListView::LeftToRight);
        list->setWrapping(true);
        list->setResizeMode(QListView::Adjust);
        list->setMovement(QListView::Static);
        list->setDragEnabled(false);
        list->setGridSize(QSize(222, 100));
        list->setUniformItemSizes(true);
    }
}

void arrangeCatalog(QWidget* page)
{
    auto* results = page->findChild<QAbstractItemView*>("packView");
    auto* search = page->findChild<QLineEdit*>("searchEdit");
    auto* description = page->findChild<QTextBrowser*>("packDescription");
    auto* versions = page->findChild<QComboBox*>("versionSelectionBox");
    if (!results || !search || !description || !versions) {
        for (const QString& name : { QStringLiteral("publicPackList"), QStringLiteral("thirdPartyPackList"),
                                    QStringLiteral("privatePackList") }) {
            if (auto* list = page->findChild<QAbstractItemView*>(name)) {
                styleCatalogResults(list);
            }
        }
        return;
    }

    auto* providerSplitter = page->findChild<QSplitter*>("splitter");
    auto* filters = providerSplitter ? providerSplitter->widget(0) : nullptr;
    auto* sort = page->findChild<QComboBox*>("sortByBox");
    auto* filterButton = page->findChild<QPushButton*>("filterButton");
    if (auto* oldVersionLabel = page->findChild<QLabel*>("label")) {
        oldVersionLabel->hide();
    }
    styleCatalogResults(results);

    auto* catalog = new QWidget(page);
    auto* catalogLayout = new QVBoxLayout(catalog);
    catalogLayout->setContentsMargins(0, 0, 0, 0);
    catalogLayout->setSpacing(14);

    auto* bar = new QHBoxLayout;
    bar->setSpacing(9);
    search->setClearButtonEnabled(true);
    search->setPlaceholderText(NewInstanceDialog::tr("Find a modpack"));
    bar->addWidget(search, 1);
    if (sort) {
        bar->addWidget(sort);
    }
    if (filterButton) {
        filterButton->setText(NewInstanceDialog::tr("Filters"));
        bar->addWidget(filterButton);
    }
    auto* resultsPage = new QWidget(catalog);
    auto* resultsLayout = new QVBoxLayout(resultsPage);
    resultsLayout->setContentsMargins(0, 0, 0, 0);
    resultsLayout->setSpacing(16);
    resultsLayout->addLayout(bar);
    auto* body = new QHBoxLayout;
    body->setSpacing(14);
    if (filters) {
        const bool shown = !filters->isHidden();
        body->addWidget(filters);
        filters->setVisible(shown);
    }
    body->addWidget(results, 1);

    auto* details = new QFrame(catalog);
    details->setObjectName("catalogDetails");
    auto* detailsLayout = new QVBoxLayout(details);
    detailsLayout->setContentsMargins(14, 13, 14, 13);
    detailsLayout->setSpacing(8);
    auto* returnToResults = new QPushButton(NewInstanceDialog::tr("Back to results"), details);
    returnToResults->setMinimumHeight(44);
    returnToResults->setAutoDefault(false);
    detailsLayout->addWidget(returnToResults, 0, Qt::AlignLeading);
    auto* heading = new QLabel(details);
    heading->setObjectName("catalogPackTitle");
    heading->setTextFormat(Qt::PlainText);
    heading->setWordWrap(true);
    detailsLayout->addWidget(heading);
    detailsLayout->addWidget(description, 1);

    auto* versionLabel = new QLabel(NewInstanceDialog::tr("Pack &version"), details);
    versionLabel->setBuddy(versions);
    versions->setMinimumContentsLength(8);
    versions->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    detailsLayout->addWidget(versionLabel);
    detailsLayout->addWidget(versions);
    resultsLayout->addLayout(body, 1);
    auto* stages = new QStackedWidget(catalog);
    stages->addWidget(resultsPage);
    stages->addWidget(details);
    catalogLayout->addWidget(stages, 1);
    QObject::connect(returnToResults, &QPushButton::clicked, results, [results] {
        results->selectionModel()->clear();
        results->setFocus(Qt::OtherFocusReason);
    });
    if (providerSplitter) {
        providerSplitter->hide();
    }
    if (auto* column = qobject_cast<QBoxLayout*>(page->layout())) {
        column->addWidget(catalog, 1);
    } else if (auto* grid = qobject_cast<QGridLayout*>(page->layout())) {
        const int row = grid->rowCount();
        grid->addWidget(catalog, row, 0, 1, grid->columnCount());
        grid->setRowStretch(row, 1);
    }

    const auto openDetails = [stages, details, heading, returnToResults](const QModelIndex& current) {
        if (!current.isValid()) {
            return;
        }
        heading->setText(catalogTitle(current));
        stages->setCurrentWidget(details);
        returnToResults->setFocus(Qt::OtherFocusReason);
        EmbervaleMotion::reveal(details);
    };
    QObject::connect(results, &QAbstractItemView::clicked, details, openDetails);
    QObject::connect(results, &QAbstractItemView::activated, details, openDetails);
    QObject::connect(results->selectionModel(), &QItemSelectionModel::currentChanged, details,
                     [stages, resultsPage, heading](const QModelIndex& current) {
                         heading->setText(catalogTitle(current));
                         if (!current.isValid()) {
                             stages->setCurrentWidget(resultsPage);
                         }
                     });
}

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
        auto* title = new QLabel(NewInstanceDialog::tr("Find a CurseForge modpack"), this);
        title->setObjectName("detailsHeading");
        layout->addWidget(title);
        auto* description = new QLabel(NewInstanceDialog::tr("Search the public catalog in your browser."), this);
        description->setWordWrap(true);
        layout->addWidget(description);

        auto* search = new QLineEdit(this);
        search->setObjectName("curseForgeWebsiteSearch");
        search->setPlaceholderText(NewInstanceDialog::tr("Modpack name"));
        search->setAccessibleName(NewInstanceDialog::tr("CurseForge modpack search"));
        search->setClearButtonEnabled(true);
        auto* browse = new QPushButton(NewInstanceDialog::tr("Search on CurseForge"), this);
        browse->setAutoDefault(false);
        browse->setProperty("embervalePrimary", true);
        auto* searchRow = new QHBoxLayout();
        searchRow->addWidget(search, 1);
        searchRow->addWidget(browse);
        layout->addLayout(searchRow);

        auto* browserError = new QLabel(NewInstanceDialog::tr("Embervale could not open your web browser."), this);
        browserError->hide();
        layout->addWidget(browserError);
        const auto openCatalog = [search, browserError] {
            QUrl catalog(QStringLiteral("https://www.curseforge.com/minecraft/search"));
            QUrlQuery query;
            query.addQueryItem(QStringLiteral("class"), QStringLiteral("modpacks"));
            const auto term = search->text().trimmed();
            if (!term.isEmpty()) {
                query.addQueryItem(QStringLiteral("search"), QString::fromLatin1(QUrl::toPercentEncoding(term)));
            }
            catalog.setQuery(query);
            browserError->setVisible(!DesktopServices::openUrl(catalog));
        };
        connect(search, &QLineEdit::returnPressed, this, openCatalog);
        connect(browse, &QPushButton::clicked, this, openCatalog);

        auto* connection =
            new QLabel(NewInstanceDialog::tr(
                           "In-app results and resolving CurseForge dependencies in ZIP imports require an approved developer connection."),
                       this);
        connection->setWordWrap(true);
        layout->addWidget(connection);
        auto* settings = new QPushButton(NewInstanceDialog::tr("Open Services settings"), this);
        settings->setAutoDefault(false);
        connect(settings, &QPushButton::clicked, this, [this] { APPLICATION->ShowGlobalSettings(this, "apis"); });
        auto* developerAccess = new QPushButton(NewInstanceDialog::tr("About developer access"), this);
        developerAccess->setAutoDefault(false);
        connect(developerAccess, &QPushButton::clicked, this, [] {
            DesktopServices::openUrl(
                QUrl(QStringLiteral("https://support.curseforge.com/support/solutions/articles/"
                                    "9000208346-about-the-curseforge-api-and-how-to-apply-for-a-key")));
        });
        auto* links = new QHBoxLayout();
        links->addWidget(settings);
        links->addWidget(developerAccess);
        links->addStretch();
        layout->addLayout(links);
        layout->addStretch();
    }

    QString id() const override { return "flame"; }
    QString displayName() const override { return "CurseForge"; }
    QIcon icon() const override { return QIcon(":/icons/multimc/scalable/instances/flame.svg"); }
    QString helpPage() const override { return "Flame-platform"; }
};
}  // namespace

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
    auto* okButton = m_buttons->button(QDialogButtonBox::Ok);
    okButton->setObjectName("workflowPrimary");
    okButton->setProperty("embervalePrimary", true);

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
    okButton->setDefault(true);
    okButton->setAutoDefault(true);
    okButton->setText(m_workflow == Workflow::Browse ? tr("Add to library") : tr("Create instance"));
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
    ui->verticalLayout->setContentsMargins(28, 20, 28, 20);
    ui->verticalLayout->setSpacing(14);
    ui->detailsLayout->setContentsMargins(17, 15, 17, 15);

    auto* heading = new QLabel(dialogTitle(), this);
    heading->setObjectName("instanceWorkflowTitle");

    m_container->hidePageList();
    m_container->hidePageHeader();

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

    if (m_workflow == Workflow::Create) {
        setupCreateLayout(heading);
    } else {
        for (auto* page : m_container->getPages()) {
            if (auto* widget = dynamic_cast<QWidget*>(page)) {
                arrangeCatalog(widget);
            }
        }

        auto* options = new QPushButton(tr("Install options"), this);
        options->setCheckable(true);
        options->setAutoDefault(false);
        options->setIcon(QIcon(":/backgrounds/chevron-down.svg"));
        ui->detailsHeading->hide();
        for (auto* widget : { static_cast<QWidget*>(ui->iconButton), static_cast<QWidget*>(ui->nameLabel),
                              static_cast<QWidget*>(ui->instNameTextBox), static_cast<QWidget*>(ui->groupLabel),
                              static_cast<QWidget*>(ui->groupBox), static_cast<QWidget*>(ui->instDirLabel),
                              static_cast<QWidget*>(ui->instDirBox) }) {
            ui->detailsLayout->removeWidget(widget);
        }
        auto* installFields = new QGridLayout;
        installFields->setHorizontalSpacing(10);
        installFields->addWidget(ui->iconButton, 0, 0, 2, 1);
        installFields->addWidget(ui->nameLabel, 0, 1);
        installFields->addWidget(ui->instNameTextBox, 1, 1);
        installFields->addWidget(ui->groupLabel, 0, 2);
        installFields->addWidget(ui->groupBox, 1, 2);
        installFields->addWidget(ui->instDirLabel, 0, 3);
        installFields->addWidget(ui->instDirBox, 1, 3);
        installFields->setColumnStretch(1, 2);
        installFields->setColumnStretch(2, 1);
        installFields->setColumnStretch(3, 1);
        ui->detailsLayout->addLayout(installFields);
        ui->detailsLayout->addWidget(m_copyTemplateDirCheckbox);
        ui->instanceDetailsPanel->hide();
        connect(options, &QPushButton::toggled, this, [this, options](bool expanded) {
            ui->instanceDetailsPanel->setVisible(expanded);
            options->setIcon(QIcon(expanded ? ":/backgrounds/chevron-up.svg" : ":/backgrounds/chevron-down.svg"));
            EmbervaleMotion::reveal(ui->instanceDetailsPanel);
        });

        auto* footer = new QHBoxLayout;
        footer->setSpacing(10);
        footer->addWidget(options);
        footer->addStretch();
        footer->addWidget(m_buttons);
        ui->verticalLayout->addWidget(heading);
        ui->verticalLayout->addWidget(m_sourceTabs);
        ui->verticalLayout->addWidget(m_container, 1);
        ui->verticalLayout->addWidget(ui->instanceDetailsPanel);
        ui->verticalLayout->addLayout(footer);
    }

    setStyleSheet(R"(
        QLabel#instanceWorkflowTitle { font-size: 30px; font-weight: 700; }
        QWidget#instanceDetailsPanel, QFrame#instanceIdentityCard, QFrame#gameOptionsCard {
            background: palette(alternate-base);
            border: 1px solid palette(mid);
            border-radius: 12px;
        }
        QWidget#instanceDetailsPanel QLabel, QFrame#instanceIdentityCard QLabel, QFrame#gameOptionsCard QLabel {
            background: transparent;
        }
        QAbstractItemView[embervaleCatalogResults="true"] { background: transparent; border: none; }
        QFrame#catalogDetails { background: palette(base); border: 1px solid palette(mid); border-radius: 12px; }
        QTextBrowser#packDescription { background: transparent; border: none; }
        QLabel#catalogPackTitle { font-size: 18px; font-weight: 700; }
        QLabel#detailsHeading { font-size: 15px; font-weight: 700; }
        QFrame#instanceIdentityCard QLabel#nameLabel, QLabel#versionLabel, QLabel#loaderLabel { font-weight: 700; }
        QFrame#versionDivider { border: none; background: palette(mid); max-height: 1px; }
        QToolButton#iconButton {
            background: palette(base);
            border: 1px solid palette(mid);
            border-radius: 8px;
            padding: 4px;
        }
        QToolButton#iconButton:hover, QToolButton#iconButton:focus { border-color: palette(highlight); }
        QPushButton[loaderChoice="true"] { text-align: left; }
        QPushButton[loaderChoice="true"]:checked {
            background: palette(highlight);
            color: palette(highlighted-text);
            border-color: palette(highlight);
            font-weight: 700;
        }
        QPushButton[loaderChoice="true"]:checked:focus { border-color: palette(window-text); }
    )");
}

void NewInstanceDialog::setupCreateLayout(QLabel* heading)
{
    auto* form = new QWidget(this);
    form->setMaximumWidth(600);
    form->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* formLayout = new QVBoxLayout(form);
    formLayout->setContentsMargins(0, 0, 0, 0);
    formLayout->setSpacing(12);
    formLayout->addWidget(heading);
    formLayout->addWidget(m_sourceTabs);

    auto* scroll = new QScrollArea(form);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    auto* content = new QWidget;
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(12);
    scroll->setWidget(content);
    formLayout->addWidget(scroll, 1);

    auto* identity = new QFrame(content);
    identity->setObjectName("instanceIdentityCard");
    auto* identityLayout = new QHBoxLayout(identity);
    identityLayout->setContentsMargins(16, 12, 16, 12);
    identityLayout->setSpacing(13);
    auto* nameLayout = new QVBoxLayout;
    nameLayout->setSpacing(5);
    ui->detailsLayout->removeWidget(ui->iconButton);
    ui->detailsLayout->removeWidget(ui->nameLabel);
    ui->detailsLayout->removeWidget(ui->instNameTextBox);
    ui->iconButton->setIconSize({ 37, 37 });
    ui->nameLabel->setText(tr("Instance &name"));
    identityLayout->addWidget(ui->iconButton, 0, Qt::AlignVCenter);
    nameLayout->addWidget(ui->nameLabel);
    nameLayout->addWidget(ui->instNameTextBox);
    identityLayout->addLayout(nameLayout, 1);
    contentLayout->addWidget(identity);

    m_container->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    sizeToCreatePage(m_container->selectedPage());
    contentLayout->addWidget(m_container);

    ui->detailsHeading->hide();
    auto* options = new QPushButton(tr("Instance options"), content);
    options->setObjectName("instanceOptionsButton");
    options->setToolTip(tr("Group, install location, and instance template"));
    options->setCheckable(true);
    options->setAutoDefault(false);
    options->setIcon(QIcon(":/backgrounds/chevron-down.svg"));
    contentLayout->addWidget(options, 0, Qt::AlignLeading);

    for (auto* widget : { static_cast<QWidget*>(ui->groupLabel), static_cast<QWidget*>(ui->groupBox),
                          static_cast<QWidget*>(ui->instDirLabel), static_cast<QWidget*>(ui->instDirBox) }) {
        ui->detailsLayout->removeWidget(widget);
    }
    auto* optionsLayout = new QGridLayout;
    optionsLayout->setHorizontalSpacing(12);
    optionsLayout->setColumnStretch(0, 1);
    optionsLayout->setColumnStretch(1, 1);
    optionsLayout->addWidget(ui->groupLabel, 0, 0);
    optionsLayout->addWidget(ui->groupBox, 1, 0);
    optionsLayout->addWidget(ui->instDirLabel, 0, 1);
    optionsLayout->addWidget(ui->instDirBox, 1, 1);
    ui->detailsLayout->addLayout(optionsLayout);
    ui->detailsLayout->addWidget(m_copyTemplateDirCheckbox);
    contentLayout->addWidget(ui->instanceDetailsPanel);
    ui->instanceDetailsPanel->hide();
    contentLayout->addStretch(1);
    connect(options, &QPushButton::toggled, this, [this, options, scroll](bool expanded) {
        ui->instanceDetailsPanel->setVisible(expanded);
        EmbervaleMotion::reveal(ui->instanceDetailsPanel);
        options->setIcon(QIcon(expanded ? ":/backgrounds/chevron-up.svg" : ":/backgrounds/chevron-down.svg"));
        if (expanded) {
            QTimer::singleShot(0, scroll, [this, scroll] { scroll->ensureWidgetVisible(ui->instanceDetailsPanel); });
        }
    });

    formLayout->addWidget(m_buttons);
    auto* centeredLayout = new QHBoxLayout;
    centeredLayout->setSpacing(0);
    centeredLayout->addStretch(1);
    centeredLayout->addWidget(form, 100);
    centeredLayout->addStretch(1);
    ui->verticalLayout->addLayout(centeredLayout, 1);
}

void NewInstanceDialog::sizeToCreatePage(BasePage* selected)
{
    for (auto* page : m_container->getPages()) {
        auto* widget = dynamic_cast<QWidget*>(page);
        auto policy = widget->sizePolicy();
        policy.setVerticalPolicy(page == selected ? QSizePolicy::Preferred : QSizePolicy::Ignored);
        widget->setSizePolicy(policy);
    }
    m_container->layout()->invalidate();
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
    return m_workflow == Workflow::Browse ? tr("Discover modpacks") : tr("New instance");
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
        sizeToCreatePage(selected);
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
