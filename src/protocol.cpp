#include "protocol.h"
#include <QRegularExpression>
void LineDecoder::feed(const QByteArray &data) {
    for (char c : data) {
        if (c == '\n') {
            if (!dropping) {
                if (buffer.endsWith('\r'))
                    buffer.chop(1);
                if (!buffer.isEmpty())
                    emit lineReady(buffer);
            }
            buffer.clear();
            dropping = false;
        } else if (!dropping) {
            if (buffer.size() >= 4096) {
                buffer.clear();
                dropping = true;
                emit malformed(QStringLiteral("消息超过4096字节，丢弃至下一换行"));
            } else
                buffer.append(c);
        }
    }
}
bool Command::parse(const QByteArray &line, Command &out) {
    const QString s = QString::fromLatin1(line);
    static const QRegularExpression re(
        QStringLiteral("^@CMD ([A-Za-z0-9_-]{1,32}) ([A-Z0-9_ ]{1,200})$"));
    const auto m = re.match(s);
    if (!m.hasMatch())
        return false;
    out.id = m.captured(1);
    out.words = m.captured(2).split(' ', QString::SkipEmptyParts);
    return !out.words.isEmpty();
}
bool decodeHex(const QString &text, QByteArray &out, QString &error) {
    QString s = text;
    s.remove(QRegularExpression(QStringLiteral("\\s+")));
    if (s.size() % 2 || s.contains(QRegularExpression(QStringLiteral("[^0-9A-Fa-f]")))) {
        error = QStringLiteral("HEX 只能包含十六进制数字和空白，且必须为偶数位");
        return false;
    }
    out = QByteArray::fromHex(s.toLatin1());
    return true;
}
