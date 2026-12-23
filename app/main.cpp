/*****************************************************************************
 * Copyright 2016 Haye Hinrichsen, Christoph Wick
 *
 * This file is part of Entropy Piano Tuner.
 *
 * Entropy Piano Tuner is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * Entropy Piano Tuner is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * Entropy Piano Tuner. If not, see http://www.gnu.org/licenses/.
 *****************************************************************************/

///////////////////////////////////////////////////////////////////////////////
/// \mainpage Entropy-Piano-Tuner
/// \author Christoph Wick and Haye Hinrichsen
/// \author Institute for Physics and Astronomy<br>
/// University of Würzburg<br> 97074 Würzburg, Germany
/// \author e-mail: N/A
///
/// The Entropy-Piano-Tuner (EPT) is a free experimental software for piano
/// tuning.
///
/// The source code of the EPT consists mainly of two parts, namely, the
/// graphical user interface, which is implemented by using Qt,
/// and a GUI-independent part called 'core'. The tuning algorithms and
/// third-party components can be found in separate folders.
///
/// To download and compile the EPT source on your system please install
/// the open-source version of Qt and the version management sytsem git.
/// Then create a local clone of the source by typing
///
/// \code git clone https://gitlab.com/entropytuner/Entropy-Piano-Tuner.git
/// \endcode
///
/// Alternatively you can also download the project without using git.
/// Go to https://gitlab.com/entropytuner/Entropy-Piano-Tuner/tree/master
/// and choose one of the download options in the upper right corner of
/// the window.
///
/// More details can be found on our development web pages at
/// http://develop.piano-tuner.org
//////////////////////////////////////////////////////////////////////////////

#include <QDir>
#include <QLibraryInfo>
#include <QMessageBox>
#include <QPalette>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QTranslator>
#include <qdebug.h>

#include "core/config.h"
#include "core/system/eptexception.h"
#include "core/system/serverinfo.h"

#include "implementations/filemanagerforqt.h"
#include "implementations/platformtools.h"
#include "implementations/settingsforqt.h"
#include "qtconfig.h"
#include "runguard.h"
#include "tunerapplication.h"

