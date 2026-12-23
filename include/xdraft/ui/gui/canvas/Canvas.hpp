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
##  @file Canvas.hpp

File Description:
##  The drawing of one view: selection, drag, zoom
\**************************************************************/

#ifndef CANVAS_H
    #define CANVAS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "../../../core/view/ViewType.hpp"    // xdraft::view::View
    #include "items.hpp"                          // xdraft::gui::ElementItem, EdgeItem
    #include <QGraphicsScene>                     // QGraphicsScene
    #include <QGraphicsView>                      // QGraphicsView
    #include <string_view>                        // std::string_view
    #include <functional>                         // std::function
    #include <string>                             // std::string
    #include <vector>                             // std::vector
    #include <map>                                // std::map

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::gui { // namespace start

// What the mouse asks for
struct CanvasCalls {
    std::function<void(const std::string& id)> selected; // empty: nothing
    std::function<void(const std::string& id, const double dx, const double dy)> moved;
    std::function<void(const std::string& id)> opened; // double click on an element
    std::function<void(const std::string& module)> created; // double click on nothing, inside `module` (empty: the root)
};

    //----------------------------------------------------------------//
    /* CLASS */

class Canvas: public QGraphicsView {
    private:
        QGraphicsScene _scene;
        xdraft::gui::CanvasCalls _calls;
        std::map<std::string, xdraft::gui::ElementItem*, std::less<>> _items; // by id, owned by the scene
        std::vector<xdraft::gui::EdgeItem*> _edges; // owned by the scene
        std::string _grabbed; // id under the mouse button
        bool _building = false; // the canvas fills or moves the scene: nothing is told
        bool _shown = false; // a first view was centered
        // ---------- Pre-Function -------- //
        void follow_(xdraft::gui::ElementItem* item); // the content of a dragged module goes with it
        void route_(void); // ends of the edges from the places of the items
        _nodiscard xdraft::gui::ElementItem* elementAt_(const QPoint& at) const; // viewport position
        _nodiscard std::string moduleAt_(const QPointF& at) const; // scene position
        void mousePressEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;
        void mouseDoubleClickEvent(QMouseEvent* event) override;
        void wheelEvent(QWheelEvent* event) override;
        void drawForeground(QPainter* painter, const QRectF& area) override;
    public:
        // ---------- Pre-Function -------- //
        void display(const xdraft::view::View& view, std::string_view selected); // replaces what is drawn
        void select(std::string_view id); // and scrolls to it
        void zoom(const double factor);
        void restyle(void); // the theme changed
        // ---------- Constructor --------- //
        explicit Canvas(xdraft::gui::CanvasCalls calls, QWidget* parent = nullptr);
        // ----------- Destructor --------- //
        ~Canvas(void) override;
};

} // namespace end

#endif /* CANVAS_H */
