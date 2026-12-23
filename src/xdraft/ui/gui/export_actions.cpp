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
##  @file export_actions.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/exports/exports.hpp"
#include "xdraft/core/generate/skeleton.hpp"
#include "xdraft/core/generate/files.hpp"
#include "xdraft/ui/gui/ProjectPage.hpp"
#include "xdraft/core/view/view.hpp"
#include "xdraft/ui/gui/dialogs.hpp"
#include "xdraft/ui/gui/picture.hpp"
#include <x/app/paths/files.hpp>
#include <QMessageBox>
#include <QFileDialog>

void xdraft::gui::ProjectPage::export_(void)
{
    QStringList names;

    for (const xdraft::exports::FormatInfo& info: xdraft::exports::formats())
        names << QString::fromUtf8(info.name.data(), static_cast<qsizetype>(info.name.size()));

    const std::optional<std::size_t> chosen = xdraft::gui::ask_choice(this, "Export", "Format", names);
    if (!chosen) return;

    const xdraft::exports::FormatInfo& info = xdraft::exports::formats()[*chosen];
    const xdraft::model::Project& project = this->_board.project();
    const QString suggested = QString::fromStdString(project.config.name + "." + std::string(info.extension));
    // the dialog itself asks before a file is replaced
    const QString target = QFileDialog::getSaveFileName(this, "Export", suggested);
    if (target.isEmpty()) return;

    const std::filesystem::path file = target.toStdString();
    xdraft::generate::check_output_folder(project, file.parent_path());

    const xdraft::exports::Subject subject = xdraft::exports::subject_of(project, this->_board.packs(), this->_board.map());
    if (info.format == xdraft::exports::Format::Png)
        xdraft::gui::write_png(xdraft::view::build_view(subject.elements, subject.positions, subject.packs, {}), file);
    else x::app::write_file(file, xdraft::exports::text_of(subject, info.format), x::app::Access::Shared);
    this->toast_("Exported to " + target, x::ui::Tone::Ok);
}

void xdraft::gui::ProjectPage::generate_(void)
{
    const xdraft::model::Project& project = this->_board.project();
    const QString target = QFileDialog::getExistingDirectory(this, "Folder of the skeleton files");
    if (target.isEmpty()) return;

    const std::filesystem::path folder = target.toStdString();
    xdraft::generate::check_output_folder(project, folder);

    const xdraft::generate::Skeleton skeleton = xdraft::generate::make_skeleton(project, this->_board.packs(), {});
    const xdraft::generate::Written result = xdraft::generate::write_new(skeleton.files, folder);
    QString report = QString("%1 written, %2 kept as they were, %3 refused")
        .arg(result.written.size()).arg(result.kept.size()).arg(result.refused.size());

    for (const std::string& path: result.refused)
        report += "\nrefused: " + QString::fromStdString(path);
    for (const std::string& note: skeleton.notes)
        report += "\nnote: " + QString::fromStdString(note);
    QMessageBox::information(this, "Skeleton files", report);
}
