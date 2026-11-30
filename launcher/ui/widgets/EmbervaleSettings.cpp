// SPDX-License-Identifier: GPL-3.0-only
#include "EmbervaleSettings.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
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

EmbervaleSettings::EmbervaleSettings(BasePageProvider* provider, QString initialPage, Mode mode, QWidget* parent)
    : QWidget(parent), m_mode(mode)
{
    setObjectName("embervaleSettings");
    buildLayout();

    const auto names = groupNames();
    for (int group = 0; group < names.size(); ++group) {
        auto* panel = new QWidget(this);
        auto* section = new QVBoxLayout(panel);
        section->setContentsMargins(0, 0, 0, 0);
        section->setSpacing(8);
        auto* heading = new QLabel(panel);
        heading->setObjectName("settingsCategory");
        section->addWidget(heading);
        auto* links = new QVBoxLayout;
        links->setSpacing(8);
        section->addLayout(links);
        m_groupRow->insertWidget(m_groupRow->count() - 1, panel);
        m_groups.append(heading);
        m_groupPanels.append(panel);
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
        const auto group = groupFor(page->id());
        auto* button = new QToolButton(m_groupPanels[group]);
        button->setObjectName(QStringLiteral("settingsEntry_") + page->id());
        button->setProperty("settingsEntry", true);
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setMinimumHeight(44);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        connect(button, &QToolButton::clicked, this, [this, page] {
            showPage(page);
            m_directoryBack->setFocus(Qt::OtherFocusReason);
        });
        m_groupLinks[group]->addWidget(button);
        m_entries.append({ page, button, group, stackIndex });
    }
    retranslate();
    selectPage(std::move(initialPage));
}

