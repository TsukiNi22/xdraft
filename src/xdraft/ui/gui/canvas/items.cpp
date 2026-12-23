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
##  @file items.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/ui/gui/canvas/items.hpp"
#include "xdraft/core/model/layout.hpp"
#include <x/ui/theme/Theme.hpp>
#include <QPainterPathStroker>
#include <QPainterPath>
#include <QPainter>
#include <cmath>
#include <QPen>

static constexpr double RADIUS = 3.0; // of the corners, as the rest of the suite
static constexpr double HEAD = 11.0; // length of the head of an edge
static constexpr double LABEL_WIDTH = 160.0;
static constexpr double LABEL_HEIGHT = 18.0;

static QColor theme(const x::design::Color name)
{
    return x::ui::Theme::color(name);
}

// Tone of a node type: a role of the theme
static QColor tone_color(const std::string& tone)
{
    if (tone == "accent") return theme(x::design::Color::Accent);
    if (tone == "ok") return theme(x::design::Color::Ok);
    if (tone == "warn") return theme(x::design::Color::Warn);
    if (tone == "normal") return theme(x::design::Color::Text);
    return theme(x::design::Color::Muted);
}

// The border tells the worst finding, the selection wins over it
static QPen border_pen(const std::string& severity, const bool selected)
{
    if (selected) return QPen(theme(x::design::Color::Accent), 2.0);
    if (severity == "error") return QPen(theme(x::design::Color::Danger), 1.5);
    if (severity == "warning") return QPen(theme(x::design::Color::Warn), 1.5);
    return QPen(theme(x::design::Color::Border), 1.0);
}

// One elided line
static void draw_line(QPainter& painter, const QRectF& area, const std::string& text, const QColor& color)
{
    const QString shown = painter.fontMetrics().elidedText(QString::fromStdString(text), Qt::ElideRight, static_cast<int>(area.width()));

    painter.setPen(color);
    painter.drawText(area, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine, shown);
}

// The severity is told by a word too, never by the color alone. Returns the width taken
static double draw_severity(QPainter& painter, const QRectF& area, const std::string& severity)
{
    if (severity != "error" && severity != "warning") return 0.0;

    const QString word = QString::fromStdString(severity);

    painter.setPen(theme(severity == "error" ? x::design::Color::Danger : x::design::Color::Warn));
    painter.drawText(area, Qt::AlignVCenter | Qt::AlignRight, word);
    return painter.fontMetrics().horizontalAdvance(word) + 6.0;
}

xdraft::gui::ElementItem::ElementItem(const std::string& id, const xdraft::view::Rect& area, const std::string& tooltip,
    xdraft::gui::Dragged dragged)
: _id{id}, _origin{area.x, area.y}, _dragged{std::move(dragged)}, _size{area.width, area.height}
{
    this->setPos(this->_origin); // before the flags: no drag is told for it
    this->setFlags(QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsSelectable | QGraphicsItem::ItemSendsGeometryChanges);
    if (!tooltip.empty()) this->setToolTip(QString::fromStdString(tooltip));
}

QVariant xdraft::gui::ElementItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    if (change == QGraphicsItem::ItemPositionHasChanged && this->_dragged) this->_dragged(this);
    return QGraphicsItem::itemChange(change, value);
}

xdraft::gui::NodeItem::NodeItem(const xdraft::view::Box& box, xdraft::gui::Dragged dragged)
: xdraft::gui::ElementItem{box.id, box.area, box.summary, std::move(dragged)}, _box{box} { /* Nothing */ };

void xdraft::gui::NodeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    const QRectF area(QPointF(0, 0), this->_size);
    const QFont plain = painter->font();
    QFont bold = plain;
    QFont mono(x::ui::monospace_family());
    double taken = 0;

    bold.setBold(true);
    mono.setPointSizeF(plain.pointSizeF() * 0.9);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(theme(x::design::Color::Surface));
    painter->setPen(border_pen(this->_box.severity, this->isSelected()));
    painter->drawRoundedRect(area, RADIUS, RADIUS);
    painter->fillRect(QRectF(1.5, 2, 3, area.height() - 4), tone_color(this->_box.tone));

    // Head: title and kind
    taken = draw_severity(*painter, QRectF(10, 4, area.width() - 18, 20), this->_box.severity);
    painter->setFont(bold);
    draw_line(*painter, QRectF(10, 4, area.width() - 18 - taken, 20), this->_box.title, theme(x::design::Color::Text));
    painter->setFont(plain);
    draw_line(*painter, QRectF(10, 22, area.width() - 18, 18), this->_box.kind, theme(x::design::Color::Muted));

    if (this->_box.rows.empty()) return;
    painter->setPen(QPen(theme(x::design::Color::Line), 1.0));
    painter->drawLine(QPointF(6, NODE_HEADER - 3), QPointF(area.width() - 6, NODE_HEADER - 3));
    painter->setFont(mono);
    for (std::size_t i = 0; i < this->_box.rows.size(); ++i)
        draw_line(*painter, QRectF(10, NODE_HEADER - 2 + static_cast<double>(i) * NODE_ROW, area.width() - 16, NODE_ROW),
            this->_box.rows[i], theme(x::design::Color::Text));
    painter->setFont(plain);
}

