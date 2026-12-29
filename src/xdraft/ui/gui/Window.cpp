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
##  @file Window.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/pack/PackSet.hpp"
#include "xdraft/core/model/store.hpp"
#include "xdraft/ui/gui/dialogs.hpp"
#include "xdraft/ui/gui/Window.hpp"
#include "xdraft/ui/actions.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/widgets/basics.hpp>
#include <x/ui/theme/Theme.hpp>
#include <QFileDialog>
#include <QVBoxLayout>
#include <QCloseEvent>
#include <QStatusBar>
#include <algorithm>
#include <QToolBar>
#include <QDialog>
#include <QTimer>
#include <memory>
#include <array>

static constexpr int REFRESH_MS = 1000; // another editor or an AI may change the files
static constexpr std::size_t RECENT = 6; // projects kept for the empty window

// Actions of the toolbar, an empty one is a separator
static constexpr std::array<std::string_view, 17> BAR = {
    "new", "link", "delete", "", "undo", "redo", "", "check", "view", "scan", "export", "generate", "", "open", "project", "", "help",
};
// Shared actions of the window that the help of the terminal does not list
static constexpr std::array<std::string_view, 3> WINDOW_ONLY = {"close", "zoom-in", "zoom-out"};

static QString text_of(const std::string& text)
{
    return QString::fromStdString(text);
}

// "1 element", "2 elements"
static QString counted(const std::size_t count, const char* word)
{
    return QString("%1 %2%3").arg(static_cast<qulonglong>(count)).arg(word, count == 1 ? "" : "s");
}

// The pack files that can be chosen for a new project
static std::vector<xdraft::gui::Choice> pack_choices(void)
{
    std::vector<xdraft::gui::Choice> choices;

    for (const std::filesystem::path& folder: xdraft::pack::builtin_folders()) {
        for (const std::filesystem::path& file: xdraft::pack::pack_files(folder)) {
            try {
                const xdraft::pack::Pack pack = xdraft::pack::load_pack(file);
                const bool known = std::ranges::find(choices, pack.name, &xdraft::gui::Choice::value) != choices.end();
                if (!known && pack.name != "base") choices.push_back({pack.name, pack.title.empty() ? pack.name : pack.title});
            } catch (const utils::exception::IException&) {
                continue; // `xdraft packs` says what is wrong with it
            }
        }
    }
    std::ranges::sort(choices, {}, &xdraft::gui::Choice::value);
    return choices;
}

xdraft::gui::Window::Window(std::filesystem::path trustFile, x::app::Document& settings, std::filesystem::path runtime,
    QWidget* parent)
: QMainWindow(parent), _trustFile{std::move(trustFile)}, _runtime{std::move(runtime)}, _settings{settings}
{
    QTimer* timer = new QTimer(this);

    for (const xdraft::ui::Action& action: xdraft::ui::own_actions())
        this->_texts.add(std::string(action.label), std::string(action.label), std::string(action.label));
    this->_stack = new QStackedWidget(this);
    this->_tabs = new QTabWidget(this->_stack);
    this->_tabs->setDocumentMode(true);
    this->_tabs->setTabsClosable(true);
    this->_tabs->setMovable(true);
    this->_stack->addWidget(this->buildWelcome_());
    this->_stack->addWidget(this->_tabs);
    this->setCentralWidget(this->_stack);
    this->fillRecent_();
    this->buildBar_();
    this->buildShortcuts_();

    QObject::connect(this->_tabs, &QTabWidget::tabCloseRequested, this, [this](const int index) {this->closeTab_(index);});
    QObject::connect(this->_tabs, &QTabWidget::currentChanged, this, [this](const int index) {
        xdraft::gui::ProjectPage* page = this->page_(index);
        if (page != nullptr) page->tick();
        this->refresh_();
    });
    QObject::connect(timer, &QTimer::timeout, this, [this]() {
        xdraft::gui::ProjectPage* page = this->page_(this->_tabs->currentIndex());
        if (page != nullptr) page->tick();
    });
    x::ui::Theme::onChange(this, [this]() {
        for (int i = 0; i < this->_tabs->count(); ++i)
            this->page_(i)->restyle();
    });
    timer->start(REFRESH_MS);
    this->resize(this->_settings.get<int>("window.width", 1300), this->_settings.get<int>("window.height", 820));
    if (this->_settings.get<bool>("window.maximized", false)) this->setWindowState(Qt::WindowMaximized);
    this->refresh_();
}

