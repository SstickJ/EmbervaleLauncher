// SPDX-License-Identifier: GPL-3.0-only
#include "EmbervaleReleases.h"

#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRegularExpression>
#include <QShowEvent>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

#include "Application.h"
#include "BuildConfig.h"
#include "DesktopServices.h"

namespace {
QString repositoryPath(const QString& configuredUrl)
{
    const QUrl url(configuredUrl, QUrl::StrictMode);
    if (!url.isValid() || url.scheme() != "https" || url.host() != "github.com" || !url.userInfo().isEmpty() || url.port() != -1
        || url.hasQuery() || url.hasFragment()) {
        return {};
    }

    static const QRegularExpression repoPattern(R"(^/([A-Za-z0-9][A-Za-z0-9-]{0,38})/([A-Za-z0-9_.-]+)/?$)");
    const auto match = repoPattern.match(url.path(QUrl::FullyDecoded));
    if (!match.hasMatch()) {
        return {};
    }

    QString repository = match.captured(2);
    if (repository.endsWith(".git", Qt::CaseInsensitive)) {
        repository.chop(4);
    }
    if (repository.isEmpty() || repository == "." || repository == "..") {
        return {};
    }
    return match.captured(1) + '/' + repository;
}

QVersionNumber releaseVersion(const QString& tag)
{
    static const QRegularExpression versionPattern(R"(^v?(\d+\.\d+\.\d+)(?:\+[A-Za-z0-9.-]+)?$)");
    const auto match = versionPattern.match(tag);
    return match.hasMatch() ? QVersionNumber::fromString(match.captured(1)) : QVersionNumber();
}

QLabel* heading(QWidget* parent, int pixelSize)
{
    auto* label = new QLabel(parent);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    QFont font = label->font();
    font.setBold(true);
    font.setPixelSize(pixelSize);
    label->setFont(font);
    return label;
}

class ReleaseNotes final : public QTextBrowser {
   public:
    using QTextBrowser::QTextBrowser;

   protected:
    QVariant loadResource(int, const QUrl&) override { return {}; }
};
}  // namespace

EmbervaleReleases::EmbervaleReleases(QWidget* parent)
    : QWidget(parent), m_repository(repositoryPath(BuildConfig.UPDATER_GITHUB_REPO))
{
    setObjectName("embervaleReleases");
    setStyleSheet(R"(
        QFrame#releaseStatus, QFrame#releaseDetail {
            background: palette(alternate-base);
            border: 1px solid palette(mid);
            border-radius: 12px;
        }
        QListWidget#releaseList {
            background: palette(base);
            border: 1px solid palette(mid);
            border-radius: 10px;
            padding: 4px;
        }
        QListWidget#releaseList::item { border-radius: 5px; padding: 8px 10px; }
        QListWidget#releaseList::item:selected { background: palette(highlight); color: palette(highlighted-text); }
        QTextBrowser#releaseNotes { background: transparent; border: none; }
        QWidget#embervaleReleases QPushButton {
            background: palette(button);
            color: palette(button-text);
            border: 1px solid palette(mid);
            border-radius: 7px;
            padding: 7px 13px;
        }
        QWidget#embervaleReleases QPushButton:hover, QWidget#embervaleReleases QPushButton:focus {
            border-color: palette(highlight);
        }
        QWidget#embervaleReleases QPushButton:disabled { color: palette(placeholder-text); }
        QWidget#embervaleReleases QPushButton#releaseDownload {
            background: palette(highlight);
            color: palette(highlighted-text);
            border-color: palette(highlight);
            font-weight: 600;
        }
    )");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(16);

    auto* header = new QHBoxLayout;
    auto* title = heading(this, 28);
    title->setText(tr("News & updates"));
    header->addWidget(title, 1);
    m_refreshButton = new QPushButton(tr("Check for updates"), this);
    m_refreshButton->setEnabled(!m_repository.isEmpty());
    connect(m_refreshButton, &QPushButton::clicked, this, &EmbervaleReleases::refresh);
    header->addWidget(m_refreshButton);
    layout->addLayout(header);

    auto* status = new QFrame(this);
    status->setObjectName("releaseStatus");
    auto* statusLayout = new QVBoxLayout(status);
    statusLayout->setContentsMargins(16, 12, 16, 12);
    statusLayout->setSpacing(4);
    m_statusTitle = heading(status, 17);
    statusLayout->addWidget(m_statusTitle);
    m_statusDetail = new QLabel(status);
    m_statusDetail->setTextFormat(Qt::PlainText);
    m_statusDetail->setWordWrap(true);
    statusLayout->addWidget(m_statusDetail);
    layout->addWidget(status);

    m_feed = new QWidget(this);
    auto* feedLayout = new QHBoxLayout(m_feed);
    feedLayout->setContentsMargins(0, 0, 0, 0);
    feedLayout->setSpacing(12);
    m_list = new QListWidget(m_feed);
    m_list->setObjectName("releaseList");
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setMinimumWidth(110);
    m_list->setMaximumWidth(205);
