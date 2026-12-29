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
##  @file Canvas.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/gui/canvas/Canvas.hpp"
#include "xdraft/core/view/view.hpp"
#include "xdraft/core/model/ids.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/theme/Theme.hpp>
#include <QResizeEvent>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QScrollBar>
#include <QShowEvent>
#include <QKeyEvent>
#include <algorithm>
#include <QPainter>
#include <QTimer>
#include <cmath>

static constexpr double MIN_ZOOM = 0.2;
static constexpr double MAX_ZOOM = 3.0;
static constexpr double STEP = 1.2; // of the zoom buttons
static constexpr double TITLE_HEIGHT = 28; // a double click there renames
static constexpr double NUDGE = 10; // of an arrow key
static constexpr double FAR_NUDGE = 50; // with Shift
static constexpr int EDGE = 12; // between the zoom buttons and the border
static constexpr double READABLE = 0.5; // the first look never shrinks more
static constexpr double AROUND = 40; // of the drawing, at the first look

static xdraft::view::Rect to_rect(const QRectF& area)
{
    return {area.x(), area.y(), area.width(), area.height()};
}

xdraft::gui::Canvas::Canvas(xdraft::gui::CanvasCalls calls, QWidget* parent)
: QGraphicsView{parent}, _calls{std::move(calls)}
{
    this->setScene(&this->_scene);
    this->setDragMode(QGraphicsView::RubberBandDrag);
    this->setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    this->setResizeAnchor(QGraphicsView::AnchorViewCenter);
    this->setAccessibleName("Design");
    this->_name = new xdraft::gui::NameBox([this](const xdraft::gui::Naming& naming) {return this->_calls.named(naming);}, this);
    this->_start = x::ui::make_button("", x::ui::ButtonKind::Primary, std::nullopt, this);
    this->_start->hide();
    this->buildTools_();
    this->restyle();
    QObject::connect(&this->_scene, &QGraphicsScene::selectionChanged, this, [this]() {
        if (!this->_building) this->report_();
    });
    QObject::connect(this->_start, &QPushButton::clicked, this, [this]() {
        if (this->_map && this->_calls.scan) this->_calls.scan();
        else if (!this->_map) this->name_(this->viewport()->rect().center(), "", "");
    });
}

xdraft::gui::Canvas::~Canvas(void)
{
    QObject::disconnect(&this->_scene, nullptr, this, nullptr); // the scene unselects while it is destroyed
}

void xdraft::gui::Canvas::display(const xdraft::view::View& view, const std::vector<std::string>& chosen, const bool map)
{
    const QPointF center = this->mapToScene(this->viewport()->rect().center());
    const xdraft::gui::Dragged dragged = [this](xdraft::gui::ElementItem* item) {this->follow_(item);};

    this->_building = true;
    if (map != this->_map) this->_looked = false; // another drawing
    this->_map = map;
    this->_bounds = QRectF(view.bounds.x, view.bounds.y, view.bounds.width, view.bounds.height);
    this->_grabbed.clear();
    this->_items.clear();
    this->_edges.clear();
    this->_scene.clear();

    // Frames behind, edges over them, boxes over everything
    for (const xdraft::view::Frame& frame: view.frames) {
        xdraft::gui::FrameItem* item = new xdraft::gui::FrameItem(frame, dragged);
        item->setZValue(1.0 + static_cast<double>(frame.depth));
        this->_scene.addItem(item);
        this->_items.emplace(frame.id, item);
    }
    for (const xdraft::view::Edge& edge: view.edges) {
        xdraft::gui::EdgeItem* item = new xdraft::gui::EdgeItem(edge);
        item->setZValue(500.0);
        this->_scene.addItem(item);
        this->_edges.push_back(item);
    }
    for (const xdraft::view::Box& box: view.boxes) {
        xdraft::gui::NodeItem* item = new xdraft::gui::NodeItem(box, dragged);
        item->setZValue(1000.0);
        this->_scene.addItem(item);
        this->_items.emplace(box.id, item);
    }
    this->route_();
    this->_scene.setSceneRect(this->_bounds.adjusted(-600, -400, 600, 400)); // room to pan

    for (const std::string& id: chosen) {
        const auto it = this->_items.find(id);
        if (it != this->_items.end()) it->second->setSelected(true);
    }

    // The same place stays looked at after an edit
    if (this->_looked) this->centerOn(center);
    else if (this->isVisible()) this->look_();
    this->_building = false;
    this->_start->setText(map ? "Scan the code" : "Add the first element");
    this->_start->setVisible(this->_items.empty());
    this->place_();
    this->viewport()->update();
}

