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
#include <x/net/exposure/Endpoint.hpp>
#include <x/security/pairing/code.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/security/pairing/Qr.hpp>
#include <exception>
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
    this->_registry.load();
    return std::make_shared<x::security::Context>(x::security::Context::server(this->_certificate.identity()));
}

bool xdraft::web::Lan::accepts(const x::net::IpAddress& peer) const
{
    bool tailnet = false;

    for (const std::string& text: this->_addresses) {
        const std::optional<x::net::IpAddress> address = x::net::IpAddress::parse(text);

        tailnet = tailnet || (address && address->isTailnet());
    }
    // The rule of libx for these two ways: private and link local ranges, this computer, and the tailnet for the second
    return x::net::refusal(tailnet ? x::net::Exposing::Tailscale : x::net::Exposing::Lan, peer).empty();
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
    for (const std::string& address: this->_addresses)
        this->_output << "  https://" << address << ":" << this->_port << std::endl;
    this->show_();
}

void xdraft::web::Lan::show_(void)
{
    if (this->_asking) return; // the question stays the last thing written

    // The only URL with the code: the one of the application, like the other apps of xsuite
    const std::string link = "xdraft://" + this->_addresses.front() + ":" + std::to_string(this->_port)
        + "?fp=" + x::security::fingerprint_text(this->_certificate.fingerprint())
        + "&code=" + x::security::normalize_code(this->_code.display());
    const std::optional<x::security::Qr> qr = x::security::Qr::encode(link);

    if (qr) this->_output << qr->terminal() << std::endl;
    this->_output << "  app link: " << link << std::endl;
    this->_output << "  pairing code: " << this->_code.display() << " (one phone, " << XDRAFT_PAIRING_LIFE / 60
        << " minutes)" << std::endl;
}

std::string xdraft::web::Lan::known_(std::string_view cookie) const
{
    const std::size_t dot = cookie.find('.');

    if (dot == std::string_view::npos) return "";

    const std::optional<x::security::Device> device = this->_registry.find(cookie.substr(0, dot));
    const std::optional<x::security::Bytes> secret = x::security::from_hex(cookie.substr(dot + 1));

    if (!device || !device->trusted || !secret || !x::security::constant_equal(device->secret, *secret)) return "";
    return device->id;
}

xdraft::web::Pairing xdraft::web::Lan::pair(std::string_view code, std::string_view address, const std::string& name,
    std::string_view cookie)
{
    std::unique_lock lock(this->_lock);

    if (this->_asking) return {.refused = "another device waits for a yes on the PC: try again after it", .device = ""};

    const std::string id = this->known_(cookie);
    // A used, expired or too often tried code is replaced by HostAuth, a banned address changes nothing
    const x::security::AuthDecision decision = this->_auth.verify(
        {.serverNonce = x::security::HostAuth::nonce(), .clientNonce = x::security::HostAuth::nonce(), .device = id,
            .address = std::string(address)},
        {{"method", "code"}, {"code", std::string(code)}, {"remember", this->_confirm}});

    if (!decision.accepted) return {.refused = decision.reason, .device = ""};

    x::security::Device device{};

    device.id = id;
    device.name = name;
    device.kind = "web";
    device.address = address;
    if (!this->_auth.needsApproval(decision)) {
        if (!id.empty()) (void)this->_auth.admit(decision, device); // seen again
        return {};
    }
    // The cookie proves a device accepted here before. Another one waits for the yes of this computer
    if (id.empty()) {
        if (!this->_approver)
            return {.refused = "no one can say yes on the PC: start `xdraft web --lan` in a terminal", .device = ""};

        xdraft::web::Answer answer = xdraft::web::Answer::No;
        const std::string shown = this->_code.display();

        this->_asking = true;
        lock.unlock(); // refresh() and the tries refused meanwhile go on
        try {
            answer = this->_approver({.name = name, .address = std::string(address)}, std::chrono::seconds(XDRAFT_APPROVAL_WAIT));
        } catch (const utils::exception::IException& e) { // no terminal any more
            this->_output << e.formated() << std::endl;
        } catch (const std::exception& e) { // whatever it is, the question is closed
            this->_output << e.what() << std::endl;
        }
        lock.lock();
        this->_asking = false;
        if (this->_port != 0 && this->_code.display() != shown) this->show_(); // expired during the question

        if (answer == xdraft::web::Answer::Silent)
            return {.refused = "no answer on the PC in time: enter the new code to ask again", .device = ""};
        if (answer != xdraft::web::Answer::Yes) return {.refused = "refused on the PC", .device = ""};
    }

    // A login by the code takes the trust off a known device: given again, with a new secret for its cookie
    const x::app::Value welcome = this->_auth.admit(decision, device);

    this->_registry.setTrusted(device.id, true);
    if (!welcome.is_object() || !welcome.contains("secret")) return {};
    return {.refused = "", .device = device.id + "." + welcome["secret"].get<std::string>()};
}

bool xdraft::web::Lan::asking(void) const
{
    const std::lock_guard lock(this->_lock);

    return this->_asking;
}

void xdraft::web::Lan::refresh(void)
{
    const std::lock_guard lock(this->_lock);

    (void)this->_code.refresh();
}

xdraft::web::Lan::Lan(const std::filesystem::path& folder, std::vector<std::string> addresses, std::ostream& output,
    xdraft::web::Approver approver, const bool confirm, x::security::Clock now)
: _certificate{folder / "tls"}, _code{XDRAFT_PAIRING_LENGTH, std::chrono::seconds(XDRAFT_PAIRING_LIFE), {}, now},
_registry{folder / "pairing", now},
_auth{"xdraft", _code, _registry, {}, {.maxFailures = XDRAFT_PAIRING_TRIES, .ban = true,
    .banDuration = std::chrono::seconds(XDRAFT_PAIRING_BAN), .approval = confirm ? x::security::Approval::Untrusted : x::security::Approval::Never,
    .codeFailures = XDRAFT_PAIRING_TRIES}},
_addresses{std::move(addresses)}, _output{output}, _approver{std::move(approver)}, _confirm{confirm}
{
    // Every change of the code goes through a method holding the lock
    this->_code.setListener([this](const std::string&) {
        if (this->_port != 0) this->show_();
    });
}
