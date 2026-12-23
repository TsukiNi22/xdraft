/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file dialogs.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/gui/dialogs.hpp"
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QFormLayout>
#include <QPushButton>
#include <QListWidget>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QDialog>
#include <QDir>

// OK and Cancel under the fields, true: accepted
static bool run_form(QDialog& dialog, QFormLayout* form)
{
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    form->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.setMinimumWidth(420);
    return dialog.exec() == QDialog::Accepted;
}

static QComboBox* make_combo(const std::vector<xdraft::gui::Choice>& choices, QWidget* parent)
{
    QComboBox* combo = new QComboBox(parent);

    for (const xdraft::gui::Choice& choice: choices)
        combo->addItem(QString::fromStdString(choice.label), QString::fromStdString(choice.value));
    return combo;
}

std::optional<QString> xdraft::gui::ask_text(QWidget* parent, const QString& title, const QString& label, const QString& initial)
{
    bool accepted = false;
    const QString text = QInputDialog::getText(parent, title, label, QLineEdit::Normal, initial, &accepted);

    if (!accepted) return std::nullopt;
    return text.trimmed();
}

std::optional<std::size_t> xdraft::gui::ask_choice(QWidget* parent, const QString& title, const QString& label, const QStringList& choices)
{
    bool accepted = false;
    const QString chosen = QInputDialog::getItem(parent, title, label, choices, 0, false, &accepted);

    if (!accepted || !choices.contains(chosen)) return std::nullopt;
    return static_cast<std::size_t>(choices.indexOf(chosen));
}

std::optional<xdraft::gui::Created> xdraft::gui::ask_element(QWidget* parent, const std::vector<xdraft::gui::Choice>& kinds, const QString& prefix)
{
    QDialog dialog(parent);
    QFormLayout* form = new QFormLayout(&dialog);
    QLineEdit* id = new QLineEdit(prefix, &dialog);
    QComboBox* kind = make_combo(kinds, &dialog);

    dialog.setWindowTitle("New element");
    form->addRow("Id", id);
    form->addRow("Kind", kind);
    id->setPlaceholderText("module/Name");
    id->setFocus();
    if (!run_form(dialog, form) || id->text().trimmed().isEmpty()) return std::nullopt;
    return xdraft::gui::Created{id->text().trimmed().toStdString(), kind->currentData().toString().toStdString()};
}

std::optional<xdraft::gui::Linked> xdraft::gui::ask_link(QWidget* parent, const QString& title, const std::vector<xdraft::gui::Choice>& kinds,
    const std::vector<std::string>& targets)
{
    QDialog dialog(parent);
    QFormLayout* form = new QFormLayout(&dialog);
    QComboBox* kind = make_combo(kinds, &dialog);
    QComboBox* target = new QComboBox(&dialog);

    dialog.setWindowTitle(title);
    target->setEditable(true); // an element not designed yet may be named
    target->setInsertPolicy(QComboBox::NoInsert);
    for (const std::string& id: targets)
        target->addItem(QString::fromStdString(id));
    form->addRow("Link", kind);
    form->addRow("To", target);
    target->setFocus();
    if (!run_form(dialog, form) || target->currentText().trimmed().isEmpty()) return std::nullopt;
    return xdraft::gui::Linked{kind->currentData().toString().toStdString(), target->currentText().trimmed().toStdString()};
}

std::optional<xdraft::gui::NewProject> xdraft::gui::ask_project(QWidget* parent, const std::vector<xdraft::gui::Choice>& packs)
{
    QDialog dialog(parent);
    QFormLayout* form = new QFormLayout(&dialog);
    QWidget* place = new QWidget(&dialog);
    QHBoxLayout* row = new QHBoxLayout(place);
    QLineEdit* name = new QLineEdit(&dialog);
    QLineEdit* folder = new QLineEdit(QDir::currentPath(), place);
    QPushButton* browse = new QPushButton("Browse", place);
    QListWidget* list = new QListWidget(&dialog);
    xdraft::gui::NewProject project;

    dialog.setWindowTitle("New project");
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(folder, 1);
    row->addWidget(browse);
    for (const xdraft::gui::Choice& pack: packs) {
        QListWidgetItem* item = new QListWidgetItem(QString::fromStdString(pack.label), list);
        item->setData(Qt::UserRole, QString::fromStdString(pack.value));
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable);
        item->setCheckState(pack.value == "object" ? Qt::Checked : Qt::Unchecked);
    }
    form->addRow("Name", name);
    form->addRow("In", place);
    form->addRow("Packs", list);
    name->setFocus();
    QObject::connect(browse, &QPushButton::clicked, &dialog, [&dialog, folder]() {
        const QString chosen = QFileDialog::getExistingDirectory(&dialog, "Folder of the project", folder->text());
        if (!chosen.isEmpty()) folder->setText(chosen);
    });

    if (!run_form(dialog, form) || name->text().trimmed().isEmpty()) return std::nullopt;
    project.name = name->text().trimmed().toStdString();
    project.folder = folder->text().trimmed().toStdString();
    for (int i = 0; i < list->count(); ++i)
        if (list->item(i)->checkState() == Qt::Checked) project.packs.push_back(list->item(i)->data(Qt::UserRole).toString().toStdString());
    return project;
}
