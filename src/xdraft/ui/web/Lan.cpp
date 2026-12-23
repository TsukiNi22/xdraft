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
    this->_registry.load();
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
    const std::string fingerprint = x::security::fingerprint_text(this->_certificate.fingerprint());
    // No code in the link: it is typed on the pairing page
    const std::string link = "xdraft://" + this->_addresses.front() + ":" + std::to_string(this->_port) + "?fp=" + fingerprint;
    const std::optional<x::security::Qr> qr = x::security::Qr::encode(link);

    this->_output << "open to the network over TLS, certificate "
        << x::security::fingerprint_short(this->_certificate.fingerprint()) << std::endl;
    for (const std::string& address: this->_addresses)
        this->_output << "  https://" << address << ":" << this->_port << std::endl;
    if (qr) this->_output << qr->terminal() << std::endl;
    this->_output << "  app link: " << link << std::endl;
    this->show_();
}

void xdraft::web::Lan::show_(void)
{
    this->_output << "  pairing code: " << this->_code.display() << " (one phone, " << XDRAFT_PAIRING_LIFE / 60
        << " minutes)" << std::endl;
}

std::optional<std::string> xdraft::web::Lan::pair(std::string_view code, std::string_view address)
{
    const std::lock_guard lock(this->_lock);

    // A banned address is not counted: it could replace the code again and again
    if (std::optional<std::string> banned = this->_auth.refusal(address, "")) return banned;

    (void)this->_code.refresh(); // first, so an expiry is not taken for the change made by this try
    const std::string current = this->_code.display();
    const x::security::AuthDecision decision = this->_auth.verify(
        {.serverNonce = x::security::HostAuth::nonce(), .clientNonce = x::security::HostAuth::nonce(), .device = "",
            .address = std::string(address)},
        {{"method", "code"}, {"code", std::string(code)}});

    if (decision.accepted) return std::nullopt;
    // HostAuth counts per address only: the tries of every address are counted here
    if (this->_code.display() == current && ++this->_failures >= XDRAFT_PAIRING_TRIES) this->_code.rotate();
    return decision.reason;
}

void xdraft::web::Lan::refresh(void)
{
    const std::lock_guard lock(this->_lock);

    (void)this->_code.refresh();
}

xdraft::web::Lan::Lan(const std::filesystem::path& folder, std::vector<std::string> addresses, std::ostream& output,
    x::security::Clock now)
: _certificate{folder / "tls"}, _code{XDRAFT_PAIRING_LENGTH, std::chrono::seconds(XDRAFT_PAIRING_LIFE), {}, now},
_registry{folder / "pairing", now},
_auth{"xdraft", _code, _registry, {}, {.maxFailures = XDRAFT_PAIRING_TRIES, .ban = true,
    .banDuration = std::chrono::seconds(XDRAFT_PAIRING_BAN), .approval = x::security::Approval::Never}},
_addresses{std::move(addresses)}, _output{output}
{
    // Every change of the code goes through a method holding the lock
    this->_code.setListener([this](const std::string&) {
        this->_failures = 0;
        if (this->_port != 0) this->show_();
    });
}
