// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "ble/DglabBleHeaders.hpp"
#include "net/DglabNetHeaders.hpp"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QSet>
#include <QString>
#include <QTimer>

#include <functional>

import Dglab.Ble;
import Dglab.Net;

class AppBridge;
class QColor;
class DeviceController;
class HomeBridge;
class LogBridge;
class MarketBridge;
class NoticeBridge;
class ModuleBridge;
class RuleGraphBridge;
class ThemeManager;
class WaveBridge;
class QQuickItem;
class UpdateBridge;

// UiConnector - QML 与 C++ 的连接集中点
class UiConnector : public QObject {
    Q_OBJECT

public:
    UiConnector(AppBridge* app, HomeBridge* home, ThemeManager* theme, DeviceController* device,
        ModuleBridge* module, WaveBridge* wave, CoyoteBleController* ble, RuleGraphBridge* rule_graph,
        LogBridge* log, UpdateBridge* update, NoticeBridge* notice, MarketBridge* market,
        QObject* parent = nullptr);

    /// @brief 在 engine.load 之后调用，连接根对象下的全部交互控件
    /// @param root_object QML 根对象
    void attach(QObject* root_object);

    /// @brief 迷你窗对象（attach 之后可用，供托盘控制器绑定）
    /// @return 迷你窗指针，attach 之前为空
    QQuickWindow* mini_window() const { return mini_window_.data(); }

    /// @brief 弹出确认弹层，用户点确认后执行 on_accept；取消只关闭弹层
    /// @note 同一时刻只保留一个待确认动作：再次调用会覆盖上一次的回调
    void ask_confirm(const QString& title, const QString& message, bool danger,
        std::function<void()> on_accept);

protected:
    /// @brief 主窗口事件过滤器：把 Esc（取消）与 Enter（主操作）接到四个对话框上
    /// @note 确认弹层可见时只认 Esc = 取消、Enter = 确认，且不穿透到底下的编辑器
    /// @param watched 事件接收对象
    /// @param event 事件对象
    /// @return 拦截该事件返回 true
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    // 导航
    /// @brief 导航项点击：切到该项对应的页面
    void on_nav_button_clicked();

    /// @brief 插件卡请求打开详情：切到插件中心页并选中该插件
    /// @param plugin_key 插件键
    void on_plugin_detail_requested(const QString& plugin_key);

    /// @brief 「规则编辑器」入口：打开规则编辑器
    void on_rule_editor_clicked();

    /// @brief 规则编辑器关闭：关闭编辑器窗口
    void on_rule_editor_close_clicked();

    /// @brief 未保存改动弹层「保存并关闭」：写盘成功后才关闭编辑器
    void on_rule_discard_save_clicked();

    /// @brief 未保存改动弹层「放弃改动」：丢弃全部草稿后关闭编辑器
    void on_rule_discard_discard_clicked();

    /// @brief 未保存改动弹层「取消」：只收起弹层，草稿保留
    void on_rule_discard_cancel_clicked();

    /// @brief 编辑器「保存」：写盘全部有未保存改动的图
    void on_rule_save_clicked();

    /// @brief 编辑器「适应视图」：把整张规则图缩放到可视区域
    void on_rule_fit_view_clicked();

    // 通用确认弹层
    /// @brief 确认弹层「确认」：执行挂起的动作
    void on_confirm_accepted();

    /// @brief 确认弹层「取消」：丢弃挂起的动作
    void on_confirm_canceled();

    // 首页通道
    /// @brief 首页通道开关：切换该通道的启用状态
    void on_channel_toggle_clicked();

    // 首页看板：默认设备下拉
    /// @brief 首页看板默认设备下拉选中：按列表下标切换默认设备
    /// @param index 下拉项下标
    void on_home_default_device_activated(int index);

    // 配置：连接
    /// @brief 配置页「连接」：启动内置中转服务
    void on_config_connect_clicked();

    // 配置：网卡 IP 选择
    /// @brief 配置页「选择网卡地址」：打开局域网地址选择对话框
    void on_config_select_ip_clicked();

