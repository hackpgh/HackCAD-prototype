#include "library_shelf.h"

#include "settings.h"

#include <QDir>

LibraryShelf::Reading LibraryShelf::reading(bool trySpace, const QString &cacheFile) const {
    const auto member = m_settings.memberFolder();
    return {.space = m_settings.spaceFolder(),
            .member = member,
            .cache = member.isEmpty() ? QString() : QDir(member).filePath(cacheFile),
            .trySpace = trySpace};
}

QString LibraryShelf::folder(Whose whose) const { return whose == Whose::space ? m_settings.spaceFolder() : m_settings.memberFolder(); }
