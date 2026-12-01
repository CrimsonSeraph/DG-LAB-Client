// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// BEGIN_FIELD_MAP / FIELD / END_FIELD_MAP 的唯一出处。宏不随模块导出，所以：
//   * 模块单元在自己的 GMF 里 include 本文件（GMF 允许 #include，宏在模块 purview 里依然可见）；
//   * 需要这些宏的未迁移代码同样 #include 本文件。
// 本文件刻意不加任何 #include：宏体用到的 nlohmann::json 与 std::runtime_error 由使用方准备，
// 这样它才能被模块的 GMF 安全 include（GMF 内不允许出现 import）。
#define BEGIN_FIELD_MAP(Class) \
    template<>                 \
    struct FieldMap<Class> {   \
        using T = Class;       \
        static void set(T& obj, const std::string& name, const nlohmann::json& val) {

#define FIELD(Class, Type, Name)    \
    if (name == #Name) {            \
        obj.Name = val.get<Type>(); \
        return;                     \
    }

#define END_FIELD_MAP()                                 \
    throw std::runtime_error("Unknown field: " + name); \
    }                                                   \
    }                                                   \
    ;
