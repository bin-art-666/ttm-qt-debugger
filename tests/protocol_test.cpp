#include <QtTest>
#include <QTemporaryDir>
#include <QDir>
#include "../src/protocol.h"
#include "../src/hardware.h"
class ProtocolTest : public QObject {
    Q_OBJECT
  private slots:
    void splitAndCombined() {
        LineDecoder d;
        QSignalSpy s(&d, &LineDecoder::lineReady);
        d.feed("@CMD 1 PI");
        QCOMPARE(s.size(), 0);
        d.feed("NG\r\n@CMD 2 STATUS GET\n");
        QCOMPARE(s.size(), 2);
        QCOMPARE(s[0][0].toByteArray(), QByteArray("@CMD 1 PING"));
    }
    void overflowResync() {
        LineDecoder d;
        QSignalSpy s(&d, &LineDecoder::lineReady), e(&d, &LineDecoder::malformed);
        d.feed(QByteArray(5000, 'A') + "@CMD evil LED SET 1\n@CMD 2 PING\n");
        QCOMPARE(e.size(), 1);
        QCOMPARE(s.size(), 1);
        QCOMPARE(s[0][0].toByteArray(), QByteArray("@CMD 2 PING"));
    }
    void syntax() {
        Command c;
        QVERIFY(Command::parse("@CMD abc_12 LED SET 1", c));
        QVERIFY(!Command::parse("noise @CMD 1 LED SET 1", c));
        QVERIFY(!Command::parse("@CMD 1 LED SET 1;reboot", c));
        QVERIFY(!Command::parse("@CMD 1 ", c));
    }
    void hex() {
        QByteArray b;
        QString error;
        QVERIFY(decodeHex("01 aF\n00", b, error));
        QCOMPARE(b, QByteArray::fromHex("01af00"));
        QVERIFY(!decodeHex("1", b, error));
        QVERIFY(!decodeHex("0x12", b, error));
    }
    void hardwareFixture() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        for (const QString &n : {QString("sys-led"), QString("beep")}) {
            QDir().mkpath(tmp.path() + "/" + n);
            QFile f(tmp.path() + "/" + n + "/brightness");
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("0");
        }
        Hardware h(true, tmp.path());
        Command c;
        QVERIFY(Command::parse("@CMD 1 LED SET 1", c));
        QCOMPARE(h.execute(c), QByteArray("@RSP 1 OK LED 1\n"));
        QVERIFY(Command::parse("@CMD 2 BEEP PULSE 1", c));
        QCOMPARE(h.execute(c), QByteArray("@RSP 2 ERR RANGE\n"));
        QVERIFY(Command::parse("@CMD 3 STATUS GET", c));
        QCOMPARE(h.execute(c), QByteArray("@RSP 3 OK LED 1 BEEP 0\n"));
        h.stop();
        QFile f(tmp.path() + "/sys-led/brightness");
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("0"));
    }
    void desktopGuard() {
        Hardware h(false);
        Command c;
        Command::parse("@CMD 1 LED SET 1", c);
        QCOMPARE(h.execute(c), QByteArray("@RSP 1 ERR NOT_BOARD\n"));
    }
};
QTEST_GUILESS_MAIN(ProtocolTest)
#include "protocol_test.moc"
