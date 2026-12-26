// Review a request (DLG-LIB-04) as the admin of a space library of the test sees it: a new version of a bin waiting for approval,
// as in the mockup, with a suggestion from Ben to the admin's own bin and its changed copy (E5); nothing to review (S1); and a part
// with a size that does not build here (S2).
#include "screen_states.h"

#include "library_parts.h"
#include "library_review.h"

#include <hackcad/hc_api.h>

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NOTHING = u"nothing to review"_s, BROKEN = u"does not build"_s;

// The built-in disc magnet as a bin of the space, in a version, with a large size that builds or not.
QByteArray bin(const QString &version, const QString &outside, bool broken = false) {
    QFile file(u"" HACKCAD_DATA "/library/disc-magnet.json"_s);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    auto part = QJsonDocument::fromJson(file.readAll()).object();
    part[u"id"_s] = u"gridfinity-bin"_s;
    part[u"name"_s] = u"Gridfinity bin"_s;
    part[u"version"_s] = version;
    auto metadata = part[u"metadata"_s].toObject();
    metadata[u"owner"_s] = u"admin"_s;
    part[u"metadata"_s] = metadata;
    const QJsonObject first{{u"name"_s, u"small"_s}, {u"values"_s, QJsonObject{{u"outside"_s, outside}, {u"h"_s, u"2 mm"_s}}}};
    const QJsonObject second{{u"name"_s, u"large"_s},
                            {u"values"_s, QJsonObject{{u"outside"_s, broken ? u"-4 mm"_s : u"10 mm"_s}, {u"h"_s, broken ? u"0 mm"_s : u"3 mm"_s}}}};
    part[u"sizes"_s] = QJsonArray{first, second};
    return QJsonDocument(part).toJson();
}

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    const QDir space(QDir(opened.folder->path()).filePath(u"space"_s));
    QDir().mkpath(space.filePath(u"library"_s));
    const auto asking = QJsonDocument(QJsonObject{{u"do"_s, u"askForApproval"_s}, {u"space"_s, space.path()}, {u"ask"_s, true}});
    if (hc_change_space_library(asking.toJson(QJsonDocument::Compact).constData()) != HC_OK) // off until the space turns it on
        return;
    if (state != BROKEN) {
        QFile shelf(space.filePath(u"library/gridfinity-bin.json"_s));
        if (!shelf.open(QIODevice::WriteOnly))
            return;
        shelf.write(bin(u"1"_s, u"6 mm"_s));
    }
    if (state != NOTHING) {
        const auto change = QJsonDocument(QJsonObject{{u"do"_s, u"send"_s},
                                                      {u"space"_s, space.path()},
                                                      {u"who"_s, u"Ana"_s},
                                                      {u"date"_s, u"2026-12-12"_s},
                                                      {u"file"_s, QString::fromUtf8(bin(u"2"_s, u"6.2 mm"_s, state == BROKEN))}})
                                .toJson(QJsonDocument::Compact);
        if (hc_change_space_library(change.constData()) != HC_OK)
            return;
    }
    if (state.isEmpty()) { // E5: Ben suggests a change to the admin's bin, with a changed copy
        const auto suggestion = QJsonDocument(QJsonObject{{u"do"_s, u"suggest"_s},
                                                          {u"space"_s, space.path()},
                                                          {u"who"_s, u"Ben"_s},
                                                          {u"date"_s, u"2026-12-13"_s},
                                                          {u"id"_s, u"gridfinity-bin"_s},
                                                          {u"text"_s, u"A label slot on the front would help."_s},
                                                          {u"copy"_s, QString::fromUtf8(bin(u"1"_s, u"6 mm"_s))}})
                                    .toJson(QJsonDocument::Compact);
        if (hc_change_space_library(suggestion.constData()) != HC_OK)
            return;
    }
    const auto parts = std::make_shared<const LibraryParts>(LibraryParts::Reading{.space = space.path(), .member = {}, .cache = {}, .who = u"admin"_s});
    auto review = std::make_unique<LibraryReview>();
    review->showRequests(parts);
    if (!QTest::qWaitFor([&review] { return !review->isDrawing(); }, 20000))
        return;
    opened.window = std::move(review);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-LIB-04"_s;
    screen.states = QStringList{NOTHING, BROKEN};
    screen.pictureStates = QStringList{NOTHING, BROKEN};
    screen.open = openState;
    return screen;
}());

} // namespace
