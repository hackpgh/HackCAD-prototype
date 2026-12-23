#include "library_details.h"

#include "interface_scale.h"
#include "lock.h"
#include "screen_part.h"
#include "translations.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>
#include <utility>

namespace {

/** Where the dimensions come from, as the file says it; never a link, since a file with one is not read (R-LIB-001 C3, UXR-LIB-001 C1). */
QString sourceText(const LibraryParts::Part &part) {
    return part.sourceStated ? LibraryDetails::tr("Dimensions from %1").arg(part.source) : LibraryDetails::tr("Source not stated");
}

} // namespace

LibraryDetails::LibraryDetails(QWidget *parent)
    : QWidget(parent), m_name(new QLabel), m_picture(new QLabel), m_source(new QLabel), m_check(new QLabel), m_sizes(new QComboBox),
      m_mode(new QComboBox), m_settings(new QFormLayout), m_explanation(new QLabel), m_insert(new QPushButton(tr("Insert"))),
      m_bringBack(new QPushButton) {
    nameScreenPart(*this, QLatin1StringView("SCR-LIB-01.E4"), tr("Part details"));
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    auto *back = new QPushButton(tr("Back to the parts"));
    back->setObjectName(QStringLiteral("libraryBack"));
    connect(back, &QPushButton::clicked, this, &LibraryDetails::closed);
    layout->addWidget(back, 0, Qt::AlignLeft);

    auto font = m_name->font();
    font.setBold(true);
    m_name->setFont(font);
    m_name->setWordWrap(true);
    m_name->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_name);
    showsWordsFrom(*m_name, WordsFrom::data);
    m_picture->setObjectName(QStringLiteral("libraryPicture"));
    m_picture->setAlignment(Qt::AlignCenter);
    setScaledFixedSize(*m_picture, {180, 116});
    layout->addWidget(m_picture, 0, Qt::AlignHCenter);

    auto *form = new QFormLayout;
    m_sizes->setAccessibleName(tr("Size"));
    showsWordsFrom(*m_sizes, WordsFrom::data);
    form->addRow(tr("Size:"), m_sizes);
    connect(m_sizes, &QComboBox::currentIndexChanged, this, [this] {
        showSize();
        emit pictureWanted(m_id, size());
    });
    layout->addLayout(form);
    layout->addLayout(m_settings);

    auto *insertForm = new QFormLayout;
    for (const auto &[mode, name] : {std::pair{"reference", tr("Reference")}, {"part", tr("Part")}, {"footprint", tr("Footprint")}})
        m_mode->addItem(name, QString::fromLatin1(mode));
    m_mode->setObjectName(QStringLiteral("libraryMode"));
    m_mode->setAccessibleName(tr("Insert as"));
    connect(m_mode, &QComboBox::currentIndexChanged, this, &LibraryDetails::showMode);
    insertForm->addRow(tr("Insert as:"), m_mode);
    m_explanation->setObjectName(QStringLiteral("libraryModeLine"));
    m_explanation->setWordWrap(true);
    m_explanation->setForegroundRole(QPalette::PlaceholderText);
    insertForm->addRow(m_explanation); // one line under the choice (SCR-LIB-02 E3)
    insertForm->setContentsMargins(0, 0, 0, 0);
    auto *insertAs = new QWidget;
    nameScreenPart(*insertAs, QLatin1StringView("SCR-LIB-02.E3"), tr("Insert as"));
    insertAs->setLayout(insertForm);
    layout->addWidget(insertAs);
    m_insert->setObjectName(QStringLiteral("libraryInsert"));
    connect(m_insert, &QPushButton::clicked, this, [this] { emit insertWanted(insertion()); });
    layout->addWidget(m_insert, 0, Qt::AlignRight);
    m_bringBack->setObjectName(QStringLiteral("libraryBringBack"));
    m_bringBack->setToolTip(tr("Puts the version before this one back on the shelf; this one is kept too"));
    connect(m_bringBack, &QPushButton::clicked, this, [this] {
        if (const auto version = earlierVersion(); !version.isEmpty())
            emit bringBackWanted(m_id, version);
    });
    layout->addWidget(m_bringBack, 0, Qt::AlignRight);

    m_source->setObjectName(QStringLiteral("librarySource"));
    m_source->setWordWrap(true);
    m_source->setTextFormat(Qt::PlainText);
    m_source->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_source);
    nameScreenPart(*m_check, QLatin1StringView("SCR-LIB-01.E5"), tr("Check note"));
    m_check->setText(tr("Check against the maker's datasheet before you cut."));
    m_check->setWordWrap(true);
    m_check->setForegroundRole(QPalette::PlaceholderText);
    layout->addWidget(m_check);
    layout->addStretch(1);
}

