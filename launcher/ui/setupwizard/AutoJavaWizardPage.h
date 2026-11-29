#pragma once
#include <QWidget>
#include "BaseWizardPage.h"

namespace Ui {
class AutoJavaWizardPage;
}

class AutoJavaWizardPage : public BaseWizardPage {
    Q_OBJECT

   public:
    explicit AutoJavaWizardPage(QWidget* parent = nullptr);
    ~AutoJavaWizardPage();

    QString title() const override;
    QString description() const override;
    bool validatePage() override;
    void retranslate() override;

   private:
    Ui::AutoJavaWizardPage* ui;
};
