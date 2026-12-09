// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "RuleGraph.h"

#include <QObject>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include <map>
#include <set>
#include <vector>

class DeviceController;

// RuleGraphBridge - 规则可视化编辑器桥接（QML 上下文属性 ruleGraph）
// 全部在本类完成；QML 只调用 Q_INVOKABLE 并绑定属性
class RuleGraphBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList nodes READ nodes NOTIFY graphChanged)
    Q_PROPERTY(QVariantList edges READ edges NOTIFY graphChanged)
    Q_PROPERTY(QVariantList ruleFiles READ rule_files NOTIFY ruleFilesChanged)
    Q_PROPERTY(QString currentRuleFile READ current_rule_file NOTIFY graphChanged)
    Q_PROPERTY(QVariantList moduleValues READ module_values NOTIFY moduleValuesChanged)
    Q_PROPERTY(int selectedNodeId READ selected_node_id NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap selectedNode READ selected_node NOTIFY selectionChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(QStringList dirtyGraphs READ dirty_graphs NOTIFY dirtyChanged)
    Q_PROPERTY(QVariantList pluginGraphs READ plugin_graphs NOTIFY pluginGraphsChanged)
    Q_PROPERTY(QString currentGraphPlugin READ current_graph_plugin NOTIFY graphChanged)
    Q_PROPERTY(QVariantList outputReferences READ output_references NOTIFY graphChanged)
    Q_PROPERTY(QVariantList channelDeviceOptions READ channel_device_options NOTIFY channelDeviceOptionsChanged)

public:
    /// @brief 构造规则编辑器桥接
    /// @param parent 父对象
    explicit RuleGraphBridge(QObject* parent = nullptr);

    /// @brief 初始化：载入当前规则文件对应的规则图
    void initialize();

    /// @brief 注入设备控制器（通道节点的目标设备下拉与「跟随默认设备」解析都取自它）
    /// @param device 设备控制器，可为空
    void attach_device(DeviceController* device);

    /// @brief 当前图的节点列表
    /// @return 每个节点一项的变体列表
    QVariantList nodes() const;
    /// @brief 当前图的连线列表
    /// @return 每条连线一项的变体列表
    QVariantList edges() const;
    /// @brief 可选规则文件列表
    /// @return 规则文件名列表
    QVariantList rule_files() const;
    /// @brief 当前规则文件
    /// @return 文件名
    QString current_rule_file() const { return current_rule_file_; }
    /// @brief 可选模块数值（模块节点下拉的数据源）
    /// @return 每个数值一项（模块标识、数值标识与展示名）
    QVariantList module_values() const;
    /// @brief 选中节点 id
    /// @return 节点 id，未选中时为 0
    int selected_node_id() const { return selected_node_id_; }
    /// @brief 选中节点详情
    /// @return 节点字段映射，未选中时为空
    QVariantMap selected_node() const;
    /// @brief 是否存在未保存改动
    /// @return 存在返回 true
    bool dirty() const { return !dirty_graphs_.empty(); }
    /// @brief 有未保存改动的图标识
    /// @return 图标识列表，空串表示总规则图
    QStringList dirty_graphs() const;
    /// @brief 已存在磁盘上的插件规则图
    /// @return 每个插件图一项（插件标识与显示名）
    QVariantList plugin_graphs() const;
    /// @brief 当前图所属插件
    /// @return 插件标识，总规则图为空串
    QString current_graph_plugin() const { return current_graph_plugin_; }
    /// @brief 当前图引用到的外部插件输出
    /// @return 每项含 graph / label / plugin
    QVariantList output_references() const;
    /// @brief 通道节点目标设备下拉选项
    /// @return 选项列表，首项为跟随默认设备
    QVariantList channel_device_options() const;

    /// @brief 切换规则文件并载入对应规则图
    /// @param file_name 规则文件名
    Q_INVOKABLE void loadRuleFile(const QString& file_name);

    /// @brief 保存全部有未保存改动的图（总图 + 插件图），写盘失败的图保留草稿与脏标记
    /// @return 全部写盘成功返回 true
    Q_INVOKABLE bool save();

    /// @brief 丢弃全部草稿与脏标记，并按磁盘内容重新载入当前图（关闭编辑器时选「放弃改动」）
    Q_INVOKABLE void discardChanges();

    /// @brief 重新读取模块数值列表
    Q_INVOKABLE void refreshModuleValues();

    // 插件级规则图
    /// @brief 切换视图到某插件的规则图（切图只换视图，未保存的草稿留在内存，不读写磁盘）
    /// @param plugin_id 插件（模块）标识；空字符串表示回到总规则图
    Q_INVOKABLE void loadPluginGraph(const QString& plugin_id);

    /// @brief 当前图的依赖集合（rules / valueIds / channels / plugins / events），整图
    /// @return 依赖映射（rules / valueIds / channels / plugins / events）
    Q_INVOKABLE QVariantMap graphDependencies() const;

    /// @brief 当前图中某节点上游的依赖集合
    /// @param from_node_id 起点节点 id
    /// @return 依赖映射，只含上游可达项
    Q_INVOKABLE QVariantMap graphDependencies(int from_node_id) const;

    /// @brief 某插件输出节点被哪些图引用（显示文本，如 "总规则图"、"gsi 规则图"）
    /// @param plugin_id 插件（模块）标识
    /// @return 引用该插件输出的图的显示名列表
    Q_INVOKABLE QStringList outputReferrers(const QString& plugin_id) const;

    // 节点编辑
    /// @brief 在当前图添加规则节点
    /// @param x 节点世界坐标 X
    /// @param y 节点世界坐标 Y
    /// @return 新节点 id
    Q_INVOKABLE int addRuleNode(double x, double y);
    /// @brief 在当前图添加模块数值节点
    /// @param value_id 模块数值标识
    /// @param x 节点世界坐标 X
    /// @param y 节点世界坐标 Y
    /// @return 新节点 id
    Q_INVOKABLE int addModuleNode(const QString& value_id, double x, double y);
    /// @brief 在当前图添加运算节点
    /// @param op 运算符标识
    /// @param x 节点世界坐标 X
    /// @param y 节点世界坐标 Y
    /// @return 新节点 id
    Q_INVOKABLE int addOperatorNode(const QString& op, double x, double y);
    /// @brief 在当前图添加高级节点
    /// @param advanced 高级节点类型标识（如 abs / square）
    /// @param x 节点世界坐标 X
    /// @param y 节点世界坐标 Y
    /// @return 新节点 id
    Q_INVOKABLE int addAdvancedNode(const QString& advanced, double x, double y);
    /// @brief 在当前图添加通道节点
    /// @param channel 通道（"A"/"B"）
    /// @param x 节点世界坐标 X
    /// @param y 节点世界坐标 Y
    /// @return 新节点 id
    Q_INVOKABLE int addChannelNode(const QString& channel, double x, double y);

    /// @brief 在当前图（仅总规则图）添加插件输出节点
    /// @param plugin_id 插件（模块）标识
    /// @param x 节点世界坐标 X
    /// @param y 节点世界坐标 Y
    /// @return 节点 id；插件标识为空或当前图是插件规则图时返回 0，同一插件已有节点时返回该节点 id
    Q_INVOKABLE int addPluginOutputNode(const QString& plugin_id, double x, double y);

    /// @brief 移动节点
    /// @param id 节点 id
    /// @param x 节点世界坐标 X
    /// @param y 节点世界坐标 Y
    Q_INVOKABLE void moveNode(int id, double x, double y);
    /// @brief 删除节点及其连线
    /// @param id 节点 id
    Q_INVOKABLE void deleteNode(int id);
    /// @brief 选中节点
    /// @param id 节点 id（0 表示取消选中）
    Q_INVOKABLE void selectNode(int id);
    /// @brief 重命名规则节点
    /// @param id 节点 id
    /// @param name 新名称
    Q_INVOKABLE void renameRuleNode(int id, const QString& name);
    /// @brief 设置规则节点的模式
    /// @param id 节点 id
    /// @param mode 模式值
    Q_INVOKABLE void setRuleMode(int id, int mode);
    /// @brief 启用或停用规则节点
    /// @param id 节点 id
    /// @param enabled 是否启用
    Q_INVOKABLE void setRuleEnabled(int id, bool enabled);
    /// @brief 设置规则节点的表达式
    /// @param id 节点 id
    /// @param expression 表达式文本
    Q_INVOKABLE void setRuleExpression(int id, const QString& expression);

    /// @brief 通道节点目标设备下拉的当前下标
    /// @param target_device 节点的 targetDevice（空表示跟随默认设备）
    /// @return 在 channelDeviceOptions 中的下标，找不到返回 0（跟随默认设备）
    Q_INVOKABLE int channelDeviceIndex(const QString& target_device) const;

    /// @brief 按 channelDeviceOptions 下标设置通道节点的目标设备（0 = 跟随默认设备）
    /// @param node_id 节点 id
    /// @param index channelDeviceOptions 的下标
    Q_INVOKABLE void setChannelDeviceTargetByIndex(int node_id, int index);

    // 连线
    /// @brief 连接两个节点
    /// @param from 起点节点 id
    /// @param to 终点节点 id
    /// @param port 起点节点的输出端口序号
    Q_INVOKABLE void connectNodes(int from, int to, int port);
    /// @brief 删除连线
    /// @param edge_id 连线标识
    Q_INVOKABLE void deleteEdge(int edge_id);

    // 剪贴板
    /// @brief 把选中节点复制到剪贴板
    Q_INVOKABLE void copySelection();
    /// @brief 粘贴剪贴板里的节点
    /// @param offset_x 相对原位置的偏移 X
    /// @param offset_y 相对原位置的偏移 Y
    Q_INVOKABLE void pasteClipboard(double offset_x, double offset_y);

private:
    /// @brief 重建模块数值列表并广播
    void rebuild_module_values();

    /// @brief 标记当前图有未保存改动（脏标记按图粒度）
    void mark_dirty();

    /// @brief 切换当前图：当前图存入草稿，目标图优先取草稿，草稿没有再读盘（禁止写盘）
    /// @param plugin_id 插件（模块）标识；空表示总规则图
    void switch_graph(const QString& plugin_id);

    /// @brief 从磁盘载入某张图（打开编辑器与放弃改动时使用）
    /// @param plugin_id 插件（模块）标识；空表示总规则图
    /// @return 图内容，文件缺失或解析失败时为空图
    RuleGraph load_graph_from_disk(const QString& plugin_id) const;

    /// @brief 某张图待保存的内容：当前图取 graph_，其余取草稿
    /// @param plugin_id 插件（模块）标识；空表示总规则图
    /// @return 待保存的图
    RuleGraph pending_graph(const QString& plugin_id) const;

    /// @brief 图的显示名（总规则图 / <插件> 规则图）
    /// @param plugin_id 插件（模块）标识；空表示总规则图
    /// @return 显示名（总规则图 / <插件> 规则图）
    QString graph_label(const QString& plugin_id) const;

    /// @brief 把当前默认设备写进图（通道节点「跟随默认设备」的唯一入边判定用）
    void apply_default_device();

    /// @brief 通道节点的目标设备显示文本
    /// @param target_device 节点的 targetDevice（空表示跟随默认设备）
    /// @return 设备显示文本
    QString device_label_for(const QString& target_device) const;

    /// @brief 节点转成 QML 可读的字段映射
    /// @param node 节点
    /// @return 字段映射
    QVariantMap node_to_map(const GraphNode& node) const;
    /// @brief 输入端口在画布上的位置
    /// @param node 节点
    /// @param port 端口序号
    /// @return 端口位置
    QPointF input_port_position(const GraphNode& node, int port) const;
    /// @brief 输出端口在画布上的位置
    /// @param node 节点
    /// @return 端口位置
    QPointF output_port_position(const GraphNode& node) const;

    RuleGraph graph_;
    DeviceController* device_ = nullptr; ///< 设备控制器（设备目标列表与默认设备）
    QString current_rule_file_;
    QString current_graph_plugin_; ///< 当前图所属插件（空表示总规则图）
    QVariantList module_values_;

    std::map<QString, RuleGraph> drafts_; ///< 非当前图的草稿（图标识 → 图）；当前图以 graph_ 为准，切出时写入，切入时取出
    std::set<QString> dirty_graphs_;      ///< 有未保存改动的图标识（空字符串 = 总规则图）
    int selected_node_id_ = 0;
    std::vector<GraphNode> clipboard_;
    int rule_node_counter_ = 1;

signals:
    /// @brief 当前图的节点、连线或规则文件变化
    void graphChanged();
    /// @brief 可选规则文件列表变化
    void ruleFilesChanged();
    /// @brief 可选模块数值列表变化
    void moduleValuesChanged();
    /// @brief 选中节点变化
    void selectionChanged();
    /// @brief 未保存改动的图集合变化
    void dirtyChanged();
    /// @brief 插件规则图列表变化
    void pluginGraphsChanged();
    /// @brief 通道节点目标设备选项变化
    void channelDeviceOptionsChanged();
    /// @brief 状态提示文案
    /// @param message 提示内容
    void statusMessage(const QString& message);
};
