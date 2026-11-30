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
 *      Authors: Andrew Okin
 *               Peterix
 *               Orochimarufan <orochimarufan.x3@gmail.com>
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

#include "Application.h"
#include "BuildConfig.h"
#include "FileSystem.h"

#include "MainWindow.h"
#include "ui/GuiUtil.h"
#include "ui_MainWindow.h"

#include <QDir>
#include <QFileInfo>
#include <QUrl>
#include <QUrlQuery>
#include <QVariant>

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QButtonGroup>
#include <QEventLoop>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QResizeEvent>
#include <QPainterPath>
#include <QPixmap>
#include <QProgressDialog>
#include <QPushButton>
#include <QScreen>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTextEdit>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QWidgetAction>
#include <memory>

#include <BaseInstance.h>
#include <BuildConfig.h>
#include <DesktopServices.h>
#include <InstanceList.h>
#include <MMCZip.h>
#include <icons/IconList.h>
#include <java/JavaInstallList.h>
#include <java/JavaUtils.h>
#include <launch/LaunchTask.h>
#include <minecraft/MinecraftInstance.h>
#include <minecraft/auth/AccountList.h>
#include <net/ApiRequest.h>
#include <net/NetJob.h>
#include <tools/BaseProfiler.h>
#include "InstanceWindow.h"

#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/CopyInstanceDialog.h"
#include "ui/dialogs/CreateShortcutDialog.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/ExportInstanceDialog.h"
#include "ui/dialogs/ExportPackDialog.h"
#include "ui/dialogs/IconPickerDialog.h"
#include "ui/dialogs/ImportResourceDialog.h"
#include "ui/dialogs/NewInstanceDialog.h"
#include "ui/dialogs/ProgressDialog.h"
#include "ui/dialogs/skins/SkinManageDialog.h"
#include "ui/instanceview/InstanceDelegate.h"
#include "ui/instanceview/InstanceProxyModel.h"
#include "ui/instanceview/InstanceView.h"
#include "ui/themes/ITheme.h"
#include "ui/themes/EmbervaleMotion.h"
#include "ui/themes/ThemeManager.h"
#include "ui/widgets/EditableLabel.h"
#include "ui/widgets/EmbervaleReleases.h"
#include "ui/widgets/EmbervaleSettings.h"
#include "ui/widgets/ProgressWidget.h"

#include "minecraft/PackProfile.h"
#include "minecraft/VersionFile.h"
#include "minecraft/WorldList.h"
#include "minecraft/mod/ModFolderModel.h"
#include "minecraft/mod/ResourcePackFolderModel.h"
#include "minecraft/mod/ShaderPackFolderModel.h"
#include "minecraft/mod/TexturePackFolderModel.h"
#include "minecraft/mod/tasks/LocalResourceParse.h"

#include "modplatform/ModIndex.h"
#include "modplatform/flame/FlameAPI.h"
#include "modplatform/flame/FlameModIndex.h"
#include "modplatform/modrinth/ModrinthAPI.h"

#include "KonamiCode.h"

#include "InstanceCopyTask.h"
#include "InstanceDirUpdate.h"

#include "Json.h"

#include "MMCTime.h"

namespace {
class LibraryBanner final : public QWidget {
   public:
    explicit LibraryBanner(QWidget* parent) : QWidget(parent) { setObjectName("libraryBanner"); }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        QPainterPath clip;
        clip.addRoundedRect(bounds, 15, 15);
        painter.setClipPath(clip);
        painter.fillRect(bounds, QColor("#251522"));
        if (!m_landscape.isNull()) {
            const QSizeF scaled = QSizeF(m_landscape.size()).scaled(bounds.size(), Qt::KeepAspectRatioByExpanding);
            painter.drawPixmap(QRectF(bounds.right() - scaled.width(), bounds.center().y() - scaled.height() / 2,
                                      scaled.width(), scaled.height()),
                               m_landscape, m_landscape.rect());
        }
        QLinearGradient shadow(bounds.topLeft(), bounds.topRight());
        shadow.setColorAt(0, QColor(32, 16, 29, 245));
        shadow.setColorAt(0.4, QColor(34, 17, 31, 214));
        shadow.setColorAt(0.78, QColor(34, 17, 31, 30));
        shadow.setColorAt(1, QColor(34, 17, 31, 12));
        painter.fillRect(bounds, shadow);
        painter.setClipping(false);
        painter.strokePath(clip, QPen(QColor(255, 196, 176, 55)));
    }

   private:
    const QPixmap m_landscape{ ":/backgrounds/embervale" };
};

enum class WorkspaceGlyph { Library, Build, Discover, News, Settings, Locations, Commands };

QIcon workspaceIcon(WorkspaceGlyph glyph)
{
    QPixmap image(48, 48);
    image.setDevicePixelRatio(2);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#927989"), 1.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    switch (glyph) {
        case WorkspaceGlyph::Library:
            for (qreal x : { 4.0, 13.0 }) {
                for (qreal y : { 4.0, 13.0 }) {
                    painter.drawRoundedRect(QRectF(x, y, 7, 7), 1.4, 1.4);
                }
            }
            break;
        case WorkspaceGlyph::Build:
            painter.drawRoundedRect(QRectF(4, 4, 16, 16), 3, 3);
            painter.drawLine(QPointF(8, 12), QPointF(16, 12));
            painter.drawLine(QPointF(12, 8), QPointF(12, 16));
            break;
        case WorkspaceGlyph::Discover: {
            painter.drawEllipse(QRectF(3, 3, 18, 18));
            const QPolygonF needle(QList<QPointF>{ { 15.8, 8.2 }, { 13.6, 13.6 }, { 8.2, 15.8 }, { 10.4, 10.4 } });
            painter.drawPolygon(needle);
            break;
        }
        case WorkspaceGlyph::News:
            painter.drawRoundedRect(QRectF(4, 4, 16, 16), 2.5, 2.5);
            for (qreal y : { 8.0, 12.0, 16.0 }) {
                painter.drawLine(QPointF(8, y), QPointF(y == 16 ? 13.5 : 16, y));
            }
            break;
        case WorkspaceGlyph::Settings:
            for (qreal y : { 6.0, 12.0, 18.0 }) {
                const qreal knob = y == 12 ? 15 : 9;
                painter.drawLine(QPointF(4, y), QPointF(knob - 2, y));
                painter.drawLine(QPointF(knob + 2, y), QPointF(20, y));
                painter.drawEllipse(QRectF(knob - 2, y - 2, 4, 4));
            }
            break;
        case WorkspaceGlyph::Locations: {
            QPainterPath folder;
            folder.moveTo(4, 7);
            folder.lineTo(10, 7);
            folder.lineTo(12, 9);
            folder.lineTo(20, 9);
            folder.lineTo(20, 18);
            folder.lineTo(4, 18);
            folder.closeSubpath();
            painter.drawPath(folder);
            break;
        }
        case WorkspaceGlyph::Commands:
            for (qreal x : { 6.0, 12.0, 18.0 }) {
                painter.drawEllipse(QRectF(x - 0.8, 11.2, 1.6, 1.6));
            }
            break;
    }
    return QIcon(image);
}

QString profileInUseFilter(const QString& profile, bool used)
{
    if (used) {
        return QObject::tr("%1 (in use)").arg(profile);
    } else {
        return profile;
    }
}
}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    resize(QSize(1200, 780).boundedTo(screen()->availableGeometry().size() - QSize(40, 50)));

    setWindowIcon(APPLICATION->logo());
    setWindowTitle(APPLICATION->applicationDisplayName());
#ifndef QT_NO_ACCESSIBILITY
    setAccessibleName(BuildConfig.LAUNCHER_DISPLAYNAME);
