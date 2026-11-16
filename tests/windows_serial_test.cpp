#include <QtTest>
#include <QtWidgets>
#include "../src/mainwindow.h"
class WindowsSerialTest : public QObject {
    Q_OBJECT
    template <class T> T *item(MainWindow &w, const char *name) {
        return w.findChild<T *>(name);
    }
    QPushButton *button(MainWindow &w, const QString &text) {
        for (auto b : w.findChildren<QPushButton *>())
            if (b->text() == text)
                return b;
        return nullptr;
    }
    void feed(MainWindow &w, const QByteArray &line) {
        QVERIFY(QMetaObject::invokeMethod(&w, "handleLine", Qt::DirectConnection,
                                          Q_ARG(QByteArray, line)));
    }
  private slots:
    void initTestCase() {
        QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    }
    void guiStateAndKeyCount() {
        MainWindow w(false, false, "/dev/input/event2");
        QVERIFY(!button(w, QStringLiteral("LED 开"))->isEnabled());
        feed(w, "@RSP status OK LED 255 BEEP 0");
        QCOMPARE(item<QLabel>(w, "ledState")->text(), QStringLiteral("LED：亮"));
        QCOMPARE(item<QLabel>(w, "beepState")->text(), QStringLiteral("蜂鸣器：关闭"));
        feed(w, "@EVT KEY 114 DOWN");
        feed(w, "@EVT KEY 114 DOWN");
        feed(w, "@EVT KEY 114 UP");
        QVERIFY(item<QLabel>(w, "keyState")->text().contains(QStringLiteral("1 次")));
        feed(w, "@EVT KEY 114 DOWN");
        feed(w, "@EVT KEY 114 UP");
        QVERIFY(item<QLabel>(w, "keyState")->text().contains(QStringLiteral("2 次")));
        feed(w, "@EVT TOUCH LED SET 0");
        feed(w, "@EVT STATE LED 0 BEEP 1");
        QVERIFY(item<QLabel>(w, "touchState")->text().contains(QStringLiteral("LED 关")));
        QCOMPARE(item<QLabel>(w, "ledState")->text(), QStringLiteral("LED：灭"));
        feed(w, "@EVT BEEP 0");
        QCOMPARE(item<QLabel>(w, "beepState")->text(), QStringLiteral("蜂鸣器：关闭"));
        feed(w, "-sh: @CMD: command not found");
        QVERIFY(item<QLabel>(w, "connectionState")->text().contains(QStringLiteral("未运行")));
        QVERIFY(!button(w, QStringLiteral("LED 开"))->isEnabled());
    }
    void actualSerialToolFeatures() {
        MainWindow w(false, false, "/dev/input/event2");
        const QString evidence = qEnvironmentVariable("TTM_TEST_EVIDENCE");
        QVERIFY(!evidence.isEmpty());
        QVERIFY(w.setSessionLog(evidence + "/windows-stage2-session.log"));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        item<QComboBox>(w, "portBox")
            ->setCurrentText(qEnvironmentVariable("TTM_TEST_PORT", "COM3"));
        auto log = item<QPlainTextEdit>(w, "receiveLog");
        auto send = item<QPlainTextEdit>(w, "sendBox");
        auto hexTx = item<QCheckBox>(w, "hexSend");
        auto hexRx = item<QCheckBox>(w, "hexReceive");
        auto periodic = item<QCheckBox>(w, "periodicSend");
        QTest::mouseClick(item<QPushButton>(w, "openButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(
            item<QLabel>(w, "connectionState")->text().contains(QStringLiteral("设备在线")), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(
            !item<QLabel>(w, "ledState")->text().contains(QStringLiteral("未知")), 5000);
        QVERIFY(button(w, QStringLiteral("LED 开"))->isEnabled());
        QVERIFY(log->toPlainText().contains("OK PONG"));
        send->setPlainText(QString::fromLatin1(QByteArray("@CMD hex1 PING").toHex(' ')));
        hexTx->setChecked(true);
        QTest::mouseClick(item<QPushButton>(w, "sendButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().contains("@RSP hex1 OK PONG"), 5000);
        hexTx->setChecked(false);
        hexRx->setChecked(true);
        send->setPlainText("@CMD hexRx STATUS GET");
        QTest::mouseClick(item<QPushButton>(w, "sendButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().contains("40 52 53 50"), 5000);
        QVERIFY(item<QLabel>(w, "connectionState")->text().contains(QStringLiteral("设备在线")));
        QVERIFY(!item<QLabel>(w, "ledState")->text().contains(QStringLiteral("未知")));
        hexRx->setChecked(false);
        send->setPlainText("@CMD periodic PING");
        item<QSpinBox>(w, "sendInterval")->setValue(100);
        periodic->setChecked(true);
        QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().count("@RSP periodic OK PONG") >= 3, 4000);
        periodic->setChecked(false);
        QTest::qWait(250);
        const int stopped = log->toPlainText().count("@RSP periodic OK PONG");
        QTest::qWait(300);
        QCOMPARE(log->toPlainText().count("@RSP periodic OK PONG"), stopped);
        const QString counts = item<QLabel>(w, "byteCounts")->text();
        hexTx->setChecked(true);
        send->setPlainText("0xGG");
        QTest::mouseClick(item<QPushButton>(w, "sendButton"), Qt::LeftButton);
        QVERIFY(log->toPlainText().contains(QStringLiteral("HEX 只能")));
        QTest::qWait(150);
        QCOMPARE(item<QLabel>(w, "byteCounts")->text(), counts);
        hexTx->setChecked(false);
        send->setPlainText("@CMD manual PING");
        QTest::mouseClick(item<QPushButton>(w, "sendButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().contains("@RSP manual OK PONG"), 4000);
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString saved = temp.path() + QStringLiteral("/串口测试日志.txt");
        QTimer picker;
        picker.setInterval(20);
        connect(&picker, &QTimer::timeout, &w, [&] {
            if (auto dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
                dialog->setDirectory(QFileInfo(saved).absolutePath());
                dialog->selectFile(QFileInfo(saved).fileName());
                if (auto name = dialog->findChild<QLineEdit *>("fileNameEdit"))
                    name->setText(QFileInfo(saved).fileName());
                QMetaObject::invokeMethod(dialog, "accept", Qt::DirectConnection);
                picker.stop();
            }
        });
        picker.start();
        QTest::mouseClick(item<QPushButton>(w, "saveLog"), Qt::LeftButton);
        picker.stop();
        QFile file(saved);
        QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(saved + " : " + file.errorString()));
        const auto savedBytes = file.readAll();
        QVERIFY(savedBytes.contains("@RSP manual OK PONG"));
        QVERIFY(QString::fromUtf8(savedBytes).contains(QStringLiteral("HEX 只能")));
        file.close();
        QFile::remove(evidence + "/windows-stage2-saved-log.txt");
        QVERIFY(QFile::copy(saved, evidence + "/windows-stage2-saved-log.txt"));
        QTest::mouseClick(item<QPushButton>(w, "resetCounts"), Qt::LeftButton);
        QCOMPARE(item<QLabel>(w, "byteCounts")->text(), QString("TX 0 B   RX 0 B"));
        QVERIFY(w.grab().save(evidence + "/windows-stage2-ui.png"));
        QTest::mouseClick(item<QPushButton>(w, "clearLog"), Qt::LeftButton);
        QVERIFY(log->toPlainText().isEmpty());
        periodic->setChecked(true);
        QTest::mouseClick(item<QPushButton>(w, "openButton"), Qt::LeftButton);
        QVERIFY(!periodic->isChecked());
        QVERIFY(!button(w, QStringLiteral("LED 开"))->isEnabled());
        QVERIFY(item<QLabel>(w, "connectionState")->text().contains(QStringLiteral("断开")));
        w.close();
    }
};
QTEST_MAIN(WindowsSerialTest)
#include "windows_serial_test.moc"