QWidget* xdraft::gui::Window::buildWelcome_(void)
{
    QWidget* welcome = new QWidget(this->_stack);
    QVBoxLayout* column = new QVBoxLayout(welcome);
    QPushButton* open = x::ui::make_button("Open a project", x::ui::ButtonKind::Primary, std::nullopt, welcome);
    QPushButton* create = x::ui::make_button("New project", x::ui::ButtonKind::Normal, std::nullopt, welcome);

    column->addStretch(1);
    column->addWidget(x::ui::make_label("No project is open", x::ui::Role::Body, welcome), 0, Qt::AlignHCenter);
    column->addWidget(open, 0, Qt::AlignHCenter);
    column->addWidget(create, 0, Qt::AlignHCenter);
    this->_recent = new QListWidget(welcome);
    this->_recent->setAccessibleName("Recent projects");
    this->_recent->setMaximumWidth(640);
    this->_recent->setMinimumWidth(320);
    this->_recent->setTextElideMode(Qt::ElideMiddle); // the end of a path tells the projects apart
    column->addWidget(this->_recent, 0, Qt::AlignHCenter);
    column->addStretch(1);
    // A click or Enter opens. Later: the list may be filled again meanwhile
    for (void (QListWidget::*signal)(QListWidgetItem*): {&QListWidget::itemClicked, &QListWidget::itemActivated}) {
        QObject::connect(this->_recent, signal, this, [this](const QListWidgetItem* item) {
            const std::filesystem::path folder = item->text().toStdString();
            QTimer::singleShot(0, this, [this, folder]() {this->open(folder);});
        });
    }
    QObject::connect(open, &QPushButton::clicked, this, [this]() {this->act_("open");});
    QObject::connect(create, &QPushButton::clicked, this, [this]() {this->act_("project");});
    return welcome;
}

void xdraft::gui::Window::buildBar_(void)
{
    QToolBar* bar = this->addToolBar("Actions");

    bar->setMovable(false);
    for (const std::string_view id: BAR) {
        if (id.empty()) {
            bar->addSeparator();
            continue;
        }

        const std::vector<std::string> keys = xdraft::ui::keys_of(id, xdraft::ui::Front::Gui);
        QPushButton* button = x::ui::make_button(text_of(xdraft::ui::label_of(id)), x::ui::ButtonKind::Ghost, std::nullopt, bar);

        button->setFocusPolicy(Qt::TabFocus);
        if (!keys.empty()) button->setToolTip(text_of(keys.front()));
        bar->addWidget(button);
        QObject::connect(button, &QPushButton::clicked, this, [this, id]() {this->act_(id);});
    }
    bar->addSeparator();
    bar->addWidget(x::ui::make_theme_switch(this->_texts, [this](const x::design::Mode) {this->saveTheme_();}, bar));
}

std::vector<x::design::Shortcut> xdraft::gui::Window::shortcuts_(void) const
{
    std::vector<x::design::Shortcut> list;
    std::vector<std::string_view> ids = xdraft::ui::action_ids();
    const std::vector<xdraft::ui::Action>& own = xdraft::ui::own_actions();

    ids.insert(ids.end(), WINDOW_ONLY.begin(), WINDOW_ONLY.end());
    for (const std::string_view id: ids) {
        const auto it = std::ranges::find(own, id, &xdraft::ui::Action::id);
        const x::design::Shortcut* shared = x::design::find_shortcut(id);

        if (it != own.end()) list.push_back({it->id, it->keys, it->web, it->tty, it->label});
        else if (shared != nullptr) list.push_back(*shared);
    }
    return list;
}

void xdraft::gui::Window::buildShortcuts_(void)
{
    for (const x::design::Shortcut& shortcut: this->shortcuts_()) {
        const std::string_view id = shortcut.id;
        x::ui::add_shortcut(this, shortcut, [this, id]() {this->act_(id);});
    }
}

xdraft::gui::Window::~Window(void)
{
    // The tabs are destroyed after the members: they must not call back
    QObject::disconnect(this->_tabs, nullptr, this, nullptr);
}

void xdraft::gui::Window::act_(std::string_view action)
{
    xdraft::gui::ProjectPage* page = this->page_(this->_tabs->currentIndex());

    if (action == "open") this->chooseProject_();
    else if (action == "project") this->newProject_();
    else if (action == "quit") this->close();
    else if (action == "help") this->help_();
    else if (action == "theme") this->switchTheme_();
    else if (action == "close") this->closeTab_(this->_tabs->currentIndex());
    else if (action == "tab-next") this->stepTab_(1);
    else if (action == "tab-previous") this->stepTab_(-1);
    else if (page != nullptr) page->act(action);
    else this->toast_("Open a project first", x::ui::Tone::Muted);
}

void xdraft::gui::Window::open(const std::filesystem::path& folder)
{
    std::error_code error;

    for (int i = 0; i < this->_tabs->count(); ++i) {
        if (std::filesystem::equivalent(this->page_(i)->board().folder(), folder, error)) {
            this->_tabs->setCurrentIndex(i);
            return;
        }
    }
    try {
        xdraft::gui::ProjectPage* page = new xdraft::gui::ProjectPage(folder, this->_trustFile, this->_texts,
            [this]() {this->refresh_();}, this->_tabs, this->_runtime);

        this->_tabs->setCurrentIndex(this->_tabs->addTab(page, text_of(page->board().project().config.name)));
        this->remember_(page->board().folder(), true);
        this->refresh_();
    } catch (const utils::exception::IException& e) {
        this->toast_(text_of(e.info()), x::ui::Tone::Danger);
        if (!std::filesystem::exists(folder, error)) this->remember_(folder, false); // removed since
    } catch (const std::exception& e) {
        this->toast_(e.what(), x::ui::Tone::Danger);
    }
}

