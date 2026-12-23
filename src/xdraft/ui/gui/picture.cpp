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
##  @file picture.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/ui/gui/canvas/items.hpp"
#include "xdraft/ui/gui/picture.hpp"
#include <x/ui/theme/Theme.hpp>
#include <QGraphicsScene>
#include <QApplication>
#include <QSaveFile>
#include <algorithm>
#include <QPainter>
#include <QImage>
#include <memory>

static constexpr double MARGIN = 16.0; // around the picture
static constexpr double SCALE = 2.0; // of a sharp picture, less when too big

// The same items as the canvas, in a scene of their own: nothing selected, nothing moved
static void fill(QGraphicsScene& scene, const xdraft::view::View& view)
{
    for (const xdraft::view::Frame& frame: view.frames) {
        xdraft::gui::FrameItem* item = new xdraft::gui::FrameItem(frame, {});
        item->setZValue(1.0 + static_cast<double>(frame.depth));
        scene.addItem(item);
    }
    for (const xdraft::view::Edge& edge: view.edges) {
        xdraft::gui::EdgeItem* item = new xdraft::gui::EdgeItem(edge);
        item->setEnds(QPointF(edge.start.x, edge.start.y), QPointF(edge.end.x, edge.end.y));
        item->setZValue(500.0);
        scene.addItem(item);
    }
    for (const xdraft::view::Box& box: view.boxes) {
        xdraft::gui::NodeItem* item = new xdraft::gui::NodeItem(box, {});
        item->setZValue(1000.0);
        scene.addItem(item);
    }
}

static void paint(const xdraft::view::View& view, const std::filesystem::path& file)
{
    const QRectF source = QRectF(view.bounds.x, view.bounds.y, view.bounds.width, view.bounds.height)
        .adjusted(-MARGIN, -MARGIN, MARGIN, MARGIN);
    const double scale = std::min(SCALE, XDRAFT_PICTURE_SIDE / std::max(source.width(), source.height()));
    QImage image((source.size() * scale).toSize(), QImage::Format_ARGB32_Premultiplied);
    QGraphicsScene scene;
    QSaveFile saved(QString::fromStdString(file.string())); // whole or not at all

    if (image.isNull())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "no memory for the picture");
    fill(scene, view);
    image.fill(x::ui::Theme::color(x::design::Color::Bg));

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    scene.render(&painter, QRectF(image.rect()), source);
    painter.end();

    if (!saved.open(QIODevice::WriteOnly) || !image.save(&saved, "PNG") || !saved.commit())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "can't write " + file.string());
}

void xdraft::gui::write_png(const xdraft::view::View& view, const std::filesystem::path& file)
{
    static char name[] = "xdraft";
    static char* arguments[] = {name, nullptr};
    static int count = 1; // Qt keeps a reference on it
    std::unique_ptr<QApplication> application; // only when no window is open: the command line

    if (QApplication::instance() == nullptr) {
        #ifndef _WIN32
            // No window: no display needed
            qputenv("QT_QPA_PLATFORM", "offscreen");
        #endif
        application = std::make_unique<QApplication>(count, arguments);
        x::ui::Theme::apply(*application, x::design::Mode::Light);
    }
    paint(view, file);
}
