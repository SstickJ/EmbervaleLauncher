#include "LanguageWizardPage.h"
#include <Application.h>
#include <translations/TranslationsModel.h>
#include "settings/SettingsObject.h"

#include <QVBoxLayout>
#include "ui/widgets/LanguageSelectionWidget.h"

LanguageWizardPage::LanguageWizardPage(QWidget* parent) : BaseWizardPage(parent)
{
    setObjectName(QStringLiteral("languagePage"));
    auto layout = new QVBoxLayout(this);
    mainWidget = new LanguageSelectionWidget(this, true);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(mainWidget);

    retranslate();
}

LanguageWizardPage::~LanguageWizardPage() {}

QString LanguageWizardPage::title() const
{
    return tr("Choose your language");
}

QString LanguageWizardPage::description() const
{
    return tr("Select the language you want to use in Embervale.");
}

bool LanguageWizardPage::wantsRefreshButton() const
{
    return true;
}

void LanguageWizardPage::refresh()
{
    auto translations = APPLICATION->translations();
    translations->downloadIndex();
}

bool LanguageWizardPage::validatePage()
{
    auto settings = APPLICATION->settings();
    QString key = mainWidget->getSelectedLanguageKey();
    settings->set("Language", key);
    return true;
}

void LanguageWizardPage::retranslate()
{
    mainWidget->retranslate();
}
