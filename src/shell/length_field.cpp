#include "length_field.h"

#include <QKeyEvent>

#include <cmath>

namespace {

/** A length in the units of the project with as many decimals as calipers show, without zeros at the end. */
QString decimals(const Project &project, double length, int more = 0) {
    const bool isMetric = project.units().id == QLatin1StringView("mm");
    auto text = QString::number(isMetric ? length : length / 25.4, 'f', (isMetric ? 2 : 3) + more);
    while (text.endsWith(u'0'))
        text.chop(1);
    if (text.endsWith(u'.'))
        text.chop(1);
    return text;
}

} // namespace

QString exactLength(const Project &project, double length) {
    const bool isMetric = project.units().id == QLatin1StringView("mm");
    if (const double sixtyFourth = std::round(length / 25.4 * 64) / 64 * 25.4; !isMetric && std::abs(sixtyFourth - length) < 0.01)
        length = sixtyFourth; // worked out from places that are kept with four decimals
    const auto shown = project.show(length);
    return (shown.rounded ? decimals(project, length) : shown.text) + (isMetric ? QStringLiteral(" mm") : QStringLiteral(" in"));
}

void markField(QLineEdit &field, bool isWrong) {
    QPalette colours; // the window's, or black on amber in both themes
    if (isWrong) {
        colours.setColor(QPalette::Base, QColor(0xffc107));
        colours.setColor(QPalette::Text, Qt::black);
    }
    field.setPalette(colours);
}

LengthField::LengthField(Project &project, QWidget *parent) : QLineEdit(parent), m_project(project) {
    connect(this, &QLineEdit::editingFinished, this, &LengthField::read);
    connect(&project, &Project::unitsChanged, this, [this] {
        // What somebody is typing stays as it is; afterwards it is read in the new units.
        if (text() == m_shown)
            showLength();
    });
    showLength();
}

void LengthField::showExactly(int moreDecimals) {
    m_isExact = true;
    m_moreDecimals = moreDecimals;
    showLength();
}

void LengthField::explain(const QString &text) {
    m_explanation = text;
    showProblem(m_problem);
}

void LengthField::setLength(double length) {
    m_length = length;
    showLength();
}

void LengthField::showNone() {
    m_length = 0;
    m_shown.clear();
    clear();
    showProblem({});
}

/** Esc brings the length back. */
void LengthField::keyPressEvent(QKeyEvent *event) {
    if (event->key() != Qt::Key_Escape || text() == m_shown) {
        QLineEdit::keyPressEvent(event);
        return;
    }
    showLength();
}

/** Takes what was typed. The text that the field wrote itself is never read, because it may be rounded. */
void LengthField::read() {
    if (text() == m_shown) {
        showProblem({});
        return;
    }
    const auto length = m_project.readLength(text());
    if (!length) {
        showProblem(m_project.problem());
        return;
    }
    const bool different = *length != m_length;
    setLength(*length);
    if (different)
        emit lengthChanged(m_length);
}

/** Writes the length into the field. */
void LengthField::showLength() {
    const auto shown = m_project.show(m_length);
    m_shown = m_isExact && shown.rounded ? decimals(m_project, m_length, m_moreDecimals) : shown.text;
    setText(m_shown);
    showProblem({});
}

/** Says what is wrong with the text, or the length in the other system when nothing is. */
void LengthField::showProblem(const QString &problem) {
    m_problem = problem;
    const auto hint = problem.isEmpty() ? m_project.show(m_length).other : problem;
    const auto explained = m_explanation.isEmpty() || !problem.isEmpty() ? QString() : m_explanation + u'\n';
    setToolTip((explained + hint).toHtmlEscaped().replace(u'\n', QLatin1StringView("<br>"))); // or a typed "<b>" would be a format
    setAccessibleDescription(explained + hint);
    markField(*this, !problem.isEmpty());
}
