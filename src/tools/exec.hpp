#pragma once

#include <cctype>
#include <charconv>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "modules/help.hpp"
#include "platform/system.hpp"
#include "tools/json.hpp"

namespace check {
    namespace detail {
        inline std::string lowercase(std::string value) {
            for (char& character : value) {
                const auto ch = static_cast<unsigned char>(character);
                character     = static_cast<char>(std::tolower(ch));
            }
            return value;
        }

        inline bool contains_case_insensitive(const std::string& text, const std::string& query) {
            return lowercase(text).find(lowercase(query)) != std::string::npos;
        }

        inline int parse_dimension(std::string_view text) {
            int value               = 0;
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (error != std::errc{} || end != text.data() + text.size() || value <= 0) {
                throw std::invalid_argument("resolution dimensions must be positive integers");
            }
            return value;
        }

        inline std::pair<int, int> parse_resolution(const json& value) {
            if (value.is_array() && value.size() == 2 &&
                value[0].is_number_integer() && value[1].is_number_integer()) {
                const int width  = value[0].get<int>();
                const int height = value[1].get<int>();
                if (width <= 0 || height <= 0) {
                    throw std::invalid_argument("resolution dimensions must be positive integers");
                }
                return {width, height};
            }
            if (value.is_string()) {
                const std::string text      = value.get<std::string>();
                const auto        separator = text.find_first_of("xX");
                if (separator != std::string::npos) {
                    return {parse_dimension(std::string_view(text).substr(0, separator)),
                            parse_dimension(std::string_view(text).substr(separator + 1))};
                }
            }
            throw std::invalid_argument("resolution must be [width,height] or 'WIDTHxHEIGHT'");
        }

        inline void validate_filters(const json& filters) {
            for (auto it = filters.begin(); it != filters.end(); ++it) {
                const auto& key   = it.key();
                const auto& value = it.value();
                if (key == "resolution") {
                    static_cast<void>(parse_resolution(value));
                } else if (key == "width" || key == "height" || key == "pid") {
                    if (!value.is_number_integer()) {
                        throw std::invalid_argument(key + " filter must be an integer");
                    }
                } else if (key == "display" || key == "display_id" || key == "monitor" || key == "title" ||
                           key == "program" || key == "program_path" || key == "program_address" || key == "executable" || key == "exe" || key == "path" ||
                           key == "address") {
                    if (!value.is_string()) {
                        throw std::invalid_argument(key + " filter must be a string");
                    }
                } else if (key == "id") {
                    if (!value.is_string() && !value.is_number_integer()) {
                        throw std::invalid_argument("id filter must be a string or integer");
                    }
                } else {
                    throw std::invalid_argument("unsupported search filter: " + key);
                }
            }
        }

        inline bool matches_window(const json& window, const json& filters) {
            for (auto it = filters.begin(); it != filters.end(); ++it) {
                const auto& key   = it.key();
                const auto& value = it.value();
                if (key == "resolution") {
                    const auto [width, height] = parse_resolution(value);
                    if (window["width"] != width || window["height"] != height)
                        return false;
                } else if (key == "width" || key == "height" || key == "pid") {
                    if (!window.contains(key) || window[key] != value)
                        return false;
                } else if (key == "display" || key == "display_id" || key == "monitor") {
                    if (!contains_case_insensitive(window.value("display_id", ""), value.get<std::string>()))
                        return false;
                } else if (key == "title") {
                    if (!contains_case_insensitive(window.value("title", ""), value.get<std::string>()))
                        return false;
                } else if (key == "program" || key == "program_path" || key == "program_address" || key == "executable" || key == "exe" || key == "path" || key == "address") {
                    if (!contains_case_insensitive(window.value("program_path", ""), value.get<std::string>()))
                        return false;
                } else if (key == "id") {
                    const std::string id = value.is_string() ? value.get<std::string>() : value.dump();
                    if (!contains_case_insensitive(window.value("id", ""), id))
                        return false;
                }
            }
            return true;
        }

        inline json search_windows(const json& filters) {
            validate_filters(filters);
            const json all_windows = platform::windows();
            json       matches     = json::array();
            for (const auto& window : all_windows) {
                if (matches_window(window, filters))
                    matches.push_back(window);
            }
            return matches;
        }
    } // namespace detail

    /// @brief 分发一组 JSON 操作并返回逐项执行结果。
    /// @param commands 操作数组，每个元素必须是仅含一个操作名的对象。
    /// @return 与输入顺序一致的操作结果数组。
    /// @throws std::invalid_argument 顶层输入不是 JSON 数组。
    [[nodiscard]] inline json exec(const json& commands) {
        if (!commands.is_array()) {
            throw std::invalid_argument("input must be a JSON array");
        }

        json results = json::array();
        for (const auto& command : commands) {
            if (!command.is_object() || command.size() != 1) {
                results.push_back({{"ok", false}, {"error", "each command must be an object with exactly one operation"}});
                continue;
            }

            const auto         operation = command.begin();
            const std::string& name      = operation.key();
            const json&        arguments = operation.value();
            json               detail    = json::object();
            try {
                if (!arguments.is_object()) {
                    throw std::invalid_argument("operation arguments must be an object");
                }
                if (name == "help") {
                    detail["ok"]   = true;
                    detail["data"] = help();
                } else if (name == "display") {
                    if (!arguments.empty())
                        throw std::invalid_argument("display takes no arguments");
                    detail["ok"]   = true;
                    detail["data"] = platform::displays();
                } else if (name == "window") {
                    if (arguments.size() != 1 || !arguments.begin().value().is_object()) {
                        throw std::invalid_argument("window expects {\"list\":{}} or {\"search\":{...}}");
                    }
                    const auto action = arguments.begin();
                    if (action.key() == "list" && action.value().empty()) {
                        detail["ok"]   = true;
                        detail["data"] = platform::windows();
                    } else if (action.key() == "search") {
                        detail["ok"]   = true;
                        detail["data"] = detail::search_windows(action.value());
                    } else {
                        throw std::invalid_argument("unknown window action: " + action.key());
                    }
                } else {
                    throw std::invalid_argument("unknown operation");
                }
            } catch (const std::exception& error) {
                detail["ok"]    = false;
                detail["error"] = error.what();
            }

            json result  = json::object();
            result[name] = std::move(detail);
            results.push_back(std::move(result));
        }
        return results;
    }
} // namespace check
