#include "library_review.h"

#include "interface_scale.h"
#include "library_suggestions.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "translations.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr int ID = Qt::UserRole;
/** The colour of the part in its picture, as on the rail. */
const QColor STEEL(182, 190, 198);

} // namespace

LibraryReview::LibraryReview(QWidget *parent)
    : QDialog(parent), m_list(new QListWidget), m_empty(new QLabel(tr("Nothing to review"))), m_name(new QLabel), m_picture(new QLabel),
      m_fault(new QLabel), m_refusal(new QLabel), m_sizes(new QComboBox), m_settings(new QFormLayout), m_changes(new QTreeWidget), m_reason(new QLineEdit),
      m_return(new QPushButton(tr("Return with reason"))), m_approve(new QPushButton(tr("Approve"))), m_ask(new QCheckBox(tr("Ask for approval"))),
      m_part(new QWidget), m_requests(new QWidget), m_content(new QWidget), m_suggestions(new LibrarySuggestions),
      m_drawing([](const Wanted &wanted, const JobToken &) { return wanted.parts->picture(wanted.id, wanted.size, wanted.pixels, STEEL); },
                [this](const Wanted &wanted) { return wanted.parts == m_requestParts && wanted.size == m_sizes->currentText(); },
                [this](const Wanted &, QImage picture) {
                    picture.setDevicePixelRatio(devicePixelRatioF());
                    m_picture->setPixmap(QPixmap::fromImage(picture));
                },
                QThread::LowPriority) {
    nameScreenPart(*this, QLatin1StringView("DLG-LIB-04"), tr("Review a request or a suggestion"));
    setWindowTitle(tr("Review a request or a suggestion"));
    auto *requests = new QVBoxLayout(m_requests);
    setScaledMargins(*requests, 0);
    auto *columns = new QHBoxLayout;
    requests->addLayout(columns, 1);

    auto *left = new QVBoxLayout;
    auto *heading = new QLabel(tr("Waiting for approval"));
    auto bold = heading->font();
    bold.setBold(true);
    heading->setFont(bold);
    left->addWidget(heading);
    nameScreenPart(*m_list, QLatin1StringView("DLG-LIB-04.E1"), tr("Parts waiting for approval"));
    showsWordsFrom(*m_list, WordsFrom::data);
    setScaledFixedWidth(*m_list, 220); // the same in every window, whatever the scale was before
    connect(m_list, &QListWidget::currentRowChanged, this, &LibraryReview::showRequest);
    left->addWidget(m_list, 1);
    m_empty->setObjectName(u"reviewEmpty"_s); // S1
    m_empty->setForegroundRole(QPalette::PlaceholderText);
    left->addWidget(m_empty);
    columns->addLayout(left);

    auto *right = new QVBoxLayout(m_part);
    setScaledMargins(*right, 0);
    m_name->setFont(bold);
    showsWordsFrom(*m_name, WordsFrom::data);
    right->addWidget(m_name);
    m_fault->setObjectName(u"reviewFault"_s); // S2: a red mark with the reason
    m_fault->setWordWrap(true);
    m_fault->setStyleSheet(u"color: #c62828;"_s);
    right->addWidget(m_fault);
    auto *preview = new QWidget;
    nameScreenPart(*preview, QLatin1StringView("DLG-LIB-04.E2"), tr("Preview"));
    auto *previewRow = new QHBoxLayout(preview);
    setScaledMargins(*previewRow, 0);
    m_picture->setAlignment(Qt::AlignCenter);
    setScaledFixedSize(*m_picture, {280, 170});
    previewRow->addWidget(m_picture);
    m_sizes->setAccessibleName(tr("Size"));
    m_sizes->setMinimumContentsLength(12);
    m_sizes->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); // one width, whatever sizes the part has
    showsWordsFrom(*m_sizes, WordsFrom::data);
    connect(m_sizes, &QComboBox::currentIndexChanged, this, &LibraryReview::showSize);
    m_settings->addRow(tr("Size:"), m_sizes);
    previewRow->addLayout(m_settings, 1);
    right->addWidget(preview);
    auto *changed = new QLabel(tr("What changed"));
    changed->setFont(bold);
    right->addWidget(changed);
    nameScreenPart(*m_changes, QLatin1StringView("DLG-LIB-04.E3"), tr("What changed"));
    m_changes->setColumnCount(3);
    m_changes->setHeaderLabels({QString(), tr("Old"), tr("New")});
    m_changes->setRootIsDecorated(false);
    showsWordsFrom(*m_changes, WordsFrom::data);
    right->addWidget(m_changes, 1);
    columns->addWidget(m_part, 1);

    auto *actions = new QWidget;
    nameScreenPart(*actions, QLatin1StringView("DLG-LIB-04.E4"), tr("Approve or return"));
    auto *row = new QHBoxLayout(actions);
    setScaledMargins(*row, 0);
    m_ask->setToolTip(tr("When this is off, a part sent to the space library goes onto its shelf at once"));
    connect(m_ask, &QCheckBox::clicked, this, [this](bool ask) { emit changeWanted({{u"do"_s, u"askForApproval"_s}, {u"ask"_s, ask}}); });
    row->addWidget(m_ask);
    row->addStretch(1);
    row->addWidget(new QLabel(tr("Reason:")));
    m_reason->setAccessibleName(tr("Reason"));
    m_reason->setPlaceholderText(tr("Why it goes back to its owner"));
    setScaledMinimumWidth(*m_reason, 160);
    row->addWidget(m_reason);
    connect(m_reason, &QLineEdit::textChanged, this, [this] { m_return->setEnabled(chosen() && !m_reason->text().trimmed().isEmpty()); });
    m_return->setEnabled(false);
    connect(m_return, &QPushButton::clicked, this, [this] {
        if (const auto *request = chosen())
            emit changeWanted({{u"do"_s, u"return"_s}, {u"id"_s, request->id}, {u"reason"_s, m_reason->text().trimmed()}});
        m_reason->clear();
    });
    row->addWidget(m_return);
    m_approve->setDefault(true);
    connect(m_approve, &QPushButton::clicked, this, [this] {
        if (const auto *request = chosen())
            emit changeWanted({{u"do"_s, u"approve"_s}, {u"id"_s, request->id}});
    });
    row->addWidget(m_approve);
    requests->addWidget(actions);
    auto *inside = new QVBoxLayout(m_content);
    setScaledMargins(*inside, 0);
    inside->addWidget(m_requests, 1);
    connect(m_suggestions, &LibrarySuggestions::changeWanted, this, &LibraryReview::changeWanted);
    inside->addWidget(m_suggestions);
    m_refusal->setObjectName(u"reviewRefusal"_s);
    m_refusal->setWordWrap(true);
    m_refusal->hide();
    auto *bottom = new QHBoxLayout;
    bottom->addWidget(m_refusal, 1);
    m_scroll = scroll_dialog::fill(*this, m_content, bottom); // the smallest window at a large scale scrolls it as a whole
    scroll_dialog::fit(*this, [this] {
        askSizesAgain(*this); // with the letters of the new scale
        return wantedSize();
    });
}

