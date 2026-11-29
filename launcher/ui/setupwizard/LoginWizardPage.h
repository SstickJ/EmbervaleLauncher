#pragma once
#include <QWidget>
#include "BaseWizardPage.h"

namespace Ui {
class LoginWizardPage;
}

class LoginWizardPage : public BaseWizardPage {
    Q_OBJECT

   public:
    explicit LoginWizardPage(QWidget* parent = nullptr);
    ~LoginWizardPage();

    QString title() const override;
    QString description() const override;
    void retranslate() override;

   signals:
    void signedIn();

   private slots:
    void on_pushButton_clicked();

   private:
    Ui::LoginWizardPage* ui;
};
