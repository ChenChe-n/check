#pragma once

#include <iostream>

#include "tools/json.hpp"

namespace check {
    /// @brief 将 JSON 值以缩进格式写入标准输出。
    inline void print(const json& value) {
        std::cout << value.dump(2) << '\n';
    }
} // namespace check