#endif

    // instance toolbar stuff
    {
        connect(ui->instanceToolBar, &QToolBar::orientationChanged, this, &MainWindow::updateInstanceToolBarOrientation);


        // if you try to add a widget to a toolbar in a .ui file
        // qt designer will delete it when you save the file >:(
        // HACK: the toolbar interferes with the sizing for some reason
        auto* infoWidget = new QWidget(this);
        auto* infoLayout = new QHBoxLayout(infoWidget);
        infoLayout->setContentsMargins(8, 4, 8, 4);
        infoLayout->setSpacing(7);

        m_changeIconButton = new QToolButton(infoWidget);
        m_changeIconButton->setObjectName(QStringLiteral("changeIconButton"));
        m_changeIconButton->setIconSize({ 24, 24 });
        m_changeIconButton->setAutoRaise(true);
        updateInstanceToolIcon("default");
        m_changeIconButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        connect(m_changeIconButton, &QToolButton::clicked, this, &MainWindow::on_actionChangeInstIcon_triggered);
        infoLayout->addWidget(m_changeIconButton);

        m_nameLabel = new EditableLabel(infoWidget);
        m_nameLabel->setObjectName(QStringLiteral("nameLabel"));
        m_nameLabel->setMinimumWidth(152);
        m_nameLabel->setText(tr("Choose an instance"));
        connect(m_nameLabel, &EditableLabel::textChanged, this, [this](const QString& newName) {
            if (m_selectedInstance == nullptr) {
                return;
            }
            auto* instances = APPLICATION->instances();
            const auto oldName = m_selectedInstance->name();
            const bool ok = instances->setData(instances->index(instances->getInstIndex(m_selectedInstance)), newName, Qt::EditRole);
            if (!ok) {
                m_nameLabel->setText(m_selectedInstance->name());
                return;
            }

            handleInstanceRename(oldName, m_selectedInstance->name());
            m_nameLabel->setText(m_selectedInstance->name());
        });

        infoLayout->addWidget(m_nameLabel);

        m_instanceInfoWidget = ui->instanceToolBar->insertWidgetBefore(ui->actionLaunchInstance, infoWidget);
        Q_ASSERT(m_instanceInfoWidget != nullptr);

        m_instanceToolBarTopSeparator = ui->instanceToolBar->insertSeparator(ui->actionLaunchInstance);
        ui->instanceToolBar->layout()->setSpacing(8);
        addToolBar(Qt::BottomToolBarArea, ui->instanceToolBar);
        ui->instanceToolBar->setAllowedAreas(Qt::BottomToolBarArea);
        ui->instanceToolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        updateInstanceToolBarOrientation(Qt::Horizontal);
    }

    // set the menu for the folders help, accounts, and export tool buttons
    {
        auto foldersMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionFoldersButton));
        ui->actionFoldersButton->setMenu(ui->foldersMenu);
        foldersMenuButton->setPopupMode(QToolButton::InstantPopup);

        helpMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionHelpButton));
        ui->actionHelpButton->setMenu(new QMenu(this));
        ui->actionHelpButton->menu()->addActions(ui->helpMenu->actions());
        ui->actionHelpButton->menu()->removeAction(ui->actionCheckUpdate);
        helpMenuButton->setPopupMode(QToolButton::InstantPopup);

        auto accountMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionAccountsButton));
        accountMenuButton->setPopupMode(QToolButton::InstantPopup);

        auto exportInstanceMenu = new QMenu(this);
        exportInstanceMenu->addAction(ui->actionExportInstanceZip);
        exportInstanceMenu->addAction(ui->actionExportInstanceMrPack);
        exportInstanceMenu->addAction(ui->actionExportInstanceFlamePack);
        ui->actionExportInstance->setMenu(exportInstanceMenu);

        auto* instanceMenu = new QMenu(this);
        instanceMenu->addActions({ ui->actionRenameInstance, ui->actionChangeInstIcon, ui->actionChangeInstGroup,
                                   ui->actionViewSelectedInstFolder, ui->actionCopyInstance, ui->actionExportInstance,
                                   ui->actionCreateInstanceShortcut });
        instanceMenu->addSeparator();
        instanceMenu->addAction(ui->actionDeleteInstance);
        m_instanceMoreButton = new QToolButton(ui->instanceToolBar);
        m_instanceMoreButton->setObjectName("instanceMoreButton");
        m_instanceMoreButton->setIcon(QIcon::fromTheme("custom-commands"));
        m_instanceMoreButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        m_instanceMoreButton->setPopupMode(QToolButton::InstantPopup);
        m_instanceMoreButton->setMenu(instanceMenu);
        ui->instanceToolBar->addWidget(m_instanceMoreButton);
    }

    // hide, disable and show stuff
    {
        ui->actionReportBug->setVisible(!BuildConfig.BUG_TRACKER_URL.isEmpty());
        ui->actionMATRIX->setVisible(!BuildConfig.MATRIX_URL.isEmpty());
        ui->actionDISCORD->setVisible(!BuildConfig.DISCORD_URL.isEmpty());
        ui->actionREDDIT->setVisible(!BuildConfig.SUBREDDIT_URL.isEmpty());

#ifndef Q_OS_MACOS
        ui->actionAddToPATH->setVisible(false);
#endif

        // disabled until we have an instance selected
        ui->instanceToolBar->setEnabled(false);
        setInstanceActionsEnabled(false);

        // add a close button at the end of the main toolbar when running on gamescope / steam deck
        // this is only needed on gamescope because it defaults to an X11/XWayland session and
        // does not implement decorations
        if (qgetenv("XDG_CURRENT_DESKTOP") == "gamescope") {
            ui->mainToolBar->addAction(ui->actionCloseWindow);
        }

        ui->actionViewJavaFolder->setEnabled(BuildConfig.JAVA_DOWNLOADER_ENABLED);
    }

    {  // logs viewing
        connect(ui->actionViewLog, &QAction::triggered, this, [] { APPLICATION->showLogWindow(); });
    }

    // add the toolbar toggles to the view menu
    ui->viewMenu->addAction(ui->instanceToolBar->toggleViewAction());

    updateThemeMenu();
    updateMainToolBar();
    // OSX magic.
    setUnifiedTitleAndToolBarOnMac(true);

    // Global shortcuts
    {
        // you can't set QKeySequence::StandardKey shortcuts in qt designer >:(
        ui->actionAddInstance->setShortcut(QKeySequence::New);
        ui->actionSettings->setShortcut(QKeySequence::Preferences);
        ui->actionUndoTrashInstance->setShortcut(QKeySequence::Undo);
        ui->actionCloseWindow->setShortcut(QKeySequence::Close);
        connect(ui->actionCloseWindow, &QAction::triggered, APPLICATION, &Application::closeCurrentWindow);

        // FIXME: This is kinda weird. and bad. We need some kind of managed shutdown.
        auto q = new QShortcut(QKeySequence::Quit, this);
        connect(q, &QShortcut::activated, this, &MainWindow::close);
    }

    // Konami Code
    {
        secretEventFilter = new KonamiCode(this);
        connect(secretEventFilter, &KonamiCode::triggered, this, &MainWindow::konamiTriggered);
    }

    // Create the instance list widget
    {
        view = new InstanceView(ui->centralWidget);

        view->setSelectionMode(QAbstractItemView::SingleSelection);
        auto delegate = new ListViewDelegate(view);
        view->setItemDelegate(delegate);
        view->setFrameShape(QFrame::NoFrame);
        // do not show ugly blue border on the mac
        view->setAttribute(Qt::WA_MacShowFocusRect, false);
        connect(delegate, &ListViewDelegate::textChanged, this, &MainWindow::handleInstanceRename);

        view->installEventFilter(this);
        view->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(view, &QWidget::customContextMenuRequested, this, &MainWindow::showInstanceContextMenu);
        connect(view, &InstanceView::droppedURLs, this, &MainWindow::processURLs, Qt::QueuedConnection);

        proxymodel = new InstanceProxyModel(this);
        proxymodel->setSourceModel(APPLICATION->instances());
        proxymodel->sort(0);
        connect(proxymodel, &InstanceProxyModel::dataChanged, this, &MainWindow::instanceDataChanged);

        view->setModel(proxymodel);
        view->setSourceOfGroupCollapseStatus(
            [](const QString& groupName) -> bool { return APPLICATION->instances()->isGroupCollapsed(groupName); });
        connect(view, &InstanceView::groupStateChanged, APPLICATION->instances(), &InstanceList::on_GroupStateChanged);
        setupLibrary();
    }
    // The cat background
    {
        // set the cat action priority here so you can still see the action in qt designer
        ui->actionCAT->setPriority(QAction::LowPriority);
        m_catSeparator = ui->mainToolBar->insertSeparator(ui->actionCAT);
        updateCatState();
        connect(ui->actionCAT, &QAction::toggled, this, &MainWindow::onCatToggled);
        connect(APPLICATION, &Application::currentCatChanged, this, &MainWindow::onCatChanged);
    }

    // Togglable status bar
    {
        bool statusBarVisible = APPLICATION->settings()->get("StatusBarVisible").toBool();
        ui->actionToggleStatusBar->setChecked(statusBarVisible);
        connect(ui->actionToggleStatusBar, &QAction::toggled, this, &MainWindow::setStatusBarVisibility);
        setStatusBarVisibility(statusBarVisible);
    }

    // Lock toolbars
    {
        bool toolbarsLocked = APPLICATION->settings()->get("ToolbarsLocked").toBool();
        ui->actionLockToolbars->setChecked(toolbarsLocked);
        connect(ui->actionLockToolbars, &QAction::toggled, this, &MainWindow::lockToolbars);
        lockToolbars(toolbarsLocked);
    }
    // start instance when double-clicked
    connect(view, &InstanceView::activated, this, &MainWindow::instanceActivated);

    // track the selection -- update the instance toolbar
    connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this, &MainWindow::instanceChanged);

    // track icon changes and update the toolbar!
    connect(APPLICATION->icons(), &IconList::iconUpdated, this, &MainWindow::iconUpdated);

    // handle newly added instances
    connect(APPLICATION->instances(), &InstanceList::instanceSelectRequest, this, &MainWindow::instanceSelectRequest);

    // When the global settings page closes, we want to know about it and update our state
    connect(APPLICATION, &Application::globalSettingsApplied, this, &MainWindow::globalSettingsClosed);

    m_statusLeft = new QLabel(tr("No instance selected"), this);
    m_statusCenter = new QLabel(tr("Total playtime: 0s"), this);
    statusBar()->addPermanentWidget(m_statusLeft, 1);
    statusBar()->addPermanentWidget(m_statusCenter, 0);

    // Add "manage accounts" button, right align
    QWidget* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->mainToolBar->insertWidget(ui->actionAccountsButton, spacer);

    // Use undocumented property... https://stackoverflow.com/questions/7121718/create-a-scrollbar-in-a-submenu-qt
    ui->accountsMenu->setStyleSheet("QMenu { menu-scrollable: 1; }");

    repopulateAccountsMenu();
    connect(ui->actionNoDefaultAccount, &QAction::triggered, this, &MainWindow::changeActiveAccount);

    // Update the menu when the active account changes.
    // Shouldn't have to use lambdas here like this, but if I don't, the compiler throws a fit.
    // Template hell sucks...
    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, this, [this] { defaultAccountChanged(); });
    connect(APPLICATION->accounts(), &AccountList::listActivityChanged, this, [this] { defaultAccountChanged(); });
    connect(APPLICATION->accounts(), &AccountList::listChanged, this, [this] { defaultAccountChanged(); });

    // Show initial account
    defaultAccountChanged();

    connect(ui->actionCheckUpdate, &QAction::triggered, this, &MainWindow::checkForUpdates);

    connect(ui->actionUndoTrashInstance, &QAction::triggered, this, &MainWindow::undoTrashInstance);

    setSelectedInstanceById(APPLICATION->settings()->get("SelectedInstance").toString());

    // removing this looks stupid
    view->setFocus();

    retranslateUi();
}

// macOS always has a native menu bar, so these fixes are not applicable
// Other systems may or may not have a native menu bar (most do not - it seems like only Ubuntu Unity does)
#ifndef Q_OS_MACOS
void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Alt && !APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool())
        ui->menuBar->setVisible(!ui->menuBar->isVisible());
    else
        QMainWindow::keyReleaseEvent(event);
}
#endif