#ifndef QT_NO_ACCESSIBILITY
    m_list->setAccessibleName(tr("Release history"));
#endif
    feedLayout->addWidget(m_list, 1);

    auto* detail = new QFrame(m_feed);
    detail->setObjectName("releaseDetail");
    auto* detailLayout = new QVBoxLayout(detail);
    detailLayout->setContentsMargins(17, 15, 17, 14);
    m_releaseName = heading(detail, 20);
    detailLayout->addWidget(m_releaseName);
    m_releaseDate = new QLabel(detail);
    m_releaseDate->setTextFormat(Qt::PlainText);
    m_releaseDate->setWordWrap(true);
    detailLayout->addWidget(m_releaseDate);
    m_notes = new ReleaseNotes(detail);
    m_notes->setObjectName("releaseNotes");
    m_notes->setOpenLinks(false);
#ifndef QT_NO_ACCESSIBILITY
    m_notes->setAccessibleName(tr("Release notes"));
#endif
    detailLayout->addWidget(m_notes, 1);
    connect(m_notes, &QTextBrowser::anchorClicked, this, [](const QUrl& url) {
        if (url.scheme() == "https" && !url.host().isEmpty() && url.userInfo().isEmpty()) {
            DesktopServices::openUrl(url);
        }
    });

    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    m_pageButton = new QPushButton(tr("View on GitHub"), detail);
    buttons->addWidget(m_pageButton);
    m_downloadButton = new QPushButton(tr("Download for Windows"), detail);
    m_downloadButton->setObjectName("releaseDownload");
    buttons->addWidget(m_downloadButton);
    detailLayout->addLayout(buttons);
    feedLayout->addWidget(detail, 3);
    layout->addWidget(m_feed, 1);
    m_feed->hide();
    layout->addStretch();

    connect(m_list, &QListWidget::currentRowChanged, this, &EmbervaleReleases::showRelease);
    connect(m_pageButton, &QPushButton::clicked, this, [this] {
        const int row = m_list->currentRow();
        if (row >= 0 && row < m_releases.size() && !m_releases.at(row).page.isEmpty()) {
            DesktopServices::openUrl(m_releases.at(row).page);
        }
    });
    connect(m_downloadButton, &QPushButton::clicked, this, [this] {
        const int row = m_list->currentRow();
        if (row >= 0 && row < m_releases.size() && !m_releases.at(row).portableDownload.isEmpty()) {
            DesktopServices::openUrl(m_releases.at(row).portableDownload);
        }
    });

    showStatus(tr("Embervale %1").arg(BuildConfig.versionString()),
               m_repository.isEmpty() ? tr("This build has no GitHub release repository configured.") : tr("Loading release history from GitHub…"));
}

void EmbervaleReleases::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!m_opened) {
        refresh();
    }
}

void EmbervaleReleases::refresh()
{
    m_opened = true;
    if (m_request || m_repository.isEmpty()) {
        return;
    }

    QUrl endpoint("https://api.github.com");
    endpoint.setPath("/repos/" + m_repository + "/releases");
    QUrlQuery query;
    query.addQueryItem("per_page", "12");
    endpoint.setQuery(query);

    QNetworkRequest request(endpoint);
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setRawHeader("User-Agent", QString("EmbervaleLauncher/%1").arg(BuildConfig.versionString()).toUtf8());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::SameOriginRedirectPolicy);
    request.setAttribute(QNetworkRequest::AutoDeleteReplyOnFinishAttribute, true);
    request.setTransferTimeout(15000);

    showStatus(tr("Checking GitHub"), tr("Installed version %1").arg(BuildConfig.versionString()));
    m_refreshButton->setEnabled(false);
    auto* reply = APPLICATION->network()->get(request);
    m_request = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] { loadReleases(reply); });
}

QUrl EmbervaleReleases::releaseLink(const QString& rawUrl, const QString& prefix) const
{
    const QUrl url(rawUrl, QUrl::StrictMode);
    if (!url.isValid() || url.scheme() != "https" || url.host() != "github.com" || !url.userInfo().isEmpty() || url.port() != -1
        || !url.path(QUrl::FullyDecoded).startsWith('/' + m_repository + prefix, Qt::CaseInsensitive)) {
        return {};
    }
    return url;
}