    /// @brief 网卡黑名单「添加」：把关键词输入框的内容加入黑名单
    void on_ip_blacklist_add_clicked();

    /// @brief 网卡黑名单「移除」：把关键词输入框的内容移出黑名单
    void on_ip_blacklist_remove_clicked();

    /// @brief 网卡白名单「添加」：把关键词输入框的内容加入白名单
    void on_ip_whitelist_add_clicked();

    /// @brief 网卡白名单「移除」：把关键词输入框的内容移出白名单
    void on_ip_whitelist_remove_clicked();

    /// @brief 地址候选行点击：把该地址记为待确认地址
    void on_ip_candidate_clicked();

    /// @brief 地址选择「自动」：恢复按名单自动选择局域网地址
    void on_ip_auto_clicked();

    /// @brief 地址选择「确定」：应用选中地址并关闭对话框
    void on_ip_select_confirm_clicked();

    /// @brief 地址选择「取消」：关闭对话框且不改动地址
    void on_ip_select_cancel_clicked();

    // 配置：主题
    /// @brief 配置页「选择主题」：打开主题预设对话框
    void on_theme_select_clicked();

    /// @brief 配置页「自定义主题」：打开自定义主/副色对话框
    void on_theme_custom_clicked();

    /// @brief 主题预设项点击：应用该预设主题
    void on_theme_preset_clicked();

    /// @brief 自定义主题「保存」：应用输入的主色与副色
    void on_custom_theme_save_clicked();

    /// @brief 自定义主题「主色」：打开取色对话框并定位到主色
    void on_custom_primary_clicked();

    /// @brief 自定义主题「副色」：打开取色对话框并定位到副色
    void on_custom_secondary_clicked();

    /// @brief 主色对话框「确定」：把选定颜色写入自定义主题主色
    void on_primary_color_accepted();

    /// @brief 副色对话框「确定」：把选定颜色写入自定义主题副色
    void on_secondary_color_accepted();

    // 自绘取色对话框：滑杆、HEX 输入与两个按钮（均经 colorDialogOwner 找回所属对话框）
    /// @brief 取色滑杆拖动：按三条滑杆的当前值刷新预览与 HEX 回显
    void on_color_dialog_slider_moved();

    /// @brief 取色 HEX 输入变化：按文本刷新颜色
    void on_color_dialog_hex_edited();

    /// @brief 取色 HEX 输入结束：把合法文本规范化
    void on_color_dialog_hex_finished();

    /// @brief 取色「确定」：把颜色写给目标属性并关闭对话框
    void on_color_dialog_confirm_clicked();

    /// @brief 取色「取消」：关闭对话框且不写入颜色
    void on_color_dialog_cancel_clicked();

    // 插件中心：统一查询周期
    /// @brief 插件中心「统一周期」应用：设置全部数值的查询周期
    void on_module_period_applied();

    // 插件中心：详情页选中插件变化时同步数值页签的模块标识
    /// @brief 插件详情选中项变化：同步数值页签的模块标识
    void on_plugin_detail_item_changed();

    // 插件卡规则入口：没有 plugin_<插件标识>.json 时新建，有则直接编辑；打开编辑器并切到该插件图
    /// @brief 插件卡「创建规则 / 编辑规则」：打开对应插件的规则图
    void on_plugin_rule_entry_clicked();

    // 波形库与编辑器
    /// @brief 「选择波形」：打开波形库对话框
    void on_wave_select_clicked();

    /// @brief 波形目标通道按钮：切换选择与指派的目标通道
    void on_wave_channel_clicked();

    /// @brief 「清除波形」：解除目标通道的波形指派
    void on_wave_clear_clicked();

    /// @brief 波形库「新建」：以空白草稿进入编辑器
    void on_wave_create_clicked();

    /// @brief 波形库条目点击：把该波形指派给目标通道并关闭对话框
    void on_wave_library_item_clicked();

    /// @brief 波形库「删除」：删除选中的波形
    void on_wave_delete_clicked();

    /// @brief 段落行点击：选中该段落
    void on_wave_section_clicked();

    /// @brief 「添加段落」：在草稿末尾追加一个段落
    void on_wave_add_section_clicked();