void MainWindow::retranslateUi()
{
    if (m_selectedInstance) {
        m_statusLeft->setText(m_selectedInstance->getStatusbarDescription());
    } else {
        m_statusLeft->setText(tr("No instance selected"));
        m_nameLabel->setText(tr("Choose an instance"));
    }

    ui->retranslateUi(this);
    m_libraryTitle->setText(tr("Play space"));
    m_heroTitle->setText(tr("Minecraft: Java Edition"));
    m_librarySearch->setPlaceholderText(tr("Find an instance"));
#ifndef QT_NO_ACCESSIBILITY
    m_librarySearch->setAccessibleName(tr("Find an instance"));
    m_libraryCount->setAccessibleName(tr("Instance count"));
#endif
    m_browseModpacks->setText(tr("Discover"));
    m_libraryButton->setText(tr("Library"));
    m_createNavigation->setText(tr("Build"));
    m_releaseNavigation->setText(tr("What’s new"));
    ui->actionMoreNews->setText(tr("News && updates"));
    ui->actionCheckUpdate->setText(tr("Check for updates"));
    ui->actionEditInstance->setText(tr("Manage instance"));
    ui->actionKillInstance->setText(tr("Stop game"));
    m_instanceMoreButton->setText(tr("More actions"));
    m_newInstanceButton->setText(tr("Create instance"));
    m_settingsButton->setText(tr("Preferences"));
    m_foldersButton->setText(tr("Locations"));
    m_moreButton->setText(tr("Commands"));
    for (auto* button : m_workspaceBar->findChildren<QToolButton*>(QString(), Qt::FindDirectChildrenOnly)) {
        const auto label = QString(button->text()).replace("&&", "&");
        button->setToolTip(label);
#ifndef QT_NO_ACCESSIBILITY
        button->setAccessibleName(label);
#endif
    }
    updateLibraryCount();
    updateLibraryLayout();

    MinecraftAccountPtr defaultAccount = APPLICATION->accounts()->defaultAccount();
    if (defaultAccount) {
        auto profileLabel = profileInUseFilter(defaultAccount->displayName(), defaultAccount->isInUse());
        ui->actionAccountsButton->setText(profileLabel);
    }

    m_changeIconButton->setToolTip(ui->actionChangeInstIcon->toolTip());

    // replace the %1 with the launcher display name in some actions
    if (helpMenuButton->toolTip().contains("%1"))
        helpMenuButton->setToolTip(helpMenuButton->toolTip().arg(BuildConfig.LAUNCHER_DISPLAYNAME));

    for (auto action : ui->helpMenu->actions()) {
        if (action->text().contains("%1"))
            action->setText(action->text().arg(BuildConfig.LAUNCHER_DISPLAYNAME));
        if (action->toolTip().contains("%1"))
            action->setToolTip(action->toolTip().arg(BuildConfig.LAUNCHER_DISPLAYNAME));
    }
}

void MainWindow::setupLibrary()
{
    auto* shell = new QVBoxLayout;
    shell->setContentsMargins(0, 0, 0, 0);
    shell->setSpacing(0);
    ui->horizontalLayout->addLayout(shell, 1);
    auto* rail = m_workspaceBar = new QWidget(ui->centralWidget);
    rail->setObjectName("workspaceBar");
    auto* navigation = new QHBoxLayout(rail);
    navigation->setContentsMargins(24, 8, 24, 8);
    navigation->setSpacing(8);
    shell->addWidget(rail);

    auto* brand = new QWidget(rail);
    auto* brandLayout = new QHBoxLayout(brand);
    brandLayout->setContentsMargins(7, 0, 0, 0);
    brandLayout->setSpacing(9);
    auto* mark = new QLabel(brand);
    mark->setPixmap(APPLICATION->logo().pixmap(QSize(30, 30), devicePixelRatioF()));
    brandLayout->addWidget(mark);
    auto* name = new QLabel("Embervale", brand);
    name->setObjectName("libraryWordmark");
    m_libraryWordmark = name;
    brandLayout->addWidget(name, 1);
    navigation->addWidget(brand);
    navigation->addSpacing(16);

    const auto railButton = [rail, navigation](const char* name, const QIcon& icon, QAction* action = nullptr) {
        auto* button = new QToolButton(rail);
        button->setObjectName(name);
        button->setProperty("libraryNav", true);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setIconSize({ 17, 17 });
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        if (action) {
            button->setDefaultAction(action);
        }
        if (!icon.isNull()) {
            button->setIcon(icon);
        }
        navigation->addWidget(button);
        return button;
    };

    m_browseModpacks = new QAction(workspaceIcon(WorkspaceGlyph::Discover), QString(), this);
    connect(m_browseModpacks, &QAction::triggered, this, [this] { addInstance({}, {}, true); });

    m_libraryButton = railButton("libraryHome", workspaceIcon(WorkspaceGlyph::Library));
    connect(m_libraryButton, &QToolButton::clicked, this, [this] {
        showLibrary();
        if (m_workspaces->currentWidget() != m_libraryPage) {
            return;
        }
        m_librarySearch->clear();
        view->setFocus();
    });
    ui->actionAddInstance->setIcon(workspaceIcon(WorkspaceGlyph::Build));
    m_createNavigation = railButton("libraryCreate", {}, ui->actionAddInstance);
    m_browseNavigation = railButton("libraryBrowse", {}, m_browseModpacks);
    navigation->addStretch();
    m_releaseNavigation = railButton("libraryReleases", workspaceIcon(WorkspaceGlyph::News));
    connect(m_releaseNavigation, &QToolButton::clicked, this, &MainWindow::showReleaseWorkspace);
    m_foldersButton = railButton("libraryFolders", workspaceIcon(WorkspaceGlyph::Locations));
    m_foldersButton->setMenu(ui->foldersMenu);
    m_foldersButton->setPopupMode(QToolButton::InstantPopup);
    ui->actionSettings->setIcon(workspaceIcon(WorkspaceGlyph::Settings));
    m_settingsButton = railButton("librarySettings", {}, ui->actionSettings);

    auto* moreMenu = new QMenu(this);
    moreMenu->addMenu(ui->fileMenu);
    moreMenu->addMenu(ui->editMenu);
    moreMenu->addMenu(ui->viewMenu);
    moreMenu->addMenu(ui->helpMenu);
    if (qgetenv("XDG_CURRENT_DESKTOP") == "gamescope") {
        moreMenu->addAction(ui->actionCloseWindow);
    }
    m_moreButton = railButton("libraryMore", workspaceIcon(WorkspaceGlyph::Commands));
    m_moreButton->setMenu(moreMenu);
    m_moreButton->setPopupMode(QToolButton::InstantPopup);

    m_workspaces = new QStackedWidget(ui->centralWidget);
    m_workspaces->setObjectName("embervaleWorkspaces");
    shell->addWidget(m_workspaces, 1);
    m_libraryPage = new QWidget(m_workspaces);
    auto* content = m_libraryPage;
    content->setObjectName("libraryContent");
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 15, 28, 18);
    layout->setSpacing(16);
    m_workspaces->addWidget(content);

    auto* header = new QHBoxLayout;
    header->setSpacing(10);
    m_libraryTitle = new QLabel(content);
    m_libraryTitle->setObjectName("libraryTitle");
    header->addWidget(m_libraryTitle);
    header->addStretch();

    auto* accounts = m_libraryAccounts = new QToolButton(content);
    accounts->setObjectName("libraryAccounts");
    accounts->setDefaultAction(ui->actionAccountsButton);
    accounts->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    accounts->setPopupMode(QToolButton::InstantPopup);
    accounts->setFocusPolicy(Qt::StrongFocus);
    header->addWidget(accounts);

    m_newInstanceButton = new QToolButton(content);
    m_newInstanceButton->setObjectName("libraryPrimary");
    m_newInstanceButton->setDefaultAction(ui->actionAddInstance);
    m_newInstanceButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_newInstanceButton->setFocusPolicy(Qt::StrongFocus);
    header->addWidget(m_newInstanceButton);
    layout->addLayout(header);

    auto* banner = m_libraryBanner = new LibraryBanner(content);
    auto* bannerLayout = new QVBoxLayout(banner);
    bannerLayout->setContentsMargins(24, 14, 24, 16);
    banner->setFixedHeight(120);
    bannerLayout->addStretch();
    m_heroTitle = new QLabel(banner);
    m_heroTitle->setObjectName("libraryArtworkTitle");
    bannerLayout->addWidget(m_heroTitle);
    layout->addWidget(banner);

    auto* tools = new QHBoxLayout;
    tools->setSpacing(12);
    m_libraryCount = new QLabel(content);
    m_libraryCount->setObjectName("libraryCount");
    tools->addWidget(m_libraryCount);
    tools->addStretch();
    m_librarySearch = new QLineEdit(content);
    m_librarySearch->setObjectName("librarySearch");
    m_librarySearch->setMaximumWidth(292);
    m_librarySearch->setClearButtonEnabled(true);
    m_librarySearch->addAction(QIcon(":/backgrounds/search.svg"), QLineEdit::LeadingPosition);
    tools->addWidget(m_librarySearch, 1);
    layout->addLayout(tools);

    view->setObjectName("libraryGrid");
    view->setMinimumHeight(120);
    layout->addWidget(view, 1);
    connect(m_librarySearch, &QLineEdit::textChanged, this, [this](const QString& text) {
        const QString previous = APPLICATION->settings()->get("SelectedInstance").toString();
        const bool searching = !text.trimmed().isEmpty();
        if (searching) {
            view->setSearchActive(true);
        }
        proxymodel->setSearchText(text);
        if (!searching) {
            view->setSearchActive(false);
            setSelectedInstanceById(previous);
        }
        updateLibraryCount();
    });
    connect(proxymodel, &QAbstractItemModel::rowsInserted, this, &MainWindow::updateLibraryCount);
    connect(proxymodel, &QAbstractItemModel::rowsRemoved, this, &MainWindow::updateLibraryCount);
    connect(proxymodel, &QAbstractItemModel::modelReset, this, &MainWindow::updateLibraryCount);
    connect(new QShortcut(QKeySequence::Find, this), &QShortcut::activated, this, [this] {
        showLibrary();
        if (m_workspaces->currentWidget() != m_libraryPage) {
            return;
        }
        m_librarySearch->setFocus(Qt::ShortcutFocusReason);
        m_librarySearch->selectAll();
    });
    showLibrary();
}

void MainWindow::updateLibraryCount()
{
    const auto count = proxymodel->rowCount();
    m_libraryCount->setText(count == 1 ? tr("1 instance") : tr("%1 instances").arg(locale().toString(count)));
}

void MainWindow::showLibrary()
{
    showWorkspace(m_libraryPage, m_libraryButton);
}

bool MainWindow::showWorkspace(QWidget* workspace, QToolButton* navigation)
{
    if (m_operationWorkspace && workspace != m_operationWorkspace) {
        return false;
    }
    auto* previous = m_workspaces->currentWidget();
    if (m_settingsWorkspace && previous == m_settingsWorkspace && workspace != previous && !applySettings(true)) {
        return false;
    }

    if (workspace != previous) {
        if (auto* instanceWindow = qobject_cast<InstanceWindow*>(previous); instanceWindow && !instanceWindow->saveAll()) {
            return false;
        }
    }

    if (previous == m_libraryPage && workspace != previous) {
        m_libraryToolBarVisible = !ui->instanceToolBar->isHidden();
    }

    if (m_workspaces->indexOf(workspace) == -1) {
        m_workspaces->addWidget(workspace);
    }
    m_workspaces->setCurrentWidget(workspace);
    if (previous != workspace) {
        EmbervaleMotion::reveal(workspace);
    }
    ui->instanceToolBar->setVisible(workspace == m_libraryPage && m_libraryToolBarVisible);
    ui->instanceToolBar->toggleViewAction()->setEnabled(workspace == m_libraryPage);

    if (m_activeNavigation != navigation) {
        const auto mark = [](QToolButton* button, bool active) {
            if (button) {
                button->setProperty("workspaceActive", active);
                button->style()->unpolish(button);
                button->style()->polish(button);
                button->update();
            }
        };
        mark(m_activeNavigation, false);
        m_activeNavigation = navigation;
        mark(m_activeNavigation, true);
    }

    if (previous != workspace) {
        if (previous && previous == m_instanceWorkflow) {
            m_instanceWorkflow = nullptr;
            previous->deleteLater();
        }
        if (previous && previous == m_actionWorkspace) {
            m_actionWorkspace = nullptr;
            previous->deleteLater();
        }
    }
    return true;
}