/** The line below the area is as high as a button at most: Approve stands for it. */
QSize LibraryReview::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_approve, 720, 480); } // more than 480 scrolls

void LibraryReview::showRefusal(const QString &reason) {
    m_refusal->setText(reason);
    m_refusal->setVisible(!reason.isEmpty());
}

void LibraryReview::showRequests(std::shared_ptr<const LibraryParts> parts) {
    m_parts = std::move(parts);
    m_requestParts = m_parts->requestParts();
    const auto *before = m_list->currentItem();
    const auto kept = before ? before->data(ID).toString() : QString();
    const QSignalBlocker quiet(m_list);
    m_list->clear();
    for (const auto &request : m_parts->space().requests) {
        if (request.state != QLatin1String("waiting"))
            continue;
        const auto from = tr("%1 · %2").arg(request.owner, request.sent);
        auto *entry = new QListWidgetItem(request.name + u'\n' + from, m_list);
        entry->setData(ID, request.id);
        // A1: the state of each entry is said with it.
        entry->setData(Qt::AccessibleTextRole, request.fault.isEmpty() ? tr("%1, from %2, waiting for approval").arg(request.name, from)
                                                                        : tr("%1, from %2, does not build").arg(request.name, from));
        if (request.id == kept)
            m_list->setCurrentItem(entry);
    }
    if (!m_list->currentItem() && m_list->count() > 0)
        m_list->setCurrentRow(0);
    {
        const QSignalBlocker still(m_ask);
        m_ask->setChecked(m_parts->space().askForApproval);
    }
    m_ask->setEnabled(m_parts->space().admin);
    m_requests->setVisible(m_parts->space().admin);
    m_suggestions->showSuggestions(m_parts);
    m_suggestions->setVisible(m_suggestions->count() > 0 || !m_parts->space().admin);
    showRequest();
    if (!isVisible()) { // the size it has when the scale changes to this one, without the hidden parts
        askSizesAgain(*this);
        fitToScreen(*this, wantedSize());
    }
}

const LibraryParts::Request *LibraryReview::chosen() const {
    const auto *entry = m_list->currentItem();
    if (!entry || !m_parts)
        return nullptr;
    for (const auto &request : m_parts->space().requests)
        if (request.id == entry->data(ID).toString())
            return &request;
    return nullptr;
}

void LibraryReview::showRequest() {
    const auto *request = chosen();
    m_list->setVisible(m_list->count() > 0);
    m_empty->setVisible(m_list->count() == 0);
    m_part->setEnabled(request != nullptr);
    m_name->setText(request ? request->name : QString());
    m_fault->setVisible(request && !request->fault.isEmpty());
    m_fault->setText(request ? tr("Does not build here: %1").arg(request->fault) : QString());
    m_approve->setEnabled(request && request->fault.isEmpty() && m_parts->space().admin);
    m_return->setEnabled(request && !m_reason->text().trimmed().isEmpty());
    m_changes->clear();
    if (request)
        for (const auto &change : request->changes)
            new QTreeWidgetItem(m_changes, {change.what, change.old, change.now});
    const auto *part = request && m_requestParts ? m_requestParts->part(request->id) : nullptr;
    const QSignalBlocker quiet(m_sizes);
    m_sizes->clear();
    if (part) {
        m_sizes->addItems(part->sizes);
        m_sizes->setCurrentText(part->shownSize);
    }
    showSize();
}

void LibraryReview::showSize() {
    while (m_settings->rowCount() > 1)
        m_settings->removeRow(1);
    m_picture->clear();
    const auto *request = chosen();
    if (!request || !m_requestParts || !m_requestParts->part(request->id))
        return;
    for (const auto &setting : m_requestParts->settings(request->id, m_sizes->currentText()))
        m_settings->addRow(tr("%1:").arg(setting.name), new QLabel(setting.isLocked ? tr("%1 (locked)").arg(setting.text) : setting.text));
    m_drawing.start({m_requestParts, request->id, m_sizes->currentText(), scaled(QSize(280, 170)) * devicePixelRatioF()});
}
