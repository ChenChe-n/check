#pragma once

#include "tools/json.hpp"

namespace check::platform {
    /// @brief 列出当前图形会话中的显示器。
    [[nodiscard]] json displays();

    /// @brief 列出当前图形会话中的顶层窗口。
    [[nodiscard]] json windows();
} // namespace check::platform
