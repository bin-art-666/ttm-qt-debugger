#include <QtTest>
#include <QtWidgets>
#include "../src/mainwindow.h"
class NetworkGuiTest:public QObject{
    Q_OBJECT
    QPushButton *button(MainWindow &w,QString text){for(auto b:w.findChildren<QPushButton*>())if(b->text()==text)return b;return nullptr;}
private slots:
    void tcpServerInterface(){
        QTcpServer reserve;QVERIFY(reserve.listen(QHostAddress::LocalHost,0));auto port=reserve.serverPort();reserve.close();
        MainWindow w(false,false,"");w.show();
        QVERIFY(w.startNetwork(NetworkLink::TcpServer,"127.0.0.1",port,"",0));
        QTcpSocket client;LineDecoder decoder;
        connect(&client,&QTcpSocket::readyRead,&decoder,[&]{decoder.feed(client.readAll());});
        connect(&decoder,&LineDecoder::lineReady,&w,[&](QByteArray line){Command c;if(Command::parse(line,c))client.write("@RSP "+c.id.toLatin1()+" OK PONG\n");});
        client.connectToHost(QHostAddress::LocalHost,port);
        QTRY_VERIFY_WITH_TIMEOUT(w.findChild<QLabel*>("connectionState")->text().contains(QStringLiteral("设备在线")),4000);
        client.disconnectFromHost();QTRY_VERIFY_WITH_TIMEOUT(!button(w,QStringLiteral("LED 开"))->isEnabled(),2000);
        w.close();
    }
    void realBoard(){
        const auto host=qEnvironmentVariable("TTM_BOARD");if(host.isEmpty())QSKIP("No board configured");
        MainWindow w(false,false,"");w.show();const auto evidence=qEnvironmentVariable("TTM_TEST_EVIDENCE");
        QVERIFY(w.setSessionLog(evidence+"/network-live-test.log"));
        for(auto mode:{NetworkLink::TcpClient,NetworkLink::Udp}){
            QVERIFY(w.startNetwork(mode,"0.0.0.0",0,host,8888));
            QTRY_VERIFY_WITH_TIMEOUT(w.findChild<QLabel*>("connectionState")->text().contains(QStringLiteral("设备在线")),5000);
            QTRY_VERIFY_WITH_TIMEOUT(!w.findChild<QLabel*>("ledState")->text().contains(QStringLiteral("未知")),5000);
            QTest::mouseClick(button(w,QStringLiteral("LED 开")),Qt::LeftButton);
            QTRY_COMPARE_WITH_TIMEOUT(w.findChild<QLabel*>("ledState")->text(),QStringLiteral("LED：亮"),3000);
            QTest::mouseClick(button(w,QStringLiteral("LED 关")),Qt::LeftButton);
            QTRY_COMPARE_WITH_TIMEOUT(w.findChild<QLabel*>("ledState")->text(),QStringLiteral("LED：灭"),3000);
            QTest::mouseClick(button(w,QStringLiteral("蜂鸣器短鸣")),Qt::LeftButton);
            QTRY_VERIFY_WITH_TIMEOUT(w.findChild<QLabel*>("beepState")->text().contains(QStringLiteral("短鸣中")),2000);
            QTRY_COMPARE_WITH_TIMEOUT(w.findChild<QLabel*>("beepState")->text(),QStringLiteral("蜂鸣器：关闭"),2000);
            const auto name=mode==NetworkLink::TcpClient?"tcp":"udp";
            QVERIFY(w.grab().save(evidence+"/network-"+name+".png"));
        }
        w.close();
    }
};
QTEST_MAIN(NetworkGuiTest)
#include "network_gui_test.moc"
