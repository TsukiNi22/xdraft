/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author TsukiNi

File Name:
##  @file NameBox.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/gui/canvas/NameBox.hpp"
#include <x/ui/theme/Theme.hpp>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <algorithm>
#include <utility>

static constexpr int BOX_WIDTH = 260;

xdraft::gui::NameBox::NameBox(xdraft::gui::Named send, QWidget* parent)
: QFrame{parent}, _send{std::move(send)}
{
    QVBoxLayout* column = new QVBoxLayout(this);

    this->_name = new QLineEdit(this);
    this->_kind = new QComboBox(this);
    this->_problem = new QLabel(this);
    this->_name->setMaxLength(1 << 20); // the default cuts a long paste without a word
    this->_name->setPlaceholderText("Name, then Enter");
    this->_kind->setAccessibleName("Kind");
    this->_problem->setWordWrap(true);
    this->_problem->setTextFormat(Qt::PlainText);
    column->setContentsMargins(8, 8, 8, 8);
    column->addWidget(this->_name);
    column->addWidget(this->_kind);
    column->addWidget(this->_problem);
    this->setFrameShape(QFrame::StyledPanel);
    this->setAutoFillBackground(true);
    this->setAttribute(Qt::WA_NoMousePropagation); // a click in the box is not one on the drawing
    this->setFixedWidth(BOX_WIDTH);
    this->hide();
}

void xdraft::gui::NameBox::open(xdraft::gui::Naming naming, const QString& prefix,
    const std::vector<xdraft::gui::Choice>& kinds, const QPoint& at)
{
    const QString last = this->_kind->currentData().toString(); // the same kind is often made again
    const bool renamed = !naming.id.empty();

    this->_naming = std::move(naming);
    this->_prefix = prefix;
    this->_initial = renamed ? QString::fromStdString(this->_naming.id).mid(prefix.size()) : QString();
    this->_kind->clear();
    for (const xdraft::gui::Choice& kind: kinds)
        this->_kind->addItem(QString::fromStdString(kind.label), QString::fromStdString(kind.value));
    if (this->_kind->findData(last) >= 0) this->_kind->setCurrentIndex(this->_kind->findData(last));
    this->_kind->setVisible(!renamed);
    this->_name->setAccessibleName(renamed ? "New name" : "Name of the new element");
    this->_name->setText(this->_initial);
    this->_name->selectAll();
    this->_problem->hide();
    this->adjustSize();
    // Whole inside the parent
    this->move(std::clamp(at.x(), 0, std::max(0, this->parentWidget()->width() - this->width())),
        std::clamp(at.y(), 0, std::max(0, this->parentWidget()->height() - this->height())));
    this->show();
    this->raise();
    this->_name->setFocus();
}

void xdraft::gui::NameBox::submit_(void)
{
    const QString typed = this->_name->text().trimmed();
    xdraft::gui::Naming naming = this->_naming;

    if (typed.isEmpty() || typed == this->_initial) {
        this->close_();
        return;
    }
    naming.name = (this->_prefix + typed).toStdString();
    naming.kind = this->_kind->currentData().toString().toStdString();

    const xdraft::gui::Refusal refusal = this->_send(naming);
    if (!refusal.has_value()) {
        this->close_();
        return;
    }
    this->_problem->setText(QString::fromStdString(*refusal));
    this->_problem->setStyleSheet("color: " + x::ui::Theme::color(x::design::Color::Danger).name());
    this->_problem->show();
    this->adjustSize();
    this->_name->setFocus();
}

void xdraft::gui::NameBox::close_(void)
{
    this->hide();
    this->parentWidget()->setFocus();
}

void xdraft::gui::NameBox::keyPressEvent(QKeyEvent* event)
{
    // The line and the list leave these two keys to the box
    if (event->key() == Qt::Key_Escape) this->close_();
    else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) this->submit_();
    event->accept(); // nothing typed here reaches the drawing
}
