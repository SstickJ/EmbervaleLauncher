#include "AutoJavaWizardPage.h"
#include "ui_AutoJavaWizardPage.h"

#include "Application.h"
#include "settings/SettingsObject.h"

AutoJavaWizardPage::AutoJavaWizardPage(QWidget* parent) : BaseWizardPage(parent), ui(new Ui::AutoJavaWizardPage)
{
    ui->setupUi(this);
}

AutoJavaWizardPage::~AutoJavaWizardPage()
{
    delete ui;
}

QString AutoJavaWizardPage::title() const
{
    return tr("Manage Java");
}

QString AutoJavaWizardPage::description() const
{
    return tr("Embervale can download the right Java version for every instance. You can change this later in Settings.");
}

bool AutoJavaWizardPage::validatePage()
{
    auto s = APPLICATION->settings();

    if (!ui->previousSettingsRadioButton->isChecked()) {
        s->set("AutomaticJavaSwitch", true);
        s->set("AutomaticJavaDownload", true);
    }
    s->set("UserAskedAboutAutomaticJavaDownload", true);
    return true;
}

void AutoJavaWizardPage::retranslate()
{
    ui->retranslateUi(this);
}
