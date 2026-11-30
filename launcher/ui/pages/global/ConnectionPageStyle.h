// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QString>

inline QString connectionPageStyle()
{
    return QStringLiteral(R"(
        QLabel[connectionHeading="true"] { font-size: 17px; font-weight: 700; }
        QLabel[connectionDetail="true"] { color: palette(placeholder-text); }
        QToolButton#advancedConnections {
            min-height: 34px;
            padding: 4px 12px;
            text-align: left;
        }
        QRadioButton { min-height: 32px; }
        QPushButton#addMicrosoftAccount, QToolButton#accountActions { min-height: 32px; }
        QTreeView#listView {
            border: none;
            background: palette(base);
            selection-background-color: palette(alternate-base);
            selection-color: palette(text);
        }
        QTreeView#listView::item { min-height: 34px; padding: 2px 6px; border: 1px solid transparent; }
        QTreeView#listView::item:focus { border-color: palette(highlight); }
        QHeaderView::section {
            background: palette(base);
            border: none;
            border-bottom: 1px solid palette(mid);
            color: palette(placeholder-text);
            padding: 6px;
        }
    )");
}
