#pragma once

#include "BaseWizardPage.h"

class LanguageSelectionWidget;

class LanguageWizardPage : public BaseWizardPage {
    Q_OBJECT
   public:
    explicit LanguageWizardPage(QWidget* parent = nullptr);

    virtual ~LanguageWizardPage();

    QString title() const override;
    QString description() const override;
    bool wantsRefreshButton() const override;

    void refresh() override;

    bool validatePage() override;

   protected:
    void retranslate() override;

   private:
    LanguageSelectionWidget* mainWidget = nullptr;
};
