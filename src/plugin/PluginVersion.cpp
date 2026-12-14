// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "PluginVersion.h"
#include "PathFinder.h"

#include <cctype>

namespace {

    // 版本号前两段
    struct VersionParts {
        int major = -1;
        int minor = -1;
    };

    /// @brief 解析版本号的前两段（major.minor），其余部分忽略
    /// @param text 版本文本
    /// @param out 解析结果
    /// @return 解析成功返回 true
    bool parse_version(const char* text, VersionParts* out) {
        if (text == nullptr || out == nullptr) {
            return false;
        }
        const char* cursor = text;
        if (!std::isdigit(static_cast<unsigned char>(*cursor))) {
            return false;
        }
        int major = 0;
        while (std::isdigit(static_cast<unsigned char>(*cursor))) {
            major = major * 10 + (*cursor - '0');
            ++cursor;
        }
        if (*cursor != '.') {
            return false;
        }
        ++cursor;
        if (!std::isdigit(static_cast<unsigned char>(*cursor))) {
            return false;
        }
        int minor = 0;
        while (std::isdigit(static_cast<unsigned char>(*cursor))) {
            minor = minor * 10 + (*cursor - '0');
            ++cursor;
        }
        if (*cursor != '\0' && *cursor != '.') {
            return false;
        }
        out->major = major;
        out->minor = minor;
        return true;
    }

} // namespace

extern "C" {

int dglab_version_compatible(const char* host, const char* required) {
    VersionParts host_parts;
    VersionParts required_parts;
    if (!parse_version(host, &host_parts) || !parse_version(required, &required_parts)) {
        return 0;
    }
    return host_parts.major == required_parts.major && host_parts.minor >= required_parts.minor ? 1 : 0;
}

int dglab_sdk_satisfies(const char* required) {
    return dglab_version_compatible(DGLAB_SDK_VERSION, required);
}

} // extern "C"
