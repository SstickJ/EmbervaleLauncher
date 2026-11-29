#include "SetupWizard.h"

#include <QEvent>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "Application.h"
#include "BaseWizardPage.h"
#include "BuildConfig.h"
#include "ui/themes/EmbervaleMotion.h"

SetupWizard::SetupWizard(QWidget* parent)
    : QDialog(parent)
    , m_brand(new QLabel(this))
    , m_progress(new QLabel(this))
    , m_title(new QLabel(this))
    , m_description(new QLabel(this))
    , m_pages(new QStackedWidget(this))
    , m_refresh(new QPushButton(this))
    , m_back(new QPushButton(this))
    , m_continue(new QPushButton(this))
{
    setObjectName(QStringLiteral("SetupWizard"));
    setMinimumSize(350, 330);
    resize(480, 396);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(8);

    auto* header = new QHBoxLayout;
    auto* logo = new QLabel(this);
    logo->setPixmap(Application::logo().pixmap(QSize(32, 32), devicePixelRatioF()));
    header->addWidget(logo);
    m_brand->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 700;"));
    header->addWidget(m_brand);
    header->addStretch();
    m_progress->setStyleSheet(QStringLiteral("color: palette(placeholder-text);"));
    header->addWidget(m_progress);
    layout->addLayout(header);
    layout->addSpacing(10);

    m_title->setWordWrap(true);
    m_title->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: 700;"));
    layout->addWidget(m_title);
    m_description->setWordWrap(true);
    m_description->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_description->setStyleSheet(QStringLiteral("color: palette(placeholder-text);"));
    layout->addWidget(m_description);
    layout->addSpacing(6);
    layout->addWidget(m_pages, 1);

    auto* footer = new QHBoxLayout;
    footer->addWidget(m_refresh);
    footer->addStretch();
    footer->addWidget(m_back);
    m_continue->setProperty("embervalePrimary", true);
    m_continue->setDefault(true);
    m_continue->setMinimumWidth(106);
    footer->addWidget(m_continue);
    layout->addLayout(footer);

    connect(m_refresh, &QPushButton::clicked, this, [this] { m_steps.at(m_pages->currentIndex())->refresh(); });
    connect(m_back, &QPushButton::clicked, this, [this] { openStep(m_pages->currentIndex() - 1); });
    connect(m_continue, &QPushButton::clicked, this, &SetupWizard::advance);
    retranslate();
}

void SetupWizard::addPage(BaseWizardPage* page)
{
    auto* scroll = new QScrollArea(m_pages);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    page->setAutoFillBackground(false);
    scroll->viewport()->setAutoFillBackground(false);
    m_steps.append(page);
    m_pages->addWidget(scroll);
}

void SetupWizard::advance()
{
    const int index = m_pages->currentIndex();
    if (index < 0 || !m_steps.at(index)->validatePage())
        return;
    if (index == m_steps.size() - 1) {
        accept();
        return;
    }
    openStep(index + 1);
}

void SetupWizard::openStep(int index)
{
    m_pages->setCurrentIndex(index);
    BaseWizardPage* page = m_steps.at(index);
    if (index > m_furthestStep) {
        m_furthestStep = index;
        page->initializePage();
    }
    m_refresh->setVisible(page->wantsRefreshButton());
    m_back->setVisible(index > 0);
    retranslate();
    EmbervaleMotion::reveal(m_pages->currentWidget());
}

void SetupWizard::retranslate()
{
    const QString brand = tr("%1 setup").arg(BuildConfig.LAUNCHER_DISPLAYNAME);
    setWindowTitle(brand);
    m_brand->setText(brand);
    m_back->setText(tr("&Back"));
    m_refresh->setText(tr("&Refresh"));

    const int index = m_pages->currentIndex();
    if (index < 0)
        return;
    m_progress->setText(tr("Step %1 of %2").arg(index + 1).arg(m_steps.size()));
    m_title->setText(m_steps.at(index)->title());
    m_description->setText(m_steps.at(index)->description());
    m_continue->setText(index == m_steps.size() - 1 ? tr("&Open launcher") : tr("&Continue"));
}

void SetupWizard::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
    if (m_furthestStep < 0 && !m_steps.isEmpty())
        openStep(0);
}

void SetupWizard::changeEvent(QEvent* event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        retranslate();
}