void xdraft::gui::Canvas::select(const std::vector<std::string>& ids)
{
    this->_building = true;
    this->_scene.clearSelection();
    for (const std::string& id: ids) {
        const auto it = this->_items.find(id);
        if (it != this->_items.end()) it->second->setSelected(true);
    }
    if (!ids.empty()) {
        const auto first = this->_items.find(ids.front());
        if (first != this->_items.end()) this->ensureVisible(first->second->area(), 40, 40);
    }
    this->_building = false;
}

void xdraft::gui::Canvas::setZoom(const double level)
{
    const double current = this->transform().m11();
    const double next = std::clamp(level, MIN_ZOOM, MAX_ZOOM);

    this->scale(next / current, next / current);
    this->_level->setText(QString::number(std::lround(next * 100)) + "%");
    this->place_();
}

void xdraft::gui::Canvas::fit(void)
{
    if (this->_items.empty()) {
        this->setZoom(1.0);
        return;
    }

    const double across = this->viewport()->width() / (this->_bounds.width() + 80);
    const double down = this->viewport()->height() / (this->_bounds.height() + 80);
    this->setZoom(std::min({across, down, 1.0}));
    this->centerOn(this->_bounds.center());
}

// The whole drawing when it stays readable, else its top left corner
void xdraft::gui::Canvas::look_(void)
{
    if (this->_items.empty()) return;

    const QRectF whole = this->_bounds.adjusted(-AROUND, -AROUND, AROUND, AROUND);
    const double across = this->viewport()->width() / whole.width();
    const double down = this->viewport()->height() / whole.height();

    this->setZoom(std::max(std::min({across, down, 1.0}), READABLE));

    const double level = this->transform().m11();
    const QPointF half(this->viewport()->width() / (2 * level), this->viewport()->height() / (2 * level));

    this->centerOn(std::min(whole.center().x(), whole.left() + half.x()), std::min(whole.center().y(), whole.top() + half.y()));
    this->_looked = true;
}

void xdraft::gui::Canvas::showEvent(QShowEvent* event)
{
    this->QGraphicsView::showEvent(event);
    // Later: the layout gives its size first
    if (!this->_looked) QTimer::singleShot(0, this, [this]() {this->look_();});
}

void xdraft::gui::Canvas::restyle(void)
{
    this->setBackgroundBrush(x::ui::Theme::color(x::design::Color::Bg));
    this->_scene.update();
    this->viewport()->update();
}

void xdraft::gui::Canvas::buildTools_(void)
{
    QFrame* tools = new QFrame(this);
    QHBoxLayout* row = new QHBoxLayout(tools);
    const std::function<QPushButton*(const QString&, const QString&)> button = [tools, row](const QString& text, const QString& hint) {
        QPushButton* made = x::ui::make_button(text, x::ui::ButtonKind::Ghost, std::nullopt, tools);
        made->setFocusPolicy(Qt::TabFocus);
        made->setToolTip(hint);
        made->setAccessibleName(hint);
        row->addWidget(made);
        return made;
    };
    QPushButton* out = button("-", "Zoom out (Ctrl and -)");

    this->_level = button("100%", "Actual size (Ctrl+0)");
    QPushButton* in = button("+", "Zoom in (Ctrl and +)");
    QPushButton* whole = button("Fit", "Show everything");
    row->setContentsMargins(4, 4, 4, 4);
    row->setSpacing(2);
    tools->setFrameShape(QFrame::StyledPanel);
    tools->setAutoFillBackground(true);
    this->_tools = tools;

    QObject::connect(out, &QPushButton::clicked, this, [this]() {this->zoom(1.0 / STEP);});
    QObject::connect(this->_level, &QPushButton::clicked, this, [this]() {this->setZoom(1.0);});
    QObject::connect(in, &QPushButton::clicked, this, [this]() {this->zoom(STEP);});
    QObject::connect(whole, &QPushButton::clicked, this, [this]() {this->fit();});
}

void xdraft::gui::Canvas::place_(void)
{
    const QRect area = this->viewport()->geometry();

    this->_tools->adjustSize();
    this->_tools->move(area.right() - this->_tools->width() - EDGE, area.bottom() - this->_tools->height() - EDGE);
    this->_start->adjustSize();
    this->_start->move(area.center().x() - this->_start->width() / 2, area.center().y() + EDGE);
}

