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
##  @file items.hpp

File Description:
##  The boxes, frames and edges of a view as graphics items
\**************************************************************/

#ifndef ITEMS_H
    #define ITEMS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                     // _nodiscard
    #include "../../../core/view/ViewType.hpp"     // xdraft::view::Box, Frame, Edge
    #include <QGraphicsItem>                       // QGraphicsItem
    #include <functional>                          // std::function
    #include <string>                              // std::string

    //----------------------------------------------------------------//
    /* TYPEDEF */

namespace xdraft::gui { // namespace start

class ElementItem;

// Told at each step of a drag
using Dragged = std::function<void(xdraft::gui::ElementItem* item)>;

    //----------------------------------------------------------------//
    /* CLASS */

// What the mouse selects and moves: a box or a frame
class ElementItem: public QGraphicsItem {
    private:
        std::string _id;
        QPointF _origin; // place given by the view
        xdraft::gui::Dragged _dragged;
        // ---------- Pre-Function -------- //
        QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;
    protected:
        QSizeF _size;
        // ---------- Constructor --------- //
        ElementItem(const std::string& id, const xdraft::view::Rect& area, const std::string& tooltip, xdraft::gui::Dragged dragged);
    public:
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::string& id(void) const {return this->_id;};
        _nodiscard inline QPointF origin(void) const        {return this->_origin;};
        _nodiscard inline QPointF offset(void) const        {return this->pos() - this->_origin;}; // of the drag
        _nodiscard inline QRectF area(void) const           {return QRectF(this->pos(), this->_size);}; // in the scene
        /* bounds */ // a margin for the selection border
        QRectF boundingRect(void) const override {return QRectF(QPointF(0, 0), this->_size).adjusted(-6, -6, 6, 6);};
};

class NodeItem: public xdraft::gui::ElementItem {
    private:
        xdraft::view::Box _box;
    public:
        // ---------- Pre-Function -------- //
        void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
        // ---------- Constructor --------- //
        NodeItem(const xdraft::view::Box& box, xdraft::gui::Dragged dragged);
};

// A module: only its title and its border are hit, the inside lets the canvas pan
class FrameItem: public xdraft::gui::ElementItem {
    private:
        xdraft::view::Frame _frame;
    public:
        // ---------- Pre-Function -------- //
        void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
        QPainterPath shape(void) const override;
        // ---------- Constructor --------- //
        FrameItem(const xdraft::view::Frame& frame, xdraft::gui::Dragged dragged);
};

class EdgeItem: public QGraphicsItem {
    private:
        xdraft::view::Edge _edge;
        QPointF _start;
        QPointF _end;
        // ---------- Pre-Function -------- //
        void paintHead_(QPainter* painter, const QColor& color) const;
    public:
        // ---------- Pre-Function -------- //
        QRectF boundingRect(void) const override;
        void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
        void setEnds(const QPointF& start, const QPointF& end);
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const xdraft::view::Edge& edge(void) const {return this->_edge;};
        // ---------- Constructor --------- //
        explicit EdgeItem(const xdraft::view::Edge& edge);
};

} // namespace end

#endif /* ITEMS_H */
