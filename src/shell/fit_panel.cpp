#include "fit_panel.h"

#include "operation_panel_parts.h"
#include "translations.h"

#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

/** The narrowest gap on the screen (R-FEAT-025 C1). */
constexpr double LEAST_GAP_PIXELS = 20;

/** A size in mm as people write it: no zeros after the point. */
QString mm(double value) { return QString::number(std::round(value * 1000) / 1000, 'g', 6); }

/** The first letter in capitals: "slides in by hand" becomes "Slides in by hand". */
QString capitalised(QString text) {
    if (!text.isEmpty())
        text[0] = text[0].toUpper();
    return text;
}

} // namespace

GapSection::GapSection(QWidget *parent) : QWidget(parent) {
    setMinimumHeight(fontMetrics().height() * 4);
    setAccessibleName(tr("Gap section"));
}

void GapSection::setGap(double gap, bool press, const QString &words) {
    m_gap = std::max(gap, 0.001);
    m_press = press;
    m_words = words;
    // The scale is a round number, 10, 20, 50, 100… times, the least that draws the gap at 20 px or more.
    m_scale = 1;
    for (double step = 1; m_gap * m_scale < LEAST_GAP_PIXELS; step *= 10)
        for (const double times : {2.0, 5.0, 10.0})
            if (m_gap * m_scale < LEAST_GAP_PIXELS)
                m_scale = step * times;
    setAccessibleDescription(text());
    update();
}

QString GapSection::text() const {
    const auto scale = tr("drawn %1:1").arg(mm(m_scale));
    return m_words.isEmpty() ? scale : m_words + u" · "_s + scale;
}

QSize GapSection::sizeHint() const { return {fontMetrics().averageCharWidth() * 30, fontMetrics().height() * 5}; }

void GapSection::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto colours = palette();
    const int line = fontMetrics().height();
    const QRectF picture(0, 0, width(), std::max(height() - line - 4, line));
    const double middle = picture.center().x(), gap = gapPixels();
    const double partRight = m_press ? middle + gap / 2 : middle - gap / 2, wallLeft = m_press ? middle - gap / 2 : middle + gap / 2;
    painter.setPen(QPen(colours.color(QPalette::WindowText), 1));
    painter.setBrush(QColor(0x9c, 0xc3, 0xee)); // the part that goes in
    painter.drawRect(QRectF(picture.left() + 2, picture.top() + 4, partRight - picture.left() - 2, picture.height() - 8));
    painter.setBrush(QColor(0xf7, 0xb9, 0x8b)); // the wall round it
    painter.drawRect(QRectF(wallLeft, picture.top() + 4, picture.right() - 2 - wallLeft, picture.height() - 8));
    // The gap between them, with arrows to its edges.
    painter.setPen(QPen(QColor(0xe8, 0x59, 0x0c), 2));
    const double y = picture.center().y();
    painter.drawLine(QPointF(std::min(partRight, wallLeft), y), QPointF(std::max(partRight, wallLeft), y));
    painter.setPen(colours.color(QPalette::WindowText));
    painter.drawText(QRectF(0, picture.bottom() + 2, width(), line + 2), Qt::AlignHCenter | Qt::AlignTop | Qt::TextSingleLine,
                     fontMetrics().elidedText(text(), Qt::ElideRight, width()));
}