void EmbervaleReleases::loadReleases(QNetworkReply* reply)
{
    m_request.clear();
    m_refreshButton->setEnabled(true);
    if (reply->error() != QNetworkReply::NoError) {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 429 || reply->rawHeader("X-RateLimit-Remaining") == "0") {
            showStatus(tr("GitHub request limit reached"), tr("Try checking for updates again in a few minutes."));
        } else if (status == 404) {
            showStatus(tr("Release repository unavailable"), tr("GitHub could not find a public repository at %1.").arg(m_repository));
        } else {
            showStatus(tr("Could not get Embervale releases"), tr("%1. Check your connection or try again.").arg(reply->errorString()));
        }
        return;
    }

    const auto document = QJsonDocument::fromJson(reply->readAll());
    if (!document.isArray()) {
        showStatus(tr("Could not get Embervale releases"), tr("GitHub returned an unexpected response."));
        return;
    }

    QString selectedTag;
    if (const int oldRow = m_list->currentRow(); oldRow >= 0 && oldRow < m_releases.size()) {
        selectedTag = m_releases.at(oldRow).tag;
    }
    QList<Release> releases;
    for (const auto& entry : document.array()) {
        const auto object = entry.toObject();
        const QString tag = object.value("tag_name").toString();
        if (tag.isEmpty() || object.value("draft").toBool()) {
            continue;
        }
        Release release;
        release.tag = tag;
        release.name = object.value("name").toString().trimmed();
        release.notes = object.value("body").toString();
        release.published = QDateTime::fromString(object.value("published_at").toString(), Qt::ISODate);
        release.page = releaseLink(object.value("html_url").toString(), "/releases/tag/");
        release.version = releaseVersion(tag);
        release.prerelease = object.value("prerelease").toBool();
#if defined(Q_OS_WIN) && defined(Q_PROCESSOR_X86_64)
        for (const auto& entry : object.value("assets").toArray()) {
            const auto asset = entry.toObject();
            if (asset.value("name").toString().compare("EmbervaleLauncher-Windows-x64.zip", Qt::CaseInsensitive) == 0) {
                release.portableDownload = releaseLink(asset.value("browser_download_url").toString(), "/releases/download/");
                break;
            }
        }
#endif
        releases.append(std::move(release));
    }

    std::stable_sort(releases.begin(), releases.end(), [](const Release& left, const Release& right) { return left.published > right.published; });
    m_releases = std::move(releases);
    m_list->clear();
    int selection = 0;
    for (qsizetype index = 0; index < m_releases.size(); ++index) {
        const auto& release = m_releases.at(index);
        auto* entry = new QListWidgetItem(release.tag, m_list);
        entry->setToolTip(release.name.isEmpty() ? release.tag : release.name.toHtmlEscaped());
        if (release.tag == selectedTag) {
            selection = static_cast<int>(index);
        }
    }
    m_feed->setVisible(!m_releases.isEmpty());
    if (!m_releases.isEmpty()) {
        m_list->setCurrentRow(selection);
    }
    showUpdateStatus();
}

void EmbervaleReleases::showRelease(int row)
{
    if (row < 0 || row >= m_releases.size()) {
        return;
    }
    const auto& release = m_releases.at(row);
    m_releaseName->setText(release.name.isEmpty() ? release.tag : release.name);
    const QString date = release.published.isValid() ? locale().toString(release.published.toLocalTime().date(), QLocale::LongFormat) : QString();
    QStringList details{ release.tag };
    if (!date.isEmpty()) {
        details.append(date);
    }
    if (release.prerelease) {
        details.append(tr("Pre-release"));
    }
    m_releaseDate->setText(details.join("  ·  "));
    if (release.notes.trimmed().isEmpty()) {
        m_notes->setPlainText(tr("This release has no notes."));
    } else {
        m_notes->document()->setMarkdown(release.notes, { QTextDocument::MarkdownDialectGitHub, QTextDocument::MarkdownNoHTML });
        m_notes->moveCursor(QTextCursor::Start);
    }
    m_pageButton->setEnabled(!release.page.isEmpty());
    m_downloadButton->setVisible(!release.portableDownload.isEmpty());
}

void EmbervaleReleases::showStatus(const QString& title, const QString& detail)
{
    m_statusTitle->setText(title);
    m_statusDetail->setText(detail);
    m_statusDetail->setVisible(!detail.isEmpty());
}

void EmbervaleReleases::showUpdateStatus()
{
    const QVersionNumber current(BuildConfig.VERSION_MAJOR, BuildConfig.VERSION_MINOR, BuildConfig.VERSION_PATCH);
    if (m_releases.isEmpty()) {
        showStatus(tr("No Embervale releases yet"), tr("Installed version %1").arg(current.toString()));
        return;
    }

    QVersionNumber latest;
    const Release* latestRelease = nullptr;
    for (const auto& release : m_releases) {
        if (!release.prerelease && !release.version.isNull() && (latest.isNull() || release.version > latest)) {
            latest = release.version;
            latestRelease = &release;
        }
    }
    if (!latestRelease) {
        showStatus(tr("No stable update listed"), tr("Installed version %1").arg(current.toString()));
    } else if (latest > current) {
        showStatus(tr("Embervale %1 is available").arg(latest.toString()),
                   tr("Installed version %1. Select %2 to view download options.").arg(current.toString(), latestRelease->tag));
    } else {
        showStatus(tr("You’re up to date"), tr("Installed version %1").arg(current.toString()));
    }
}
