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
##  @file Lan.hpp

File Description:
##  The web editor opened to the local network: its TLS identity and the pairing of phones
\**************************************************************/

//@

#ifndef LAN_H
    #define LAN_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>                       // _cold, _nodiscard
    #include <x/security/pairing/DeviceRegistry.hpp> // x::security::DeviceRegistry
    #include <x/security/pairing/PairingCode.hpp>    // x::security::PairingCode, Clock
    #include <x/security/pairing/HostAuth.hpp>       // x::security::HostAuth
    #include <x/security/tls/Certificate.hpp>        // x::security::Certificate
    #include <x/net/socket/IpAddress.hpp>            // x::net::IpAddress
    #include <x/security/tls/Context.hpp>            // x::security::Context
    #include <x/net/http/Access.hpp>                 // x::net::Access
    #include <string_view>                           // std::string_view
    #include <functional>                            // std::function
    #include <filesystem>                            // std::filesystem::path
    #include <cstdint>                               // std::uint16_t
    #include <ostream>                               // std::ostream
    #include <memory>                                // std::shared_ptr
    #include <string>                                // std::string
    #include <vector>                                // std::vector
    #include <chrono>                                // std::chrono::system_clock, std::chrono::seconds
    #include <mutex>                                 // std::mutex

    //----------------------------------------------------------------//
    /* DEFINE */

    #define XDRAFT_LAN_PORT 47600 // fixed, so a paired phone finds the editor again
    #define XDRAFT_PAIRING_LENGTH 9 // characters of the code
    #define XDRAFT_PAIRING_TRIES 5 // wrong ones before the code changes and the address is banned
    #define XDRAFT_PAIRING_LIFE 600 // seconds a code is valid
    #define XDRAFT_PAIRING_BAN 600 // seconds an address stays banned
    #define XDRAFT_APPROVAL_WAIT 60 // seconds the yes of this computer is waited for, under the reply limit of the server

namespace xdraft::web { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// What this computer said of a new device
enum class Answer {
    Yes,
    No,
    Silent, // nothing in time: refused
};

//----------------------------------------------------------------//
/* STRUCT */

// A device that gave the right code and asks for the yes
struct Newcomer {
    std::string name; // fixed words only, never text of the client: it is written on the terminal
    std::string address;
};

// What a try gave
struct Pairing {
    std::string refused; // "" = paired, else why not
    std::string device; // cookie value of a device just accepted here, "" = nothing to keep
};

//----------------------------------------------------------------//
/* TYPEDEF */

// Asks the person at this computer, waiting at most `limit`. Empty: no one can be asked
using Approver = std::function<xdraft::web::Answer(const xdraft::web::Newcomer& device, const std::chrono::seconds limit)>;

//----------------------------------------------------------------//
/* PROTOTYPE */

// IPv4 addresses of this computer on its local networks and its tailnet
_cold _nodiscard std::vector<std::string> lan_addresses(void);

//----------------------------------------------------------------//
/* CLASS */

/*
 * One code at a time, for one phone, changed after its life and after too many wrong tries. A device not accepted
 * here yet also needs a yes on this computer, unless `confirm` is off. Thread safe
*/
class Lan {
    private:
        x::security::Certificate _certificate;
        x::security::PairingCode _code;
        x::security::DeviceRegistry _registry; // accepted devices and address bans
        x::security::HostAuth _auth; // one use of the code, wrong tries per address and per code, bans
        std::vector<std::string> _addresses;
        std::uint16_t _port = 0; // 0: not announced yet
        std::ostream& _output;
        mutable std::mutex _lock;
        xdraft::web::Approver _approver;
        bool _confirm; // a new device needs a yes here
        bool _asking = false; // a question is open: no other try, nothing written

        // ---------- Pre-Function -------- //
        void show_(void); // QR code and app link holding the code, and the code: on the terminal only
        // Id of the device this cookie value proves, "" for an unknown one
        _nodiscard std::string known_(std::string_view cookie) const;

    public:
        // ---------- Pre-Function -------- //
        // TLS settings of the server, the certificate made on the first use. Throws InvalidAction with no network
        _cold _nodiscard std::shared_ptr<x::security::Context> open(void);
        _cold void announce(x::net::Access& access, const std::uint16_t port); // the addresses are allowed and told
        /*
         * A code tried by a client, `cookie` being what it kept of a former yes. Blocks while the yes is asked:
         * not on the thread of the server then
        */
        _nodiscard xdraft::web::Pairing pair(std::string_view code, std::string_view address, const std::string& name = "unknown device",
            std::string_view cookie = "");
        _nodiscard bool asking(void) const; // a question is open: pair() answers at once
        // A peer of the local networks or this computer, of the tailnet when one of its addresses is served
        _nodiscard bool accepts(const x::net::IpAddress& peer) const;
        void refresh(void); // an expired code is replaced and shown, to call now and then

        // ------------ Function ---------- //
        /* getter */
        _nodiscard std::string code(void) const {return this->_code.display();}; // as shown

        // ---------- Constructor --------- //
        // `folder` holds the certificate, the accepted devices and the bans
        Lan(const std::filesystem::path& folder, std::vector<std::string> addresses, std::ostream& output,
            xdraft::web::Approver approver = {}, const bool confirm = true, x::security::Clock now = std::chrono::system_clock::now);
};

} // namespace end

#endif /* LAN_H */
