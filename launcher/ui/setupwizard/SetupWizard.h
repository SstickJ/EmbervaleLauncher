/* Copyright 2017-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <QDialog>
#include <QList>

class BaseWizardPage;
class QLabel;
class QPushButton;
class QStackedWidget;

class SetupWizard : public QDialog {
    Q_OBJECT

   public:
    explicit SetupWizard(QWidget* parent = nullptr);
    void addPage(BaseWizardPage* page);
    void advance();

   protected:
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;

   private:
    void openStep(int index);
    void retranslate();

    QList<BaseWizardPage*> m_steps;
    int m_furthestStep = -1;
    QLabel* m_brand;
    QLabel* m_progress;
    QLabel* m_title;
    QLabel* m_description;
    QStackedWidget* m_pages;
    QPushButton* m_refresh;
    QPushButton* m_back;
    QPushButton* m_continue;
};
