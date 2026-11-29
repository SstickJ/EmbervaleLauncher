#include <QCloseEvent>
#include <QLabel>
#include <QVBoxLayout>

#include "ViewLogWindow.h"

#include "ui/pages/instance/OtherLogsPage.h"

ViewLogWindow::ViewLogWindow(QWidget* parent)
    : QMainWindow(parent), m_page(new OtherLogsPage("launcher-logs", tr("Launcher Logs"), "Launcher-Logs", nullptr, parent))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowIcon(QIcon::fromTheme("log"));
    setWindowTitle(tr("View Launcher Logs"));
    setWindowFlags(parent ? Qt::Widget : Qt::Window);
    auto* workspace = new QWidget(this);
    auto* layout = new QVBoxLayout(workspace);
    layout->setContentsMargins(24, 18, 24, 16);
    auto* title = new QLabel(tr("Launcher logs"), workspace);
    title->setStyleSheet("font-size: 28px; font-weight: 700;");
    layout->addWidget(title);
    layout->addWidget(m_page, 1);
    setCentralWidget(workspace);
    m_page->opened();
    if (!parent) {
        show();
    }
}

void ViewLogWindow::closeEvent(QCloseEvent* event)
{
    m_page->closed();
    emit isClosing();
    event->accept();
}
