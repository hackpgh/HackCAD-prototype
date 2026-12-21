// A share of the rows of a test that looks at every screen, so that several runs of its program do the work of one, side by side.
#pragma once

#include <QRegularExpression>
#include <QString>
#include <QtEnvironmentVariables>
#include <QtLogging>

#include <array>

/**
 * Deals the rows of a table out to the shards. HACKCAD_TEST_SHARD says which one this run is: "graphics 1/4" takes the first, the
 * fifth, the ninth … of the rows that draw the model, "plain 2/2" the second, the fourth … of the others, and "others" takes no row
 * at all, for the run that does the rest of the program. Without it the run takes every row. hackcad_add_sharded_test()
 * (cmake/HackCADTests.cmake) sets it, and build.shards adds the shards up.
 */
class Shard {
public:
    Shard() : m_text(qEnvironmentVariable("HACKCAD_TEST_SHARD")) {
        if (m_text.isEmpty() || m_text == QLatin1StringView("others"))
            return;
        static const QRegularExpression form(QStringLiteral("^(plain|graphics) ([1-9]\\d?)/([1-9]\\d?)$"));
        const auto match = form.match(m_text);
        m_graphics = match.captured(1) == QLatin1StringView("graphics");
        m_which = match.captured(2).toInt();
        m_of = match.captured(3).toInt();
        if (!match.hasMatch() || m_which > m_of) // a run that quietly checked nothing would look like one that passed
            qFatal("HACKCAD_TEST_SHARD is \"%s\", and not such as \"graphics 1/4\", \"plain 2/2\" or \"others\"", qPrintable(m_text));
    }

    /** Whether the next row of the table is of this run: to be asked once for each row, in their order. */
    bool takes(bool graphics) {
        const int row = m_seen[graphics ? 1 : 0]++;
        if (m_text.isEmpty())
            return true;
        return m_of > 0 && graphics == m_graphics && row % m_of == m_which - 1;
    }

    /** Whether no row at all is of this run. QtTest wants one all the same: it then gets NOT_HERE, which the test skips. */
    bool takesNone() const { return isPart() && m_of == 0; }
    static constexpr auto NOT_HERE = "looked at by other runs";

    /** Whether this run is a part only, and which one, as part of a file name. */
    bool isPart() const { return !m_text.isEmpty(); }
    QString name() const { return QString(m_text).replace(u'/', QLatin1StringView(" of ")); }

private:
    QString m_text;
    bool m_graphics = false;
    int m_which = 0;
    int m_of = 0;
    std::array<int, 2> m_seen{}; // rows seen: plain ones, and those that draw
};