FitPanel::FitPanel(QWidget *parent)
    : ToolPanel(parent), m_part(new QLabel), m_value(new QLabel), m_result(new QLabel), m_source(new QLabel), m_problem(new QLabel),
      m_testLabel(new QLabel(tr("Which one fitted?"))), m_fit(new QComboBox), m_sectionButton(new QToolButton), m_section(new GapSection),
      m_tests(new QWidget), m_fields(new QWidget) {
    auto *layout = panelLayout(*this);
    m_form = formOf(*m_fields);
    const auto named = [&](const QString &label, QWidget *field, QWidget *row, const char *clause) {
        return addPart(m_parts, *m_form, label, field, row, QLatin1StringView(clause));
    };

    // E1: the part that goes in, and its size.
    m_part->setWordWrap(true);
    m_part->setAccessibleName(tr("Part that goes in"));
    named(tr("Part"), m_part, rowOf(m_part), "SCR-MODEL-09.E1");

    // E2: the fit, with its feel and the value it takes.
    fillFits(*m_fit);
    m_fit->setAccessibleName(tr("Fit"));
    m_fit->installEventFilter(this);
    auto *fitBox = new QWidget;
    auto *fitColumn = new QVBoxLayout(fitBox);
    fitColumn->setContentsMargins(0, 0, 0, 0);
    fitColumn->setSpacing(2);
    fitColumn->addWidget(m_fit);
    fitColumn->addWidget(m_value);
    m_value->setAccessibleName(tr("Gap value"));
    named(tr("Fit"), m_fit, fitBox, "SCR-MODEL-09.E2");
    connect(m_fit, &QComboBox::currentIndexChanged, this, [this] {
        if (m_filling)
            return;
        showSection(true); // E4: opens by itself when a fit is chosen
        emit edited();
    });

    // E3: the size that will be made.
    m_result->setAccessibleName(tr("Result"));
    showsWordsFrom(*m_result, WordsFrom::core); // the sum as the core writes it
    m_result->setWordWrap(true);
    named(tr("Result"), m_result, rowOf(m_result), "SCR-MODEL-09.E3");

    // E4: the section across the gap, which can be closed.
    m_sectionButton->setText(tr("Gap section"));
    m_sectionButton->setCheckable(true);
    m_sectionButton->setToolTip(tr("Shows the gap between the part and the wall, magnified"));
    m_sectionButton->setAccessibleName(tr("Gap section"));
    connect(m_sectionButton, &QToolButton::toggled, this, [this](bool on) { m_form->setRowVisible(m_sectionRow, on); });
    m_form->addRow(m_sectionButton);
    m_sectionRow = named(tr("Gap"), m_section, rowOf(m_section), "SCR-MODEL-09.E4");

    // E6: the sizes of the test pieces, to pick the one that fitted once they are printed.
    auto *testColumn = new QVBoxLayout(m_tests);
    testColumn->setContentsMargins(0, 0, 0, 0);
    testColumn->setSpacing(2);
    testColumn->addWidget(m_testLabel);
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(2);
    for (int i = 0; i < 5; ++i) {
        auto *button = new QPushButton;
        button->setAutoDefault(false);
        button->setMinimumWidth(0);
        buttons->addWidget(button);
        m_testButtons << button;
        connect(button, &QPushButton::clicked, this, [this, i] {
            if (i < m_testGaps.size())
                emit fitted(m_testGaps[i]);
        });
    }
    testColumn->addLayout(buttons);
    m_testRow = named(tr("Tested"), m_testLabel, m_tests, "SCR-MODEL-09.E6");

    // E7: where the value comes from.
    m_source->setWordWrap(true);
    m_source->setAccessibleName(tr("Source"));
    showsWordsFrom(*m_source, WordsFrom::core); // the built-in default says so in the core's words
    named(tr("From"), m_source, rowOf(m_source), "SCR-MODEL-09.E7");

    m_problem->setWordWrap(true);
    m_problem->setObjectName(u"fitProblem"_s);
    m_form->addRow(m_problem);
    addScrolled(*layout, m_fields);

    // E5: Test fit is the OK of the panel; Cancel ends the tool.
    const auto okCancel = addOkCancel(*layout, QLatin1StringView("fit"));
    m_ok = okCancel.ok;
    attachStatus(*this, *m_form, *m_problem, nullptr, *m_ok);
    m_ok->setText(tr("Test fit"));
    m_ok->setToolTip(tr("Makes five test pieces of this fit as a part of their own, ready to print"));
    m_parts.append({m_ok, QLatin1StringView("SCR-MODEL-09.E5")});
    connect(okCancel.ok, &QPushButton::clicked, this, &FitPanel::accepted);
    connect(okCancel.cancel, &QPushButton::clicked, this, &FitPanel::cancelled);
    reset();
    nameParts(false);
}

