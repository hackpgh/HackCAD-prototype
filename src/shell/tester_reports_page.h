/**
 * @file
 * The page "Tester reports" of the settings, DLG-HELP-02.
 */
#pragma once

#include "tester_reports.h"

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

/** Where problem reports go, and the token that allows them. The token is never shown once it is saved. */
class TesterReportsPage : public QWidget {
    Q_OBJECT
public:
    /** The page for the reports, which must live longer. */
    explicit TesterReportsPage(TesterReports &reports, QWidget *parent = nullptr);

protected:
    void changeEvent(QEvent *event) override;

private:
    void showState();
    void takeRepository();

    TesterReports &m_reports;
    QLineEdit *m_repository;
    QLabel *m_badRepository;
    QLineEdit *m_token;
    QLabel *m_saved;
    QPushButton *m_save;
    QPushButton *m_remove;
    QLabel *m_state;
    QWidget *m_offline;
    bool m_changingColour = false;
};
