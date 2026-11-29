// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QList>
#include <QString>
#include <QWidget>

#include "ui/pages/BasePageContainer.h"

class BasePageProvider;
class QBoxLayout;
class QLabel;
class QLayout;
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

   private:
    struct Entry {
        BasePage* page;
        QToolButton* button;
        int group;
        int stackIndex;
    };

    void buildLayout();
    void showPage(BasePage* page);
    void selectGroup(int group);
    void updateNavigation();
    void retranslate();
    QStringList groupNames() const;
    int groupFor(const QString& pageId) const;

    const Mode m_mode;
    BasePageContainer* m_parentContainer = nullptr;
    BasePage* m_currentPage = nullptr;
    bool m_active = true;
    bool m_titleOverride = false;
    QList<Entry> m_entries;
    QList<QToolButton*> m_groups;
    QStackedWidget* m_stack = nullptr;
    QBoxLayout* m_groupRow = nullptr;
    QBoxLayout* m_tabRow = nullptr;
    QBoxLayout* m_footer = nullptr;
    QLabel* m_title = nullptr;
    QLabel* m_pageTitle = nullptr;
    QPushButton* m_help = nullptr;
    QPushButton* m_cancel = nullptr;
    QPushButton* m_save = nullptr;
};
