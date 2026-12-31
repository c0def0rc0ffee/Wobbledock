/**
 * <summary>Implementation of the question asked before quitting.</summary>
 * <remarks>See QuitPrompt.h.</remarks>
 */
#include "QuitPrompt.h"

#include <QCoreApplication>
#include <QMessageBox>
#include <QPushButton>

QuitPrompt::QuitPrompt(QObject *parent)
    : QObject(parent)
{
}

QuitPrompt::~QuitPrompt()
{
    if (m_box) {
        // Closing it is enough: it is set to remove itself when closed.
        m_box->close();
    }
}

void QuitPrompt::ask()
{
    if (m_box) {
        // showNormal, not show: a question that was minimised comes back.
        m_box->showNormal();
        m_box->raise();
        m_box->activateWindow();
        return;
    }
    // No parent window: on Wayland the dock's own surface cannot have a
    // child window (QuitPrompt.h).
    auto *box = new QMessageBox(QMessageBox::Question, tr("Quit Wobbledock?"), tr("Are you sure you want to quit Wobbledock?"),
                                QMessageBox::NoButton, nullptr);
    box->setInformativeText(tr("Every dock will close, and stay closed until Wobbledock is started again."));
    box->setAttribute(Qt::WA_DeleteOnClose);
    // With every dock hidden from the tray icon this may be the only window
    // open, and Qt quits when the last such window closes. Cancel would then
    // quit the program, which is the one thing it must not do.
    box->setAttribute(Qt::WA_QuitOnClose, false);
    // Not modal: the docks and the settings window stay usable behind it.
    box->setModal(false);
    QPushButton *quit = box->addButton(tr("Quit Wobbledock"), QMessageBox::DestructiveRole);
    QPushButton *cancel = box->addButton(QMessageBox::Cancel);
    // Enter and Escape both keep the program running; quitting takes a
    // deliberate click, or a deliberate move to the button.
    box->setDefaultButton(cancel);
    box->setEscapeButton(cancel);
    connect(box, &QMessageBox::buttonClicked, this, [quit](QAbstractButton *clicked) {
        if (clicked == quit) {
            QCoreApplication::quit();
        }
    });
    m_box = box;
    box->show();
    box->raise();
    box->activateWindow();
}
