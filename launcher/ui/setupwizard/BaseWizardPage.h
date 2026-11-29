#pragma once

#include <QEvent>
#include <QWidget>

class BaseWizardPage : public QWidget {
   public:
    explicit BaseWizardPage(QWidget* parent = nullptr) : QWidget(parent) {}

    virtual QString title() const = 0;
    virtual QString description() const = 0;
    virtual bool wantsRefreshButton() const { return false; }
    virtual void refresh() {}
    virtual void initializePage() {}
    virtual bool validatePage() { return true; }

   protected:
    virtual void retranslate() {}
    void changeEvent(QEvent* event) override
    {
        if (event->type() == QEvent::LanguageChange) {
            retranslate();
        }
        QWidget::changeEvent(event);
    }
};
