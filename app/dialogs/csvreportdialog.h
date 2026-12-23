#ifndef CSVREPORTDIALOG_H
#define CSVREPORTDIALOG_H

#include "core/piano/piano.h"
#include <QDialog>
#include <QString>

class QLineEdit;
class QPlainTextEdit;

class CsvReportDialog : public QDialog {
    Q_OBJECT
public:
    CsvReportDialog(const Piano &piano,
                    bool hasMqttHumidity,
                    double mqttHumidity,
                    QWidget *parent = nullptr);

    static bool exportReportToFile(const QString &filePath,
                                   const Piano &piano,
                                   const QString &timestamp,
                                   const QString &humidityText,
                                   const QString &note);

    QString humidityText() const;
    QString noteText() const;
    QString timestampText() const { return mTimestamp; }

private:
    QString mTimestamp;
    QLineEdit *mHumidityEdit;
    QPlainTextEdit *mNoteEdit;
};

#endif // CSVREPORTDIALOG_H
