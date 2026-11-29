// SPDX-License-Identifier: GPL-3.0-only
#include "EmbervaleSettings.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"
#include "DesktopServices.h"
#include "settings/SettingsObject.h"
#include "ui/pages/BasePageProvider.h"
#include "ui/themes/EmbervaleMotion.h"

namespace {
QToolButton* navigationButton(QWidget* parent, const char* name)
{
    auto* button = new QToolButton(parent);
    button->setObjectName(name);
    button->setCheckable(true);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    return button;
}
}  // namespace

EmbervaleSettings::EmbervaleSettings(BasePageProvider* provider, QString initialPage, Mode mode, QWidget* parent)
    : QWidget(parent), m_mode(mode)
{
    setObjectName("embervaleSettings");
    buildLayout();

    const auto names = groupNames();
    for (int group = 0; group < names.size(); ++group) {
        auto* heading = new QLabel(this);
        heading->setObjectName("settingsCategory");
        auto* links = new QVBoxLayout;
        links->setSpacing(5);
        m_groupRow->insertWidget(m_groupRow->count() - 1, heading);
        m_groupRow->insertLayout(m_groupRow->count() - 1, links);
        m_groupRow->insertSpacing(m_groupRow->count() - 1, 9);
        m_groups.append(heading);
        m_groupLinks.append(links);
    }
    const auto pages = provider->getPages();
    for (auto* page : pages) {
        auto* widget = dynamic_cast<QWidget*>(page);
        Q_ASSERT(widget);
        if (!widget) {
            delete page;
            continue;
        }
        widget->setParent(m_stack, Qt::Widget);
        page->setParentContainer(this);
        QWidget* panel = widget;
        if (m_mode == Mode::Global && page->id() != "launcher-settings") {
            auto* scroll = new QScrollArea(m_stack);
            scroll->setFrameShape(QFrame::NoFrame);
            scroll->setWidgetResizable(true);
            scroll->setWidget(widget);
            panel = scroll;
        }
        const int stackIndex = m_stack->addWidget(panel);
        auto* button = navigationButton(this, "settingsTab");
        button->setIconSize(QSize(15, 15));
        connect(button, &QToolButton::clicked, this, [this, page] { showPage(page); });
        const auto group = groupFor(page->id());
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        m_groupLinks[group]->addWidget(button);
        m_entries.append({ page, button, group, stackIndex });
    }
    retranslate();
    selectPage(std::move(initialPage));
}