void LibraryDetails::showPart(std::shared_ptr<const LibraryParts> parts, const QString &id) {
    m_parts = std::move(parts);
    m_id = id;
    const auto *part = m_parts ? m_parts->part(id) : nullptr;
    if (!part)
        return;
    m_name->setText(part->name);
    m_picture->clear();
    {
        const QSignalBlocker quiet(m_sizes);
        m_sizes->clear();
        m_sizes->addItems(part->sizes);
        m_sizes->setCurrentText(part->shownSize);
        m_sizes->setEnabled(part->sizes.size() > 1);
    }
    const auto earlier = earlierVersion();
    m_bringBack->setVisible(!earlier.isEmpty());
    m_bringBack->setText(tr("Bring back version %1").arg(earlier));
    m_source->setText(sourceText(*part));
    m_source->setToolTip(part->sourceStated ? part->source : QString());
    m_check->setVisible(part->bought);
    m_bought = part->bought;
    {
        const QSignalBlocker quiet(m_mode);
        m_mode->setCurrentIndex(std::max(0, m_mode->findData(part->mode))); // preset as the part says (R-LIB-004 C4)
    }
    showMode();
    showSize();
}

QString LibraryDetails::earlierVersion() const {
    const auto *part = m_parts ? m_parts->part(m_id) : nullptr;
    if (!part || !m_parts->space().admin || part->origin != QLatin1String("space"))
        return {};
    auto earlier = m_parts->space().earlier.value(m_id);
    earlier.removeAll(part->version);
    return earlier.isEmpty() ? QString() : earlier.last();
}

QString LibraryDetails::size() const { return m_sizes->currentText(); }

void LibraryDetails::setPicture(const QString &id, const QString &size, const QImage &picture) {
    if (id != m_id || size != this->size())
        return;
    if (picture.isNull()) {
        m_picture->setText(tr("No picture: the part does not build in this size"));
        return;
    }
    m_picture->setPixmap(QPixmap::fromImage(picture));
}

void LibraryDetails::setInsertable(bool insertable) {
    m_insert->setEnabled(insertable);
    m_insert->setToolTip(insertable ? tr("Puts the part into the model, on a part of its own; Move or Edit places it")
                                    : tr("Open or start a project to insert parts into it"));
}

QString LibraryDetails::explanation(const QString &mode, bool bought) {
    if (mode == QLatin1String("reference"))
        return tr("Reference: shows the part to model around it · not in the parts list, not exported");
    if (mode == QLatin1String("footprint"))
        return tr("Footprint: cuts its holes into the part it sits on · in the parts list, not exported");
    return bought ? tr("Part: a body of its own, bought · in the parts list, not exported")
                  : tr("Part: a body of its own · in the parts list and exported");
}

void LibraryDetails::showMode() { m_explanation->setText(explanation(m_mode->currentData().toString(), m_bought)); }

LibraryInsertion LibraryDetails::insertion() const {
    LibraryInsertion chosen{.part = m_id, .size = size(), .mode = m_mode->currentData().toString(), .settings = {}};
    for (auto field = m_fields.constBegin(); field != m_fields.constEnd(); ++field)
        if (const auto text = field.value()->text().trimmed(); !text.isEmpty() && text != m_shown.value(field.key()))
            chosen.settings.insert(field.key(), text);
    return chosen;
}

void LibraryDetails::showSize() {
    while (m_settings->rowCount() > 0)
        m_settings->removeRow(0);
    m_fields.clear();
    m_shown.clear();
    if (!m_parts)
        return;
    for (const auto &setting : m_parts->settings(m_id, size())) {
        if (setting.isLocked) { // shown with a lock (SCR-LIB-02 E2)
            auto *value = new QLabel(setting.text);
            value->setTextInteractionFlags(Qt::TextSelectableByMouse);
            auto *row = new QHBoxLayout;
            auto *lock = new QLabel;
            lock->setPixmap(lockIcon(*this).pixmap(scaled(12)));
            lock->setToolTip(tr("Locked: the part keeps this setting as it is"));
            row->addWidget(lock);
            row->addWidget(value, 1);
            m_settings->addRow(tr("%1:").arg(setting.name), row);
            continue;
        }
        auto *value = new QLineEdit(setting.text);
        value->setAccessibleName(setting.name);
        showsWordsFrom(*value, WordsFrom::data);
        m_fields.insert(setting.name, value);
        m_shown.insert(setting.name, setting.text);
        m_settings->addRow(tr("%1:").arg(setting.name), value);
    }
}
