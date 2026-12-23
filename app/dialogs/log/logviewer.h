#ifndef LOGVIEWER_H
#define LOGVIEWER_H

#include <QDialog>

class LogViewer : public QDialog {
    Q_OBJECT
public:
    enum LogType {
        CURRENT_LOG,
        PREVIOUS_LOG
    };

    explicit LogViewer(LogType type, QWidget *parent = nullptr);
};

#endif // LOGVIEWER_H