void EmbervaleSettings::buildLayout()
{
    setStyleSheet(QStringLiteral(R"(
        QFrame#settingsRail {
            background: palette(base);
            border: 1px solid palette(mid);
            border-radius: 12px;
        }
        QWidget#settingsLinks { background: palette(base); }
        QLabel#settingsTitle { font-size: 30px; font-weight: 700; }
        QLabel#settingsPageTitle { font-size: 24px; font-weight: 700; }
        QLabel#settingsCategory {
            color: palette(placeholder-text);
            font-weight: 700;
            padding: 4px 9px 1px;
        }
        QToolButton#settingsTab {
            background: transparent;
            border: 1px solid transparent;
            border-radius: 8px;
            min-height: 24px;
            padding: 4px 9px;
            text-align: left;
        }
        QToolButton#settingsTab:hover:enabled { background: palette(alternate-base); }
        QToolButton#settingsTab:checked:enabled {
            background: palette(button);
            color: palette(link);
            font-weight: 700;
        }
        QToolButton#settingsTab:focus:enabled { border-color: palette(highlight); }
        QToolButton#settingsLaunch:enabled {
            background: palette(highlight);
            color: palette(highlighted-text);
            font-weight: 700;
        }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 20, 28, 20);
    root->setSpacing(14);
    m_title = new QLabel(this);
    m_title->setTextFormat(Qt::PlainText);
    m_title->setObjectName("settingsTitle");
    root->addWidget(m_title);

    auto* body = new QHBoxLayout;
    body->setSpacing(24);
    root->addLayout(body, 1);
    auto* rail = new QFrame(this);
    rail->setObjectName("settingsRail");
    auto* railLayout = new QVBoxLayout(rail);
    railLayout->setContentsMargins(7, 8, 7, 8);
    auto* navigation = new QScrollArea(rail);
    navigation->setFrameShape(QFrame::NoFrame);
    navigation->setWidgetResizable(true);
    auto* links = new QWidget;
    links->setObjectName("settingsLinks");
    m_groupRow = new QVBoxLayout(links);
    m_groupRow->setContentsMargins(0, 0, 0, 0);
    m_groupRow->setSpacing(4);
    m_groupRow->addStretch();
    navigation->setWidget(links);
    railLayout->addWidget(navigation);
    rail->setMinimumWidth(168);
    rail->setMaximumWidth(208);
    body->addWidget(rail);

    auto* content = new QVBoxLayout;
    content->setSpacing(12);
    body->addLayout(content, 1);
    m_pageTitle = new QLabel(this);
    m_pageTitle->setObjectName("settingsPageTitle");
    m_pageTitle->setTextFormat(Qt::PlainText);
    content->addWidget(m_pageTitle);
    m_stack = new QStackedWidget(this);
    m_stack->setMinimumSize(0, 0);
    m_stack->addWidget(new QWidget(m_stack));
    content->addWidget(m_stack, 1);

    m_footer = new QHBoxLayout;
    m_footer->setSpacing(10);
    content->addLayout(m_footer);
    auto* footer = this;
    if (m_mode == Mode::Global) {
        m_help = new QPushButton(footer);
        m_cancel = new QPushButton(footer);
        m_save = new QPushButton(footer);
        m_save->setObjectName("settingsSave");
        m_save->setProperty("embervalePrimary", true);
        connect(m_help, &QPushButton::clicked, this, &EmbervaleSettings::help);
        connect(m_cancel, &QPushButton::clicked, this, &EmbervaleSettings::backRequested);
        connect(m_save, &QPushButton::clicked, this, &EmbervaleSettings::saveRequested);
        m_footer->addWidget(m_help);
        m_footer->addStretch();
        m_footer->addWidget(m_cancel);
        m_footer->addWidget(m_save);
    }
}

QStringList EmbervaleSettings::groupNames() const
{
    if (m_mode == Mode::Global) {
        return { tr("Launcher"), tr("Game & Java"), tr("Connections") };
    }
    return { tr("Setup"), tr("Content"), tr("Play"), tr("Logs") };
}

int EmbervaleSettings::groupFor(const QString& pageId) const
{
    if (m_mode == Mode::Global) {
        if (pageId == "minecraft-settings" || pageId == "java-settings" || pageId == "external-tools") {
            return 1;
        }
        if (pageId == "accounts" || pageId == "apis" || pageId == "proxy-settings") {
            return 2;
        }
    } else {
        if (pageId == "mods" || pageId == "coremods" || pageId == "nilmods" || pageId == "resourcepacks" ||
            pageId == "datapacks" || pageId == "texturepacks" || pageId == "shaderpacks") {
            return 1;
        }
        if (pageId == "worlds" || pageId == "servers" || pageId == "screenshots") {
            return 2;
        }
        if (pageId == "console" || pageId == "logs") {
            return 3;
        }
    }
    return 0;
}

void EmbervaleSettings::setTitle(const QString& title)
{
    m_titleOverride = true;
    m_title->setText(title);
}

bool EmbervaleSettings::selectPage(QString pageId)
{
    if (pageId == "global-settings") {
        pageId = "launcher-settings";
    } else if (pageId == "log") {
        pageId = "console";
    }
    auto* wanted = getPage(pageId);
    if (wanted && wanted->shouldDisplay()) {
        showPage(wanted);
        return true;
    }
    selectGroup(0);
    if (!m_currentPage) {
        for (const auto& entry : m_entries) {
            if (entry.page->shouldDisplay()) {
                showPage(entry.page);
                break;
            }
        }
    }
    return m_currentPage != nullptr;
}

BasePage* EmbervaleSettings::getPage(QString pageId)
{
    for (const auto& entry : m_entries) {
        if (entry.page->id() == pageId) {
            return entry.page;
        }
    }
    return nullptr;
}

