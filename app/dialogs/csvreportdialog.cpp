#include "csvreportdialog.h"

#include <QDateTime>
#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextStream>
#include <QVBoxLayout>
#include <cmath>

CsvReportDialog::CsvReportDialog(const Piano &piano,
                                 bool hasMqttHumidity,
                                 double mqttHumidity,
                                 QWidget *parent)
    : QDialog(parent) {
    Q_UNUSED(piano);
    setWindowTitle(tr("Izvezi CSV izvještaj stanja štima"));
    setMinimumWidth(440);

    mTimestamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));

    auto *mainLayout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    auto *dateLabel = new QLabel(mTimestamp, this);
    form->addRow(tr("Datum i vrijeme:"), dateLabel);

    const QString initialRh = hasMqttHumidity
        ? QString("%1% [MQTT]").arg(mqttHumidity, 0, 'f', 1)
        : QStringLiteral("N/A");
    mHumidityEdit = new QLineEdit(initialRh, this);
    form->addRow(tr("Vlaga zraka (RH%):"), mHumidityEdit);

    mNoteEdit = new QPlainTextEdit(this);
    mNoteEdit->setPlaceholderText(tr("Kratka bilješka o instrumentu ili uvjetima mjerenja..."));
    mNoteEdit->setMaximumHeight(90);
    form->addRow(tr("Bilješka:"), mNoteEdit);

    mainLayout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttons);
}

QString CsvReportDialog::humidityText() const {
    return mHumidityEdit->text().trimmed();
}

QString CsvReportDialog::noteText() const {
    return mNoteEdit->toPlainText().trimmed().replace(QLatin1Char('\n'), QLatin1Char(' '));
}

bool CsvReportDialog::exportReportToFile(const QString &filePath,
                                         const Piano &piano,
                                         const QString &timestamp,
                                         const QString &humidityText,
                                         const QString &note) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    out << "# Entropy Piano Tuner - Izvjestaj stanja stima\n";
    out << "# Datum i vrijeme: " << timestamp << "\n";
    out << "# Relativna vlaga zraka (RH%): " << (humidityText.isEmpty() ? QStringLiteral("N/A") : humidityText) << "\n";
    if (!note.isEmpty()) {
        out << "# Biljeska: " << note << "\n";
    }
    out << "Broj_tipke,Naziv_tona,Izmjerena_frekvencija_Hz,Ciljna_frekvencija_Hz,Odstupanje_centi,Faktor_neharmonicnosti_B\n";

    const Keyboard &kb = piano.getKeyboard();
    const int numKeys = kb.getNumberOfKeys();
    const double pitchRatio = piano.getConcertPitch() / 440.0;

    for (int i = 0; i < numKeys; ++i) {
        const Key &key = kb[i];
        const QString noteName = QString::fromStdString(kb.getNoteName(i));

        const double measuredHz = (key.getTunedFrequency() > 0.0)
            ? key.getTunedFrequency()
            : key.getRecordedFrequency();

        const double targetHz = (key.getComputedFrequency() > 0.0)
            ? (key.getComputedFrequency() * pitchRatio)
            : piano.getEqualTempFrequency(i);

        double deviationCents = 0.0;
        bool hasDeviation = false;
        if (measuredHz > 0.0 && targetHz > 0.0) {
            deviationCents = 1200.0 * std::log2(measuredHz / targetHz);
            hasDeviation = std::isfinite(deviationCents);
        }

        const double B = key.getMeasuredInharmonicity();

        out << (i + 1) << ","
            << noteName << ","
            << (measuredHz > 0.0 ? QString::number(measuredHz, 'f', 3) : QStringLiteral("")) << ","
            << (targetHz > 0.0 ? QString::number(targetHz, 'f', 3) : QStringLiteral("")) << ","
            << (hasDeviation ? QString::number(deviationCents, 'f', 2) : QStringLiteral("")) << ","
            << (B > 0.0 ? QString::number(B, 'e', 5) : QStringLiteral("0")) << "\n";
    }

    return out.status() == QTextStream::Ok;
}
