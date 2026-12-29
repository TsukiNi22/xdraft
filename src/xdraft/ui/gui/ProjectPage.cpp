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
##  @file ProjectPage.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/gui/ProjectPage.hpp"
#include "xdraft/core/model/outline.hpp"
#include "xdraft/core/model/ids.hpp"
#include "xdraft/core/view/tree.hpp"
#include <QTreeWidgetItemIterator>
#include <x/ui/theme/Theme.hpp>
#include <QApplication>
#include <QGridLayout>
#include <QHeaderView>
#include <QBoxLayout>
#include <QSplitter>
#include <QTabBar>
#include <algorithm>
#include <utility>
#include <vector>
#include <map>

QWidget* xdraft::gui::ProjectPage::buildList_(void)
{
    QWidget* list = new QWidget(this);
    QVBoxLayout* column = new QVBoxLayout(list);

    this->_search = new QLineEdit(list);
    this->_tree = new QTreeWidget(list);
    this->_search->setPlaceholderText("Search: id, summary, member");
    this->_search->setAccessibleName("Search the elements");
    this->_search->setClearButtonEnabled(true);
    this->_tree->setHeaderLabels({"Element", "Kind"});
    this->_tree->setAccessibleName("Elements");
    this->_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    this->_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    this->_tree->header()->setStretchLastSection(false);
    x::ui::decorate_view(this->_tree);
    column->setContentsMargins(8, 8, 0, 8);
    column->addWidget(this->_search);
    column->addWidget(this->_tree, 1);

    QObject::connect(this->_search, &QLineEdit::textChanged, this, [this]() {this->filterTree_();});
    QObject::connect(this->_tree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* current) {
        if (this->_filling || current == nullptr) return;
        this->select(current->data(0, Qt::UserRole).toString().toStdString());
    });
    return list;
}

QWidget* xdraft::gui::ProjectPage::buildElement_(void)
{
    QWidget* tab = new QWidget(this);
    QVBoxLayout* column = new QVBoxLayout(tab);
    this->_actions = new QWidget(tab);

    QGridLayout* buttons = new QGridLayout(this->_actions);
    int position = 0;

    buttons->setContentsMargins(0, 0, 0, 0);

    this->_details = new QPlainTextEdit(tab);
    this->_details->setReadOnly(true);
    this->_details->setFont(QFont(x::ui::monospace_family()));
    this->_details->setAccessibleName("The selected element");
    column->addWidget(this->_details, 1);
    const std::vector<std::pair<QString, std::string>> actions = {
        {"Summary", "summary"}, {"Member", "member"}, {"Remove member", "member-del"}, {"Link", "link"},
        {"Unlink", "unlink"}, {"Rename", "rename"}, {"Remove", "delete"},
    };
    for (const auto &[label, action]: actions) {
        QPushButton* button = x::ui::make_button(label, action == "delete" ? x::ui::ButtonKind::Danger : x::ui::ButtonKind::Normal);
        QObject::connect(button, &QPushButton::clicked, this, [this, action]() {this->act(action);});
        buttons->addWidget(button, position / 2, position % 2);
        ++position;
    }
    column->addWidget(this->_actions);
    return tab;
}

QWidget* xdraft::gui::ProjectPage::buildGaps_(void)
{
    QWidget* tab = new QWidget(this);
    QVBoxLayout* column = new QVBoxLayout(tab);
    QHBoxLayout* row = new QHBoxLayout();
    QPushButton* scan = x::ui::make_button("Scan the code");
    QPushButton* accept = x::ui::make_button("Accept", x::ui::ButtonKind::Primary);

    this->_gaps = new QTreeWidget(tab);
    this->_gaps->setHeaderLabels({"Element", "Gap"});
    this->_gaps->setRootIsDecorated(false);
    this->_gaps->setSelectionMode(QAbstractItemView::ExtendedSelection);
    this->_gaps->setWordWrap(true);
    this->_gaps->setAccessibleName("Gaps between the design and the code");
    x::ui::decorate_view(this->_gaps);
    accept->setToolTip("The design follows the code for the chosen gaps");
    row->addWidget(scan);
    row->addStretch(1);
    row->addWidget(accept);
    column->addWidget(this->_gaps, 1);
    column->addLayout(row);

    QObject::connect(this->_gaps, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item) {
        const std::string id = item->data(0, Qt::UserRole).toString().toStdString();

        // Only the map has it: show the map
        if (!this->_board.elements().contains(id)) this->act("view");
        this->select(id);
    });
    QObject::connect(scan, &QPushButton::clicked, this, [this]() {this->act("scan");});
    QObject::connect(accept, &QPushButton::clicked, this, [this]() {this->act("accept-gap");});
    return tab;
}

