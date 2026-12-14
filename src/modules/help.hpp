#pragma once

#include "tools/json.hpp"

namespace check {
    /// @brief 生成命令行帮助信息。
    [[nodiscard]] inline json help() {
        return json::array({
            "Usage: check <mode>",
            "  -h, --help                 Show this help text",
            "  -c, --command <json>       Execute a JSON command array",
            "  -f, --file <input.json>    Read a JSON command array from a file",
            "  -s, --shell                Read JSON command arrays from stdin, one per line",
            "",
            "Example: [{\"help\":{}},{\"MoveMouse\":{\"xy\":[100,100]}}]"
        });
    }
} // namespace check
