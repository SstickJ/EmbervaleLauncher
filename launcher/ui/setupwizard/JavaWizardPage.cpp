#include "JavaWizardPage.h"
#include "Application.h"
#include "BuildConfig.h"
#include "settings/SettingsObject.h"

#include <QPushButton>
#include <QVBoxLayout>

#include "ui/themes/EmbervaleMotion.h"
#include "ui/widgets/JavaWizardWidget.h"

JavaWizardPage::JavaWizardPage(QWidget* parent) : BaseWizardPage(parent)
{
    setupUi();
}

void JavaWizardPage::setupUi()
{
    setObjectName(QStringLiteral("javaPage"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    m_java_widget = new JavaWizardWidget(this);
    if (BuildConfig.JAVA_DOWNLOADER_ENABLED) {
        m_options = new QPushButton(this);
        m_options->setCheckable(true);
        layout->addWidget(m_options, 0, Qt::AlignLeading);
        m_java_widget->hide();
        m_options->setIcon(QIcon(":/backgrounds/chevron-down.svg"));
        connect(m_options, &QPushButton::toggled, this, [this](bool visible) {
            m_java_widget->setVisible(visible);
            m_options->setIcon(QIcon(visible ? ":/backgrounds/chevron-up.svg" : ":/backgrounds/chevron-down.svg"));
            EmbervaleMotion::reveal(m_java_widget);
        });
    }
    m_java_widget->layout()->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_java_widget);
    layout->addStretch();

    retranslate();
}

void JavaWizardPage::refresh()
{
    if (m_options)
        m_options->setChecked(true);
    m_java_widget->refresh();
}

void JavaWizardPage::initializePage()
{
    m_java_widget->initialize();
}

QString JavaWizardPage::title() const
{
    return tr("Set up Java");
}

QString JavaWizardPage::description() const
{
    if (BuildConfig.JAVA_DOWNLOADER_ENABLED)
        return tr("Embervale can download the Java version your game needs.");
    return tr("Choose an installed Java version and how much memory Minecraft can use.");
}

bool JavaWizardPage::wantsRefreshButton() const
{
    return true;
}

bool JavaWizardPage::validatePage()
{
    auto settings = APPLICATION->settings();
    auto result = m_java_widget->validate();
    settings->set("AutomaticJavaSwitch", m_java_widget->autoDetectJava());
    settings->set("AutomaticJavaDownload", m_java_widget->autoDownloadJava());
    settings->set("UserAskedAboutAutomaticJavaDownload", true);
    switch (result) {
        default:
        case JavaWizardWidget::ValidationStatus::Bad: {
            if (m_options)
                m_options->setChecked(true);
            return false;
        }
        case JavaWizardWidget::ValidationStatus::AllOK: {
            settings->set("JavaPath", m_java_widget->javaPath());
        } /* fallthrough */
        case JavaWizardWidget::ValidationStatus::JavaBad: {
            // Memory
            auto s = APPLICATION->settings();
            s->set("MinMemAlloc", m_java_widget->minHeapSize());
            s->set("MaxMemAlloc", m_java_widget->maxHeapSize());
            return true;
        }
    }
}

void JavaWizardPage::retranslate()
{
    if (m_options)
        m_options->setText(tr("Java and memory options"));
    m_java_widget->retranslate();
}
