// The questions about new parameters (DLG-PARAM-01): the value of a new name, and the name for a size; with what they say when a name
// cannot be used, and under the field they belong to.
#include "screen_states.h"

#include "interface_scale.h"
#include "left_behind.h"
#include "new_parameter_dialog.h"
#include "project.h"
#include "translations.h"
#include "value_field.h"

#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

std::unique_ptr<QDialog> question(Project &project, const QString &state, QWidget &beside) {
    const bool several = state == u"several names", forField = state == u"under its field";
    if (state.isEmpty() || several || forField) {
        NewNames asked{{{u"r_side"_s, {}, u"length"_s}}, u"r_side"_s, u"length"_s, {}, u"6 mm"_s};
        if (several) {
            asked.names << NewParameter{u"r_top"_s, {}, u"length"_s};
            asked.formula = u"r_side + r_top"_s;
        }
        return namesDialog(project, asked, beside);
    }
    auto dialog = nameDialog(project, {u"Corner radius"_s, u"6 mm"_s, u"6 mm"_s, u"length"_s, state == u"two sizes" ? 2 : 1}, beside);
    if (const auto name = state == u"name taken" ? u"wall"_s : state == u"name not allowed" ? u"2 walls"_s : QString(); !name.isEmpty()) {
        dialog->findChild<QLineEdit *>(u"DLG-PARAM-01.E3"_s)->setText(name);
        for (auto *button : dialog->findChildren<QPushButton *>())
            if (button->isDefault())
                button->click();
    }
    return dialog;
}

void openState(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    addParameter(project, "wall", "2");
    if (state != u"under its field") {
        QWidget beside; // the dialog is shown by itself
        auto dialog = question(project, state, beside);
        dialog->setParent(nullptr, dialog->windowFlags());
        opened.window = std::move(dialog);
        return;
    }
    opened.window = std::make_unique<QWidget>();
    auto *row = new QHBoxLayout(opened.window.get());
    setScaledMargins(*row, 16);
    setScaledSpacing(*row, 8);
    auto *field = new ValueField(project);
    field->setLabel(u"Radius"_s);
    auto *label = new QLabel(u"Radius:"_s);
    showsWordsFrom(*label, WordsFrom::data); // the mockup's caption, not a word of HackCAD
    row->addWidget(label, 0, Qt::AlignTop);
    row->addWidget(field, 1, Qt::AlignTop);
    opened.window->setMinimumSize(scaled(460), scaled(220));
    opened.popup = [&project, state, field] {
        field->line()->setText(u"=r_side"_s);
        auto *dialog = question(project, state, *field).release(); // the window has it now
        dialog->move(field->mapToGlobal(QPoint(0, field->height() + scaled(4))));
        dialog->show();
        return dialog;
    };
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-PARAM-01"_s;
    screen.states = QStringList{u"make parameter"_s, u"two sizes"_s, u"name taken"_s, u"name not allowed"_s, u"several names"_s, u"under its field"_s};
    screen.pictureStates = QStringList{u"two sizes"_s, u"name taken"_s, u"name not allowed"_s, u"several names"_s, u"under its field"_s};
    screen.open = openState;
    return screen;
}());

} // namespace