    /// @brief 「删除段落」：删除选中的段落
    void on_wave_remove_section_clicked();

    /// @brief 「应用段落参数」：把编辑器控件上的值写入选中段落
    void on_wave_apply_section_clicked();

    /// @brief 「应用原始帧」：用文本框里的帧文本替换草稿
    void on_wave_apply_raw_clicked();

    /// @brief 编辑器「保存」：把草稿保存到波形库
    void on_wave_save_clicked();

    /// @brief 编辑器「发送」：把草稿发送到按钮对应的通道
    void on_wave_send_clicked();

    /// @brief 编辑器「关闭」：关闭波形编辑器
    void on_wave_editor_close_clicked();

    /// @brief 波形库「关闭」：关闭波形库对话框
    void on_wave_select_close_clicked();

    // 波形导入导出
    /// @brief 「导入」：打开导入文件对话框
    void on_wave_import_clicked();

    /// @brief 「导出」：打开导出对话框
    void on_wave_export_clicked();

    /// @brief 导出「取消」：关闭导出对话框
    void on_wave_export_cancel_clicked();

    /// @brief 导出「确定」：校验当前导出选择，通过后打开保存对话框
    void on_wave_export_confirm_clicked();

    /// @brief 导出格式下拉选中：设置导出格式
    /// @param index 格式下标
    void on_wave_export_format_selected(int index);

    /// @brief 导出范围下拉选中：设置导出范围
    /// @param index 范围下标
    void on_wave_export_scope_selected(int index);

    /// @brief 导出保存对话框确认：按选中路径导出
    void on_wave_export_file_accepted();

    /// @brief 导入文件对话框确认：解析选中的导入文件
    void on_wave_import_file_accepted();

    /// @brief 导入遇到重名：预填建议名称并打开冲突弹窗
    /// @param count 冲突条数
    void on_wave_conflict_requested(int count);

    /// @brief 冲突弹窗「覆盖」：用导入件覆盖同名波形
    void on_wave_conflict_overwrite_clicked();

    /// @brief 冲突弹窗「重命名」：按输入框名称导入
    void on_wave_conflict_rename_clicked();

    /// @brief 冲突弹窗「跳过」：跳过重名条目
    void on_wave_conflict_skip_clicked();

    /// @brief 冲突弹窗「取消」：放弃待导入条目
    void on_wave_conflict_cancel_clicked();

    // 波形标签
    /// @brief 波形标签「编辑」：进入当前波形的标签编辑
    void on_wave_tag_edit_clicked();

    /// @brief 标签条目点击：勾选或取消该标签
    void on_wave_tag_toggle_clicked();

    /// @brief 标签弹窗「新建」：按输入框内容新建标签并勾选
    void on_wave_tag_create_clicked();

    /// @brief 标签弹窗「删除」：删除当前目标波形上的该标签
    void on_wave_tag_delete_clicked();

    /// @brief 标签弹窗关闭：结束标签编辑
    void on_wave_tag_dialog_close_clicked();

    /// @brief 标签分类标题点击：展开或收起该分类
    void on_wave_tag_category_header_clicked();

    /// @brief 分类「新建」：在输入的分类名下新建标签
    void on_wave_tag_category_create_clicked();

    /// @brief 分类「删除」：删除该自建分类
    void on_wave_tag_category_remove_clicked();

    /// @brief 「新分类」：按输入框内容新建分类
    void on_wave_tag_new_category_clicked();

    /// @brief 波形栏标题点击：展开或收起该波形的标签区
    void on_wave_tag_wave_header_clicked();

    // 波形库筛选：按标签过滤列表
    /// @brief 筛选标签 chip 点击：切换该标签的选中态
    void on_wave_filter_tag_clicked();

    /// @brief 筛选模式按钮：按 objectName 的 Or/And 后缀切换任一 / 全部命中
    void on_wave_filter_mode_clicked();

    /// @brief 「清除筛选」：清空全部筛选标签
    void on_wave_filter_clear_clicked();

    // 蓝牙直连（设备管理页）：扫描与强度增减
    /// @brief 「扫描」：发起一轮蓝牙扫描
    void on_ble_scan_clicked();