void MainWindow::showSettingsWorkspace(BasePageProvider* provider, const QString& page)
{
    if (m_settingsWorkspace) {
        if (!page.isEmpty()) {
            m_settingsWorkspace->selectPage(page);
        }
        return;
    }
    auto* workspace = new EmbervaleSettings(provider, page, EmbervaleSettings::Mode::Global, m_workspaces);
    m_settingsWorkspace = workspace;
    connect(workspace, &EmbervaleSettings::saveRequested, this, [this] { applySettings(false); });
    connect(workspace, &EmbervaleSettings::backRequested, this, &MainWindow::showLibrary);
    showWorkspace(workspace, m_settingsButton);
}

bool MainWindow::applySettings(bool closing)
{
    auto* workspace = m_settingsWorkspace;
    const bool applied = closing ? workspace->prepareToClose() : workspace->saveAll();
    if (!applied) {
        return false;
    }
    if (closing) {
        m_settingsWorkspace = nullptr;
        workspace->deleteLater();
    }
    emit APPLICATION->globalSettingsApplied();
    return true;
}

bool MainWindow::showInstanceWorkspace(InstanceWindow* workspace)
{
    connect(workspace, &InstanceWindow::backRequested, this, &MainWindow::showLibrary, Qt::UniqueConnection);
    return showWorkspace(workspace, m_libraryButton);
}

bool MainWindow::showLogWorkspace(QWidget* workspace)
{
    return showWorkspace(workspace);
}

void MainWindow::removeWorkspace(QWidget* workspace)
{
    if (m_workspaces->currentWidget() == workspace) {
        showLibrary();
    }
    m_workspaces->removeWidget(workspace);
}

void MainWindow::showReleaseWorkspace()
{
    if (!m_releaseWorkspace) {
        m_releaseWorkspace = new EmbervaleReleases(m_workspaces);
    }
    showWorkspace(m_releaseWorkspace, m_releaseNavigation);
}

