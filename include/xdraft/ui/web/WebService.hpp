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
##  @file WebService.hpp

File Description:
##  What the web editor asks for and does, on one board: no socket here
\**************************************************************/

#ifndef WEBSERVICE_H
    #define WEBSERVICE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "../../core/model/ModelType.hpp"    // xdraft::model::Value
    #include "../shared/Board.hpp"               // xdraft::ui::Board
    #include <x/app/settings/Document.hpp>       // x::app::Document
    #include <string_view>                       // std::string_view
    #include <filesystem>                        // std::filesystem::path
    #include <cstdint>                           // std::uint64_t
    #include <string>                            // std::string
    #include <deque>                             // std::deque
    #include <utility>                           // std::pair
    #include <chrono>                            // std::chrono::system_clock

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::web { // namespace start

// Not thread safe: the server runs every request on the thread of its loop
class WebService {
    private:
        xdraft::ui::Board _board;
        x::app::Document _settings; // the theme, shared with the window
        // Grows with every change of what is shown. Starts at the time: a page left open over a restart sees it
        std::uint64_t _revision = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
        std::deque<std::pair<std::string, xdraft::model::Value>> _answered; // <request id, answer>, the last ones

        // ---------- Pre-Function -------- //
        /* state */
        _nodiscard xdraft::model::Value findings_(void) const;
        _nodiscard xdraft::model::Value proposals_(void);
        _nodiscard xdraft::model::Value gaps_(void) const;
        _nodiscard xdraft::model::Value scan_(void);
        _nodiscard xdraft::model::Value acceptGaps_(const xdraft::model::Value& ids);
        _nodiscard xdraft::model::Value types_(void) const;
        /* actions */
        _nodiscard xdraft::model::Value apply_(const std::string& action, const xdraft::model::Value& request);
        void unchanged_(const xdraft::model::Value& request); // throws when what a dialog was filled from changed
        _nodiscard xdraft::model::Value member_(const xdraft::model::Value& request);
        _nodiscard xdraft::model::Value move_(const xdraft::model::Value& request);
        _nodiscard xdraft::model::Value element_(const std::string& id) const;
        _nodiscard xdraft::model::Value search_(const std::string& text) const;
        _nodiscard xdraft::model::Value history_(const bool redo);
        _nodiscard xdraft::model::Value edit_(const xdraft::model::Value& ops, const xdraft::model::Positions& placed = {});
        _nodiscard xdraft::model::Value theme_(const std::string& mode);
        _nodiscard xdraft::model::Value export_(const std::string& format) const; // <name, text> of a file to download

    public:
        // ---------- Pre-Function -------- //
        _nodiscard xdraft::model::Value setup(void) const; // what never changes: keys, theme
        _nodiscard xdraft::model::Value state(const std::uint64_t since); // the revision alone when nothing is newer
        // Throws, nothing is changed then. A `request` id sent twice is applied once: the first answer again
        _nodiscard xdraft::model::Value act(const xdraft::model::Value& request);

        // ---------- Constructor --------- //
        // `runtime`: empty for the folder of the user
        WebService(const std::filesystem::path& folder, const std::filesystem::path& trustFile,
            const std::filesystem::path& settingsFile, const std::filesystem::path& runtime = {});
};

} // namespace end

#endif /* WEBSERVICE_H */
