// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QList>
#include <QString>
#include <QWidget>

#include "ui/pages/BasePageContainer.h"

class BasePageProvider;
class QBoxLayout;
class QGridLayout;
class QLabel;
class QLayout;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QToolButton;

class EmbervaleSettings final : public QWidget, public BasePageContainer {
    Q_OBJECT

   public:
    enum class Mode { Global, Instance };

    explicit EmbervaleSettings(BasePageProvider* provider, QString initialPage, Mode mode, QWidget* parent = nullptr);

    bool selectPage(QString pageId) override;
    BasePage* selectedPage() const override { return m_currentPage; }
    BasePage* getPage(QString pageId) override;
    void refreshContainer() override;
    bool requestClose() override;

    void setParentContainer(BasePageContainer* container) { m_parentContainer = container; }
    void setTitle(const QString& title);
    void setPageActive(bool active);
    void addButtons(QLayout* buttons);
    bool saveAll();
    bool prepareToClose();

   public slots:
    void help();

   signals:
    void backRequested();
    void saveRequested();

   protected:
    void changeEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

   private:
    struct Entry {
        BasePage* page;
        QToolButton* button;
        QLabel* label;
        QLabel* summary;
        int group;
        int stackIndex;
    };

    void buildLayout();
    void showPage(BasePage* page);
    void showDirectory();
    QString pageTitle(const BasePage* page) const;
    void updateNavigation();
    void arrangeGroups();
    QString pageSummary(const BasePage* page) const;
    void retranslate();
    QStringList groupNames() const;
    int groupFor(const QString& pageId) const;

    const Mode m_mode;
    BasePageContainer* m_parentContainer = nullptr;
    BasePage* m_currentPage = nullptr;
    bool m_active = true;
    bool m_titleOverride = false;
    QList<Entry> m_entries;
    QList<QLabel*> m_groups;
    QList<QWidget*> m_groupPanels;
    QList<QBoxLayout*> m_groupLinks;
    QStackedWidget* m_stack = nullptr;
    QGridLayout* m_directoryGrid = nullptr;
    int m_directoryColumns = 0;
    QBoxLayout* m_footer = nullptr;
    QLabel* m_title = nullptr;
    QLabel* m_pageTitle = nullptr;
    QLabel* m_noResults = nullptr;
    QLineEdit* m_search = nullptr;
    QPushButton* m_directoryBack = nullptr;
    QPushButton* m_help = nullptr;
    QPushButton* m_cancel = nullptr;
    QPushButton* m_save = nullptr;
};
