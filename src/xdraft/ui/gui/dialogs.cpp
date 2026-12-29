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
#include <x/ui/theme/Theme.hpp>
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QInputDialog>
#include <QFileDialog>
#include <QFormLayout>
#include <QPushButton>
#include <QListWidget>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QShortcut>
#include <QDialog>
#include <QLabel>
#include <QDir>

static constexpr int TYPED_LIMIT = 1 << 20; // the default of a line cuts a long paste without a word

// OK and Cancel under the fields. OK applies and closes only when nothing is refused
static bool run_form(QDialog& dialog, QFormLayout* form, const std::function<xdraft::gui::Refusal(void)>& apply)
{
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    QLabel* problem = new QLabel(&dialog);

    problem->setWordWrap(true);
    problem->setTextFormat(Qt::PlainText);
    problem->setStyleSheet("color: " + x::ui::Theme::color(x::design::Color::Danger).name());
    problem->hide();
    form->addRow(problem);
    form->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, problem, &apply]() {
        const xdraft::gui::Refusal refusal = apply();

        if (!refusal.has_value()) {
            dialog.accept();
            return;
        }
        problem->setText(QString::fromStdString(*refusal));
        problem->show();
        dialog.adjustSize();
    });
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

bool xdraft::gui::ask_text(QWidget* parent, const QString& title, const QString& label, const QString& initial, const bool multiline,
    const std::function<xdraft::gui::Refusal(const std::string& text)>& apply)
{
    QDialog dialog(parent);
    QFormLayout* form = new QFormLayout(&dialog);
    QLabel* explain = new QLabel(label, &dialog);
    QPlainTextEdit* area = multiline ? new QPlainTextEdit(initial, &dialog) : nullptr;
    QLineEdit* line = multiline ? nullptr : new QLineEdit(&dialog);
    QWidget* field = multiline ? static_cast<QWidget*>(area) : static_cast<QWidget*>(line);
    const std::function<std::string(void)> typed = [area, line]() {return (area != nullptr ? area->toPlainText() : line->text()).trimmed().toStdString();};

    dialog.setWindowTitle(title);
    explain->setTextFormat(Qt::PlainText);
    explain->setWordWrap(true);
    field->setAccessibleName(title);
    if (line != nullptr) {
        line->setMaxLength(TYPED_LIMIT);
        line->setText(initial);
    } else {
        area->setTabChangesFocus(true);
        area->moveCursor(QTextCursor::End);
        area->setToolTip("Enter adds a line, Ctrl+Enter is OK");
    }
    form->addRow(explain);
    form->addRow(field);
    field->setFocus();
    // Enter adds a line in the large field: Ctrl with it is OK
    if (area != nullptr) {
        for (const Qt::Key key: {Qt::Key_Return, Qt::Key_Enter}) {
            QShortcut* shortcut = new QShortcut(QKeySequence(Qt::CTRL | key), &dialog);
            QObject::connect(shortcut, &QShortcut::activated, &dialog, [&dialog]() {
                QDialogButtonBox* buttons = dialog.findChild<QDialogButtonBox*>();
                if (buttons != nullptr) buttons->button(QDialogButtonBox::Ok)->click();
            });
        }
    }
    return run_form(dialog, form, [&apply, &typed]() {return apply(typed());});
}

std::optional<std::size_t> xdraft::gui::ask_choice(QWidget* parent, const QString& title, const QString& label, const QStringList& choices)
{
    bool accepted = false;
    const QString chosen = QInputDialog::getItem(parent, title, label, choices, 0, false, &accepted);

    if (!accepted || !choices.contains(chosen)) return std::nullopt;
    return static_cast<std::size_t>(choices.indexOf(chosen));
}

bool xdraft::gui::ask_element(QWidget* parent, const std::vector<xdraft::gui::Choice>& kinds, const QString& prefix,
    const std::function<xdraft::gui::Refusal(const xdraft::gui::Created& created)>& apply)
{
    QDialog dialog(parent);
    QFormLayout* form = new QFormLayout(&dialog);
    QLineEdit* id = new QLineEdit(&dialog);
    QComboBox* kind = make_combo(kinds, &dialog);

    dialog.setWindowTitle("New element");
    id->setMaxLength(TYPED_LIMIT);
    id->setText(prefix);
    id->setPlaceholderText("module/Name");
    form->addRow("Id", id);
    form->addRow("Kind", kind);
    id->setFocus();
    return run_form(dialog, form, [&apply, id, kind]() -> xdraft::gui::Refusal {
        if (id->text().trimmed().isEmpty()) return "Give it a name";
        return apply({id->text().trimmed().toStdString(), kind->currentData().toString().toStdString()});
    });
}

bool xdraft::gui::ask_link(QWidget* parent, const QString& title, const std::vector<xdraft::gui::Choice>& kinds,
    const std::vector<std::string>& targets, const std::function<xdraft::gui::Refusal(const xdraft::gui::Linked& linked)>& apply)
{
    QDialog dialog(parent);
    QFormLayout* form = new QFormLayout(&dialog);
    QComboBox* kind = make_combo(kinds, &dialog);
    QComboBox* target = new QComboBox(&dialog);

    dialog.setWindowTitle(title);
    target->setEditable(true); // an element not designed yet may be named
    target->setInsertPolicy(QComboBox::NoInsert);
    target->lineEdit()->setMaxLength(TYPED_LIMIT);
    for (const std::string& id: targets)
        target->addItem(QString::fromStdString(id));
    form->addRow("Link", kind);
    form->addRow("To", target);
    target->setFocus();
    return run_form(dialog, form, [&apply, kind, target]() -> xdraft::gui::Refusal {
        if (target->currentText().trimmed().isEmpty()) return "Choose what it links to";
        return apply({kind->currentData().toString().toStdString(), target->currentText().trimmed().toStdString()});
    });
}

bool xdraft::gui::ask_project(QWidget* parent, const std::vector<xdraft::gui::Choice>& packs,
    const std::function<xdraft::gui::Refusal(const xdraft::gui::NewProject& project)>& apply)
{
    QDialog dialog(parent);
    QFormLayout* form = new QFormLayout(&dialog);
    QWidget* place = new QWidget(&dialog);
    QHBoxLayout* row = new QHBoxLayout(place);
    QLineEdit* name = new QLineEdit(&dialog);
    QLineEdit* folder = new QLineEdit(QDir::currentPath(), place);
    QPushButton* browse = new QPushButton("Browse", place);
    QListWidget* list = new QListWidget(&dialog);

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

    return run_form(dialog, form, [&apply, name, folder, list]() -> xdraft::gui::Refusal {
        xdraft::gui::NewProject project;

        if (name->text().trimmed().isEmpty()) return "Give it a name";
        project.name = name->text().trimmed().toStdString();
        project.folder = folder->text().trimmed().toStdString();
        for (int i = 0; i < list->count(); ++i)
            if (list->item(i)->checkState() == Qt::Checked) project.packs.push_back(list->item(i)->data(Qt::UserRole).toString().toStdString());
        return apply(project);
    });
}