void xdraft::gui::Window::fillRecent_(void)
{
    const std::vector<std::string> recent = this->_settings.get<std::vector<std::string>>("recent", {});

    this->_recent->clear();
    for (const std::string& folder: recent)
        this->_recent->addItem(text_of(folder));
    this->_recent->setVisible(!recent.empty());
}

void xdraft::gui::Window::remember_(const std::filesystem::path& folder, const bool opened)
{
    std::error_code error;
    const std::filesystem::path whole = std::filesystem::absolute(folder, error);
    const std::string path = (error ? folder : whole).lexically_normal().string();
    std::vector<std::string> recent = this->_settings.get<std::vector<std::string>>("recent", {});

    (void)std::erase(recent, path);
    if (opened) recent.insert(recent.begin(), path);
    if (recent.size() > RECENT) recent.resize(RECENT);
    this->_settings.set("recent", recent);
    this->save_();
    this->fillRecent_();
}

void xdraft::gui::Window::closeEvent(QCloseEvent* event)
{
    const QSize size = this->normalGeometry().isValid() ? this->normalGeometry().size() : this->size();

    this->_settings.set("window.width", size.width());
    this->_settings.set("window.height", size.height());
    this->_settings.set("window.maximized", this->isMaximized());
    this->save_();
    this->QMainWindow::closeEvent(event);
}

void xdraft::gui::Window::chooseProject_(void)
{
    const QString chosen = QFileDialog::getExistingDirectory(this, "Folder of the project");

    if (chosen.isEmpty()) return;
    try {
        this->open(xdraft::model::find_project(chosen.toStdString()));
    } catch (const utils::exception::IException& e) {
        this->toast_(text_of(e.info()), x::ui::Tone::Danger);
    }
}

void xdraft::gui::Window::newProject_(void)
{
    std::filesystem::path folder;
    const bool made = xdraft::gui::ask_project(this, pack_choices(), [&folder](const xdraft::gui::NewProject& project) -> xdraft::gui::Refusal {
        if (project.name.find_first_of("/\\") != std::string::npos) return "A project name has no path separator";
        folder = project.folder / (project.name + ".xdraft");
        try {
            xdraft::model::create_project(folder, project.name, project.packs);
        } catch (const utils::exception::IException& e) {
            return std::string(e.info());
        }
        return std::nullopt;
    });

    if (made) this->open(folder);
}

void xdraft::gui::Window::closeTab_(const int index)
{
    QWidget* page = this->_tabs->widget(index);

    if (page == nullptr) return; // nothing open
    this->_tabs->removeTab(index);
    page->deleteLater(); // every edit is written already
    this->refresh_();
}

void xdraft::gui::Window::stepTab_(const int step)
{
    const int count = this->_tabs->count();

    if (count > 0) this->_tabs->setCurrentIndex((this->_tabs->currentIndex() + step + count) % count);
}

void xdraft::gui::Window::help_(void)
{
    const std::unique_ptr<QDialog> dialog(x::ui::make_shortcuts_dialog(this->_texts, this->shortcuts_(), this));

    (void)dialog->exec();
}

void xdraft::gui::Window::switchTheme_(void)
{
    x::ui::Theme::setMode(x::ui::Theme::scheme() == x::design::Scheme::Dark ? x::design::Mode::Light : x::design::Mode::Dark);
    this->saveTheme_();
}

void xdraft::gui::Window::saveTheme_(void)
{
    this->_settings.set("theme", std::string(x::design::mode_name(x::ui::Theme::mode())));
    this->save_();
}

void xdraft::gui::Window::save_(void)
{
    try {
        this->_settings.save();
    } catch (const utils::exception::IException& e) {
        this->toast_(text_of(e.info()), x::ui::Tone::Danger);
    }
}

void xdraft::gui::Window::refresh_(void)
{
    const xdraft::gui::ProjectPage* page = this->page_(this->_tabs->currentIndex());

    this->_stack->setCurrentIndex(this->_tabs->count() == 0 ? 0 : 1);
    for (int i = 0; i < this->_tabs->count(); ++i) {
        const xdraft::ui::Board& board = this->page_(i)->board();
        this->_tabs->setTabText(i, text_of(board.project().config.name));
        this->_tabs->setTabToolTip(i, text_of(board.folder().string()));
    }
    if (page == nullptr) {
        this->setWindowTitle("xdraft");
        this->statusBar()->clearMessage();
        return;
    }

    const xdraft::ui::Board& board = page->board();
    this->setWindowTitle(text_of(board.project().config.name) + " - xdraft");
    this->statusBar()->showMessage(QStringList{board.map() ? "Map" : "Design", counted(board.elements().size(), "element"),
        counted(board.findings().size(), "finding"), counted(board.proposals().size(), "proposal"),
        counted(board.gaps().size(), "gap")}.join(" · "));
}