QWidget* xdraft::gui::ProjectPage::buildSide_(void)
{
    QWidget* proposals = new QWidget(this);
    QVBoxLayout* column = new QVBoxLayout(proposals);
    QHBoxLayout* row = new QHBoxLayout();
    QPushButton* accept = x::ui::make_button("Accept", x::ui::ButtonKind::Primary);
    QPushButton* reject = x::ui::make_button("Reject");

    this->_side = new QTabWidget(this);
    this->_checks = new QTreeWidget(this->_side);
    this->_proposals = new QTreeWidget(proposals);
    this->_changes = new QPlainTextEdit(proposals);

    this->_checks->setHeaderLabels({"Severity", "Element", "Finding"});
    this->_checks->setRootIsDecorated(false);
    this->_checks->setWordWrap(true);
    this->_checks->setAccessibleName("Findings of the checks");
    x::ui::decorate_view(this->_checks);
    this->_proposals->setHeaderLabels({"Proposal", "By"});
    this->_proposals->setRootIsDecorated(false);
    this->_proposals->setAccessibleName("Proposals waiting");
    x::ui::decorate_view(this->_proposals);
    this->_changes->setReadOnly(true);
    this->_changes->setFont(QFont(x::ui::monospace_family()));
    this->_changes->setAccessibleName("What the proposal changes");
    row->addStretch(1);
    row->addWidget(reject);
    row->addWidget(accept);
    column->addWidget(this->_proposals, 1);
    column->addWidget(this->_changes, 1);
    column->addLayout(row);

    this->_side->addTab(this->buildElement_(), "Element");
    this->_side->addTab(this->_checks, "Checks");
    this->_side->addTab(proposals, "Proposals");
    this->_side->addTab(this->buildGaps_(), "Gaps");

    QObject::connect(this->_checks, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item) {
        this->select(item->data(0, Qt::UserRole).toString().toStdString());
    });
    QObject::connect(this->_proposals, &QTreeWidget::currentItemChanged, this, [this]() {
        if (!this->_filling) this->previewProposal_();
    });
    QObject::connect(accept, &QPushButton::clicked, this, [this]() {this->act("accept");});
    QObject::connect(reject, &QPushButton::clicked, this, [this]() {this->act("reject");});
    return this->_side;
}

void xdraft::gui::ProjectPage::buildCanvas_(void)
{
    xdraft::gui::CanvasCalls calls;

    calls.selected = [this](const std::vector<std::string>& ids) {this->choose_(ids);};
    calls.moved = [this](const std::vector<std::string>& ids, const double dx, const double dy) {
        this->attempt_([this, &ids, dx, dy]() {this->_board.moveAll(ids, dx, dy);});
        this->reload(); // also when refused: the items go back
    };
    calls.opened = [this](const std::string& id) {
        this->select(id);
        this->act("summary");
    };
    calls.kinds = [this]() {return this->kinds_();};
    calls.named = [this](const xdraft::gui::Naming& naming) {return this->name_(naming);};
    calls.scan = [this]() {this->act("scan");};
    this->_canvas = new xdraft::gui::Canvas(std::move(calls), this);
}

std::vector<xdraft::gui::Choice> xdraft::gui::ProjectPage::kinds_(void)
{
    std::vector<xdraft::gui::Choice> kinds;

    if (this->_board.map()) {
        this->toast_("The map is what the code says: edit the design", x::ui::Tone::Warn);
        return kinds;
    }
    for (const xdraft::pack::NodeType* type: this->_board.packs().types())
        kinds.push_back({type->name, type->title.empty() ? type->name : type->title});
    return kinds;
}

xdraft::gui::Refusal xdraft::gui::ProjectPage::name_(const xdraft::gui::Naming& naming)
{
    const xdraft::gui::Refusal refusal = this->refusal_([this, &naming]() {
        if (naming.id.empty()) {
            const xdraft::model::Value op = {{"op", "add"}, {"id", naming.name}, {"kind", naming.kind}, {"summary", ""}};
            (void)this->_board.edit(op, {{naming.name, {naming.x, naming.y}}});
        } else (void)this->_board.edit({{"op", "rename"}, {"id", naming.id}, {"to", naming.name}});
    });

    if (refusal.has_value()) return refusal;
    this->reload();
    this->select(naming.name);
    return std::nullopt;
}

