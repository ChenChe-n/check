#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

#include "platform/system.hpp"

namespace check::platform {
    namespace {
        std::string utf8(const wchar_t* text) {
            if (text == nullptr || *text == L'\0')
                return {};
            const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
            if (size <= 1)
                return {};
            std::string result(static_cast<std::size_t>(size), '\0');
            WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr, nullptr);
            result.pop_back();
            return result;
        }

        struct Monitor {
            std::string id;
            std::string name;
            int         x{};
            int         y{};
            int         width{};
            int         height{};
            int         refresh{};
            bool        primary{};
        };

        BOOL CALLBACK collect_monitor(HMONITOR handle, HDC, LPRECT, LPARAM data) {
            auto&          monitors = *reinterpret_cast<std::vector<Monitor>*>(data);
            MONITORINFOEXW info{};
            info.cbSize = sizeof(info);
            if (!GetMonitorInfoW(handle, &info))
                return TRUE;

            DEVMODEW mode{};
            mode.dmSize              = sizeof(mode);
            const bool      has_mode = EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) != FALSE;
            DISPLAY_DEVICEW device{};
            device.cb             = sizeof(device);
            const bool has_device = EnumDisplayDevicesW(info.szDevice, 0, &device, 0) != FALSE;
            monitors.push_back({utf8(info.szDevice), has_device ? utf8(device.DeviceString) : utf8(info.szDevice), info.rcMonitor.left, info.rcMonitor.top, info.rcMonitor.right - info.rcMonitor.left, info.rcMonitor.bottom - info.rcMonitor.top, has_mode ? static_cast<int>(mode.dmDisplayFrequency) : 0, (info.dwFlags & MONITORINFOF_PRIMARY) != 0});
            return TRUE;
        }

        std::vector<Monitor> enumerate_monitors() {
            std::vector<Monitor> monitors;
            EnumDisplayMonitors(nullptr, nullptr, collect_monitor, reinterpret_cast<LPARAM>(&monitors));
            return monitors;
        }

        std::string process_path(DWORD pid) {
            HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            if (process == nullptr)
                return {};
            std::array<wchar_t, 32768> buffer{};
            DWORD                      length = static_cast<DWORD>(buffer.size());
            const BOOL                 ok     = QueryFullProcessImageNameW(process, 0, buffer.data(), &length);
            CloseHandle(process);
            return ok ? utf8(buffer.data()) : std::string{};
        }

        struct WindowContext {
            json& result;
        };

        BOOL CALLBACK collect_window(HWND handle, LPARAM data) {
            if (!IsWindowVisible(handle))
                return TRUE;
            RECT bounds{};
            if (!GetWindowRect(handle, &bounds))
                return TRUE;
            const int width  = static_cast<int>(std::max(0L, bounds.right - bounds.left));
            const int height = static_cast<int>(std::max(0L, bounds.bottom - bounds.top));
            if (width == 0 || height == 0)
                return TRUE;

            const int    length = GetWindowTextLengthW(handle);
            std::wstring title(static_cast<std::size_t>(length) + 1, L'\0');
            const int    copied = GetWindowTextW(handle, title.data(), length + 1);
            title.resize(static_cast<std::size_t>(std::max(copied, 0)));

            DWORD pid = 0;
            GetWindowThreadProcessId(handle, &pid);
            const HMONITOR owner = MonitorFromWindow(handle, MONITOR_DEFAULTTONEAREST);
            MONITORINFOEXW monitor_info{};
            monitor_info.cbSize = sizeof(monitor_info);
            std::string display_id;
            if (GetMonitorInfoW(owner, &monitor_info))
                display_id = utf8(monitor_info.szDevice);

            auto& result = reinterpret_cast<WindowContext*>(data)->result;
            result.push_back({{"id", std::to_string(reinterpret_cast<std::uintptr_t>(handle))},
                              {"title", utf8(title.c_str())},
                              {"width", width},
                              {"height", height},
                              {"resolution", {width, height}},
                              {"display_id", display_id},
                              {"program_path", process_path(pid)},
                              {"pid", pid}});
            return TRUE;
        }
    } // namespace

    json displays() {
        json result = json::array();
        for (const auto& monitor : enumerate_monitors()) {
            result.push_back({{"id", monitor.id}, {"name", monitor.name}, {"x", monitor.x}, {"y", monitor.y}, {"width", monitor.width}, {"height", monitor.height}, {"resolution", {monitor.width, monitor.height}}, {"refresh_rate", monitor.refresh}, {"primary", monitor.primary}});
        }
        return result;
    }

    json windows() {
        json          result = json::array();
        WindowContext context{result};
        EnumWindows(collect_window, reinterpret_cast<LPARAM>(&context));
        return result;
    }
} // namespace check::platform
