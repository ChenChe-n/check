#pragma once

#include <stdexcept>
#include <string>
#include <utility>

#include "modules/help.hpp"
#include "tools/json.hpp"

namespace check {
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
                json error = json::object();
                error["error"] = "each command must be an object with exactly one operation";
                results.push_back(std::move(error));
                continue;
            }

            const auto operation = command.begin();
            const std::string& name = operation.key();
            const json& arguments = operation.value();
            json result = json::object();
            json detail = json::object();

            if (!arguments.is_object()) {
                detail["ok"] = false;
                detail["error"] = "operation arguments must be an object";
            } else if (name == "help") {
                detail["ok"] = true;
                detail["data"] = help();
            } else {
                detail["ok"] = false;
                detail["error"] = "unknown operation";
            }

            result[name] = std::move(detail);
            results.push_back(std::move(result));
        }
        return results;
    }
} // namespace check