    /// @brief 蓝牙基座强度按钮：按按钮携带的通道调整强度
    void on_ble_strength_clicked();

    // 设备管理页：扫描结果行连接 / 断开、已连接链路行断开、默认设备、按设备通道上下限
    /// @brief 扫描结果行动作：连接或断开该设备
    void on_device_scan_action_clicked();

    /// @brief 已连接链路行「断开」：断开该设备
    void on_device_link_disconnect_clicked();

    /// @brief 设备管理页默认设备下拉选中：按列表下标切换默认设备
    /// @param index 下拉项下标
    void on_device_default_activated(int index);

    /// @brief 上下限编辑目标下拉选中：切换正在编辑的设备
    /// @param index 下拉项下标
    void on_device_limit_device_activated(int index);

    /// @brief 设备上下限数值编辑：把该数值写入当前编辑目标
    void on_device_limit_value_modified();

    /// @brief 通道上下限变化：按新值回填上下限输入框
    void on_device_limits_changed();

    // 设备管理页：通道级回退值（app.channels.<通道>，设备未单独设置时使用）
    /// @brief 通道级回退值编辑：把该数值写入对应通道的全局回退值
    void on_device_channel_fallback_modified();

    // 日志
    /// @brief 日志「导出」：打开日志导出对话框
    void on_log_export_clicked();

    /// @brief 日志「清空」：清空界面日志列表
    void on_log_clear_clicked();

    /// @brief 日志级别切换：设置界面日志过滤级别
    void on_log_level_changed();

    /// @brief 导出级别切换：设置手动导出级别
    void on_log_export_level_changed();

    /// @brief 导出范围切换：设置手动导出范围
    void on_log_export_range_changed();

    /// @brief 导出目录应用：按输入框内容设置手动导出目录
    void on_log_export_dir_applied();

    /// @brief 日志列表滚动结束：按是否贴底更新自动跟随
    void on_log_list_movement_ended();

    /// @brief 日志列表内容变化：维护贴底跟随
    void on_log_messages_changed();

    /// @brief 日志「刷新」：按当前级别重新过滤日志列表
    void on_log_refresh_clicked();

    // 动态内容变化后重扫热区
    /// @brief 被监听的列表子项变化：重新扫描其中的交互热区
    void on_tracked_children_changed();

    // 软件更新
    /// @brief 「检查更新」：发起一次手动检查
    void on_check_update_clicked();

    /// @brief 关于面板「检查更新」：发起一次手动检查
    void on_panel_check_update_clicked();

    /// @brief 「下载更新」：开始下载更新包
    void on_update_download_clicked();

    /// @brief 「应用更新」：二次确认后重启并安装
    void on_update_apply_clicked();

    /// @brief 「打开发布页」：在系统浏览器打开发布页面
    void on_update_open_release_clicked();

    /// @brief 更新对话框关闭：关闭更新对话框
    void on_update_dialog_close_clicked();

    /// @brief NoticeBridge 请求展示版本注意事项（主窗口显示后延迟触发）
    void on_notice_requested();

    /// @brief 版本注意事项「我知道了」：写入 user.json 的 app.notice_acknowledged 后关闭
    void on_notice_confirm_clicked();

    // 迷你窗
    /// @brief 首页「迷你窗」：打开迷你窗
    void on_home_mini_window_clicked();

    /// @brief 迷你窗「锁定」：切换锁定状态
    void on_mini_window_lock_clicked();

    /// @brief 迷你窗「关闭」：隐藏迷你窗
    void on_mini_window_close_clicked();

    /// @brief 迷你窗位置或尺寸变化：延迟合并保存
    void on_mini_window_geometry_changed();

    /// @brief 迷你窗透明度滑杆拖动：更新透明度
    void on_mini_window_opacity_moved();

    /// @brief 迷你窗大小档位按钮：切换大小档位
    void on_mini_window_size_clicked();

    /// @brief 迷你窗显示状态变化：按可见性启停波形滚动
    void on_mini_window_visibility_changed();