void xdraft::gui::Canvas::follow_(xdraft::gui::ElementItem* item)
{
    if (this->_building) return;
    if (dynamic_cast<xdraft::gui::FrameItem*>(item) != nullptr) {
        this->_building = true;
        for (const auto &[id, other]: this->_items)
            if (other != item && xdraft::model::is_under(id, item->id())) other->setPos(other->origin() + item->offset());
        this->_building = false;
    }
    this->route_();
}

void xdraft::gui::Canvas::route_(void)
{
    for (xdraft::gui::EdgeItem* edge: this->_edges) {
        const auto from = this->_items.find(edge->edge().from);
        const auto to = this->_items.find(edge->edge().to);
        if (from == this->_items.end() || to == this->_items.end()) continue;

        const QRectF source = from->second->area();
        const QRectF target = to->second->area();
        const xdraft::view::Point start = xdraft::view::border_of(to_rect(source), {target.center().x(), target.center().y()});
        const xdraft::view::Point end = xdraft::view::border_of(to_rect(target), {source.center().x(), source.center().y()});
        edge->setEnds(QPointF(start.x, start.y), QPointF(end.x, end.y));
    }
}

xdraft::gui::ElementItem* xdraft::gui::Canvas::elementAt_(const QPoint& at) const
{
    for (QGraphicsItem* item: this->items(at)) { // the topmost first
        xdraft::gui::ElementItem* element = dynamic_cast<xdraft::gui::ElementItem*>(item);
        if (element != nullptr) return element;
    }
    return nullptr;
}

std::string xdraft::gui::Canvas::moduleAt_(const QPointF& at) const
{
    std::string module;

    // The longest id is the deepest module
    for (const auto &[id, item]: this->_items)
        if (dynamic_cast<const xdraft::gui::FrameItem*>(item) != nullptr && item->area().contains(at) && id.size() > module.size()) module = id;
    return module;
}

void xdraft::gui::Canvas::report_(void)
{
    std::vector<std::string> ids;

    if (!this->_calls.selected) return;
    for (const auto &[id, item]: this->_items)
        if (item->isSelected()) ids.insert(id == this->_grabbed ? ids.begin() : ids.end(), id);
    this->_calls.selected(ids);
}

std::vector<std::string> xdraft::gui::Canvas::tops_(void) const
{
    std::vector<std::string> ids;

    // In the order of the ids a module comes before what it holds
    for (const auto &[id, item]: this->_items) {
        if (!item->isSelected()) continue;
        if (std::ranges::none_of(ids, [&id](const std::string& top) {return xdraft::model::is_under(id, top);})) ids.push_back(id);
    }
    return ids;
}

void xdraft::gui::Canvas::selectAll_(void)
{
    this->_building = true;
    for (const auto &[id, item]: this->_items)
        item->setSelected(true);
    this->_building = false;
    this->report_();
}

bool xdraft::gui::Canvas::nudge_(const int key, const bool far)
{
    const double step = far ? FAR_NUDGE : NUDGE;
    const std::vector<std::string> ids = this->tops_();
    double dx = 0;
    double dy = 0;

    if (key == Qt::Key_Left) dx = -step;
    else if (key == Qt::Key_Right) dx = step;
    else if (key == Qt::Key_Up) dy = -step;
    else if (key == Qt::Key_Down) dy = step;
    else return false;
    if (ids.empty() || !this->_calls.moved) return false; // the arrows scroll
    // Later: the view is drawn again
    QTimer::singleShot(0, this, [this, ids, dx, dy]() {this->_calls.moved(ids, dx, dy);});
    return true;
}

void xdraft::gui::Canvas::name_(const QPoint& at, const std::string& renamed, const std::string& module)
{
    if (!this->_calls.kinds || !this->_calls.named) return;

    const std::vector<xdraft::gui::Choice> kinds = this->_calls.kinds();
    if (kinds.empty()) return;

    const std::string holder = renamed.empty() ? module : xdraft::model::module_of(renamed);
    const QPointF place = this->mapToScene(at);
    this->_name->open({renamed, "", "", std::round(place.x()), std::round(place.y())},
        QString::fromStdString(holder.empty() ? "" : holder + "/"), renamed.empty() ? kinds : std::vector<xdraft::gui::Choice>{},
        this->viewport()->mapTo(this, at) - QPoint(20, 16));
}

