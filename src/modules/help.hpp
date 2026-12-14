#pragma once

#include <iostream>
#include <stdexcept>

#include "tools/json.hpp"
namespace check {
    void help(json& text) {
        if (!text.is_array())
            throw std::runtime_error("");
        text.push_back(
            "-h, --help         show help text");
        text.push_back(
            "-h, --help         show help text");
        std::string h =
            R"(check help text
    [-h | --help]                   show help text
    [-f | --flie <input.json>]      use file mode
    [-c | --command <json>]         use command mode
    [-s | --shell]                  use shell mode
)";
    }
} // namespace check