    /// @brief 迷你窗波形滚动复位：游标回到起点
    void on_mini_window_wave_reset();

    /// @brief 迷你窗波形推进一帧：把最近若干帧推给首页面板
    void on_mini_window_wave_advanced();

    // 插件市场
    /// @brief 插件市场「刷新」：重新拉取清单
    void on_market_refresh_clicked();

    /// @brief 市场卡片动作按钮：按插件标识安装或更新
    void on_market_action_clicked();

private:
    /// @brief 把根对象下指定控件的点击接到槽
    /// @param root_object QML 根对象
    /// @param object_name 控件 objectName
    /// @param slot 槽名
    void connect_clicked(QObject* root_object, const char* object_name, const char* slot);

    /// @brief 打开对话框
    /// @param object_name 对话框 objectName
    void open_dialog(const char* object_name);

    /// @brief 关闭对话框
    /// @param object_name 对话框 objectName
    void close_dialog(const char* object_name);

    /// @param object_name 控件 objectName
    /// @return 可见返回 true
    /// @brief 对话框是否处于可见状态（键位过滤器只在可见时生效）
    bool dialog_visible(const char* object_name) const;

    /// @param root_object QML 根对象
    /// @param owner_name 列表控件 objectName
    /// @param item_name 热区 objectName
    /// @param slot 槽名
    /// @brief 监听列表 contentItem 或布局项，并连接其中名为 item_name 的热区
    void watch_items(QObject* root_object, const char* owner_name, const QString& item_name, const char* slot);

    /// @brief 扫描父项下的子项并连接其中名为 item_name 的热区
    /// @param parent 父项
    /// @param item_name 热区 objectName
    /// @param slot 槽名
    void scan_dynamic_items(QQuickItem* parent, const QString& item_name, const char* slot);

    /// @brief 按 objectName 在根对象下查找控件
    /// @param object_name 控件 objectName
    /// @return 控件指针，未找到返回空
    QObject* find(const char* object_name) const;

    /// @brief 取根对象所在 QML 上下文里的上下文属性对象（如注入的 eventBridge）
    /// @param name 上下文属性名
    /// @return 对象指针，取不到时返回空
    QObject* context_object(const char* name) const;

    /// @brief 把选中地址写入地址栏并走既有地址更新路径（二维码载荷随之刷新）
    /// @param ip 选中的地址
    void apply_selected_ip(const QString& ip);

    /// @brief 按关键词输入框的内容增删名单（空关键词给出提示）
    /// @param field_name 关键词输入框 objectName
    /// @param whitelist 为 true 时操作白名单，否则操作黑名单
    void add_keyword_from_field(const char* field_name, bool whitelist);

    /// @brief 定位迷你窗并恢复上次保存的位置（越界时夹回可见区域）
    /// @param root_object QML 根对象
    void setup_mini_window(QObject* root_object);

    /// @brief 把迷你窗当前位置、尺寸、透明度与大小档位写回配置
    void save_mini_window_state();

    /// @brief 把滚动波形游标处的最近若干帧推给 HomeBridge
    void apply_mini_window_wave();

    /// @brief 按当前选中的设备回填四条上下限（无在线设备时回填通道回退值并标注「默认」）
    void refresh_device_limits_fields();

    /// @brief 刷新插件卡「创建规则 / 编辑规则」状态：把已有规则图文件的插件标识推给插件中心页
    /// @note 触发点：加载插件列表、启用 / 停用插件（ModuleBridge::dataChanged）、保存规则（RuleGraphBridge::pluginGraphsChanged）
    void refresh_plugin_rule_entries();

    /// @brief 上下限编辑目标列表：在线输出设备 + 已记忆设备（app.devices 里出现过、且不是纯输入设备的 MAC）
    /// @return 列表项含 address / name / label / online，离线项名称带「离线」
    QVariantList limit_targets() const;

    /// @brief 打开系统文件对话框（保存对话框先写入建议文件名）
    /// @param object_name 文件对话框 objectName
    /// @param suggested_path 建议文件路径（为空时不写入）
    void open_file_dialog(const char* object_name, const QString& suggested_path);

