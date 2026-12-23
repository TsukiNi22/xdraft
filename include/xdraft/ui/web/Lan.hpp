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
    #include <x/security/pairing/PairingCode.hpp>    // x::security::PairingCode
    #include <x/security/tls/Certificate.hpp>        // x::security::Certificate
    #include <x/security/tls/Context.hpp>            // x::security::Context
    #include <x/net/http/Access.hpp>                 // x::net::Access
    #include <string_view>                           // std::string_view
    #include <filesystem>                            // std::filesystem::path
    #include <cstddef>                               // std::size_t
    #include <cstdint>                               // std::uint16_t
    #include <ostream>                               // std::ostream
    #include <memory>                                // std::shared_ptr
    #include <string>                                // std::string
    #include <vector>                                // std::vector
    #include <chrono>                                // std::chrono::seconds
    #include <mutex>                                 // std::mutex

    //----------------------------------------------------------------//
    /* DEFINE */

    #define XDRAFT_LAN_PORT 47600 // fixed, so a paired phone finds the editor again
    #define XDRAFT_PAIRING_LENGTH 9 // characters of the code
    #define XDRAFT_PAIRING_TRIES 5 // wrong ones before the code changes

namespace xdraft::web { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// IPv4 addresses of this computer on its local networks and its tailnet
_cold _nodiscard std::vector<std::string> lan_addresses(void);

//----------------------------------------------------------------//
/* CLASS */

// One code at a time, changed after each pairing and after too many wrong ones. Thread safe
class Lan {
    private:
        x::security::Certificate _certificate;
        // no expiry: the code stays on the terminal until it is used
        x::security::PairingCode _code{XDRAFT_PAIRING_LENGTH, std::chrono::seconds(0)};
        std::vector<std::string> _addresses;
        std::uint16_t _port = 0; // 0: not announced yet
        std::ostream& _output;
        std::size_t _failures = 0; // wrong tries of the current code
        std::mutex _lock;

        // ---------- Pre-Function -------- //
        void show_(void); // the code, the link and its QR

    public:
        // ---------- Pre-Function -------- //
        // TLS settings of the server, the certificate made on the first use. Throws InvalidAction with no network
        _cold _nodiscard std::shared_ptr<x::security::Context> open(void);
        _cold void announce(x::net::Access& access, const std::uint16_t port); // the addresses are allowed and told
        _nodiscard bool pair(std::string_view code); // true: the right code, which then changes

        // ------------ Function ---------- //
        /* getter */
        _nodiscard std::string code(void) const {return this->_code.display();}; // as shown

        // ---------- Constructor --------- //
        Lan(std::filesystem::path folder, std::vector<std::string> addresses, std::ostream& output)
        : _certificate{std::move(folder)}, _addresses{std::move(addresses)}, _output{output}
        { /* Nothing */ };
};

} // namespace end

#endif /* LAN_H */
