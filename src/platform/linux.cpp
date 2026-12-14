#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

#include "platform/system.hpp"

namespace check::platform {
    namespace {
        using DisplayHandle = std::unique_ptr<Display, decltype(&XCloseDisplay)>;

        DisplayHandle open_display() {
            Display* display = XOpenDisplay(nullptr);
            if (display == nullptr) {
                throw std::runtime_error("cannot connect to X11; Wayland does not expose global window enumeration");
            }
            return DisplayHandle(display, XCloseDisplay);
        }

        std::string atom_name(Display* display, Atom atom) {
            char* name = XGetAtomName(display, atom);
            if (name == nullptr)
                return {};
            std::string result(name);
            XFree(name);
            return result;
        }

        json read_displays(Display* display) {
            json            result   = json::array();
            const Window    root     = DefaultRootWindow(display);
            int             count    = 0;
            XRRMonitorInfo* monitors = XRRGetMonitors(display, root, True, &count);
            if (monitors == nullptr)
                return result;

            XRRScreenResources* resources = XRRGetScreenResourcesCurrent(display, root);
            for (int i = 0; i < count; ++i) {
                const auto&       monitor = monitors[i];
                const std::string id      = atom_name(display, monitor.name);
                int               refresh = 0;
                if (resources != nullptr && monitor.noutput > 0) {
                    XRROutputInfo* output = XRRGetOutputInfo(display, resources, monitor.outputs[0]);
                    if (output != nullptr && output->crtc != None) {
                        XRRCrtcInfo* crtc = XRRGetCrtcInfo(display, resources, output->crtc);
                        if (crtc != nullptr) {
                            for (int mode_index = 0; mode_index < resources->nmode; ++mode_index) {
                                const auto& mode = resources->modes[mode_index];
                                if (mode.id == crtc->mode && mode.hTotal != 0 && mode.vTotal != 0) {
                                    refresh = static_cast<int>(mode.dotClock /
                                                                   (static_cast<double>(mode.hTotal) * mode.vTotal) +
                                                               0.5);
                                    break;
                                }
                            }
                            XRRFreeCrtcInfo(crtc);
                        }
                        XRRFreeOutputInfo(output);
                    } else if (output != nullptr) {
                        XRRFreeOutputInfo(output);
                    }
                }
                result.push_back({{"id", id}, {"name", id}, {"x", monitor.x}, {"y", monitor.y}, {"width", monitor.width}, {"height", monitor.height}, {"resolution", {monitor.width, monitor.height}}, {"refresh_rate", refresh}, {"primary", monitor.primary != False}});
            }
            if (resources != nullptr)
                XRRFreeScreenResources(resources);
            XRRFreeMonitors(monitors);
            return result;
        }

        std::string window_title(Display* display, Window window) {
            const Atom name_atom = XInternAtom(display, "_NET_WM_NAME", True);
            const Atom utf8_atom = XInternAtom(display, "UTF8_STRING", True);
            if (name_atom != None && utf8_atom != None) {
                Atom           actual_type{};
                int            actual_format{};
                unsigned long  count{};
                unsigned long  remaining{};
                unsigned char* value = nullptr;
                if (XGetWindowProperty(display, window, name_atom, 0, 4096, False, utf8_atom, &actual_type, &actual_format, &count, &remaining, &value) == Success && value != nullptr) {
                    std::string title(reinterpret_cast<char*>(value), count);
                    XFree(value);
                    return title;
                }
            }
            char* legacy = nullptr;
            if (XFetchName(display, window, &legacy) != 0 && legacy != nullptr) {
                std::string title(legacy);
                XFree(legacy);
                return title;
            }
            return {};
        }

        long window_pid(Display* display, Window window) {
            const Atom pid_atom = XInternAtom(display, "_NET_WM_PID", True);
            if (pid_atom == None)
                return 0;
            Atom           actual_type{};
            int            actual_format{};
            unsigned long  count{};
            unsigned long  remaining{};
            unsigned char* value  = nullptr;
            const int      status = XGetWindowProperty(display, window, pid_atom, 0, 1, False, XA_CARDINAL, &actual_type, &actual_format, &count, &remaining, &value);
            if (status != Success || value == nullptr || count == 0) {
                if (value != nullptr)
                    XFree(value);
                return 0;
            }
            const long pid = static_cast<long>(*reinterpret_cast<unsigned long*>(value));
            XFree(value);
            return pid;
        }

        std::string program_path(long pid) {
            if (pid <= 0)
                return {};
            std::error_code error;
            const auto      path = std::filesystem::read_symlink(
                std::filesystem::path("/proc") / std::to_string(pid) / "exe",
                error);
            return error ? std::string{} : path.string();
        }

        std::string display_for_window(const json& monitors, int x, int y, int width, int height) {
            const int center_x = x + width / 2;
            const int center_y = y + height / 2;
            for (const auto& monitor : monitors) {
                if (center_x >= monitor["x"].get<int>() &&
                    center_x < monitor["x"].get<int>() + monitor["width"].get<int>() &&
                    center_y >= monitor["y"].get<int>() &&
                    center_y < monitor["y"].get<int>() + monitor["height"].get<int>()) {
                    return monitor["id"].get<std::string>();
                }
            }
            return {};
        }
    } // namespace

    json displays() {
        auto display = open_display();
        return read_displays(display.get());
    }

    json windows() {
        auto         display      = open_display();
        const json   monitors     = read_displays(display.get());
        const Window root         = DefaultRootWindow(display.get());
        const Atom   client_list  = XInternAtom(display.get(), "_NET_CLIENT_LIST_STACKING", True);
        Window*      clients      = nullptr;
        unsigned int client_count = 0;
        if (client_list != None) {
            Atom           actual_type{};
            int            actual_format{};
            unsigned long  count{};
            unsigned long  remaining{};
            unsigned char* value = nullptr;
            if (XGetWindowProperty(display.get(), root, client_list, 0, 65536, False, XA_WINDOW, &actual_type, &actual_format, &count, &remaining, &value) == Success && value != nullptr) {
                clients      = reinterpret_cast<Window*>(value);
                client_count = static_cast<unsigned int>(count);
            }
        }
        if (clients == nullptr) {
            Window  returned_root{};
            Window  parent{};
            Window* children = nullptr;
            XQueryTree(display.get(), root, &returned_root, &parent, &children, &client_count);
            clients = children;
        }

        json result = json::array();
        for (unsigned int i = 0; i < client_count; ++i) {
            XWindowAttributes attributes{};
            if (!XGetWindowAttributes(display.get(), clients[i], &attributes))
                continue;
            int    x = 0;
            int    y = 0;
            Window child{};
            XTranslateCoordinates(display.get(), clients[i], root, 0, 0, &x, &y, &child);
            const int  width  = attributes.width;
            const int  height = attributes.height;
            const long pid    = window_pid(display.get(), clients[i]);
            result.push_back({{"id", std::to_string(static_cast<std::uint64_t>(clients[i]))},
                              {"title", window_title(display.get(), clients[i])},
                              {"width", width},
                              {"height", height},
                              {"resolution", {width, height}},
                              {"display_id", display_for_window(monitors, x, y, width, height)},
                              {"program_path", program_path(pid)},
                              {"pid", pid}});
        }
        if (clients != nullptr)
            XFree(clients);
        return result;
    }
} // namespace check::platform
