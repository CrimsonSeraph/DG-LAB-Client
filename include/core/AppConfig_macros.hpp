// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// BEGIN_FIELD_MAP / FIELD / END_FIELD_MAP 宏的唯一出处，宏不随模块导出
// 本文件无 #include，宏体用到的 nlohmann::json 与 std::runtime_error 由使用方准备
// 模块单元在自己的 GMF 里 include 本文件，未迁移代码直接 include 本文件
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
