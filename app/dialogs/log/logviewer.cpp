#include "logviewer.h"

#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QPlainTextEdit>
#include <QStandardPaths>
#include <QTextStream>
#include <QVBoxLayout>

LogViewer::LogViewer(LogType type, QWidget *parent) : QDialog(parent) {
    setWindowTitle(type == CURRENT_LOG ? tr("Current Log") : tr("Previous Log"));
    resize(720, 480);

    auto *layout = new QVBoxLayout(this);
    auto *textEdit = new QPlainTextEdit(this);
    textEdit->setReadOnly(true);
    layout->addWidget(textEdit);

    const QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString fileName = (type == CURRENT_LOG) ? QStringLiteral("log.txt")
                                                   : QStringLiteral("log_prev.txt");
    QFile f(QDir(logDir).filePath(fileName));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        textEdit->setPlainText(QTextStream(&f).readAll());
    } else {
        textEdit->setPlainText(tr("No log file available."));
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}
