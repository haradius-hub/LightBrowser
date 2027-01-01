// SPDX-License-Identifier: GPL-3.0-or-later
#include "AdBlockFilterList.h"

#include <QFile>
#include <QRegularExpression>
#include <utility>

namespace
{
constexpr qint64 MaxFilterBytes = 10 * 1024 * 1024;
constexpr int MaxFilterLines = 100000;
constexpr int MaxLineLength = 4096;

bool isValidDomain(const QString &domain)
{
    if (domain.isEmpty() || domain.size() > 253 || domain.startsWith(QLatin1Char('.'))
        || domain.endsWith(QLatin1Char('.')))
        return false;
    static const QRegularExpression label(
        QStringLiteral("^[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?$"));
    const QStringList labels = domain.split(QLatin1Char('.'));
    if (labels.size() < 2)
        return false;
    for (const QString &part : labels) {
        if (!label.match(part).hasMatch())
            return false;
    }
    return true;
}
}

QString AdBlockFilterList::normalizedDomain(const QString &domain)
{
    const QString trimmed = domain.trimmed();
    if (trimmed.isEmpty())
        return {};
    QString ascii = QString::fromLatin1(QUrl::toAce(trimmed)).toLower();
    while (ascii.endsWith(QLatin1Char('.')))
        ascii.chop(1);
    return ascii;
}

bool AdBlockFilterList::load(const QString &filePath, QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Could not open filter list"));
    if (file.size() < 0 || file.size() > MaxFilterBytes)
        return fail(QStringLiteral("Filter list exceeds the 10 MiB size limit"));

    const QByteArray bytes = file.readAll();
    if (bytes.contains('\0'))
        return fail(QStringLiteral("Filter list contains a NUL byte"));
    const QString text = QString::fromUtf8(bytes.constData(), bytes.size());
    if (text.toUtf8() != bytes)
        return fail(QStringLiteral("Filter list is not valid UTF-8"));

    QSet<QString> parsed;
    const QStringList lines = text.split(QLatin1Char('\n'));
    if (lines.size() > MaxFilterLines)
        return fail(QStringLiteral("Filter list exceeds the 100000-line limit"));

    int lineNumber = 0;
    for (QString line : lines) {
        ++lineNumber;
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
        if (line.size() > MaxLineLength)
            return fail(QStringLiteral("Filter line %1 exceeds the 4096-character limit")
                            .arg(lineNumber));
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('!'))
            || line.startsWith(QLatin1Char('#')) || line.startsWith(QStringLiteral("[")))
            continue;

        QString domain;
        if (line.startsWith(QStringLiteral("||")) && line.endsWith(QLatin1Char('^'))) {
            domain = line.mid(2, line.size() - 3);
            if (domain.contains(QLatin1Char('/')) || domain.contains(QLatin1Char('*'))
                || domain.contains(QLatin1Char('$')) || domain.contains(QLatin1Char('|')))
                return fail(QStringLiteral("Unsupported filter syntax on line %1").arg(lineNumber));
        } else {
            const QStringList fields = line.split(QRegularExpression(QStringLiteral("\\s+")),
                                                  Qt::SkipEmptyParts);
            if (fields.size() < 2)
                return fail(QStringLiteral("Unsupported filter syntax on line %1").arg(lineNumber));
            const QString address = fields.first();
            if (address != QStringLiteral("0.0.0.0")
                && address != QStringLiteral("127.0.0.1")
                && address != QStringLiteral("::")
                && address != QStringLiteral("::1"))
                return fail(QStringLiteral("Invalid hosts-file address on line %1").arg(lineNumber));
            // Hosts files may map several aliases on one line. A trailing
            // comment is ignored, but every hostname before it is validated.
            for (qsizetype i = 1; i < fields.size(); ++i) {
                if (fields.at(i).startsWith(QLatin1Char('#')))
                    break;
                const QString normalized = normalizedDomain(fields.at(i));
                if (!isValidDomain(normalized))
                    return fail(QStringLiteral("Invalid domain on filter line %1").arg(lineNumber));
                parsed.insert(normalized);
                if (parsed.size() > MaxFilterLines)
                    return fail(QStringLiteral("Filter list exceeds the rule-count limit"));
            }
            continue;
        }

        const QString normalized = normalizedDomain(domain);
        if (!isValidDomain(normalized))
            return fail(QStringLiteral("Invalid domain on filter line %1").arg(lineNumber));
        parsed.insert(normalized);
        if (parsed.size() > MaxFilterLines)
            return fail(QStringLiteral("Filter list exceeds the rule-count limit"));
    }

    domains_ = std::move(parsed);
    if (error)
        error->clear();
    return true;
}

bool AdBlockFilterList::isBlocked(const QUrl &url) const
{
    if (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https"))
        return false;
    const QString host = normalizedDomain(url.host());
    if (host.isEmpty())
        return false;
    QString candidate = host;
    while (!candidate.isEmpty()) {
        if (domains_.contains(candidate))
            return true;
        const qsizetype dot = candidate.indexOf(QLatin1Char('.'));
        if (dot < 0)
            break;
        candidate = candidate.mid(dot + 1);
    }
    return false;
}
