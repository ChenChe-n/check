#pragma once

#include "tools/json.hpp"

namespace check {
    /// @brief 生成命令行和 JSON 操作帮助信息。
    [[nodiscard]] inline json help() {
        return json::array({"Usage: check <mode>",
                            "  -h, --help                 Show this help text",
                            "  -c, --command <json>       Execute a JSON command array",
                            "  -f, --file <input.json>    Read a JSON command array from a file",
                            "  -s, --shell                Read JSON command arrays from stdin, one per line",
                            "",
                            "JSON operations:",
                            "  {\"display\":{}}",
                            "  {\"window\":{\"list\":{}}}",
                            "  {\"window\":{\"search\":{\"resolution\":[1920,1080],\"display\":\"DISPLAY1\",\"title\":\"editor\",\"program_path\":\"app.exe\"}}}",
                            "Search filters: resolution, width, height, display/display_id/monitor, title, program_path/program_address/program/path/address, id, pid"});
    }
} // namespace check
