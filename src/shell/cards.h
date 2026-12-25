/**
 * @file
 * The cards and rows with pictures on the start screen.
 */
#pragma once

#include <QColor>
#include <QCoreApplication>
#include <QPushButton>
#include <QRadioButton>
#include <QString>
#include <QStringList>

class QLabel;

/** A project type to choose: a picture, the name and one line. All in one parent are one group of radio buttons. */
class TypeCard : public QRadioButton {
    Q_OBJECT
public:
    /** A large card shows the line; on a small one, of which many fit in a row, only screen readers say it. */
    enum Size { Large, Small };
    /** A card; `picture` is a name of drawPicture(). */
    TypeCard(Size size, const QString &picture, const QString &name, const QString &line, QWidget *parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /** A click chose the card, and not a key. */
    void picked();
    /** Somebody clicked twice. */
    void doubleClicked();

protected:
    bool hitButton(const QPoint &at) const override { return rect().contains(at); }
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void showChoice();

    QString m_line;
    QLabel *m_selected;
};

/** The colour of a thin line between rows, which can be seen on light and on dark. */
QColor separatorColour(const QPalette &palette);

/** The picture of a built-in project type, which those made from it have as well. */
QString pictureOfType(const QString &basedOn);

/** A button that looks like a card: what is on it comes from whoever makes it, and it is as large as that needs. */
class CardButton : public QPushButton {
    Q_DECLARE_TR_FUNCTIONS(CardButton) // without it tr() would take the words of QPushButton, which no catalogue has
public:
    /** An empty card. Screen readers say the name and the description. */
    CardButton(const QString &name, const QString &description, bool framed, QWidget *parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool m_framed;
};

/** A template or a sample: a picture above its name, and small grey lines below it, named `cardLine1` and so on. */
CardButton *pictureCard(const QString &picture, const QString &name, const QStringList &lines = {});

/** A project that was open before: a picture, its name above its folder, and when that was. */
CardButton *recentRow(const QString &picture, const QString &name, const QString &folder, const QString &opened);

/** Makes the text of a label grey, and smaller if asked. */
void makeQuiet(QLabel &label, bool smaller);
/** Makes the text of a label bold, larger than usual by some points. */
void makeBold(QLabel &label, int larger);

/** The colour of a label's words. */
void colourWords(QLabel &label, const QColor &colour);

/** A label in the grey of things that are less important. */
QLabel *quietLabel(const QString &text, bool smaller = false);

/** A label in bold letters, larger than usual by some points. */
QLabel *boldLabel(const QString &text, int larger = 0);