int main(int argc, char *argv[]) {
  // basic application properties (needed for settings)
  QCoreApplication::setOrganizationName("tp3");
  QCoreApplication::setOrganizationDomain(serverinfo::SERVER_DOMAIN.c_str());
  QCoreApplication::setApplicationName("Entropy Piano Tuner");

  // =========================================================================================
  // Create application an initialize the basic components:
  //  - Plaform dependent tools
  //  - Settings
  //  - Translation

  // create our application object
  TunerApplication a(argc, argv);

  // Apply Dark Mode & high-contrast theme for low-glare piano stand visibility
  a.setStyle(QStyleFactory::create("Fusion"));
  QPalette darkPalette;
  darkPalette.setColor(QPalette::Window, QColor(24, 27, 34));
  darkPalette.setColor(QPalette::WindowText, QColor(235, 240, 248));
  darkPalette.setColor(QPalette::Base, QColor(18, 21, 27));
  darkPalette.setColor(QPalette::AlternateBase, QColor(30, 34, 44));
  darkPalette.setColor(QPalette::ToolTipBase, QColor(32, 36, 46));
  darkPalette.setColor(QPalette::ToolTipText, QColor(235, 240, 248));
  darkPalette.setColor(QPalette::Text, QColor(235, 240, 248));
  darkPalette.setColor(QPalette::Button, QColor(36, 41, 52));
  darkPalette.setColor(QPalette::ButtonText, QColor(235, 240, 248));
  darkPalette.setColor(QPalette::BrightText, QColor(255, 110, 110));
  darkPalette.setColor(QPalette::Link, QColor(88, 175, 255));
  darkPalette.setColor(QPalette::Highlight, QColor(52, 130, 220));
  darkPalette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
  darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(120, 128, 142));
  darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(120, 128, 142));
  a.setPalette(darkPalette);
  a.setStyleSheet(
      "QMainWindow, QDialog { background-color: #181b22; color: #ebf0f8; }"
      "QToolBar { background-color: #1f242e; border-bottom: 1px solid #2f3646; spacing: 4px; }"
      "QToolButton { background-color: transparent; color: #ebf0f8; border-radius: 4px; padding: 3px; }"
      "QToolButton:hover { background-color: #2c3342; }"
      "QToolButton:checked { background-color: #2b5b9e; border: 1px solid #4e8fe0; }"
      "QGroupBox { border: 1px solid #353d4f; border-radius: 6px; margin-top: 10px; font-weight: bold; color: #dce4f2; }"
      "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }"
      "QStatusBar { background-color: #14171d; color: #cfd8e8; border-top: 1px solid #2b3240; }"
      "QMenuBar { background-color: #1c2029; color: #ebf0f8; }"
      "QMenuBar::item:selected { background-color: #2f384a; }"
      "QMenu { background-color: #202530; color: #ebf0f8; border: 1px solid #384152; }"
      "QMenu::item:selected { background-color: #3478c6; }"
      "QPushButton { background-color: #2a3140; color: #ebf0f8; border: 1px solid #414b60; border-radius: 4px; padding: 5px 12px; }"
      "QPushButton:hover { background-color: #353e52; }"
      "QPushButton:pressed { background-color: #222836; }"
      "QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit { background-color: #13161c; color: #ebf0f8; border: 1px solid #3b4458; border-radius: 3px; padding: 3px; }"
      "QCheckBox { color: #ebf0f8; spacing: 6px; }"
      "QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid #55627c; border-radius: 3px; background-color: #161a22; }"
      "QCheckBox::indicator:checked { background-color: #2ecc71; border-color: #2ecc71; }"
      "QGraphicsView { background-color: #14171f; border: 1px solid #2f3646; }");

  // setup platformtools

  // required if no platform specific platform tools
  std::unique_ptr<PlatformTools> defaultPlatformTools;
  if (!PlatformTools::getSingleton()) {
    defaultPlatformTools.reset(new PlatformTools());
    // no platform specific platform tools, use default ones
  }

  // Settings object
  QSettings settings;

  // install language files
  QTranslator qtTranslator;

  QString localeName(
      settings.value(SettingsForQt::KEY_LANGUAGE_ID, QString()).toString());
  if (localeName.isEmpty()) {
    // system language
    localeName = QLocale::system().name();
  }
  // set default to be sure that this is not "C"
  QLocale::setDefault(QLocale(localeName));

  // Qt translation
  qtTranslator.load(QLocale(), "qt", "_", ":/languages/translations");
  a.installTranslator(&qtTranslator);

  // application translation
  QTranslator myappTranslator;
  myappTranslator.load(QLocale(), "piano_tuner", "_",
                       ":/languages/translations");
  a.installTranslator(&myappTranslator);

  // =========================================================================================
  // Check if app is already running

  // only single instance also on desktop (on mobile platforms this is handled
  // already, winphone needs an "extra sausage")
#if defined(Q_OS_DESKTOP) && !defined(Q_OS_WINPHONE)
  RunGuard guard("entropypianotuner_runguard");
  if (!guard.tryToRun()) {
    // a QApplication is required for showing message boxes
    QMessageBox::warning(nullptr, a.tr("Application can not be started"),
                         a.tr("The Entropy Piano Tuner could not be started "
                              "because another instance is already running."));
    return 0;
  }
#endif

  // =========================================================================================
  // Launching the application, mainwindow, core, ...

  // create file manager instance to initialize file paths
  new FileManagerForQt();

  // Initialize log
  tp3Log::setLogPath(QString::fromStdString(
      FileManagerForQt::getSingleton().getLogFilePath("log.txt")));

  int exitCode = -1;

  try {
    // create settings
    (new SettingsForQt())->load();

    // increase run count
    SettingsForQt::getSingleton().increaseApplicationRuns();

    a.playStartupSound();

    // init all components
    a.init();

    // start the application
    a.start();

    // execute the application
    exitCode = a.exec();
  } catch (const EptException &e) {
    qCritical() << "Unhandled exception: ";
    qCritical() << QString::fromStdString(e.getFullDescription());
    exitCode = EXIT_FAILURE;
  } catch (const std::exception &e) {
    qCritical() << "Unhandled exception: ";
    qCritical() << QString::fromStdString(e.what());
    exitCode = EXIT_FAILURE;
  } catch (...) {
    qCritical() << "Unhandled exception: ";
    qCritical() << "unknown exception";
    exitCode = EXIT_FAILURE;
  }

  PlatformTools::getSingleton()->enableScreensaver();

  return exitCode;
}