void EmbervaleSettings::selectGroup(int group)
{
    if (m_currentPage && groupFor(m_currentPage->id()) == group && m_currentPage->shouldDisplay()) {
        updateNavigation();
        return;
    }
    for (const auto& entry : m_entries) {
        if (entry.group == group && entry.page->shouldDisplay()) {
            showPage(entry.page);
            return;
        }
    }
    updateNavigation();
}

void EmbervaleSettings::showPage(BasePage* page)
{
    if (page != m_currentPage) {
        if (m_currentPage && m_active) {
            m_currentPage->closed();
        }
        m_currentPage = page;
        m_stack->setCurrentIndex(0);
        for (const auto& entry : m_entries) {
            if (entry.page == m_currentPage) {
                m_stack->setCurrentIndex(entry.stackIndex);
                EmbervaleMotion::reveal(m_stack->currentWidget());
                break;
            }
        }
        if (m_currentPage && m_active) {
            m_currentPage->opened();
        }
    }
    updateNavigation();
}

void EmbervaleSettings::refreshContainer()
{
    if (m_currentPage && !m_currentPage->shouldDisplay()) {
        showPage(nullptr);
        selectPage({});
    } else {
        updateNavigation();
    }
}

void EmbervaleSettings::updateNavigation()
{
    QList<bool> groupVisible(m_groups.size(), false);
    for (const auto& entry : m_entries) {
        const bool visible = entry.page->shouldDisplay();
        groupVisible[entry.group] = groupVisible[entry.group] || visible;
        entry.button->setVisible(visible);
        entry.button->setChecked(entry.page == m_currentPage);
    }
    for (int group = 0; group < m_groups.size(); ++group) {
        m_groups[group]->setVisible(groupVisible[group]);
    }
    m_pageTitle->setText(m_currentPage ? m_currentPage->displayName() : QString());
    if (m_help) {
        m_help->setEnabled(m_currentPage && !m_currentPage->helpPage().isEmpty());
    }
}

void EmbervaleSettings::setPageActive(bool active)
{
    if (m_active == active) {
        return;
    }
    m_active = active;
    if (m_currentPage) {
        if (active) {
            m_currentPage->opened();
        } else {
            m_currentPage->closed();
        }
    }
}

void EmbervaleSettings::addButtons(QLayout* buttons)
{
    m_footer->addLayout(buttons);
}

bool EmbervaleSettings::saveAll()
{
    const auto apply = [this] {
        for (const auto& entry : m_entries) {
            if (!entry.page->apply()) {
                selectPage(entry.page->id());
                return false;
            }
        }
        return true;
    };
    if (m_mode == Mode::Global) {
        SettingsObject::Lock lock(APPLICATION->settings());
        return apply();
    }
    return apply();
}

bool EmbervaleSettings::prepareToClose()
{
    if (!saveAll()) {
        return false;
    }
    setPageActive(false);
    return true;
}

bool EmbervaleSettings::requestClose()
{
    if (m_parentContainer) {
        return m_parentContainer->requestClose();
    }
    emit backRequested();
    return true;
}

void EmbervaleSettings::help()
{
    if (m_currentPage && !m_currentPage->helpPage().isEmpty()) {
        DesktopServices::openUrl(QUrl(BuildConfig.HELP_URL.arg(m_currentPage->helpPage())));
    }
}

void EmbervaleSettings::retranslate()
{
    if (!m_titleOverride) {
        m_title->setText(m_mode == Mode::Global ? tr("Settings") : tr("Instance"));
    }
    const auto names = groupNames();
    for (int group = 0; group < m_groups.size(); ++group) {
        m_groups[group]->setText(names[group]);
    }
    for (const auto& entry : m_entries) {
        entry.page->retranslate();
        entry.button->setIcon(entry.page->icon());
        entry.button->setText(QString(entry.page->displayName()).replace("&", "&&"));
        entry.button->setToolTip(entry.page->displayName());
    }
    if (m_help) {
        m_help->setText(tr("Help"));
        m_cancel->setText(tr("Back"));
        m_save->setText(tr("Save changes"));
    }
    updateNavigation();
}

void EmbervaleSettings::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslate();
    }
    QWidget::changeEvent(event);
}
