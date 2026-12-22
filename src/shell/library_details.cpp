#include "library_details.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "translations.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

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
      m_settings(new QFormLayout) {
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

    auto *insert = new QComboBox;
    insert->addItems({tr("Reference"), tr("Part"), tr("Footprint")});
    insert->setAccessibleName(tr("Insert as"));
    insert->setEnabled(false); // placing a part is #56: it says so rather than doing nothing
    insert->setToolTip(tr("Placing parts comes in a later version"));
    auto *insertForm = new QFormLayout;
    insertForm->addRow(tr("Insert as:"), insert);
    layout->addLayout(insertForm);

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
    m_source->setText(sourceText(*part));
    m_source->setToolTip(part->sourceStated ? part->source : QString());
    m_check->setVisible(part->bought);
    showSize();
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

void LibraryDetails::showSize() {
    while (m_settings->rowCount() > 0)
        m_settings->removeRow(0);
    if (!m_parts)
        return;
    for (const auto &setting : m_parts->settings(m_id, size())) {
        auto *value = new QLabel(setting.text);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_settings->addRow(tr("%1:").arg(setting.name), value);
    }
}