void xdraft::gui::ProjectPage::choose_(const std::vector<std::string>& ids)
{
    this->_chosen = ids;
    this->_selected = ids.empty() ? "" : ids.front();
    this->_filling = true;
    this->_tree->setCurrentItem(nullptr);
    for (QTreeWidgetItemIterator it(this->_tree); *it != nullptr; ++it)
        if ((*it)->data(0, Qt::UserRole).toString().toStdString() == this->_selected) this->_tree->setCurrentItem(*it);
    this->_filling = false;
    this->fillDetails_();
}

xdraft::gui::ProjectPage::ProjectPage(const std::filesystem::path& folder, const std::filesystem::path& trustFile,
    const x::design::Texts& texts, std::function<void(void)> changed, QWidget* parent, const std::filesystem::path& runtime)
: QWidget{parent}, _board{folder, trustFile, "gui", runtime}, _texts{texts}, _changed{std::move(changed)}
{
    QHBoxLayout* page = new QHBoxLayout(this);
    QSplitter* split = new QSplitter(Qt::Horizontal, this);

    this->buildCanvas_();

    split->addWidget(this->buildList_());
    split->addWidget(this->_canvas);
    split->addWidget(this->buildSide_());
    split->setStretchFactor(1, 1);
    split->setSizes({240, 720, 340});
    split->setChildrenCollapsible(false);
    page->setContentsMargins(0, 0, 0, 0);
    page->addWidget(split);
    this->reload();
}

void xdraft::gui::ProjectPage::reload(void)
{
    const xdraft::model::Elements& elements = this->_board.elements();

    // What was removed or renamed meanwhile is no longer selected
    (void)std::erase_if(this->_chosen, [&elements](const std::string& id) {return !elements.contains(id);});
    if (!this->_selected.empty() && !elements.contains(this->_selected)) this->_selected.clear();
    if (this->_selected.empty() && !this->_chosen.empty()) this->_selected = this->_chosen.front();
    this->_canvas->display(this->_board.view(), this->_chosen, this->_board.map());
    this->fillTree_();
    this->fillDetails_();
    this->fillChecks_();
    this->fillProposals_();
    this->fillGaps_();
    this->_side->setMinimumWidth(this->_side->tabBar()->sizeHint().width() + 8);
    if (this->_changed) this->_changed();
}

void xdraft::gui::ProjectPage::select(const std::string& id)
{
    const std::vector<std::string> ids = this->_board.elements().contains(id) ? std::vector<std::string>{id} : std::vector<std::string>{};

    this->_canvas->select(ids);
    this->choose_(ids);
}

void xdraft::gui::ProjectPage::tick(void)
{
    if (QApplication::mouseButtons() != Qt::NoButton) return; // a drag is under way: its items must stay
    this->attempt_([this]() {
        if (this->_board.refresh()) this->reload();
    });
}

void xdraft::gui::ProjectPage::restyle(void)
{
    this->_canvas->restyle();
    this->fillChecks_();
}

void xdraft::gui::ProjectPage::fillTree_(void)
{
    std::map<std::string, QTreeWidgetItem*, std::less<>> items;

    this->_filling = true;
    this->_tree->clear();
    for (const xdraft::view::TreeLine& line: xdraft::view::tree_lines(this->_board.elements())) {
        const std::string module = xdraft::model::module_of(line.id); // already listed: parents come first
        QTreeWidgetItem* item = module.empty() ? new QTreeWidgetItem(this->_tree) : new QTreeWidgetItem(items.at(module));
        item->setText(0, QString::fromStdString(line.name));
        item->setText(1, QString::fromStdString(line.kind));
        item->setData(0, Qt::UserRole, QString::fromStdString(line.id));
        item->setExpanded(true);
        items.emplace(line.id, item);
        if (line.id == this->_selected) this->_tree->setCurrentItem(item);
    }
    this->_filling = false;
    this->filterTree_();
}

// A module is shown when something in it is kept
static bool filter_item(QTreeWidgetItem* item, const xdraft::model::Elements& elements, const std::string& text)
{
    const auto element = elements.find(item->data(0, Qt::UserRole).toString().toStdString());
    bool kept = text.empty() || (element != elements.end() && xdraft::model::matches_text(element->second, text));

    for (int i = 0; i < item->childCount(); ++i)
        if (filter_item(item->child(i), elements, text)) kept = true;
    item->setHidden(!kept);
    return kept;
}

void xdraft::gui::ProjectPage::filterTree_(void)
{
    const std::string text = this->_search->text().toStdString();

    for (int i = 0; i < this->_tree->topLevelItemCount(); ++i)
        (void)filter_item(this->_tree->topLevelItem(i), this->_board.elements(), text);
}

