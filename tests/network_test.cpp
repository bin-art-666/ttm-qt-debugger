#include <QtTest>
#include <QNetworkProxy>
#include "../src/networklink.h"
class NetworkTest:public QObject{
    Q_OBJECT
private slots:
    void directConnectionsIgnoreProxy(){
        struct Restore {QNetworkProxy old=QNetworkProxy::applicationProxy();~Restore(){QNetworkProxy::setApplicationProxy(old);}} restore;
        QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy,"127.0.0.1",9));
        NetworkLink server,client,udp;
        QSignalSpy received(&server,&NetworkLink::received);
        QVERIFY(server.open(NetworkLink::Dual,"127.0.0.1",0,"",0));
        QVERIFY(client.open(NetworkLink::TcpClient,"127.0.0.1",0,"127.0.0.1",server.localPort()));
        QTRY_VERIFY(client.canSend());QTRY_VERIFY(server.canSend());
        QVERIFY(client.send("direct tcp"));QTRY_COMPARE(received.size(),1);
        QVERIFY(udp.open(NetworkLink::Udp,"127.0.0.1",0,"127.0.0.1",server.localPort()));
        QVERIFY(udp.send("direct udp"));QTRY_COMPARE(received.size(),2);
    }
    void synchronousBindFailureDoesNotCrash(){
        NetworkLink client;
        QVERIFY(!client.open(NetworkLink::TcpClient,"192.0.2.254",0,"127.0.0.1",1));
        QVERIFY(!client.isOpen());QVERIFY(!client.errorString().isEmpty());
    }

    void tcpRoundTripAndReconnect(){
        NetworkLink server,client;QSignalSpy in(&server,&NetworkLink::received),out(&client,&NetworkLink::received);
        QVERIFY(server.open(NetworkLink::TcpServer,"127.0.0.1",0,"",0));
        QVERIFY(client.open(NetworkLink::TcpClient,"127.0.0.1",0,"127.0.0.1",server.localPort()));
        QTRY_VERIFY(client.canSend());QTRY_VERIFY(server.canSend());
        QVERIFY(client.send("first"));QTRY_COMPARE(in.size(),1);QCOMPARE(in[0][0].toByteArray(),QByteArray("first"));
        QVERIFY(server.send("reply"));QTRY_COMPARE(out.size(),1);QCOMPARE(out[0][0].toByteArray(),QByteArray("reply"));
        client.close();QTRY_VERIFY(!server.canSend());QVERIFY(server.isOpen());
        QVERIFY(client.open(NetworkLink::TcpClient,"127.0.0.1",0,"127.0.0.1",server.localPort()));
        QTRY_VERIFY(client.canSend());QTRY_VERIFY(server.canSend());QVERIFY(client.send("again"));QTRY_COMPARE(in.size(),2);
    }
    void dualAndDatagrams(){
        NetworkLink server,udp,tcp;QSignalSpy in(&server,&NetworkLink::received),out(&udp,&NetworkLink::received);
        QVERIFY(server.open(NetworkLink::Dual,"127.0.0.1",0,"",0));
        QVERIFY(udp.open(NetworkLink::Udp,"127.0.0.1",0,"127.0.0.1",server.localPort()));
        QVERIFY(udp.send("one"));QVERIFY(udp.send("two"));QTRY_COMPARE(in.size(),2);
        QCOMPARE(in[0][0].toByteArray(),QByteArray("one"));QCOMPARE(in[1][0].toByteArray(),QByteArray("two"));
        QCOMPARE(in[0][1].toString(),QString("udp"));
        QVERIFY(server.send("udp reply","udp"));QTRY_COMPARE(out.size(),1);
        QVERIFY(tcp.open(NetworkLink::TcpClient,"127.0.0.1",0,"127.0.0.1",server.localPort()));QTRY_VERIFY(tcp.canSend());
        QVERIFY(tcp.send("tcp"));QTRY_COMPARE(in.size(),3);QCOMPARE(in[2][1].toString(),QString("tcp"));
        QVERIFY(!udp.send(QByteArray(65508,'x')));
    }
    void invalidAndBindConflict(){
        NetworkLink a,b;QVERIFY(!a.open(NetworkLink::Udp,"bad",0,"127.0.0.1",1));
        QVERIFY(!a.open(NetworkLink::TcpClient,"127.0.0.1",0,"bad",1));
        QVERIFY(a.open(NetworkLink::TcpServer,"127.0.0.1",0,"",0));
        QVERIFY(!b.open(NetworkLink::TcpServer,"127.0.0.1",a.localPort(),"",0));
    }
};
QTEST_GUILESS_MAIN(NetworkTest)
#include "network_test.moc"
