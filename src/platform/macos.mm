#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>

#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

#include "platform/system.hpp"

namespace check::platform {
namespace {
    std::string utf8(NSString* value) {
        if (value == nil) return {};
        const char* bytes = value.UTF8String;
        return bytes == nullptr ? std::string{} : std::string(bytes);
    }

    std::string display_id(CGDirectDisplayID identifier) {
        char buffer[24]{};
        std::snprintf(buffer, sizeof(buffer), "D%X", identifier);
        return buffer;
    }

    std::string display_for_rect(CGRect bounds) {
        const CGPoint center = CGPointMake(CGRectGetMidX(bounds), CGRectGetMidY(bounds));
        uint32_t count = 0;
        if (CGGetActiveDisplayList(0, nullptr, &count) != kCGErrorSuccess) return {};
        std::vector<CGDirectDisplayID> ids(count);
        if (CGGetActiveDisplayList(count, ids.data(), &count) != kCGErrorSuccess) return {};
        for (const auto id : ids) {
            if (CGRectContainsPoint(CGDisplayBounds(id), center)) return display_id(id);
        }
        return {};
    }
} // namespace

json displays() {
    uint32_t count = 0;
    if (CGGetActiveDisplayList(0, nullptr, &count) != kCGErrorSuccess) {
        throw std::runtime_error("failed to enumerate displays");
    }
    std::vector<CGDirectDisplayID> ids(count);
    if (CGGetActiveDisplayList(count, ids.data(), &count) != kCGErrorSuccess) {
        throw std::runtime_error("failed to enumerate displays");
    }

    json result = json::array();
    for (const auto id : ids) {
        const CGRect bounds = CGDisplayBounds(id);
        CGDisplayModeRef mode = CGDisplayCopyDisplayMode(id);
        const double rate = mode == nullptr ? 0.0 : CGDisplayModeGetRefreshRate(mode);
        if (mode != nullptr) CGDisplayModeRelease(mode);
        result.push_back({
            {"id", display_id(id)}, {"name", display_id(id)},
            {"x", static_cast<int>(CGRectGetMinX(bounds))},
            {"y", static_cast<int>(CGRectGetMinY(bounds))},
            {"width", static_cast<int>(CGDisplayPixelsWide(id))},
            {"height", static_cast<int>(CGDisplayPixelsHigh(id))},
            {"resolution", {static_cast<int>(CGDisplayPixelsWide(id)),
                             static_cast<int>(CGDisplayPixelsHigh(id))}},
            {"refresh_rate", rate}, {"primary", CGDisplayIsMain(id) != 0}
        });
    }
    return result;
}

json windows() {
    @autoreleasepool {
        CFArrayRef raw = CGWindowListCopyWindowInfo(
            kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements,
            kCGNullWindowID);
        if (raw == nullptr) throw std::runtime_error("failed to enumerate windows");
        json result = json::array();
        NSArray<NSDictionary*>* entries = (NSArray<NSDictionary*>*)raw;
        for (NSDictionary* entry in entries) {
            const NSInteger layer = [entry[(id)kCGWindowLayer] integerValue];
            if (layer != 0) continue;
            NSDictionary* rect_data = entry[(id)kCGWindowBounds];
            CGRect bounds{};
            if (rect_data == nil || !CGRectMakeWithDictionaryRepresentation(
                    (CFDictionaryRef)rect_data, &bounds)) continue;
            const int width = static_cast<int>(std::lround(CGRectGetWidth(bounds)));
            const int height = static_cast<int>(std::lround(CGRectGetHeight(bounds)));
            if (width <= 0 || height <= 0)
                continue;
            const pid_t pid = [entry[(id)kCGWindowOwnerPID] intValue];
            NSString* title = entry[(id)kCGWindowName];
            NSRunningApplication* application =
                [NSRunningApplication runningApplicationWithProcessIdentifier:pid];
            NSString* path = application.executableURL.path;
            result.push_back({
                {"id", std::to_string([entry[(id)kCGWindowNumber] unsignedIntValue])},
                {"title", utf8(title)}, {"width", width}, {"height", height},
                {"resolution", {width, height}},
                {"display_id", display_for_rect(bounds)},
                {"program_path", utf8(path)}, {"pid", pid}
            });
        }
        CFRelease(raw);
        return result;
    }
}
} // namespace check::platform