void FitPanel::fillFits(QComboBox &fits) {
    for (const auto &[fit, label, feel] : {std::tuple{"clearance", tr("Clearance"), tr("falls in freely")},
                                           std::tuple{"running", tr("Running"), tr("turns or slides")},
                                           std::tuple{"slip", tr("Slip"), tr("slides in by hand")},
                                           std::tuple{"press", tr("Press"), tr("pressed in, holds")}})
        fits.addItem(label + u" · "_s + capitalised(feel), QString::fromLatin1(fit));
}

void FitPanel::reset() {
    m_filling = true;
    m_fit->setCurrentIndex(m_fit->findData(u"slip"_s));
    m_filling = false;
    showFit({});
    showSection(true);
    refuse({});
}

QString FitPanel::fit() const { return m_fit->currentData().toString(); }

void FitPanel::setFit(const QString &fit) {
    if (const auto index = m_fit->findData(fit); index >= 0)
        m_fit->setCurrentIndex(index);
}

void FitPanel::showFit(const QJsonObject &fit) {
    const bool picked = !fit.isEmpty();
    m_part->setText(picked ? fit[u"part"_s].toString() : tr("Click the part that goes in")); // S2
    const double gap = fit[u"gap"_s].toDouble();
    const auto from = fit[u"from"_s].toString(), gapName = fit[u"gapName"_s].toString();
    m_value->setText(!picked ? QString()
                             : (from == u"default"_s ? tr("built-in %1 = %2").arg(gapName, mm(gap)) : u"%1.%2 = %3"_s.arg(from, gapName, mm(gap))));
    m_result->setText(picked ? fit[u"sum"_s].toString() : QString());
    // E7: the profile and when it was tested, or the built-in default (S1).
    const auto source = fit[u"source"_s].toString(), tested = fit[u"tested"_s].toString();
    if (!picked)
        m_source->clear();
    else if (from == u"default"_s)
        m_source->setText(source);
    else if (!tested.isEmpty())
        m_source->setText(tr("From %1 · tested %2").arg(source.section(u" · "_s, 0, 0), tested));
    else
        m_source->setText(tr("From %1 · not tested on it").arg(source.section(u" · "_s, 0, 0)));
    m_section->setGap(picked ? gap : 0.2, fit[u"fit"_s].toString() == u"press"_s,
                      picked ? tr("gap %1 mm per side").arg(mm(gap)) : QString());
    for (auto *row : {m_testRow})
        m_form->setRowVisible(row, picked);
    m_form->setRowVisible(m_sectionRow, m_sectionButton->isChecked());
    setAcceptable(picked);
}

void FitPanel::setTestSizes(const QList<double> &gaps) {
    m_testGaps = gaps;
    for (int i = 0; i < m_testButtons.size(); ++i) {
        auto *button = m_testButtons[i];
        button->setVisible(i < gaps.size());
        if (i < gaps.size()) {
            button->setText(mm(gaps[i]));
            button->setAccessibleName(tr("Gap %1 mm fitted").arg(mm(gaps[i])));
            button->setToolTip(tr("Save %1 mm as the gap of this fit").arg(mm(gaps[i])));
        }
    }
}

QList<double> FitPanel::testSizes() const { return m_testGaps; }

void FitPanel::showSection(bool shown) {
    m_sectionButton->setChecked(shown);
    m_form->setRowVisible(m_sectionRow, shown);
}

void FitPanel::enter() { m_fit->setFocus(Qt::OtherFocusReason); }

void FitPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : part == m_ok ? u"fitOk"_s : QString());
}

QString FitPanel::partText() const { return m_part->text(); }
QString FitPanel::valueText() const { return m_value->text(); }
QString FitPanel::resultText() const { return m_result->text(); }
QString FitPanel::sourceText() const { return m_source->text(); }

/** Enter in the list makes the test pieces, as OK does. */
bool FitPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
