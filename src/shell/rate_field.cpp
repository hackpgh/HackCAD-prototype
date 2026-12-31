#include "rate_field.h"

#include "length_field.h"
#include "project.h"
#include "stock_facts.h"

#include <QKeyEvent>
#include <QLocale>

#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double INCH = 25.4; ///< In mm.

} // namespace

RateField::RateField(Kind kind, const Project &project, QWidget *parent) : QLineEdit(parent), m_kind(kind), m_project(project) {
    connect(this, &QLineEdit::editingFinished, this, &RateField::read);
}

void RateField::setLimits(std::optional<double> lowest, std::optional<double> highest) {
    m_lowest = lowest;
    m_highest = highest;
}

void RateField::setRate(std::optional<double> rate, const QString &shown) {
    m_rate = rate;
    m_shown = shown;
    setText(shown);
    showProblem({});
}

QString RateField::textOf(double rate) const {
    if (m_kind == Kind::speed)
        return tr("%1 rpm").arg(QLocale().toString(rate, 'f', 0));
    return usesMillimetres(m_project) ? tr("%1 mm/min").arg(QLocale().toString(rate, 'f', 0)) : tr("%1 in/min").arg(QLocale().toString(rate / INCH, 'f', 1));
}

/** The number with or without its unit; mm/min and in/min both do in any project. */
std::optional<double> RateField::numberIn(QString text) const {
    text = text.trimmed();
    double factor = m_kind == Kind::speed || usesMillimetres(m_project) ? 1 : INCH;
    const auto units = m_kind == Kind::speed ? QList<std::pair<QString, double>>{{u"rpm"_s, 1}}
                                             : QList<std::pair<QString, double>>{{u"mm/min"_s, 1}, {u"in/min"_s, INCH}, {u"ipm"_s, INCH}};
    for (const auto &[unit, size] : units)
        if (text.endsWith(unit, Qt::CaseInsensitive)) {
            text.chop(unit.size());
            factor = size;
            break;
        }
    bool isNumber = false;
    double number = QLocale().toDouble(text.trimmed(), &isNumber);
    if (!isNumber)
        number = QLocale::c().toDouble(text.trimmed(), &isNumber);
    return isNumber && std::isfinite(number) && number > 0 ? std::optional(number * factor) : std::nullopt;
}

// trace: R-CAM-007.C9, R-CAM-007.C10
void RateField::read() {
    if (text() == m_shown) {
        showProblem({});
        return;
    }
    if (text().trimmed().isEmpty()) {
        showProblem({});
        emit typed({});
        return;
    }
    const auto rate = numberIn(text());
    if (!rate) {
        showProblem(tr("Type a number over 0"));
        return;
    }
    if (m_highest && *rate > *m_highest) {
        showProblem(tr("This machine can do at most %1").arg(textOf(*m_highest)));
        return;
    }
    if (m_lowest && *rate < *m_lowest) {
        showProblem(tr("This machine can do no less than %1").arg(textOf(*m_lowest)));
        return;
    }
    setRate(rate, textOf(*rate));
    emit typed(rate);
}

/** Esc brings the number back. */
void RateField::keyPressEvent(QKeyEvent *event) {
    if (event->key() != Qt::Key_Escape || text() == m_shown) {
        QLineEdit::keyPressEvent(event);
        return;
    }
    setText(m_shown);
    showProblem({});
}

void RateField::explain(const QString &text) {
    m_explained = text;
    showProblem(m_problem);
}

void RateField::showProblem(const QString &problem) {
    m_problem = problem;
    const auto &says = problem.isEmpty() ? m_explained : problem;
    setToolTip(says);
    setAccessibleDescription(says);
    markField(*this, !problem.isEmpty());
}