void MainWindow::showActionWorkspace(QDialog* dialog)
{
    auto* workspace = new QWidget(m_workspaces);
    auto* layout = new QVBoxLayout(workspace);
    layout->setContentsMargins(24, 18, 24, 16);
    layout->setSpacing(13);
    auto* title = new QLabel(dialog->windowTitle(), workspace);
    title->setTextFormat(Qt::PlainText);
    title->setObjectName("operationHeading");
    layout->addWidget(title);
    dialog->setParent(workspace, Qt::Widget);
    layout->addWidget(dialog, 1);
    if (!showWorkspace(workspace, m_libraryButton)) {
        workspace->deleteLater();
        return;
    }
    m_actionWorkspace = workspace;
    connect(dialog, &QDialog::finished, this, [this, workspace] {
        if (m_actionWorkspace == workspace) {
            showLibrary();
        }
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

QMenu* MainWindow::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(ui->mainToolBar->toggleViewAction());

    filteredMenu->addAction(ui->actionToggleStatusBar);
    filteredMenu->addAction(ui->actionLockToolbars);

    return filteredMenu;
}
void MainWindow::setStatusBarVisibility(bool state)
{
    statusBar()->setVisible(state);
    APPLICATION->settings()->set("StatusBarVisible", state);
}
void MainWindow::lockToolbars(bool state)
{
    ui->mainToolBar->setMovable(!state);
    ui->instanceToolBar->setMovable(!state);
    APPLICATION->settings()->set("ToolbarsLocked", state);
}

void MainWindow::konamiTriggered()
{
    QString gradient =
        " stop:0 rgba(125, 0, 0, 255), stop:0.166 rgba(125, 125, 0, 255), stop:0.333 rgba(0, 125, 0, 255), stop:0.5 rgba(0, 125, 125, "
        "255), stop:0.666 rgba(0, 0, 125, 255), stop:0.833 rgba(125, 0, 125, 255), stop:1 rgba(125, 0, 0, 255));";
    QString stylesheet = "background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0," + gradient;
    if (ui->mainToolBar->styleSheet() == stylesheet) {
        ui->mainToolBar->setStyleSheet("");
        ui->instanceToolBar->setStyleSheet("");
        ui->centralWidget->setStyleSheet("");
        ui->statusBar->setStyleSheet("");
        qDebug() << "Super Secret Mode DEACTIVATED!";
    } else {
        ui->mainToolBar->setStyleSheet(stylesheet);
        ui->instanceToolBar->setStyleSheet("background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1," + gradient);
        ui->centralWidget->setStyleSheet("background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:1," + gradient);
        ui->statusBar->setStyleSheet(stylesheet);
        qDebug() << "Super Secret Mode ACTIVATED!";
    }
}

void MainWindow::showInstanceContextMenu(const QPoint& pos)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    QList<QAction*> actions;

    auto* actionSep = new QAction("", menu);
    actionSep->setSeparator(true);

    bool onInstance = view->indexAt(pos).isValid();
    if (onInstance) {
        // reuse the file menu actions
        actions = ui->fileMenu->actions();

        // remove the add instance action, launcher settings action and close action
        actions.removeFirst();
        actions.removeLast();
        actions.removeLast();

        actions.prepend(ui->actionChangeInstIcon);
        actions.prepend(ui->actionRenameInstance);

        // add header
        actions.prepend(actionSep);
        auto* actionVoid = new QAction(m_selectedInstance->name(), menu);
        actionVoid->setEnabled(false);
        actions.prepend(actionVoid);
    } else {
        auto group = view->groupNameAt(pos);

        auto* actionVoid = new QAction(group.isNull() ? BuildConfig.LAUNCHER_DISPLAYNAME : group, menu);
        actionVoid->setEnabled(false);

        auto* actionCreateInstance = new QAction(tr("&Create instance"), menu);
        actionCreateInstance->setToolTip(ui->actionAddInstance->toolTip());
        if (!group.isNull()) {
            QVariantMap instanceActionData;
            instanceActionData["group"] = group;
            actionCreateInstance->setData(instanceActionData);
        }

        connect(actionCreateInstance, &QAction::triggered, this, &MainWindow::on_actionAddInstance_triggered);

        actions.prepend(actionSep);
        actions.prepend(actionVoid);
        actions.append(actionCreateInstance);
        if (!group.isNull()) {
            auto* actionDeleteGroup = new QAction(tr("&Delete group"), menu);
            connect(actionDeleteGroup, &QAction::triggered, this, [this, group] { deleteGroup(group); });
            actions.append(actionDeleteGroup);

            auto* actionRenameGroup = new QAction(tr("&Rename group"), menu);
            connect(actionRenameGroup, &QAction::triggered, this, [this, group] { renameGroup(group); });
            actions.append(actionRenameGroup);

            QAction* actionChangeGroupIcon = new QAction(tr("Change group &icon"), this);
            connect(actionChangeGroupIcon, &QAction::triggered, this, [this, group] { setGroupIcon(group); });
            actions.append(actionChangeGroupIcon);

            if (!APPLICATION->instances()->getGroupIconKey(group).isEmpty()) {
                QAction* actionRemoveGroupIcon = new QAction(tr("Delete &group icon"), this);
                connect(actionRemoveGroupIcon, &QAction::triggered, this, [this, group] { removeGroupIcon(group); });
                actions.append(actionRemoveGroupIcon);
            }
        }
    }
    menu->addActions(actions);
    menu->popup(view->mapToGlobal(pos));
}

void MainWindow::updateMainToolBar()
{
    ui->menuBar->setVisible(APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());
    ui->mainToolBar->hide();
}

void MainWindow::updateLaunchButton()
{
    QMenu* launchMenu = ui->actionLaunchInstance->menu();
    if (launchMenu)
        launchMenu->clear();
    else
        launchMenu = new QMenu(this);
    if (m_selectedInstance)
        m_selectedInstance->populateLaunchMenu(launchMenu);
    ui->actionLaunchInstance->setMenu(launchMenu);
}

void MainWindow::updateThemeMenu()
{
    auto* themeMenu = ui->actionChangeTheme->menu();

    if (themeMenu) {
        themeMenu->deleteLater();
    }
    themeMenu = new QMenu(this);

    auto themes = APPLICATION->themeManager()->getValidApplicationThemes();

    auto currentThemeID = APPLICATION->settings()->get("ApplicationTheme").toString();
    for (auto* theme : themes) {
        auto* themeAction = new QAction(theme->name(), themeMenu);

        themeAction->setCheckable(true);
        themeAction->setChecked(currentThemeID == theme->id());
        themeAction->setData(theme->id());

        connect(themeAction, &QAction::triggered, APPLICATION, [id = theme->id(), themeMenu]() {
            APPLICATION->themeManager()->setApplicationTheme(id);
            APPLICATION->settings()->set("ApplicationTheme", id);
            for (auto* a : themeMenu->actions()) {
                a->setChecked(a->data().toString() == id);
            }
        });
        themeMenu->addAction(themeAction);
    }

    ui->actionChangeTheme->setMenu(themeMenu);
}

void MainWindow::repopulateAccountsMenu()
{
    ui->accountsMenu->clear();

    // NOTE: this is done so the accounts button text is not set to the accounts menu title
    QMenu* accountsButtonMenu = ui->actionAccountsButton->menu();
    if (accountsButtonMenu) {
        accountsButtonMenu->deleteLater();
    }
    accountsButtonMenu = new QMenu(this);
    ui->actionAccountsButton->setMenu(accountsButtonMenu);

    auto* accounts = APPLICATION->accounts();
    auto defaultAccount = accounts->defaultAccount();

    bool canChangeSkin = defaultAccount && (defaultAccount->accountType() == AccountType::MSA) && !defaultAccount->isActive();
    ui->actionManageSkins->setEnabled(canChangeSkin);

    QString activeProfileId = "";
    if (defaultAccount) {
        // this can be called before accountMenuButton exists
        if (ui->actionAccountsButton) {
            auto profileLabel = profileInUseFilter(defaultAccount->displayName(), defaultAccount->isInUse());
            ui->actionAccountsButton->setText(profileLabel);
        }
    }

    auto* accountsGroup = new QActionGroup(accountsButtonMenu);

    if (accounts->count() <= 0) {
        ui->actionNoAccountsAdded->setEnabled(false);
        ui->accountsMenu->addAction(ui->actionNoAccountsAdded);
    } else {
        // TODO: Nicer way to iterate?
        for (int i = 0; i < accounts->count(); i++) {
            auto account = accounts->at(i);
            auto profileLabel = profileInUseFilter(account->displayName(), account->isInUse());
            auto* action = new QAction(profileLabel, accountsGroup);
            action->setData(i);
            action->setCheckable(true);
            if (defaultAccount == account) {
                action->setChecked(true);
            }

            auto face = account->getFace();
            if (!face.isNull()) {
                action->setIcon(face);
            } else {
                action->setIcon(QIcon::fromTheme("noaccount"));
            }

            const int highestNumberKey = 9;
            if (i < highestNumberKey) {
                action->setShortcut(QKeySequence(tr("Ctrl+%1").arg(i + 1)));
            }

            ui->accountsMenu->addAction(action);
            connect(action, &QAction::triggered, this, &MainWindow::changeActiveAccount);
        }
    }

    ui->accountsMenu->addSeparator();

    ui->actionNoDefaultAccount->setData(-1);
    ui->actionNoDefaultAccount->setChecked(!defaultAccount);
    ui->actionNoDefaultAccount->setActionGroup(accountsGroup);

    ui->accountsMenu->addAction(ui->actionNoDefaultAccount);

    ui->accountsMenu->addSeparator();
    ui->accountsMenu->addAction(ui->actionManageSkins);
    ui->accountsMenu->addAction(ui->actionManageAccounts);

    if (!APPLICATION->capabilities().testFlag(Application::SupportsMSA)) {
        auto* configureSignIn = new QAction(QIcon::fromTheme("settings"), tr("Configure Microsoft sign-in…"), accountsButtonMenu);
        ui->accountsMenu->addAction(configureSignIn);
        connect(configureSignIn, &QAction::triggered, this, [this] { APPLICATION->ShowGlobalSettings(this, "apis"); });
    }

    accountsButtonMenu->addActions(ui->accountsMenu->actions());
}

/*
 * Assumes the sender is a QAction
 */
void MainWindow::changeActiveAccount()
{
    QAction* sAction = (QAction*)sender();

    // Profile's associated Mojang username
    if (sAction->data().typeId() != QMetaType::Int)
        return;

    QVariant action_data = sAction->data();
    bool valid = false;
    int index = action_data.toInt(&valid);
    if (!valid) {
        index = -1;
    }
    auto accounts = APPLICATION->accounts();
    accounts->setDefaultAccount(index == -1 ? nullptr : accounts->at(index));
    defaultAccountChanged();
}

void MainWindow::defaultAccountChanged()
{
    repopulateAccountsMenu();

    MinecraftAccountPtr account = APPLICATION->accounts()->defaultAccount();

    // FIXME: this needs adjustment for MSA
    if (account && account->profileName() != "") {
        auto profileLabel = profileInUseFilter(account->displayName(), account->isInUse());
        ui->actionAccountsButton->setText(profileLabel);
        auto face = account->getFace();
        if (face.isNull()) {
            ui->actionAccountsButton->setIcon(QIcon::fromTheme("noaccount"));
        } else {
            ui->actionAccountsButton->setIcon(face);
        }
        return;
    }

    // Set the icon to the "no account" icon.
    ui->actionAccountsButton->setIcon(QIcon::fromTheme("noaccount"));
    ui->actionAccountsButton->setText(tr("Accounts"));
}

bool MainWindow::eventFilter(QObject* obj, QEvent* ev)
{
    if (obj == view) {
        if (ev->type() == QEvent::KeyPress) {
            secretEventFilter->input(ev);
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(ev);
            switch (keyEvent->key()) {
                    /*
                case Qt::Key_Enter:
                case Qt::Key_Return:
                    activateInstance(m_selectedInstance);
                    return true;
                    */
                case Qt::Key_Delete:
                case Qt::Key_Backspace:
                    on_actionDeleteInstance_triggered();
                    return true;
                case Qt::Key_F5:
                    refreshInstances();
                    return true;
                case Qt::Key_F2:
                    on_actionRenameInstance_triggered();
                    return true;
                default:
                    break;
            }
        }
    }
    return QMainWindow::eventFilter(obj, ev);
}

void MainWindow::onCatToggled(bool state)
{
    setCatBackground(state);
    APPLICATION->settings()->set("TheCat", state);
}

void MainWindow::setCatBackground(bool enabled)
{
    view->setPaintCat(enabled);
    view->viewport()->repaint();
}

void MainWindow::updateCatState()
{
    SettingsObject* settings = APPLICATION->settings();
    const bool catEnabled = settings->get("EnableCat").toBool();
    bool catVisible = settings->get("TheCat").toBool();
    if (!catEnabled && catVisible) {
        settings->set("TheCat", false);
        catVisible = false;
    }

    ui->actionCAT->setVisible(catEnabled);
    m_catSeparator->setVisible(catEnabled);
    ui->actionCAT->setChecked(catVisible);
    setCatBackground(catVisible);
}

void MainWindow::runInstanceOperation(Task* task)
{
    if (!task->isFinished()) {
        auto* workspace = new QWidget(m_workspaces);
        auto* layout = new QVBoxLayout(workspace);
        layout->setContentsMargins(26, 22, 26, 20);
        layout->setSpacing(14);
        auto* heading = new QLabel(tr("Preparing your instance"), workspace);
        heading->setObjectName("operationHeading");
        layout->addWidget(heading);
        auto* card = new QFrame(workspace);
        card->setObjectName("operationCard");
        auto* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(16, 12, 16, 12);
        auto* progress = new ProgressWidget(card);
        cardLayout->addWidget(progress);
        auto* cancel = new QPushButton(tr("Cancel"), card);
        cancel->setEnabled(task->canAbort());
        cardLayout->addWidget(cancel, 0, Qt::AlignTrailing);
        layout->addWidget(card);
        layout->addStretch();

        if (!showWorkspace(workspace)) {
            workspace->deleteLater();
            return;
        }
        m_operationWorkspace = workspace;
        m_libraryButton->parentWidget()->setEnabled(false);
        connect(cancel, &QPushButton::clicked, task, &Task::abort);
        connect(task, &Task::abortStatusChanged, cancel, &QPushButton::setEnabled);
        connect(task, &Task::abortButtonTextChanged, cancel, &QPushButton::setText);
        QEventLoop completion;
        connect(task, &Task::finished, &completion, &QEventLoop::quit);
        progress->start(task);
        if (!task->isFinished()) {
            completion.exec();
        }
        m_operationWorkspace = nullptr;
        m_libraryButton->parentWidget()->setEnabled(true);
        removeWorkspace(workspace);
        workspace->deleteLater();
    }
    if (task->getState() == Task::State::Failed) {
        CustomMessageBox::selectable(this, tr("Instance operation failed"), task->failReason(), QMessageBox::Critical)->show();
    } else if (task->wasSuccessful() && !task->warnings().isEmpty()) {
        CustomMessageBox::selectable(this, tr("Instance warnings"), task->warnings().join('\n'), QMessageBox::Warning)->show();
    }
}

void MainWindow::instanceFromInstanceTask(InstanceTask* rawTask)
{
    unique_qobject_ptr<Task> task(APPLICATION->instances()->wrapInstanceTask(rawTask));
    runInstanceOperation(task.get());
}

void MainWindow::on_actionCopyInstance_triggered()
{
    if (!m_selectedInstance || m_operationWorkspace)
        return;

    const QString id = m_selectedInstance->id();
    auto* dialog = new CopyInstanceDialog(m_selectedInstance, this);
    dialog->layout()->setSizeConstraint(QLayout::SetDefaultConstraint);
    connect(dialog, &QDialog::accepted, this, [this, dialog, id] {
        auto* original = APPLICATION->instances()->getInstanceById(id);
        if (!original) {
            return;
        }
        auto* task = new InstanceCopyTask(original, dialog->getChosenOptions());
        task->setName(dialog->instName());
        task->setGroup(dialog->instGroup());
        task->setIcon(dialog->iconKey());
        instanceFromInstanceTask(task);
    });
    showActionWorkspace(dialog);
}

void MainWindow::addInstance(const QString& url, const QMap<QString, QString>& extra_info, bool browseCatalog)
{
    if (m_operationWorkspace) {
        return;
    }
    QString groupName;
    do {
        QObject* obj = sender();
        if (!obj)
            break;
        QAction* action = qobject_cast<QAction*>(obj);
        if (!action)
            break;
        auto map = action->data().toMap();
        if (!map.contains("group"))
            break;
        groupName = map["group"].toString();
    } while (0);

    if (groupName.isEmpty()) {
        groupName = APPLICATION->settings()->get("LastUsedGroupForNewInstance").toString();
    }

    if (m_settingsWorkspace && m_workspaces->currentWidget() == m_settingsWorkspace && !applySettings(true)) {
        return;
    }

    const bool browse = browseCatalog || QUrl(url).scheme().compare("modrinth", Qt::CaseInsensitive) == 0;
    const auto workflow = browse ? NewInstanceDialog::Workflow::Browse : NewInstanceDialog::Workflow::Create;
    auto* navigation = browse ? m_browseNavigation : m_createNavigation;
    auto* dialog = new NewInstanceDialog(groupName, url, extra_info, m_workspaces, workflow);
    if (!showWorkspace(dialog, navigation)) {
        dialog->deleteLater();
        return;
    }
    m_instanceWorkflow = dialog;
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        APPLICATION->settings()->set("LastUsedGroupForNewInstance", dialog->instGroup());
        APPLICATION->settings()->set("LastUsedInstDirForNewInstance", dialog->instDir());
        auto* task = dialog->extractTask();
        m_instanceWorkflow = nullptr;
        removeWorkspace(dialog);
        if (task) {
            instanceFromInstanceTask(task);
        }
        dialog->deleteLater();
    });
    connect(dialog, &QDialog::rejected, this, &MainWindow::showLibrary);
}

void MainWindow::on_actionAddInstance_triggered()
{
    addInstance();
}

