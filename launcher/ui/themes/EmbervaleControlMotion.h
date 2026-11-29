// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QHash>
#include <QObject>

class QApplication;
class QWidget;
class EmbervaleControlHighlight;

class EmbervaleControlMotion final : public QObject {
   public:
    explicit EmbervaleControlMotion(QApplication* application);

    void setEnabled(bool enabled);

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    EmbervaleControlHighlight* highlightFor(QWidget* target);

    QHash<QWidget*, EmbervaleControlHighlight*> m_highlights;
    bool m_enabled = true;
};