void xdraft::gui::Canvas::mousePressEvent(QMouseEvent* event)
{
    const QPoint at = event->position().toPoint();

    this->_name->dismiss();
    if (event->button() == Qt::MiddleButton) {
        this->_panning = true;
        this->_pan = at;
        this->viewport()->setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }

    xdraft::gui::ElementItem* element = event->button() == Qt::LeftButton ? this->elementAt_(at) : nullptr;
    this->_grabbed = element == nullptr ? "" : element->id();
    // Shift adds or takes out one element, as Ctrl does
    if (element != nullptr && (event->modifiers() & Qt::ShiftModifier) != 0) {
        this->_grabbed.clear();
        element->setSelected(!element->isSelected());
        event->accept();
        return;
    }
    this->QGraphicsView::mousePressEvent(event);
}

void xdraft::gui::Canvas::mouseMoveEvent(QMouseEvent* event)
{
    if (!this->_panning) {
        this->QGraphicsView::mouseMoveEvent(event);
        return;
    }

    const QPoint step = event->position().toPoint() - this->_pan;
    this->_pan = event->position().toPoint();
    this->horizontalScrollBar()->setValue(this->horizontalScrollBar()->value() - step.x());
    this->verticalScrollBar()->setValue(this->verticalScrollBar()->value() - step.y());
    event->accept();
}

void xdraft::gui::Canvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (this->_panning && event->button() == Qt::MiddleButton) {
        this->_panning = false;
        this->viewport()->unsetCursor();
        event->accept();
        return;
    }
    this->QGraphicsView::mouseReleaseEvent(event);

    const auto it = this->_items.find(this->_grabbed);
    this->_grabbed.clear();
    if (it == this->_items.end() || !this->_calls.moved) return;

    const QPointF offset = it->second->offset();
    if (offset.manhattanLength() < 1.0) return;

    // Every selected element went with the grabbed one
    const std::vector<std::string> ids = it->second->isSelected() ? this->tops_() : std::vector<std::string>{it->first};
    // Later: the view is drawn again, and the item of this event with it
    QTimer::singleShot(0, this, [this, ids, offset]() {this->_calls.moved(ids, offset.x(), offset.y());});
}

void xdraft::gui::Canvas::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;

    const QPoint at = event->position().toPoint();
    const xdraft::gui::ElementItem* element = this->elementAt_(at);

    this->_grabbed.clear();
    if (element == nullptr) this->name_(at, "", this->moduleAt_(this->mapToScene(at)));
    else if (this->mapToScene(at).y() - element->pos().y() <= TITLE_HEIGHT) this->name_(at, element->id(), "");
    else if (this->_calls.opened) {
        const std::string id = element->id();
        QTimer::singleShot(0, this, [this, id]() {this->_calls.opened(id);});
    }
}

void xdraft::gui::Canvas::keyPressEvent(QKeyEvent* event)
{
    const bool control = (event->modifiers() & Qt::ControlModifier) != 0;
    const bool shift = (event->modifiers() & Qt::ShiftModifier) != 0;

    if (event->key() == Qt::Key_Escape) this->_scene.clearSelection();
    else if (control && event->key() == Qt::Key_A) this->selectAll_();
    else if (control && event->key() == Qt::Key_0) this->setZoom(1.0);
    else if (control || !this->nudge_(event->key(), shift)) {
        this->QGraphicsView::keyPressEvent(event);
        return;
    }
    event->accept();
}

void xdraft::gui::Canvas::wheelEvent(QWheelEvent* event)
{
    if ((event->modifiers() & Qt::ControlModifier) == 0) {
        this->QGraphicsView::wheelEvent(event);
        return;
    }
    this->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    this->zoom(std::pow(1.0015, event->angleDelta().y()));
    this->setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    event->accept();
}

void xdraft::gui::Canvas::resizeEvent(QResizeEvent* event)
{
    this->QGraphicsView::resizeEvent(event);
    this->place_();
}

void xdraft::gui::Canvas::drawForeground(QPainter* painter, const QRectF&)
{
    if (!this->_items.empty()) return;

    painter->save();
    painter->resetTransform();
    painter->setPen(x::ui::Theme::color(x::design::Color::Muted));
    painter->drawText(this->viewport()->rect().translated(0, -EDGE * 2), Qt::AlignCenter,
        this->_map ? "The map shows what the linked code holds: nothing was scanned" : "Nothing here yet: double-click to add an element");
    painter->restore();
}