void MainWindow::processURLs(QList<QUrl> urls)
{
    // NOTE: This loop only processes one dropped file!
    for (auto& url : urls) {
        if (url.isEmpty() || url.toString().trimmed().isEmpty())
            continue;

        qDebug() << "Processing" << url;

        // The isLocalFile() check below doesn't work as intended without an explicit scheme.
        if (url.scheme().isEmpty())
            url.setScheme("file");

        ModPlatform::IndexedVersion version;
        QMap<QString, QString> extra_info;
        QUrl local_url;
        if (!url.isLocalFile()) {  // download the remote resource and identify
            if (url.scheme().compare("modrinth", Qt::CaseInsensitive) == 0) {
                const auto packId = ModrinthAPI::getModpackIdFromUrl(url);
                if (!packId.isEmpty()) {
                    extra_info.insert("pack_id", packId);
                    addInstance(url.toString(), extra_info);
                } else {
                    CustomMessageBox::selectable(
                        this, tr("Error"),
                        tr("Unsupported Modrinth link.\n\nEmbervale supports modpack links such as "
                           "modrinth://modpack/fabulously-optimized."),
                        QMessageBox::Critical)
                        ->show();
                }
                continue;
            }

            const bool isExternalURLImport = (url.host().toLower() == "import") || (url.path().startsWith("/import", Qt::CaseInsensitive));

            QUrl dl_url;
            if (url.scheme() == "curseforge" || (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME && url.host() == "install")) {
                // need to find the download link for the modpack / resource
                // format of url curseforge://install?addonId=IDHERE&fileId=IDHERE
                // format of url binaryname://install?platform=curseforge&addonId=IDHERE&fileId=IDHERE
                QUrlQuery query(url);

                // check if this is a binaryname:// url
                if (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME) {
                    // check this is an curseforge platform request
                    if (query.queryItemValue("platform").toLower() != "curseforge") {
                        qDebug() << "Invalid mod distribution platform:" << query.queryItemValue("platform");
                        continue;
                    }
                }

                if (query.allQueryItemValues("addonId").isEmpty() || query.allQueryItemValues("fileId").isEmpty()) {
                    qDebug() << "Invalid curseforge link:" << url;
                    continue;
                }

                auto addonId = query.allQueryItemValues("addonId")[0];
                auto fileId = query.allQueryItemValues("fileId")[0];

                extra_info.insert("pack_id", addonId);
                extra_info.insert("pack_version_id", fileId);

                auto [job, array] = FlameAPI::getFile(addonId, fileId);

                connect(job.get(), &Task::failed, this, [this](const QString& reason) {
                    CustomMessageBox::selectable(this, tr("Error"), reason, QMessageBox::Critical)->show();
                });
                connect(job.get(), &Task::succeeded, this, [this, array, addonId, fileId, &dl_url, &version] {
                    qDebug() << "Returned CFURL Json:\n" << array->toStdString().c_str();
                    auto doc = Json::requireDocument(*array);
                    if (!doc) {
                        CustomMessageBox::selectable(this, tr("Error"), doc.error(), QMessageBox::Critical)->show();
                        return;
                    }
                    auto data = doc->object()["data"].toObject();
                    // No way to find out if it's a mod or a modpack before here
                    // And also we need to check if it ends with .zip, instead of any better way
                    auto versionRes = FlameMod::loadIndexedPackVersion(data);
                    if (!versionRes) {
                        CustomMessageBox::selectable(this, tr("Error"), versionRes.error(), QMessageBox::Critical)->show();
                        return;
                    }
                    version = versionRes.value();
                    auto fileName = version.fileName;

                    // Have to use ensureString then use QUrl to get proper url encoding
                    dl_url = QUrl(version.downloadUrl);
                    if (!dl_url.isValid()) {
                        CustomMessageBox::selectable(
                            this, tr("Error"),
                            tr("The modpack, mod, or resource %1 is blocked for third-parties! Please download it manually.").arg(fileName),
                            QMessageBox::Critical)
                            ->show();
                        return;
                    }
                });

                {  // drop stack
                    ProgressDialog dlUrlDialod(this);
                    dlUrlDialod.showSkipButton();
                    dlUrlDialod.execWithTask(job.get());
                }

            } else if (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME && !isExternalURLImport) {
                QVariantMap receivedData;
                const QUrlQuery query(url.query());
                const auto items = query.queryItems();
                for (auto it = items.begin(), end = items.end(); it != end; ++it)
                    receivedData.insert(it->first, it->second);
                emit APPLICATION->oauthReplyRecieved(receivedData);
                continue;
            } else if ((url.scheme() == "prismlauncher" || url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME) && isExternalURLImport) {
                // PrismLauncher URL protocol modpack import
                // works for any prism fork
                // preferred import format: prismlauncher://import?url=ENCODED
                const auto host = url.host().toLower();
                const auto path = url.path();

                QString encodedTarget;

                {
                    QUrlQuery query(url);
                    const auto values = query.allQueryItemValues("url");
                    if (!values.isEmpty()) {
                        encodedTarget = values.first();
                    }
                }

                // alternative import format: prismlauncher://import/ENCODED
                if (encodedTarget.isEmpty()) {
                    QString p = path;

                    if (p.startsWith("/import/", Qt::CaseInsensitive)) {
                        p = p.mid(QString("/import/").size());
                    } else if (host == "import" && p.startsWith("/")) {
                        p = p.mid(1);
                    }

                    if (!p.isEmpty() && p != "/import") {
                        encodedTarget = p;
                    }
                }

                if (encodedTarget.isEmpty()) {
                    CustomMessageBox::selectable(this, tr("Error"), tr("Invalid import link: missing 'url' parameter."),
                                                 QMessageBox::Critical)
                        ->show();
                    continue;
                }

                const QString decodedStr = QUrl::fromPercentEncoding(encodedTarget.toUtf8()).trimmed();

                QUrl target = QUrl::fromUserInput(decodedStr);

                // Validate: only allow http(s)
                if (!target.isValid() || (target.scheme() != "https" && target.scheme() != "http")) {
                    CustomMessageBox::selectable(this, tr("Error"), tr("Invalid import link: URL must be http(s)."), QMessageBox::Critical)
                        ->show();
                    continue;
                }

                const auto res = QMessageBox::question(
                    this, tr("Install modpack"),
                    tr("Do you want to download and import a modpack from:\n%1\n\nURL:\n%2").arg(target.host(), target.toString()),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
                if (res != QMessageBox::Yes) {
                    continue;
                }

                dl_url = target;
            } else {
                dl_url = url;
            }

            if (!dl_url.isValid()) {
                continue;  // no valid url to download this resource
            }

            const QString path = dl_url.host() + '/' + dl_url.path();
            auto entry = APPLICATION->metacache()->resolveEntry("general", path);
            entry->setStale(true);
            auto dl_job = unique_qobject_ptr<NetJob>(new NetJob(tr("Modpack download"), APPLICATION->network()));
            dl_job->addNetAction(Net::ApiRequest::makeCached(dl_url, entry));
            auto archivePath = entry->getFullPath();

            bool dl_success = false;
            connect(dl_job.get(), &Task::failed, this,
                    [this](QString reason) { CustomMessageBox::selectable(this, tr("Error"), reason, QMessageBox::Critical)->show(); });
            connect(dl_job.get(), &Task::succeeded, this, [&dl_success] { dl_success = true; });

            {  // drop stack
                ProgressDialog dlUrlDialod(this);
                dlUrlDialod.showSkipButton();
                dlUrlDialod.execWithTask(dl_job.get());
            }

            if (!dl_success) {
                continue;  // no local file to identify
            }
            local_url = QUrl::fromLocalFile(archivePath);

        } else {
            local_url = url;
        }

        auto localFileName = QDir::toNativeSeparators(local_url.toLocalFile());
        QFileInfo localFileInfo(localFileName);

        if (localFileName.isEmpty() || !localFileInfo.exists()) {
            qDebug() << "Ignoring invalid path" << localFileName;
            continue;
        }

        auto type = ResourceUtils::identify(localFileInfo);

        if (ModPlatform::ResourceTypeUtils::g_VALID_RESOURCES.count(type) == 0) {  // probably instance/modpack
            addInstance(localFileName, extra_info);
            continue;
        }

        if (APPLICATION->instances()->count() <= 0) {
            CustomMessageBox::selectable(this, tr("No instance!"),
                                         tr("No instance available to add the resource to.\nPlease create a new instance before "
                                            "attempting to install this resource again."),
                                         QMessageBox::Critical)
                ->show();
            continue;
        }
        ImportResourceDialog dlg(localFileName, type, this);

        if (dlg.exec() != QDialog::Accepted)
            continue;

        qDebug() << "Adding resource" << localFileName << "to" << dlg.selectedInstanceKey;

        auto inst = APPLICATION->instances()->getInstanceById(dlg.selectedInstanceKey);
        auto minecraftInst = inst;

        switch (type) {
            case ModPlatform::ResourceType::ResourcePack:
                minecraftInst->resourcePackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::TexturePack:
                minecraftInst->texturePackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::DataPack:
                qWarning() << "Importing of Data Packs not supported at this time. Ignoring" << localFileName;
                break;
            case ModPlatform::ResourceType::Mod:
                minecraftInst->loaderModList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::ShaderPack:
                minecraftInst->shaderPackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::World:
                minecraftInst->worldList()->installWorld(localFileInfo);
                break;
            case ModPlatform::ResourceType::Unknown:
            default:
                qDebug() << "Can't Identify" << localFileName << "Ignoring it.";
                break;
        }
    }
}

void MainWindow::on_actionREDDIT_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.SUBREDDIT_URL));
}

void MainWindow::on_actionDISCORD_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.DISCORD_URL));
}

void MainWindow::on_actionMATRIX_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.MATRIX_URL));
}

void MainWindow::on_actionChangeInstIcon_triggered()
{
    if (!m_selectedInstance)
        return;

    IconPickerDialog dlg(this);
    dlg.execWithSelection(m_selectedInstance->iconKey());
    if (dlg.result() == QDialog::Accepted) {
        m_selectedInstance->setIconKey(dlg.selectedIconKey);
        auto icon = APPLICATION->icons()->getIcon(dlg.selectedIconKey);
        ui->actionChangeInstIcon->setIcon(icon);
        m_changeIconButton->setIcon(icon);
    }
}

void MainWindow::iconUpdated(QString icon)
{
    if (icon == m_currentInstIcon) {
        updateInstanceToolIcon(icon);
    }
}

void MainWindow::updateInstanceToolIcon(QString new_icon)
{
    m_currentInstIcon = new_icon;
    auto icon = APPLICATION->icons()->getIcon(m_currentInstIcon);
    ui->actionChangeInstIcon->setIcon(icon);
    m_changeIconButton->setIcon(icon);
}

