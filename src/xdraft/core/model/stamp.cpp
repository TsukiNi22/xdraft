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
##  @file stamp.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/stamp.hpp"
#include <x/app/paths/files.hpp>
#include <x/app/system.hpp>
#include <system_error>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <ctime>

static constexpr std::size_t SAME_SECOND_LIMIT = 100;

static std::string time_text(const char* format)
{
    const std::tm time = x::app::local_time(std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
    std::ostringstream text;

    text << std::put_time(&time, format);
    return text.str();
}

// Digits and dashes only: an id never leaves its folder
static std::filesystem::path record_file(const std::filesystem::path& folder, std::string_view id)
{
    const bool valid = !id.empty() && id.size() <= 40 && std::ranges::all_of(id, [](const char c) {return (c >= '0' && c <= '9') || c == '-';});
    std::error_code error;

    if (!valid || !std::filesystem::is_regular_file(folder / (std::string(id) + ".json"), error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no such record: " + std::string(id));
    return folder / (std::string(id) + ".json");
}

std::string xdraft::model::now_text(void) // xstyle: ignore CPP-SINGLE-STATEMENT (the format helper is private to this file)
{
    return time_text("%Y-%m-%dT%H:%M:%S");
}

std::string xdraft::model::add_record(const std::filesystem::path& folder, xdraft::model::Value record)
{
    const std::string date = time_text("%Y%m%d-%H%M%S");
    std::error_code error;

    // The number keeps the order of the records of one second
    for (std::size_t i = 0; i < SAME_SECOND_LIMIT; ++i) {
        const std::string number = std::to_string(i);
        const std::string id = date + "-" + std::string(2 - std::min<std::size_t>(number.size(), 2), '0') + number;
        const std::filesystem::path file = folder / (id + ".json");
        if (std::filesystem::exists(file, error)) continue;
        record["id"] = id;
        x::app::write_file(file, record.dump(2) + "\n", x::app::Access::Shared);
        return id;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "too many records in one second: " + folder.string());
}

std::vector<std::string> xdraft::model::record_ids(const std::filesystem::path& folder)
{
    std::vector<std::string> ids;
    std::error_code error;

    for (std::filesystem::directory_iterator it(folder, error); !error && it != std::filesystem::directory_iterator(); it.increment(error))
        if (it->path().extension() == ".json") ids.push_back(it->path().stem().string());
    std::ranges::sort(ids);
    return ids;
}

xdraft::model::Value xdraft::model::read_record(const std::filesystem::path& folder, std::string_view id)
{
    const std::string text = x::app::read_file(record_file(folder, id)).value_or("");
    xdraft::model::Value record = xdraft::model::Value::parse(text, nullptr, false);

    if (!record.is_object())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "not a JSON object: " + std::string(id));
    record["id"] = std::string(id); // the name of the file is the id
    return record;
}

void xdraft::model::remove_record(const std::filesystem::path& folder, std::string_view id)
{
    std::error_code error;

    if (!std::filesystem::remove(record_file(folder, id), error) || error)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "can't remove the record: " + std::string(id));
}
