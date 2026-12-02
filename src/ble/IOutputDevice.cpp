// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// IOutputDevice 是纯抽象接口（头文件里全是内联/纯虚），因此没有业务实现；
// 这个实现单元只承载 moc 生成的元对象（Q_OBJECT 的 staticMetaObject 等）。

module;

#include "ble/DglabBleHeaders.hpp"

#include "core/DglabCoreHeaders.hpp"
#include "core/DebugLog_macros.hpp"

// moc 生成的 metaobject 代码会 #include 这几个头：GMF 先包含，purview 里才是空操作
#include <QObject>
#include <QtCore/qmetatype.h>
#include <QtCore/qtmochelpers.h>
#include <QtCore/qxptype_traits.h>
#include <memory>

module Dglab.Ble:IOutputDevice;

// 分区单元对其它分区没有隐式可见性
import Dglab.Core;
import :IOutputDevice;

// moc -i 的原始输出：元对象定义（moc 不认识模块，由构建期 dglab_add_module_moc 生成）
#include "moc_IOutputDevice.inc"
