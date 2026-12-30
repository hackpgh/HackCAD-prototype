/**
 * @file
 * What the member chooses about the files of an export, DLG-EXPORT-01 E2 to E5 and E8.
 */
#pragma once

#include "settings.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

#include <optional>

class ChoiceButton;
class Project;
class QCheckBox;
class QComboBox;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QRadioButton;

/**
 * The rows for the format, the quality, one file per body, the units and the slicer. A STEP file has exact surfaces and is always in
 * millimetres: for it the quality and the units rest and say why, and what was chosen for STL comes back with it. A 3MF file is in
 * millimetres too and has every body once, on its plate; it is written for the slicer that opens it.
 */
class ExportChoices : public QObject {
    Q_OBJECT
public:
    /** Adds its rows to a form, as they were for the last export of the project. */
    ExportChoices(QGridLayout &form, const Project &project, const std::optional<Settings::Export> &last, QObject *parent);

    /** `stl`, `3mf`, `ap242` or `ap214`, as `format` of `export_options` in hc_schema.json. */
    QString format() const;
    /** Whether the files have exact surfaces instead of triangles. */
    bool isStep() const;
    bool is3mf() const;
    /** Chooses a format, as from the Print tab. */
    void choose(const QString &format);
    /** Adds E8, "Open with", proposing a slicer: that of the printer's profile, or none. */
    void addOpenWith(QGridLayout &form, const QString &proposed);
    /** The slicer that E8 names; empty for "Don't open". */
    QString slicer() const;
    /** The slicer that a 3MF file is written for: that of E8, or else the proposed one, or Bambu Studio. */
    QString fileSlicer() const;
    /** The ending of the files, without its point. */
    QString ending() const;
    /** `draft`, `normal` or `fine`. */
    QString quality() const;
    bool onePerBody() const;
    bool inInches() const;
    /** Makes DXF and SVG ready, for a face or a sketch that is selected (DLG-EXPORT-01 E2, DLG-EXPORT-02 I1). */
    void offerCutting();

signals:
    /** Something else is chosen. */
    void changed();
    /** A format with options of its own was clicked: `dxf`, `svg` or `pdf`. */
    void ownOptionsWanted(const QString &format);

private:
    ChoiceButton *addOther(QHBoxLayout &row, const QString &text, const QString &format, bool can, const QString &tip);
    ChoiceButton *addChoice(QHBoxLayout &row, const QString &text, const QString &name);
    void addFormats(QHBoxLayout &row, const QString &last);
    void addQualities(QHBoxLayout &row, const QString &last);
    void showFormat();
    void showDistance();

    QHash<QString, QString> m_distances; ///< The largest distance of each quality, as text.
    QList<ChoiceButton *> m_qualities;
    ChoiceButton *m_stl, *m_3mf, *m_step;
    QList<ChoiceButton *> m_cutting; ///< DXF and SVG.
    QComboBox *m_form;
    QComboBox *m_slicers = nullptr;
    QString m_proposed;
    QLabel *m_tolerance;
    QCheckBox *m_onePerBody;
    QRadioButton *m_millimetres, *m_inches;
    bool m_eachStl = true, m_eachStep = false; ///< One file per body, for each kind of file.
    bool m_stlInInches = false;
};
