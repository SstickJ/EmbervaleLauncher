// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QDateTime>
#include <QList>
#include <QPointer>
#include <QUrl>
#include <QVersionNumber>
#include <QWidget>

class QLabel;
class QListWidget;
class QNetworkReply;
class QPushButton;
class QShowEvent;
class QTextBrowser;

class EmbervaleReleases final : public QWidget {
    Q_OBJECT

   public:
    explicit EmbervaleReleases(QWidget* parent = nullptr);

    void refresh();
    void checkForUpdates() { refresh(); }

   protected:
    void showEvent(QShowEvent* event) override;

   private:
    struct Release {
        QString tag;
        QString name;
        QString notes;
        QDateTime published;
        QUrl page;
        QUrl portableDownload;
        QVersionNumber version;
        bool prerelease = false;
    };

    void loadReleases(QNetworkReply* reply);
    void showRelease(int row);
    void showStatus(const QString& title, const QString& detail = {});
    void showUpdateStatus();
    QUrl releaseLink(const QString& rawUrl, const QString& prefix) const;

    const QString m_repository;
    QList<Release> m_releases;
    QPointer<QNetworkReply> m_request;
    bool m_opened = false;
    QLabel* m_statusTitle = nullptr;
    QLabel* m_statusDetail = nullptr;
    QWidget* m_feed = nullptr;
    QListWidget* m_list = nullptr;
    QLabel* m_releaseName = nullptr;
    QLabel* m_releaseDate = nullptr;
    QTextBrowser* m_notes = nullptr;
    QPushButton* m_refreshButton = nullptr;
    QPushButton* m_pageButton = nullptr;
    QPushButton* m_downloadButton = nullptr;
};
