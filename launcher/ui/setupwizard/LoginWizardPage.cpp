#include "LoginWizardPage.h"
#include "minecraft/auth/AccountList.h"
#include "ui/dialogs/MSALoginDialog.h"
#include "ui_LoginWizardPage.h"

#include "Application.h"

LoginWizardPage::LoginWizardPage(QWidget* parent) : BaseWizardPage(parent), ui(new Ui::LoginWizardPage)
{
    ui->setupUi(this);
    ui->pushButton->setProperty("embervalePrimary", true);
}

LoginWizardPage::~LoginWizardPage()
{
    delete ui;
}

QString LoginWizardPage::title() const
{
    return tr("Connect your Minecraft account");
}

QString LoginWizardPage::description() const
{
    return tr("Sign in with the Microsoft account you use for Minecraft. You can also do this later in Settings.");
}

void LoginWizardPage::retranslate()
{
    ui->retranslateUi(this);
}

void LoginWizardPage::on_pushButton_clicked()
{
    auto account = MSALoginDialog::newAccount(this);
    if (account) {
        APPLICATION->accounts()->addAccount(account);
        APPLICATION->accounts()->setDefaultAccount(account);
        emit signedIn();
    }
}