xdraft::gui::FrameItem::FrameItem(const xdraft::view::Frame& frame, xdraft::gui::Dragged dragged)
: xdraft::gui::ElementItem{frame.id, frame.area, frame.summary, std::move(dragged)}, _frame{frame} { /* Nothing */ };

QPainterPath xdraft::gui::FrameItem::shape(void) const
{
    const QRectF area(QPointF(0, 0), this->_size);
    QPainterPathStroker stroker;
    QPainterPath border;
    QPainterPath shape;

    border.addRect(area);
    stroker.setWidth(10.0);
    shape.addRect(QRectF(0, 0, area.width(), FRAME_HEADER));
    shape.addPath(stroker.createStroke(border));
    shape.setFillRule(Qt::WindingFill);
    return shape;
}

void xdraft::gui::FrameItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    const QRectF area(QPointF(0, 0), this->_size);
    const QFont plain = painter->font();
    QFont bold = plain;
    double taken = 0;

    bold.setBold(true);
    painter->setRenderHint(QPainter::Antialiasing);
    // Two neutral surfaces in turn: a module inside a module stays seen
    painter->setBrush(theme(this->_frame.depth % 2 == 0 ? x::design::Color::Sidebar : x::design::Color::Bg));
    painter->setPen(border_pen(this->_frame.severity, this->isSelected()));
    painter->drawRoundedRect(area, RADIUS, RADIUS);
    taken = draw_severity(*painter, QRectF(10, 4, area.width() - 18, FRAME_HEADER - 8), this->_frame.severity);
    painter->setFont(bold);
    draw_line(*painter, QRectF(10, 4, area.width() - 18 - taken, FRAME_HEADER - 8), this->_frame.title, theme(x::design::Color::Muted));
    painter->setFont(plain);
}

xdraft::gui::EdgeItem::EdgeItem(const xdraft::view::Edge& edge)
: _edge{edge}
{
    this->setAcceptedMouseButtons(Qt::NoButton); // never in the way of what is under it
    this->setToolTip(QString::fromStdString(edge.from + " " + edge.kind + " " + edge.to));
}

void xdraft::gui::EdgeItem::setEnds(const QPointF& start, const QPointF& end)
{
    this->prepareGeometryChange();
    this->_start = start;
    this->_end = end;
}

QRectF xdraft::gui::EdgeItem::boundingRect(void) const
{
    const QPointF middle = (this->_start + this->_end) / 2;
    const QRectF label(middle - QPointF(LABEL_WIDTH / 2, LABEL_HEIGHT / 2), QSizeF(LABEL_WIDTH, LABEL_HEIGHT));

    return QRectF(this->_start, this->_end).normalized().adjusted(-2 * HEAD, -2 * HEAD, 2 * HEAD, 2 * HEAD).united(label);
}

void xdraft::gui::EdgeItem::paintHead_(QPainter* painter, const QColor& color) const
{
    const QPointF line = this->_end - this->_start;
    const double length = std::hypot(line.x(), line.y());

    if (this->_edge.head == "none" || length < HEAD) return;

    const QPointF along = line / length;
    const QPointF across(-along.y(), along.x());
    const QPointF back = this->_end - along * HEAD;
    const QColor fill = this->_edge.line == "dashed" ? theme(x::design::Color::Surface) : color;

    painter->setPen(QPen(color, 1.4));
    if (this->_edge.head == "triangle") {
        painter->setBrush(theme(x::design::Color::Surface));
        painter->drawPolygon(QPolygonF({this->_end, back + across * HEAD / 2, back - across * HEAD / 2}));
    } else if (this->_edge.head == "diamond") { // at the source: the one that holds
        const QPointF middle = this->_start + along * HEAD * 0.75;
        painter->setBrush(fill);
        painter->drawPolygon(QPolygonF({this->_start, middle + across * HEAD * 0.4, this->_start + along * HEAD * 1.5, middle - across * HEAD * 0.4}));
    } else {
        painter->drawLine(this->_end, back + across * HEAD * 0.45);
        painter->drawLine(this->_end, back - across * HEAD * 0.45);
    }
}

void xdraft::gui::EdgeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    const QColor color = theme(this->_edge.inCycle ? x::design::Color::Danger : x::design::Color::Muted);
    QPen pen(color, this->_edge.inCycle ? 2.0 : 1.4);

    if (this->_edge.line == "dashed") pen.setStyle(Qt::DashLine);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(pen);
    painter->drawLine(this->_start, this->_end);
    this->paintHead_(painter, color);

    if (this->_edge.label.empty()) return;

    const QString text = painter->fontMetrics().elidedText(QString::fromStdString(this->_edge.label), Qt::ElideRight, static_cast<int>(LABEL_WIDTH) - 8);
    const double width = painter->fontMetrics().horizontalAdvance(text) + 8.0;
    const QPointF middle = (this->_start + this->_end) / 2;
    const QRectF area(middle - QPointF(width / 2, LABEL_HEIGHT / 2), QSizeF(width, LABEL_HEIGHT));

    painter->fillRect(area, theme(x::design::Color::Bg));
    painter->setPen(theme(x::design::Color::Muted));
    painter->drawText(area, Qt::AlignCenter, text);
}