void MainWindow::setSelectedInstanceById(const QString& id)
{
    if (id.isNull())
        return;
    const QModelIndex index = APPLICATION->instances()->getInstanceIndexById(id);
    if (index.isValid()) {
        QModelIndex selectionIndex = proxymodel->mapFromSource(index);
        view->selectionModel()->setCurrentIndex(selectionIndex, QItemSelectionModel::ClearAndSelect);
        updateStatusCenter();
    }
}

void MainWindow::on_actionChangeInstGroup_triggered()
{
    if (!m_selectedInstance)
        return;

    InstanceId instId = m_selectedInstance->id();
    QString src(APPLICATION->instances()->getInstanceGroup(instId));

    QStringList groups = APPLICATION->instances()->getGroups();
    groups.prepend("");
    int index = groups.indexOf(src);
    bool ok = false;
    QString dst = QInputDialog::getItem(this, tr("Group name"), tr("Enter a new group name."), groups, index, true, &ok);
    dst = dst.simplified();

    if (ok) {
        APPLICATION->instances()->setInstanceGroup(instId, dst);
    }
}

void MainWindow::deleteGroup(QString group)
{
    Q_ASSERT(!group.isEmpty());

    const int reply = QMessageBox::question(this, tr("Delete group"), tr("Are you sure you want to delete the group '%1'?").arg(group),
                                            QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes)
        APPLICATION->instances()->deleteGroup(group);
}

void MainWindow::setGroupIcon(QString group)
{
    Q_ASSERT(!group.isEmpty());

    InstanceList* instances = APPLICATION->instances();

    IconPickerDialog dlg(this);
    dlg.execWithSelection(instances->getGroupIconKey(group));

    if (dlg.result() == QDialog::Accepted) {
        instances->setGroupIconKey(group, dlg.selectedIconKey);
        view->updateGeometries();
        view->viewport()->update();
    }
}

void MainWindow::removeGroupIcon(QString group)
{
    Q_ASSERT(!group.isEmpty());

    InstanceList* instances = APPLICATION->instances();
    instances->setGroupIconKey(group, "");
    view->updateGeometries();
    view->viewport()->update();
}

void MainWindow::renameGroup(QString group)
{
    Q_ASSERT(!group.isEmpty());

    QString name = QInputDialog::getText(this, tr("Rename group"), tr("Enter a new group name."), QLineEdit::Normal, group);
    name = name.simplified();
    if (name.isNull() || name == group)
        return;

    const bool empty = name.isEmpty();
    const bool duplicate = APPLICATION->instances()->getGroups().contains(name, Qt::CaseInsensitive) && group.toLower() != name.toLower();

    if (empty || duplicate) {
        QMessageBox::warning(this, tr("Cannot rename group"), empty ? tr("Cannot set empty name.") : tr("Group already exists. :/"));
        return;
    }

    APPLICATION->instances()->renameGroup(group, name);
}

void MainWindow::undoTrashInstance()
{
    if (!APPLICATION->instances()->undoTrashInstance())
        QMessageBox::warning(
            this, tr("Failed to undo trashing instance"),
            tr("Some instances and shortcuts could not be restored.\nPlease check your trashbin to manually restore them."));
    ui->actionUndoTrashInstance->setEnabled(APPLICATION->instances()->trashedSomething());
}

void MainWindow::on_actionViewLauncherRootFolder_triggered()
{
    DesktopServices::openPath(".");
}

void MainWindow::on_actionViewInstanceFolder_triggered()
{
    QString str = APPLICATION->settings()->get("InstanceDir").toString();
    DesktopServices::openPath(str);
}

void MainWindow::on_actionViewCentralModsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->settings()->get("CentralModsDir").toString(), true);
}

void MainWindow::on_actionViewSkinsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->settings()->get("SkinsDir").toString(), true);
}

void MainWindow::on_actionViewIconThemeFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->themeManager()->getIconThemesFolder().path(), true);
}


void MainWindow::on_actionViewCatPackFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->themeManager()->getCatPacksFolder().path(), true);
}

void MainWindow::on_actionViewIconsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->icons()->getDirectory(), true);
}

void MainWindow::on_actionViewLogsFolder_triggered()
{
    DesktopServices::openPath("logs", true);
}

void MainWindow::on_actionViewJavaFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->javaPath(), true);
}

void MainWindow::on_actionViewTemplateFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->settings()->get("TemplateDir").toString(), true);
}

void MainWindow::refreshInstances()
{
    APPLICATION->instances()->loadList();
}

void MainWindow::checkForUpdates()
{
    showReleaseWorkspace();
    if (m_workspaces->currentWidget() == m_releaseWorkspace) {
        m_releaseWorkspace->checkForUpdates();
    }
}

void MainWindow::on_actionSettings_triggered()
{
    APPLICATION->ShowGlobalSettings(this, "global-settings");
}

void MainWindow::globalSettingsClosed()
{
    proxymodel->invalidate();
    proxymodel->sort(0);
    updateMainToolBar();
    updateLaunchButton();
    updateThemeMenu();
    repopulateAccountsMenu();
    updateStatusCenter();
    updateCatState();
    update();
}

void MainWindow::on_actionEditInstance_triggered()
{
    if (!m_selectedInstance)
        return;

    if (m_selectedInstance->canEdit()) {
        APPLICATION->showInstanceWindow(m_selectedInstance);
    } else {
        CustomMessageBox::selectable(this, tr("Instance not editable"),
                                     tr("This instance is not editable. It may be broken, invalid, or too old. Check logs for details."),
                                     QMessageBox::Critical)
            ->show();
    }
}

void MainWindow::on_actionManageSkins_triggered()
{
    auto account = APPLICATION->accounts()->defaultAccount();

    if (account && (account->accountType() == AccountType::MSA) && !account->isActive()) {
        showActionWorkspace(new SkinManageDialog(this, account));
    }
}

void MainWindow::on_actionManageAccounts_triggered()
{
    APPLICATION->ShowGlobalSettings(this, "accounts");
}

void MainWindow::on_actionReportBug_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.BUG_TRACKER_URL));
}

void MainWindow::on_actionClearMetadata_triggered()
{
    // This if contains side effects!
    if (!APPLICATION->metacache()->evictAll()) {
        CustomMessageBox::selectable(this, tr("Error"),
                                     tr("Metadata cache clear Failed!\nTo clear the metadata cache manually, press Folders -> Launcher "
                                        "Data, and after closing the launcher delete the folder named \"meta\"\n"),
                                     QMessageBox::Warning)
            ->show();
    }

    APPLICATION->metacache()->SaveNow();
}

