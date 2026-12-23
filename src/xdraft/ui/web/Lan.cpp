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
##  @file Lan.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/ui/web/Lan.hpp"
#include <x/net/socket/interfaces.hpp>
#include <x/security/pairing/Qr.hpp>
#include <algorithm>
#include <optional>

std::vector<std::string> xdraft::web::lan_addresses(void)
{
    const std::vector<x::net::Interface> all = x::net::interfaces();
    const std::optional<x::net::IpAddress> tailnet = x::net::tailscale_address(all);
    std::vector<std::string> addresses;

    for (const x::net::Interface& entry: x::net::lan_interfaces(all))
        addresses.push_back(entry.address.text());
    if (tailnet) addresses.push_back(tailnet->text());
    return addresses;
}

std::shared_ptr<x::security::Context> xdraft::web::Lan::open(void)
{
    if (this->_addresses.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "no local network to open the editor to");

    this->_certificate.load({.app = "xdraft", .names = {}, .addresses = this->_addresses});
    return std::make_shared<x::security::Context>(x::security::Context::server(this->_certificate.identity()));
}

void xdraft::web::Lan::announce(x::net::Access& access, const std::uint16_t port)
{
    const std::lock_guard lock(this->_lock);

    this->_port = port;
    for (const std::string& address: this->_addresses) {
        const std::string host = address + ":" + std::to_string(port);

        access.allow(host, "https://" + host);
    }
    this->_output << "open to the network over TLS, certificate "
        << x::security::fingerprint_short(this->_certificate.fingerprint()) << std::endl;
    this->show_();
}

void xdraft::web::Lan::show_(void)
{
    std::string code = this->_code.display();

    for (const std::string& address: this->_addresses)
        this->_output << "  https://" << address << ":" << this->_port << std::endl;
    this->_output << "  pairing code: " << code << std::endl;
    std::erase(code, '-');

    const std::string link = "xdraft://" + this->_addresses.front() + ":" + std::to_string(this->_port) + "?fp="
        + x::security::fingerprint_text(this->_certificate.fingerprint()) + "&code=" + code;
    const std::optional<x::security::Qr> qr = x::security::Qr::encode(link);

    if (qr) this->_output << qr->terminal() << std::endl;
    this->_output << "  app link: " << link << std::endl;
}

bool xdraft::web::Lan::pair(std::string_view code)
{
    const std::lock_guard lock(this->_lock);
    const bool right = this->_code.checkPlain(code);

    if (!right && ++this->_failures < XDRAFT_PAIRING_TRIES) return false;
    this->_failures = 0;
    this->_code.rotate();
    if (this->_port != 0) this->show_();
    return right;
}
