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
    #include "NameBox.hpp"                        // xdraft::gui::NameBox, Named, Choice
    #include "items.hpp"                          // xdraft::gui::ElementItem, EdgeItem
    #include <QGraphicsScene>                     // QGraphicsScene
    #include <QGraphicsView>                      // QGraphicsView
    #include <QPushButton>                        // QPushButton
    #include <functional>                         // std::function
    #include <QWidget>                            // QWidget
    #include <string>                             // std::string
    #include <vector>                             // std::vector
    #include <QPoint>                             // QPoint
    #include <QRectF>                             // QRectF
    #include <map>                                // std::map

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::gui { // namespace start

// What the mouse and the keys ask for
struct CanvasCalls {
    std::function<void(const std::vector<std::string>& ids)> selected; // empty: nothing
    std::function<void(const std::vector<std::string>& ids, const double dx, const double dy)> moved;
    std::function<void(const std::string& id)> opened; // double click inside an element
    std::function<std::vector<xdraft::gui::Choice>(void)> kinds; // of a new element, empty: nothing can be written
    xdraft::gui::Named named; // a name typed on the drawing
    std::function<void(void)> scan; // the button of an empty map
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
        xdraft::gui::NameBox* _name = nullptr; // the widgets are owned by the view
        QWidget* _tools = nullptr; // zoom buttons, over a corner
        QPushButton* _level = nullptr; // shows the zoom
        QPushButton* _start = nullptr; // first action of an empty drawing
        QRectF _bounds; // of what is drawn
        QPoint _pan; // last place of a pan
        bool _panning = false; // middle button held
        bool _map = false; // the map is shown
        bool _building = false; // the canvas fills or moves the scene: nothing is told
        bool _looked = false; // the drawing was centered once

        // ---------- Pre-Function -------- //
        /* build */
        void buildTools_(void);
        void look_(void); // the first view of a drawing
        void place_(void); // the widgets over the drawing
        /* scene */
        void follow_(xdraft::gui::ElementItem* item); // the content of a dragged module goes with it
        void route_(void); // ends of the edges from the places of the items
        _nodiscard xdraft::gui::ElementItem* elementAt_(const QPoint& at) const; // viewport position
        _nodiscard std::string moduleAt_(const QPointF& at) const; // scene position
        /* selection */
        void report_(void); // tells what is selected, the grabbed one first
        _nodiscard std::vector<std::string> tops_(void) const; // selected, without what a selected module holds
        void selectAll_(void);
        _nodiscard bool nudge_(const int key, const bool far); // false: the key is not an arrow or nothing is selected
        // `renamed` empty: a new element inside `module`. `at`: viewport position
        void name_(const QPoint& at, const std::string& renamed, const std::string& module);
        /* events */
        void mousePressEvent(QMouseEvent* event) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void mouseReleaseEvent(QMouseEvent* event) override;
        void mouseDoubleClickEvent(QMouseEvent* event) override;
        void keyPressEvent(QKeyEvent* event) override;
        void wheelEvent(QWheelEvent* event) override;
        void resizeEvent(QResizeEvent* event) override;
        void showEvent(QShowEvent* event) override;
        void drawForeground(QPainter* painter, const QRectF& area) override;

    public:
        // ---------- Pre-Function -------- //
        void display(const xdraft::view::View& view, const std::vector<std::string>& chosen, const bool map); // replaces what is drawn
        void select(const std::vector<std::string>& ids); // and scrolls to the first
        void setZoom(const double level);
        void fit(void); // everything in the window, never above the actual size
        void restyle(void); // the theme changed

        // ------------ Function ---------- //
        inline void zoom(const double factor) {this->setZoom(this->transform().m11() * factor);};

        // ---------- Constructor --------- //
        explicit Canvas(xdraft::gui::CanvasCalls calls, QWidget* parent = nullptr);

        // ----------- Destructor --------- //
        ~Canvas(void) override;
};

} // namespace end

#endif /* CANVAS_H */