#ifdef Q_OS_MACOS
void MainWindow::on_actionAddToPATH_triggered()
{
    auto binaryPath = APPLICATION->applicationFilePath();
    auto targetPath = QString("/usr/local/bin/%1").arg(BuildConfig.LAUNCHER_APP_BINARY_NAME);
    qDebug() << "Symlinking" << binaryPath << "to" << targetPath;

    QStringList args;
    args << "-e";
    args << QString("do shell script \"mkdir -p /usr/local/bin && ln -sf '%1' '%2'\" with administrator privileges")
                .arg(binaryPath, targetPath);
    auto outcome = QProcess::execute("/usr/bin/osascript", args);
    if (!outcome) {
        QMessageBox::information(this, tr("Successfully added %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME),
                                 tr("%1 was successfully added to your PATH. You can now start it by running `%2`.")
                                     .arg(BuildConfig.LAUNCHER_DISPLAYNAME, BuildConfig.LAUNCHER_APP_BINARY_NAME));
    } else {
        QMessageBox::critical(this, tr("Failed to add %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME),
                              tr("An error occurred while trying to add %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME));
    }
}
#endif

void MainWindow::on_actionOpenWiki_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.WIKI_URL));
}

void MainWindow::on_actionMoreNews_triggered()
{
    showReleaseWorkspace();
}

void MainWindow::onCatChanged(int)
{
    setCatBackground(APPLICATION->settings()->get("TheCat").toBool());
}

void MainWindow::on_actionAbout_triggered()
{
    showActionWorkspace(new AboutDialog(this));
}

void MainWindow::on_actionDeleteInstance_triggered()
{
    if (!m_selectedInstance) {
        return;
    }

    if (m_selectedInstance->isRunning()) {
        CustomMessageBox::selectable(this, tr("Cannot Delete Running Instance"),
                                     tr("The selected instance is currently running and cannot be deleted. Please stop the instance before "
                                        "attempting to delete it."),
                                     QMessageBox::Warning, QMessageBox::Ok)
            ->exec();
        return;
    }
    auto id = m_selectedInstance->id();

    QString shortcutStr;
    auto shortcuts = m_selectedInstance->shortcuts();
    if (!shortcuts.isEmpty())
        shortcutStr = tr(" and its %n registered shortcut(s)", "", shortcuts.size());
    auto response = CustomMessageBox::selectable(
                        this, tr("Confirm Deletion"),
                        tr("You are about to delete \"%1\"%2.\n"
                           "The instance will be sent to your %3 if possible. If this fails the instance will be permanently deleted!\n\n"
                           "Are you sure?")
                            .arg(m_selectedInstance->name(), shortcutStr, GuiUtil::trashName()),
                        QMessageBox::Warning, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                        ->exec();

    if (response != QMessageBox::Yes)
        return;

    if (!checkLinkedInstances(id, this, tr("Deleting")))
        return;

    if (APPLICATION->instances()->trashInstance(id)) {
        ui->actionUndoTrashInstance->setEnabled(APPLICATION->instances()->trashedSomething());
    } else {
        APPLICATION->instances()->deleteInstance(id);
    }
    APPLICATION->settings()->set("SelectedInstance", QString());
    selectionBad();
}

void MainWindow::on_actionExportInstanceZip_triggered()
{
    if (m_selectedInstance) {
        showActionWorkspace(new ExportInstanceDialog(m_selectedInstance, this));
    }
}

void MainWindow::on_actionExportInstanceMrPack_triggered()
{
    if (m_selectedInstance) {
        showActionWorkspace(new ExportPackDialog(m_selectedInstance, this));
    }
}

void MainWindow::on_actionExportInstanceFlamePack_triggered()
{
    if (m_selectedInstance) {
        if (auto cmp = m_selectedInstance->getPackProfile()->getComponent("net.minecraft");
            cmp && cmp->getVersionFile() && cmp->getVersionFile()->type == "snapshot") {
            QMessageBox msgBox(this);
            msgBox.setText("Snapshots are currently not supported by CurseForge modpacks.");
            msgBox.exec();
            return;
        }
        showActionWorkspace(new ExportPackDialog(m_selectedInstance, this, ModPlatform::ResourceProvider::FLAME));
    }
}

void MainWindow::on_actionRenameInstance_triggered()
{
    if (m_selectedInstance) {
        view->edit(view->currentIndex());
    }
}

void MainWindow::on_actionViewSelectedInstFolder_triggered()
{
    if (m_selectedInstance) {
        QString str = m_selectedInstance->instanceRoot();
        DesktopServices::openPath(QFileInfo(str));
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_operationWorkspace) {
        event->ignore();
        return;
    }
    showLibrary();
    if (m_workspaces->currentWidget() != m_libraryPage) {
        event->ignore();
        return;
    }
    for (auto* workspace : m_workspaces->findChildren<InstanceWindow*>(QString(), Qt::FindDirectChildrenOnly)) {
        if (!workspace->close()) {
            event->ignore();
            return;
        }
    }
    // Save the window state and geometry.
    APPLICATION->settings()->set("MainWindowState", QString::fromUtf8(saveState().toBase64()));
    APPLICATION->settings()->set("MainWindowGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    event->accept();
    emit isClosing();
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    updateLibraryLayout();
}

void MainWindow::updateLibraryLayout()
{
    if (!m_workspaceBar || !m_libraryBanner) {
        return;
    }
    const bool compact = width() < 1100;
    if (m_compactWorkspaceBar != compact) {
        m_compactWorkspaceBar = compact;
        m_libraryWordmark->setVisible(!compact);
        m_workspaceBar->layout()->setContentsMargins(compact ? 12 : 24, 8, compact ? 12 : 24, 8);
        for (auto* button : m_workspaceBar->findChildren<QToolButton*>(QString(), Qt::FindDirectChildrenOnly)) {
            button->setToolButtonStyle(compact ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextBesideIcon);
        }
        m_libraryAccounts->setToolButtonStyle(compact ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextBesideIcon);
    }
    m_libraryBanner->setVisible(height() >= 620);
}

void MainWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::instanceActivated(QModelIndex index)
{
    if (!index.isValid())
        return;
    QString id = index.data(InstanceList::InstanceIDRole).toString();
    MinecraftInstance* inst = APPLICATION->instances()->getInstanceById(id);
    if (!inst)
        return;

    if (APPLICATION->settings()->get("EditInstanceOnDoubleClick").toBool()) {
        if (inst->canEdit()) {
            APPLICATION->showInstanceWindow(inst);
        } else {
            CustomMessageBox::selectable(
                this, tr("Instance not editable"),
                tr("This instance is not editable. It may be broken, invalid, or too old. Check logs for details."), QMessageBox::Critical)
                ->show();
        }
        return;
    }
    APPLICATION->launch(inst);
}

void MainWindow::on_actionLaunchInstance_triggered()
{
    if (m_selectedInstance && !m_selectedInstance->isRunning()) {
        APPLICATION->launch(m_selectedInstance);
    }
}

void MainWindow::on_actionKillInstance_triggered()
{
    if (m_selectedInstance && m_selectedInstance->isRunning()) {
        APPLICATION->kill(m_selectedInstance);
    }
}

void MainWindow::on_actionCreateInstanceShortcut_triggered()
{
    if (!m_selectedInstance)
        return;

    CreateShortcutDialog shortcutDlg(m_selectedInstance, this);
    if (!shortcutDlg.exec())
        return;
    shortcutDlg.createShortcut();
}

void MainWindow::taskEnd()
{
    QObject* sender = QObject::sender();
    if (sender == m_versionLoadTask)
        m_versionLoadTask = NULL;

    sender->deleteLater();
}

void MainWindow::startTask(Task* task)
{
    connect(task, &Task::succeeded, this, &MainWindow::taskEnd);
    connect(task, &Task::failed, this, &MainWindow::taskEnd);
    task->start();
}

void MainWindow::instanceChanged(const QModelIndex& current, [[maybe_unused]] const QModelIndex& previous)
{
    disconnect(m_runningStatusConnection);
    disconnect(m_profilerConnection);
    m_selectedInstance = current.isValid()
        ? APPLICATION->instances()->getInstanceById(current.data(InstanceList::InstanceIDRole).toString())
        : nullptr;
    if (m_selectedInstance) {
        ui->instanceToolBar->setEnabled(true);
        setInstanceActionsEnabled(true);
        ui->actionLaunchInstance->setEnabled(m_selectedInstance->canLaunch());

        ui->actionKillInstance->setEnabled(m_selectedInstance->isRunning());
        ui->actionKillInstance->setVisible(m_selectedInstance->isRunning());
        ui->actionExportInstance->setEnabled(m_selectedInstance->canExport());
        m_nameLabel->setText(m_selectedInstance->name());
        m_statusLeft->setText(m_selectedInstance->getStatusbarDescription());
        updateStatusCenter();
        updateInstanceToolIcon(m_selectedInstance->iconKey());

        updateLaunchButton();

        if (!view->isSearching()) {
            APPLICATION->settings()->set("SelectedInstance", m_selectedInstance->id());
        }

        m_runningStatusConnection = connect(m_selectedInstance, &BaseInstance::runningStatusChanged, this, &MainWindow::refreshCurrentInstance);
        m_profilerConnection = connect(m_selectedInstance, &BaseInstance::profilerChanged, this, &MainWindow::refreshCurrentInstance);
    } else {
        if (!view->isSearching()) {
            APPLICATION->settings()->set("SelectedInstance", QString());
        }
        selectionBad();
        return;
    }
}

void MainWindow::instanceSelectRequest(QString id)
{
    m_librarySearch->clear();
    setSelectedInstanceById(id);
}

void MainWindow::instanceDataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight)
{
    auto current = view->selectionModel()->currentIndex();
    QItemSelection test(topLeft, bottomRight);
    if (test.contains(current)) {
        instanceChanged(current, current);
    }
}

void MainWindow::selectionBad()
{
    // start by reseting everything...
    m_selectedInstance = nullptr;
    m_statusLeft->setText(tr("No instance selected"));

    statusBar()->clearMessage();
    ui->instanceToolBar->setEnabled(false);
    setInstanceActionsEnabled(false);
    updateLaunchButton();
    m_nameLabel->setText(tr("Choose an instance"));
    updateInstanceToolIcon("default");

    // ...and then see if we can enable the previously selected instance
    if (!view->isSearching()) {
        setSelectedInstanceById(APPLICATION->settings()->get("SelectedInstance").toString());
    }
}

void MainWindow::checkInstancePathForProblems()
{
    QString instanceFolder = APPLICATION->settings()->get("InstanceDir").toString();
    if (FS::checkProblemticPathJava(QDir(instanceFolder))) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder contains \'!\' and this is known to cause Java problems!"));
        warning.setInformativeText(tr("You have now two options: <br/>"
                                      " - change the instance folder in the settings <br/>"
                                      " - move this installation of %1 to a different folder")
                                       .arg(BuildConfig.LAUNCHER_DISPLAYNAME));
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
    auto tempFolderText =
        tr("This is a problem: <br/>"
           " - The launcher will likely be deleted without warning by the operating system <br/>"
           " - close the launcher now and extract it to a real location, not a temporary folder");
    QString pathfoldername = QDir(instanceFolder).absolutePath();
    if (pathfoldername.contains("Rar$", Qt::CaseInsensitive)) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder contains \'Rar$\' - that means you haven't extracted the launcher archive!"));
        warning.setInformativeText(tempFolderText);
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    } else if (pathfoldername.startsWith(QDir::tempPath()) || pathfoldername.contains("/TempState/")) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder is in a temporary folder: \'%1\'!").arg(QDir::tempPath()));
        warning.setInformativeText(tempFolderText);
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
}

void MainWindow::updateStatusCenter()
{
    m_statusCenter->setVisible(APPLICATION->settings()->get("ShowGlobalGameTime").toBool());
    int64_t timePlayed = APPLICATION->playtimeSettings()->get("TotalPlayTime").toLongLong();
    if (timePlayed > 0) {
        m_statusCenter->setText(
            tr("Total playtime: %1")
                .arg(Time::prettifyDuration(timePlayed, APPLICATION->settings()->get("ShowGameTimeWithoutDays").toBool())));
    }
}
// "Instance actions" are actions that require an instance to be selected (i.e. "new instance" is not here)
// Actions that also require other conditions (e.g. a running instance) won't be changed.
void MainWindow::setInstanceActionsEnabled(bool enabled)
{
    ui->actionLaunchInstance->setEnabled(enabled);
    ui->actionKillInstance->setEnabled(enabled);
    ui->actionKillInstance->setVisible(enabled && m_selectedInstance && m_selectedInstance->isRunning());
    ui->actionRenameInstance->setEnabled(enabled);
    ui->actionChangeInstIcon->setEnabled(enabled);
    ui->actionEditInstance->setEnabled(enabled);
    ui->actionChangeInstGroup->setEnabled(enabled);
    ui->actionViewSelectedInstFolder->setEnabled(enabled);
    ui->actionExportInstance->setEnabled(enabled);
    ui->actionDeleteInstance->setEnabled(enabled);
    ui->actionCopyInstance->setEnabled(enabled);
    ui->actionCreateInstanceShortcut->setEnabled(enabled);
}

void MainWindow::refreshCurrentInstance()
{
    auto current = view->selectionModel()->currentIndex();
    instanceChanged(current, current);
}

void MainWindow::updateInstanceToolBarOrientation(Qt::Orientation orientation)
{
    ui->instanceToolBar->removeAction(ui->actionRenameInstance);
    ui->instanceToolBar->removeAction(ui->actionChangeInstIcon);

    m_instanceInfoWidget->setVisible(orientation == Qt::Horizontal);
}

void MainWindow::handleInstanceRename(const QString& before, const QString& after)
{
    const auto newRoot = askToUpdateInstanceDirName(m_selectedInstance, before, after, this);
    if (newRoot.isEmpty()) {
        return;
    }

    auto oldID = m_selectedInstance->id();
    auto newID = QFileInfo(newRoot).fileName();
    QString origGroup(APPLICATION->instances()->getInstanceGroup(oldID));
    bool syncGroup = origGroup != GroupId() && oldID != newID;
    if (syncGroup) {
        APPLICATION->instances()->setInstanceGroup(oldID, GroupId());
    }

    refreshInstances();
    setSelectedInstanceById(newID);

    if (syncGroup) {
        APPLICATION->instances()->setInstanceGroup(newID, origGroup);
    }
}
