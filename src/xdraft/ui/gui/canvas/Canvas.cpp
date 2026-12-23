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
#include <x/ui/theme/Theme.hpp>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <QPainter>
#include <QTimer>
#include <cmath>

static constexpr double MIN_ZOOM = 0.2;
static constexpr double MAX_ZOOM = 3.0;

static xdraft::view::Rect to_rect(const QRectF& area)
{
    return {area.x(), area.y(), area.width(), area.height()};
}

xdraft::gui::Canvas::Canvas(xdraft::gui::CanvasCalls calls, QWidget* parent)
: QGraphicsView{parent}, _calls{std::move(calls)}
{
    this->setScene(&this->_scene);
    this->setDragMode(QGraphicsView::ScrollHandDrag);
    this->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    this->setAccessibleName("Design");
    this->restyle();
    QObject::connect(&this->_scene, &QGraphicsScene::selectionChanged, this, [this]() {
        if (this->_building || !this->_calls.selected) return;
        for (const QGraphicsItem* item: this->_scene.selectedItems()) {
            const xdraft::gui::ElementItem* element = dynamic_cast<const xdraft::gui::ElementItem*>(item);
            if (element != nullptr) {this->_calls.selected(element->id()); return;}
        }
        this->_calls.selected("");
    });
}

xdraft::gui::Canvas::~Canvas(void)
{
    QObject::disconnect(&this->_scene, nullptr, this, nullptr); // the scene unselects while it is destroyed
}

void xdraft::gui::Canvas::display(const xdraft::view::View& view, std::string_view selected)
{
    const QPointF center = this->mapToScene(this->viewport()->rect().center());
    const xdraft::gui::Dragged dragged = [this](xdraft::gui::ElementItem* item) {this->follow_(item);};
    const QRectF bounds(view.bounds.x, view.bounds.y, view.bounds.width, view.bounds.height);

    this->_building = true;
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
    this->_scene.setSceneRect(bounds.adjusted(-600, -400, 600, 400)); // room to pan

    const auto it = this->_items.find(selected);
    if (it != this->_items.end()) it->second->setSelected(true);

    // The same place stays looked at after an edit
    this->centerOn(this->_shown ? center : bounds.center());
    this->_shown = true;
    this->_building = false;
}

void xdraft::gui::Canvas::select(std::string_view id)
{
    const auto it = this->_items.find(id);

    this->_building = true;
    this->_scene.clearSelection();
    if (it != this->_items.end()) {
        it->second->setSelected(true);
        this->ensureVisible(it->second->area(), 40, 40);
    }
    this->_building = false;
}

void xdraft::gui::Canvas::zoom(const double factor)
{
    const double current = this->transform().m11();
    const double next = std::clamp(current * factor, MIN_ZOOM, MAX_ZOOM);

    this->scale(next / current, next / current);
}

void xdraft::gui::Canvas::restyle(void)
{
    this->setBackgroundBrush(x::ui::Theme::color(x::design::Color::Bg));
    this->_scene.update();
    this->viewport()->update();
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

void xdraft::gui::Canvas::mousePressEvent(QMouseEvent* event)
{
    const xdraft::gui::ElementItem* element = event->button() == Qt::LeftButton ? this->elementAt_(event->position().toPoint()) : nullptr;

    // One element at a time: a drag moves what is grabbed
    if ((event->modifiers() & Qt::ControlModifier) != 0) this->_scene.clearSelection();
    this->_grabbed = element == nullptr ? "" : element->id();
    this->QGraphicsView::mousePressEvent(event);
}

void xdraft::gui::Canvas::mouseReleaseEvent(QMouseEvent* event)
{
    this->QGraphicsView::mouseReleaseEvent(event);

    const auto it = this->_items.find(this->_grabbed);
    this->_grabbed.clear();
    if (it == this->_items.end() || !this->_calls.moved) return;

    const std::string id = it->first;
    const QPointF offset = it->second->offset();
    if (offset.manhattanLength() < 1.0) return;
    // Later: the view is drawn again, and the item of this event with it
    QTimer::singleShot(0, this, [this, id, offset]() {this->_calls.moved(id, offset.x(), offset.y());});
}

void xdraft::gui::Canvas::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;

    const xdraft::gui::ElementItem* element = this->elementAt_(event->position().toPoint());
    const std::string id = element == nullptr ? this->moduleAt_(this->mapToScene(event->position().toPoint())) : element->id();

    this->_grabbed.clear();
    const std::function<void(const std::string&)> call = element == nullptr ? this->_calls.created : this->_calls.opened;
    if (call) QTimer::singleShot(0, this, [call, id]() {call(id);});
}

void xdraft::gui::Canvas::wheelEvent(QWheelEvent* event)
{
    if ((event->modifiers() & Qt::ControlModifier) == 0) {
        this->QGraphicsView::wheelEvent(event);
        return;
    }
    this->zoom(std::pow(1.0015, event->angleDelta().y()));
    event->accept();
}

void xdraft::gui::Canvas::drawForeground(QPainter* painter, const QRectF&)
{
    if (!this->_items.empty()) return;

    painter->save();
    painter->resetTransform();
    painter->setPen(x::ui::Theme::color(x::design::Color::Muted));
    painter->drawText(this->viewport()->rect(), Qt::AlignCenter, "Nothing here yet: double-click to add an element");
    painter->restore();
}