void EmbervaleSettings::buildLayout()
{
    setStyleSheet(QStringLiteral(R"(
        QLabel#settingsTitle { font-size: 30px; font-weight: 700; }
        QLabel#settingsPageTitle { font-size: 22px; font-weight: 650; }
        QLabel#settingsCategory { color: palette(placeholder-text); font-weight: 650; }
        QLabel#settingsNoResults { color: palette(placeholder-text); }
        QToolButton[settingsEntry="true"] {
            background: palette(base);
            border: 1px solid transparent;
            border-radius: 12px;
            padding: 0 16px;
            text-align: left;
        }
        QToolButton[settingsEntry="true"]:hover:enabled { background: palette(alternate-base); }
        QToolButton[settingsEntry="true"]:pressed:enabled { background: palette(button); }
        QToolButton[settingsEntry="true"]:focus:enabled { border-color: palette(highlight); }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(16);
    auto* header = new QHBoxLayout;
    header->setSpacing(16);
    m_title = new QLabel(this);
    m_title->setTextFormat(Qt::PlainText);
    m_title->setWordWrap(true);
    m_title->setObjectName("settingsTitle");
    header->addWidget(m_title, 1);
    m_directoryBack = new QPushButton(this);
    m_directoryBack->setObjectName("settingsDirectoryBack");
    m_directoryBack->setMinimumHeight(44);
    connect(m_directoryBack, &QPushButton::clicked, this, &EmbervaleSettings::showDirectory);
    header->addWidget(m_directoryBack);
    root->addLayout(header);

    m_pageTitle = new QLabel(this);
    m_pageTitle->setObjectName("settingsPageTitle");
    m_pageTitle->setTextFormat(Qt::PlainText);
    m_pageTitle->setWordWrap(true);
    root->addWidget(m_pageTitle);

    m_stack = new QStackedWidget(this);
    m_stack->setMinimumSize(0, 0);
    root->addWidget(m_stack, 1);

    auto* directory = new QWidget(m_stack);
    directory->setObjectName("settingsDirectory");
    auto* directoryLayout = new QVBoxLayout(directory);
    directoryLayout->setContentsMargins(0, 0, 0, 0);
    directoryLayout->setSpacing(16);
    m_search = new QLineEdit(directory);
    m_search->setObjectName("settingsSearch");
    m_search->setMinimumHeight(44);
    m_search->setClearButtonEnabled(true);
    directoryLayout->addWidget(m_search);
    connect(m_search, &QLineEdit::textChanged, this, &EmbervaleSettings::updateNavigation);
    connect(m_search, &QLineEdit::returnPressed, this, [this] {
        for (const auto& entry : m_entries) {
            if (!entry.button->isHidden()) {
                entry.button->click();
                break;
            }
        }
    });

    auto* scroll = new QScrollArea(directory);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    auto* links = new QWidget(scroll);
    m_groupRow = new QVBoxLayout(links);
    m_groupRow->setContentsMargins(0, 0, 8, 0);
    m_groupRow->setSpacing(24);
    m_noResults = new QLabel(links);
    m_noResults->setObjectName("settingsNoResults");
    m_noResults->setWordWrap(true);
    m_groupRow->addWidget(m_noResults);
    m_groupRow->addStretch();
    scroll->setWidget(links);
    directoryLayout->addWidget(scroll, 1);
    m_stack->addWidget(directory);

    m_footer = new QHBoxLayout;
    m_footer->setSpacing(8);
    root->addLayout(m_footer);
    auto* footer = this;
    if (m_mode == Mode::Global) {
        m_help = new QPushButton(footer);
        m_cancel = new QPushButton(footer);
        m_save = new QPushButton(footer);
        for (auto* button : { m_help, m_cancel, m_save }) {
            button->setMinimumHeight(44);
        }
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
        return { tr("Embervale"), tr("Game and runtime"), tr("Accounts and services") };
    }
    return { tr("Instance setup"), tr("Add-ons"), tr("Game data"), tr("Diagnostics") };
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
    if (pageId.isEmpty() || pageId == "global-settings") {
        showPage(nullptr);
        return true;
    }
    if (pageId == "log") {
        pageId = "console";
    }
    auto* wanted = getPage(pageId);
    if (wanted && wanted->shouldDisplay()) {
        showPage(wanted);
        return true;
    }
    showPage(nullptr);
    return false;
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

void EmbervaleSettings::showDirectory()
{
    auto* previous = m_currentPage;
    showPage(nullptr);
    for (const auto& entry : m_entries) {
        if (entry.page == previous && !entry.button->isHidden()) {
            entry.button->setFocus(Qt::OtherFocusReason);
            return;
        }
    }
    m_search->setFocus(Qt::OtherFocusReason);
}

QString EmbervaleSettings::pageTitle(const BasePage* page) const
{
    const auto id = page->id();
    if (m_mode == Mode::Global) {
        if (id == "launcher-settings") return tr("Library and storage");
        if (id == "java-settings") return tr("Java runtime");
        if (id == "apis") return tr("Service connections");
        if (id == "accounts") return tr("Player accounts");
        if (id == "minecraft-settings") return tr("Game defaults");
    } else {
        if (id == "version") return tr("Game version and loaders");
        if (id == "console") return tr("Live game log");
        if (id == "logs") return tr("Saved logs");
        if (id == "settings") return tr("Launch settings");
    }
    return page->displayName();
}

void EmbervaleSettings::showPage(BasePage* page)
{
    if (page != m_currentPage) {
        if (m_currentPage && m_active) {
            m_currentPage->closed();
        }
        m_currentPage = page;
        int destination = 0;
        for (const auto& entry : m_entries) {
            if (entry.page == m_currentPage) {
                destination = entry.stackIndex;
                break;
            }
        }
        m_stack->setCurrentIndex(destination);
        EmbervaleMotion::reveal(m_stack->currentWidget());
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
    } else {
        updateNavigation();
    }
}

void EmbervaleSettings::updateNavigation()
{
    const auto query = m_search->text().simplified();
    const auto terms = query.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    QList<bool> groupVisible(m_groupPanels.size(), false);
    bool hasResults = false;
    for (const auto& entry : m_entries) {
        const auto searchable = QString("%1 %2 %3").arg(pageTitle(entry.page), entry.page->displayName(), m_groups[entry.group]->text());
        bool matches = entry.page->shouldDisplay();
        for (const auto& term : terms) {
            matches = matches && searchable.contains(term, Qt::CaseInsensitive);
        }
        groupVisible[entry.group] = groupVisible[entry.group] || matches;
        hasResults = hasResults || matches;
        entry.button->setVisible(matches);
    }
    for (int group = 0; group < m_groupPanels.size(); ++group) {
        m_groupPanels[group]->setVisible(groupVisible[group]);
    }
    m_noResults->setVisible(!hasResults);
    m_noResults->setText(query.isEmpty() ? tr("There are no options to show here.") : tr("No sections match your search."));
    m_directoryBack->setVisible(m_currentPage != nullptr);
    m_pageTitle->setVisible(m_currentPage != nullptr);
    m_pageTitle->setText(m_currentPage ? pageTitle(m_currentPage) : QString());
    if (m_help) {
        m_help->setVisible(m_currentPage && !m_currentPage->helpPage().isEmpty());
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
        m_title->setText(m_mode == Mode::Global ? tr("Settings") : tr("Manage instance"));
    }
    const auto names = groupNames();
    for (int group = 0; group < m_groups.size(); ++group) {
        m_groups[group]->setText(names[group]);
    }
    for (const auto& entry : m_entries) {
        entry.page->retranslate();
        const auto title = pageTitle(entry.page);
        entry.button->setText(QString(title).replace("&", "&&"));
#ifndef QT_NO_ACCESSIBILITY
        entry.button->setAccessibleName(title);
#endif
    }
    m_search->setPlaceholderText(m_mode == Mode::Global ? tr("Find a settings section") : tr("Find an instance section"));
#ifndef QT_NO_ACCESSIBILITY
    m_search->setAccessibleName(m_search->placeholderText());
#endif
    m_directoryBack->setText(m_mode == Mode::Global ? tr("All settings") : tr("All sections"));
    if (m_help) {
        m_help->setText(tr("Section help"));
        m_cancel->setText(tr("Return to launcher"));
        m_save->setText(tr("Apply settings"));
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