    /// @brief 翻转波形设置页上的展开集合（纯视图状态：集合声明在 QML 页面上，C++ 只调页面函数翻转一项）
    /// @param property_name 页面上的集合名（expandedCategories / expandedWaves）
    /// @param name_property 点击项上携带名称的属性名（categoryName / waveName）
    void toggle_view_expansion(const char* property_name, const char* name_property);


    /// @brief 绑定自绘取色对话框：三条滑杆、HEX 输入与确定 / 取消的交互都在这里连接
    /// @param dialog 取色对话框
    void bind_color_dialog(QObject* dialog);

    /// @brief 取回控件所属的取色对话框（绑定控件时记在 colorDialogOwner 上）
    /// @param control 绑定在对话框内的控件
    /// @return 所属对话框，未绑定返回空
    QObject* color_dialog_of(QObject* control) const;

    /// @brief 打开自绘取色对话框，初始值取目标属性上的当前颜色
    /// @param dialog_object_name 取色对话框 objectName
    /// @param target_property 自定义主题对话框上的颜色属性（customPrimary / customSecondary）
    void open_color_dialog(const char* dialog_object_name, const char* target_property);

    /// @brief 把颜色写入取色对话框：预览、HEX 回显与三条滑杆同步
    /// @param dialog 取色对话框
    /// @param color 要显示的颜色
    /// @param update_hex_field 为 false 时保留输入框文本（用户正在输入 HEX）
    void set_color_dialog_color(QObject* dialog, const QColor& color, bool update_hex_field);

    /// @brief 由三条滑杆的当前值重算颜色并刷新预览与 HEX 回显
    /// @param dialog 取色对话框
    void sync_color_dialog_from_hsv(QObject* dialog);

    /// @brief 由 HEX 文本更新颜色，格式非法时只写错误提示
    /// @param dialog 取色对话框
    /// @param text HEX 文本
    void sync_color_dialog_from_hex(QObject* dialog, const QString& text);

    /// @brief 编辑结束把合法的 HEX 文本规范化成 #RRGGBB
    /// @param dialog 取色对话框
    void normalize_color_dialog_hex(QObject* dialog);

    struct ItemWatch {
        QQuickItem* owner = nullptr;
        QString item_name;
        const char* slot = nullptr;
    };

    AppBridge* app_ = nullptr;
    HomeBridge* home_ = nullptr;
    ThemeManager* theme_ = nullptr;
    DeviceController* device_ = nullptr;
    ModuleBridge* module_ = nullptr;
    WaveBridge* wave_ = nullptr;
    CoyoteBleController* ble_ = nullptr;
    IpSelector* ip_selector_ = nullptr; ///< 局域网地址选择器（device.ipSelector）
    RuleGraphBridge* rule_graph_ = nullptr;
    LogBridge* log_ = nullptr;
    QPointer<QObject> root_;
    QPointer<QObject> confirm_dialog_;       ///< 通用确认弹层
    std::function<void()> confirm_callback_; ///< 确认后要执行的动作（取消即丢弃）
    QPointer<QObject> log_list_;             ///< 日志列表（贴底跟随在此维护）
    qreal log_scroll_y_ = 0.0;               ///< 用户滚动停留时的 contentY
    QString wave_last_error_;                ///< 上一次已反馈过的波形错误（避免重复 Toast）
    QPointer<QQuickWindow> mini_window_;     ///< 迷你窗（QML 侧 MiniWindow.qml）
    QTimer mini_window_save_timer_;          ///< 迷你窗状态保存的延迟合并计时器
    QTimer mini_window_wave_timer_;          ///< 迷你窗波形滚动计时器（100 ms，与波形帧同拍）
    qint64 mini_window_wave_cursor_ = 0;     ///< 波形滚动游标（帧序号，循环播放）
    QString limits_device_;                  ///< 设备管理页正在编辑上下限的设备 MAC（空串表示通道回退值）
    QList<ItemWatch> watches_;
    QSet<QObject*> connected_items_;
    UpdateBridge* update_ = nullptr;
    NoticeBridge* notice_ = nullptr;
    MarketBridge* market_ = nullptr;
};