void xdraft::gui::ProjectPage::fillDetails_(void)
{
    // Nothing to press with nothing to press it on
    this->_actions->setVisible(!this->_selected.empty() && !this->_board.map());
    if (this->_chosen.size() > 1) {
        QString text = QString("%1 elements selected: they move together, Delete removes them\n").arg(this->_chosen.size());

        for (const std::string& id: this->_chosen)
            text += "\n" + QString::fromStdString(id);
        this->_details->setPlainText(text);
        return;
    }
    if (this->_selected.empty()) {
        this->_details->setPlainText(this->_board.map() ? "No element selected\n\nClick one in the list or in the drawing"
            : "No element selected\n\nClick one in the list or in the drawing.\nDouble-click the drawing to add one.");
        return;
    }
    this->_details->setPlainText(QString::fromStdString(xdraft::model::element_text(this->_board.elements(), this->_selected)));
}

void xdraft::gui::ProjectPage::fillChecks_(void)
{
    const std::size_t count = this->_board.findings().size();

    this->_checks->clear();
    for (const xdraft::check::Finding& finding: this->_board.findings()) {
        QTreeWidgetItem* item = new QTreeWidgetItem(this->_checks, {
            QString::fromStdString(finding.severity),
            QString::fromStdString(finding.element),
            QString::fromStdString(finding.message),
        });
        const x::design::Color color = finding.severity == "error" ? x::design::Color::Danger
            : finding.severity == "warning" ? x::design::Color::Warn : x::design::Color::Muted;
        item->setForeground(0, x::ui::Theme::color(color));
        item->setData(0, Qt::UserRole, QString::fromStdString(finding.element));
        item->setToolTip(2, QString::fromStdString(finding.code + ": " + finding.message));
    }
    for (const std::string& problem: this->_board.packs().problems())
        (void)new QTreeWidgetItem(this->_checks, {"warning", "", QString::fromStdString(problem)});
    this->_side->setTabText(1, count == 0 ? QString("Checks") : QString("Checks (%1)").arg(count));
}

void xdraft::gui::ProjectPage::fillProposals_(void)
{
    const std::string chosen = this->chosenProposal_();
    const std::size_t count = this->_board.proposals().size();

    this->_filling = true;
    this->_proposals->clear();
    for (const xdraft::model::Proposal& proposal: this->_board.proposals()) {
        QTreeWidgetItem* item = new QTreeWidgetItem(this->_proposals, {
            QString::fromStdString(proposal.summary), QString::fromStdString(proposal.author),
        });
        item->setData(0, Qt::UserRole, QString::fromStdString(proposal.id));
        item->setToolTip(0, QString::fromStdString(proposal.id + ", " + proposal.created));
        if (proposal.id == chosen) this->_proposals->setCurrentItem(item);
    }
    if (this->_proposals->currentItem() == nullptr && this->_proposals->topLevelItemCount() > 0)
        this->_proposals->setCurrentItem(this->_proposals->topLevelItem(0));
    this->_filling = false;
    this->_side->setTabText(2, count == 0 ? QString("Proposals") : QString("Proposals (%1)").arg(count));
    this->previewProposal_();
}

void xdraft::gui::ProjectPage::fillGaps_(void)
{
    const std::size_t count = this->_board.gaps().size();

    this->_gaps->clear();
    for (const xdraft::scan::Gap& gap: this->_board.gaps()) {
        QTreeWidgetItem* item = new QTreeWidgetItem(this->_gaps, {
            QString::fromStdString(gap.element), QString::fromStdString(gap.message),
        });
        item->setData(0, Qt::UserRole, QString::fromStdString(gap.element));
        item->setData(1, Qt::UserRole, QString::fromStdString(xdraft::scan::id_of(gap)));
        item->setToolTip(1, QString::fromStdString(gap.code + ": " + gap.message));
    }
    this->_side->setTabText(3, count == 0 ? QString("Gaps") : QString("Gaps (%1)").arg(count));
}

std::string xdraft::gui::ProjectPage::chosenProposal_(void) const
{
    const QTreeWidgetItem* item = this->_proposals->currentItem();

    return item == nullptr ? "" : item->data(0, Qt::UserRole).toString().toStdString();
}

void xdraft::gui::ProjectPage::previewProposal_(void)
{
    const std::string id = this->chosenProposal_();
    const auto it = std::ranges::find(this->_board.proposals(), id, &xdraft::model::Proposal::id);
    std::string text = "No proposal waiting";

    if (it != this->_board.proposals().end()) text = this->_board.describe(*it);
    this->_changes->setPlainText(QString::fromStdString(text));
}
