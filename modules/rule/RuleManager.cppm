// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// RuleManager 分区的接口单元，含同分区的 RuleGraph / GraphNode / GraphDependency 声明

module;

#include "rule/DglabRuleHeaders.hpp"

export module Dglab.Rule:RuleManager;

// 分区单元对其它分区没有隐式可见性，用到的要显式 import
import :Rule;
// ConfigManager 在 Dglab.Core 里，声明用 std::shared_ptr<ConfigManager> 持有配置管理器
import Dglab.Core;

// 规则图模型与原分区 :RuleGraph 的声明整体并在这里：与 RuleManager 同属一个分区
export {
    // 规则图模型（可视化规则编辑器 + 规则数据层）
    enum class GraphNodeType {
        Rule,         ///< 规则节点：输入端口数量 = 表达式中的 {} 个数
        Module,       ///< 模块源节点：来自某个已启用模块的数值
        Operator,     ///< 基础运算节点：+ - * /
        Advanced,     ///< 高级节点：abs / square / sqrt / expression
        Channel,      ///< 通道输出节点（数据汇）：A / B，单输入端口，按目标设备下发
        PluginOutput, ///< 插件输出节点（只属于总规则图）：代表某插件规则图的最终输出，无输入
        DefaultOutput ///< 默认输出节点（只属于插件规则图）：本图唯一出口，单输入
    };

    /// @brief 节点类型转字符串标识
    /// @param type 节点类型
    /// @return 字符串标识
    QString graph_node_type_to_string(GraphNodeType type);
    /// @brief 字符串标识转节点类型
    /// @param text 字符串标识
    /// @return 节点类型
    GraphNodeType graph_node_type_from_string(const QString& text);

    /// @brief 总规则图的图标识
    /// @return 总规则图的图标识
    QString rule_graph_top_ref();

    /// @brief 插件规则图的图标识
    /// @param plugin_id 插件（模块）标识
    /// @return 插件规则图的图标识
    QString rule_graph_plugin_ref(const QString& plugin_id);

    /// @brief 判断图标识是否为总规则图
    /// @param ref 图标识
    /// @return 是总规则图返回 true
    bool rule_graph_ref_is_top(const QString& ref);

    /// @brief 取出图标识中的插件标识（总规则图返回空字符串）
    /// @param ref 图标识
    /// @return 插件标识；总规则图返回空字符串
    QString rule_graph_ref_plugin(const QString& ref);

    /// @brief 图标识的显示文本（"总规则图" / "<插件标识> 规则图"），用于引用文本与跳转
    /// @param ref 图标识
    /// @return 显示文本
    QString rule_graph_ref_display(const QString& ref);

    /// @brief 通道节点的目标设备解析状态（规则图求值与设备下发共用同一份判定）
    enum class ChannelTargetStatus {
        Ready,     ///< 解析到一台在线输出设备
        NoDefault, ///< 跟随默认设备，但当前没有默认设备
        Offline    ///< 指定了设备 MAC，但该设备不在在线输出设备列表中
    };

    /// @brief 通道节点的目标设备解析结果
    struct ChannelTargetResolution {
        QString mac;                                                 ///< 解析到的设备 MAC（未解析成功时为空）
        ChannelTargetStatus status = ChannelTargetStatus::NoDefault; ///< 解析状态
    };

    /// @brief 设备 MAC 归一（去首尾空白 + 大写，空字符串保持为空）
    /// @param mac 设备 MAC
    /// @return 归一化后的 MAC
    QString rule_graph_normalize_device(const QString& mac);

    /// @brief 通道节点的唯一入边作用域键（同一设备同一通道只允许一条入边）
    /// @param channel 通道（"A"/"B"）
    /// @param target_device 节点的 targetDevice（空表示跟随默认设备）
    /// @param default_device 当前默认设备 MAC（跟随默认设备时用它落成具体设备）
    /// @return 作用域键（"<通道>@<MAC>"；设备未知时按 "<通道>@default" 成组）
    QString rule_graph_channel_scope_key(const QString& channel, const QString& target_device,
        const QString& default_device);

    /// @brief 解析通道节点的目标设备（纯逻辑：跟随默认设备 / 指定 MAC / 离线 MAC）
    /// @param target_device 节点的 targetDevice（空表示跟随默认设备）
    /// @param default_device 当前默认设备 MAC（无默认设备时为空）
    /// @param online_devices 在线输出设备的 MAC 列表（大小写不敏感比较）
    /// @return 解析结果：Ready 带目标 MAC，NoDefault / Offline 的 mac 为空
    ChannelTargetResolution rule_graph_resolve_channel_target(const QString& target_device,
        const QString& default_device, const QStringList& online_devices);

    /// @brief 规则图依赖集合（启用级联：启动通道或图输出时其子规则/事件一并启用）
    struct GraphDependency {
        std::vector<std::string> rules;     ///< 上游可达的规则节点名（去重排序）
        std::vector<std::string> value_ids; ///< 上游可达的模块数值 ID（去重排序）
        std::vector<std::string> channels;  ///< 上游可达的通道（去重排序）
        std::vector<std::string> plugins;   ///< 图涉及的插件标识（去重排序）
        std::vector<std::string> events;    ///< 涉及插件声明的事件（"<插件标识>/<事件 ID>"，由 RuleManager 补齐）
    };

    struct GraphNode {
        int id = 0;
        GraphNodeType type = GraphNodeType::Rule;
        QString name;       ///< 显示名
        QString rule_name;  ///< Rule：规则名
        QString value_id;   ///< Module：数值 ID
        QString label;      ///< Module：数值显示名
        QString op;         ///< Operator：+ - * /
        QString advanced;   ///< Advanced：abs / square / sqrt / expression
        QString expression; ///< Rule：基础 valuePattern；Advanced：自定义表达式
        QString channel;    ///< Channel：A / B
        /// @brief Channel：目标设备 MAC；空字符串表示跟随默认设备（旧文件缺该字段时为空的缺省值）
        QString target_device;
        int mode = 1;        ///< Rule：模式 0-4
        bool enabled = true; ///< Rule：启用
        double x = 0.0;
        double y = 0.0;
        /// @brief 插件（模块）标识
        QString plugin_id;
        /// @brief 图标识列表（引用关系，见 rule_graph_*）
        QStringList references;
    };

    struct GraphEdge {
        int id = 0;
        int from = 0;
        int to = 0;
        int port = 0;
    };

    class RuleGraph {
    public:
        // 访问
        /// @brief 全部节点
        /// @return 节点列表
        const std::vector<GraphNode>& nodes() const { return nodes_; }
        /// @brief 全部连线
        /// @return 连线列表
        const std::vector<GraphEdge>& edges() const { return edges_; }

        /// @brief 所属插件标识（空字符串表示总规则图）
        /// @return 插件标识
        const QString& plugin_id() const { return plugin_id_; }

        /// @brief 设置所属插件标识
        /// @param plugin_id 插件（模块）标识，总规则图为空
        void set_plugin_id(const QString& plugin_id) { plugin_id_ = plugin_id; }

        /// @brief 按 id 取节点
        /// @param id 节点 id
        /// @return 节点指针；不存在时为 nullptr
        GraphNode* find_node(int id);
        /// @brief 按 id 取节点（只读）
        /// @param id 节点 id
        /// @return 节点指针；不存在时为 nullptr
        const GraphNode* find_node(int id) const;

        /// @brief 当前默认设备 MAC（通道节点「跟随默认设备」的唯一入边判定用）
        /// @return 默认设备 MAC；无默认设备时为空字符串
        const QString& default_device() const { return default_device_; }

        /// @brief 设置当前默认设备 MAC（归一为大写）
        /// @param mac 默认设备 MAC；无默认设备时传空
        void set_default_device(const QString& mac) { default_device_ = rule_graph_normalize_device(mac); }

        /// @brief 通道节点的唯一入边作用域键
        /// @param node_id 节点 id（非通道节点返回空）
        /// @return 作用域键；非通道节点返回空字符串
        QString channel_scope_key(int node_id) const;

        /// @brief 节点输入端口数量
        /// @param id 节点 id
        /// @return 输入端口数量
        int input_count(int id) const;
        /// @brief 输入端口显示名（占位符内容 / A / B / 输入）
        /// @param id 节点 id
        /// @param port 端口序号
        /// @return 端口显示名
        QString input_label(int id, int port) const;

        // 输出节点（数据层不变量：插件图恰好一个默认输出节点，不可手动新增/删除）
        /// @brief 默认输出节点 id
        /// @return 节点 id，图中没有默认输出节点返回 -1
        int default_output_node() const;

        /// @brief 确保插件图恰好一个默认输出节点（缺失则新增，重复则保留首个）
        /// @param plugin_id 插件标识（节点归属，为空时取图自身的插件标识）
        /// @return 默认输出节点 id
        int ensure_default_output(const QString& plugin_id);

        /// @brief 全部插件输出节点 id（总规则图里的插件入口）
        /// @return 节点 id 列表
        std::vector<int> plugin_output_nodes() const;

        /// @brief 默认输出节点的引用列表（被哪些图引用）
        /// @return 图标识列表
        QStringList output_references() const;

        /// @brief 重设默认输出节点的引用列表
        /// @param references 图标识列表
        void set_output_references(const QStringList& references);

        /// @brief 追加一条引用（已存在时不重复追加）
        /// @param reference 图标识
        void add_output_reference(const QString& reference);

        // 依赖集合（启用级联）
        /// @brief 从某节点向上游回溯的依赖集合
        /// @param from_node_id 起点节点 id；0 表示整图（优先以输出/通道节点为起点）
        /// @return 依赖集合，事件列表由 RuleManager 补齐
        GraphDependency dependencies(int from_node_id = 0) const;

        // 求值（多图求值：插件图默认输出 → 总图的插件输出节点）
        /// @brief 模块数值解析回调
        /// @param value_id 数值 ID
        /// @return 数值，尚未取到（无数据源）时返回空
        using ValueResolver = std::function<std::optional<int>(const QString& value_id)>;

        /// @brief 求值某节点的上游子图
        /// @param node_id 起点节点 id（输出节点或通道节点）；0 表示默认输出节点，总规则图退化为首个通道节点
        /// @param resolve 模块数值解析
        /// @param plugin_outputs 插件输出节点的取值（键为插件标识，由调用方先求值插件图）
        /// @return 求值结果；上游无水值、未连线或不可求值（如插件图里的插件输出节点）时返回空
        /// @note 规则节点按 Rule 的空值语义与模式钳位求值；运算/高级节点沿用 Math.floor 的取整口径
        std::optional<int> evaluate(int node_id, const ValueResolver& resolve,
            const std::map<QString, int>& plugin_outputs = {}) const;

        // 编辑
        /// @brief 新增节点（默认输出节点唯一：已存在时返回既有节点 id）
        /// @param node 节点定义
        /// @return 节点 id
        int add_node(const GraphNode& node);

        /// @brief 删除节点（默认输出节点不可删除）
        /// @param id 节点 id
        /// @return 删除成功返回 true
        bool remove_node(int id);

        /// @brief 更新节点位置
        /// @param id 节点 id
        /// @param x 横坐标
        /// @param y 纵坐标
        /// @return 节点存在返回 true
        bool move_node(int id, double x, double y);

        /// @brief 连接两个节点（自动替换目标端口上的既有连线；插件输出节点不接受输入）
        /// @param from 起点节点 id
        /// @param to 目标节点 id
        /// @param port 目标端口序号
        /// @return 连线 id
        int connect_nodes(int from, int to, int port);

        /// @brief 断开指定连线
        /// @param edge_id 连线 id
        /// @return 断开成功返回 true
        bool disconnect_edge(int edge_id);
        /// @brief 断开目标端口上的连线
        /// @param to 目标节点 id
        /// @param port 端口序号
        /// @return 断开成功返回 true
        bool disconnect_port(int to, int port);
        /// @brief 判断两个节点间是否已有连线
        /// @param from 起点节点 id
        /// @param to 目标节点 id
        /// @param port 目标端口序号
        /// @return 存在返回 true
        bool has_edge(int from, int to, int port) const;
        /// @brief 取目标端口上的连线 id
        /// @param to 目标节点 id
        /// @param port 端口序号
        /// @return 连线 id；无连线返回 -1
        int edge_at_port(int to, int port) const;

        /// @brief 取目标端口的上游节点 id
        /// @param port 目标端口序号（占位符下标，类型为 qsizetype）
        /// @param to 目标节点 id
        /// @return 上游节点 id；无连线返回 -1
        int source_at_port(int to, qsizetype port) const;

        // 导入 / 写回
        /// @brief 从当前 RuleManager 规则集导入（无侧车文件时使用）
        void import_from_rules();

        /// @brief 按插件已登记的数值生成默认插件图（数值源节点 + 默认输出节点）
        /// @param plugin_id 插件（模块）标识
        void import_from_plugin(const QString& plugin_id);

        /// @brief 生成规则 JSON（rules 对象）
        /// @return 规则 JSON
        nlohmann::json to_rules_json() const;

        /// @brief 序列化节点与连线
        /// @return JSON 对象
        nlohmann::json to_json() const;
        /// @brief 从 JSON 载入节点与连线
        /// @param json 图的 JSON 内容
        void from_json(const nlohmann::json& json);

        /// @brief 旧版侧车文件路径（保存节点位置与辅助节点，仅用于读入历史文件）
        /// @param rule_file 规则文件路径
        /// @return 侧车文件路径
        static QString sidecar_path(const QString& rule_file);

        /// @brief 载入规则图：规则文件的 "graph" 字段 -> 旧版侧车文件 -> 从规则集导入
        /// @param rule_file 规则文件路径
        /// @return 载入成功返回 true
        bool load(const QString& rule_file);

        /// @brief 保存：写回规则文件的 "graph" 字段 + 写回规则文件并重载，随后重建引用列表
        /// @param rule_file 规则文件路径
        /// @return 保存成功返回 true
        bool save(const QString& rule_file);


    private:
        /// @brief 求值单个节点（递归上游，memo 去重）
        std::optional<int> evaluate_node(int node_id, int depth, const ValueResolver& resolve,
            const std::map<QString, int>& plugin_outputs,
            std::map<int, std::optional<int>>& memo) const;

        /// @brief 输入端口上的取值（未连线或上游无值返回空）
        std::optional<int> input_value(int node_id, int port, int depth, const ValueResolver& resolve,
            const std::map<QString, int>& plugin_outputs,
            std::map<int, std::optional<int>>& memo) const;

        /// @brief 求值纯数值表达式（复用 QJSEngine，与 valuePattern 的口径一致）
        /// @param expression JS 表达式（不含占位符）
        /// @return 结果，求值失败返回空
        static std::optional<int> evaluate_number(const QString& expression);

        /// @brief 依据上游生成展示用公式
        /// @param node_id 节点 id
        /// @param depth 递归深度
        /// @return 公式文本
        QString formula_of(int node_id, int depth) const;

        /// @brief 生成输入端口来源的展示公式
        /// @param port 端口序号（占位符下标，类型为 qsizetype）
        /// @param node_id 节点 id
        /// @param depth 递归深度
        /// @return 公式文本
        QString source_formula(int node_id, qsizetype port, int depth) const;

        /// @brief 输入端口的占位符文本
        /// @param node_id 节点 id
        /// @param port 端口序号
        /// @return 占位符文本
        QString placeholder_text(int node_id, int port) const;
        /// @brief 判断新增连线是否成环
        /// @param from 起点节点 id
        /// @param to 终点节点 id
        /// @return 成环返回 true
        bool would_create_cycle(int from, int to) const;
        /// @brief 按规则名取规则序号
        /// @param rule_name 规则名
        /// @return 规则序号；不存在返回 -1
        int rule_index_of(const QString& rule_name) const;

        /// @brief 默认输出节点唯一性归一（保留首个，丢弃多余的节点与连线）
        void normalize_output_nodes();

        /// @brief 断开同一设备同一通道上其它通道节点的入边（唯一入边）
        /// @param keep_node_id 本次连入的通道节点 id（它的入边由调用方另行处理）
        /// @param scope 作用域键（见 rule_graph_channel_scope_key）
        /// @return 被顶掉的入边数量
        int supersede_channel_edges(int keep_node_id, const QString& scope);

        std::vector<GraphNode> nodes_;
        std::vector<GraphEdge> edges_;
        QString plugin_id_;
        QString default_device_; ///< 当前默认设备 MAC（通道节点唯一入边与「跟随默认设备」的落点）
        int next_node_id_ = 1;
        int next_edge_id_ = 1;
    };
}

// RuleManager - 规则管理器（单例）
export class RuleManager : public QObject {
    Q_OBJECT

public:
    // 单例
    /// @brief 获取单例实例
    /// @return 单例引用
    static RuleManager& instance();

    /// @brief 初始化规则目录和关键字（从 AppConfig 读取）
    void init();

    /// @brief 获取所有可用的规则文件（不含默认的 rules.json）
    /// @return 文件名列表
    std::vector<std::string> get_available_rule_files() const;

    /// @brief 加载指定的规则文件
    /// @param filename 文件名（如 "rules.json" 或 "rule_custom.json"）
    void load_rule_file(const std::string& filename);

    /// @brief 创建新的规则文件（不能是 "rules.json"）
    /// @param filename 文件名
    /// @param rules_content 规则 JSON
    /// @return 创建成功返回 true
    bool create_rule_file(const std::string& filename, const nlohmann::json& rules_content);

    /// @brief 修改规则文件（保存规则内容到指定文件）
    /// @param filename 文件名
    /// @param rules_content 规则 JSON
    /// @return 写入成功返回 true
    bool modify_rule_file(const std::string& filename, const nlohmann::json& rules_content);

    /// @brief 删除规则文件（不能删除 "rules.json"）
    /// @param filename 文件名
    /// @return 删除成功返回 true
    bool delete_rule_file(const std::string& filename);

    /// @brief 保存当前加载的规则到当前文件
    /// @return 保存成功返回 true
    bool save_current_rule_file();

    /// @brief 获取当前加载的规则文件名
    /// @return 当前规则文件名
    inline std::string get_current_rule_file() const { return current_file_; }

    /// @brief 插件级规则图文件名
    /// @param plugin_id 插件（模块）标识
    /// @return 文件名（如 "plugin_gsi.json"）
    std::string get_plugin_graph_file(const std::string& plugin_id) const;

    /// @brief 列出已有插件级规则图的插件标识
    /// @return 插件标识列表（按标识排序）
    std::vector<std::string> get_plugin_rule_graphs() const;

    /// @brief 判断某插件是否已有规则图文件
    /// @param plugin_id 插件（模块）标识
    /// @return 规则图文件存在返回 true
    bool has_plugin_rule_graph(const std::string& plugin_id) const;

    /// @brief 读取插件级规则图
    /// @param plugin_id 插件（模块）标识
    /// @return 规则图；文件缺失或损坏时按插件已登记的数值生成默认图（不落盘）
    RuleGraph get_plugin_rule_graph(const std::string& plugin_id) const;

    /// @brief 保存插件级规则图（写 plugin_<插件标识>.json 的 graph 与 rules）
    /// @param plugin_id 插件（模块）标识
    /// @param graph 规则图
    /// @return 保存成功返回 true；成功后重建默认输出节点的引用列表
    bool save_plugin_rule_graph(const std::string& plugin_id, const RuleGraph& graph);

    /// @brief 批量保存规则图：总规则图在前，插件图按标识排序，全部写完后统一重建引用列表
    /// @param top_file 总规则图所在规则文件名；空表示总图没有可写入的文件（记一次失败）
    /// @param top_graph 总规则图，nullptr 表示本次不写总图
    /// @param plugin_graphs 插件图（插件标识 → 规则图）
    /// @param failures 写盘失败的条目（空字符串表示总规则图，其余为插件标识），按写入顺序
    /// @return 全部成功返回 true；某一张失败不中断其余（失败的条目留在 failures 里）
    bool save_rule_graphs(const std::string& top_file, const RuleGraph* top_graph,
        const std::map<std::string, RuleGraph>& plugin_graphs,
        std::vector<std::string>& failures);

    /// @brief 读取规则文件内的规则图 JSON（"graph" 字段）
    /// @param filename 规则文件名
    /// @return 规则图 JSON；文件缺失、无 "graph" 字段或字段非对象时返回空
    std::optional<nlohmann::json> read_rule_graph_json(const std::string& filename) const;

    /// @brief 写入规则文件内的规则图 JSON（"graph" 字段，保留其它字段）
    /// @param filename 规则文件名
    /// @param graph_json 规则图 JSON
    /// @return 写入成功返回 true
    bool write_rule_graph_json(const std::string& filename, const nlohmann::json& graph_json);

    /// @brief 重建全部插件图默认输出节点的引用列表（总图与插件图里的插件输出节点 → 被引用方）
    /// @return 全部写入成功返回 true
    bool sync_output_references();

    /// @brief 查询某插件输出节点被哪些图引用
    /// @param plugin_id 插件（模块）标识
    /// @return 图标识列表（"top" 为总规则图，"plugin:<插件标识>" 为插件规则图；显示文本见
    /// rule_graph_ref_display）
    std::vector<std::string> get_output_referrers(const std::string& plugin_id) const;

    /// @brief 查询规则图的依赖集合（启用级联：子规则、数值、通道、插件与事件）
    /// @param graph 规则图
    /// @param from_node_id 起点节点 id；0 表示整图
    /// @return 依赖集合；总规则图会并入其插件输出节点对应插件图的依赖（只展开一层）；
    /// 事件取依赖插件声明的事件（"<插件标识>/<事件 ID>"）
    GraphDependency get_graph_dependencies(const RuleGraph& graph, int from_node_id = 0) const;

    /// @brief 把依赖插件声明的事件补进依赖集合（"<插件标识>/<事件 ID>"，去重排序）
    /// @param plugin_events 插件标识 → 已声明的事件 ID 列表
    /// @param dependency 待补齐的依赖集合（读取其 plugins 字段）
    static void fill_dependency_events(
        const std::map<std::string, std::vector<std::string>>& plugin_events,
        GraphDependency& dependency);

    // 多图求值（插件图默认输出 → 总图的插件输出节点 → 通道节点）
    /// @brief 求值全部插件图与总规则图（模块数值变化、通道或图输出启用时调用）
    /// @note 顺序为先插件图、后总规则图；通道节点的命令在解锁后经 rule_command_ready 发出
    void evaluate_graph_outputs();

    /// @brief 插件图默认输出的最近一次求值结果
    /// @param plugin_id 插件（模块）标识
    /// @return 求值结果，无图、无值或尚未求值返回空
    std::optional<int> get_plugin_graph_output(const std::string& plugin_id) const;

    /// @brief 总规则图通道节点的最近一次求值结果
    /// @param channel 通道（"A"/"B"）
    /// @return 求值结果，无通道节点或尚未求值返回空
    std::optional<int> get_graph_channel_output(const std::string& channel) const;

    // 启用级联（启动通道或图输出时连带启用依赖集合中的子规则与事件）
    /// @brief 启用/停用某规则图的输出
    /// @param graph_ref 图标识（"top" 总规则图，"plugin:<插件标识>" 插件规则图）
    /// @param enabled 是否启用
    /// @return 图存在且状态已更新返回 true
    bool set_graph_output_enabled(const std::string& graph_ref, bool enabled);

    /// @brief 查询某规则图的输出是否已启用
    /// @param graph_ref 图标识
    /// @return 已启用返回 true
    bool is_graph_output_enabled(const std::string& graph_ref) const;

    /// @brief 当前级联视为启用的规则名（去重排序）
    /// @return 规则名列表
    std::vector<std::string> get_cascade_enabled_rules() const;

    /// @brief 当前级联视为启用的事件（"<插件标识>/<事件 ID>"，去重排序）
    /// @return 事件标识列表
    std::vector<std::string> get_cascade_enabled_events() const;

    // 规则加载（从配置管理器）
    /// @brief 从指定的配置管理器加载规则
    /// @param config_manager 配置管理器
    void load_rules(std::shared_ptr<ConfigManager> config_manager);

    /// @brief 重新加载规则（从当前配置管理器）
    void reload_rules();

    // 规则查询
    /// @brief 获取所有规则名称（按规则序号排序）
    /// @return 规则名称列表
    std::vector<std::string> get_rule_names() const;

    /// @brief 获取规则的显示字符串（含序号、启用状态、模式与值表达式）
    /// @param rule_name 规则名称
    /// @return 显示字符串，规则不存在时返回空字符串
    std::string get_rule_display_string(const std::string& rule_name) const;

    /// @brief 获取所有规则的显示字符串
    /// @return 显示字符串列表
    std::vector<std::string> get_all_rule_display_strings() const;

    /// @brief 获取规则通道（"A"/"B"/空，兼容旧字段）
    /// @param rule_name 规则名称
    /// @return 通道字符串，规则不存在时返回空字符串
    std::string get_rule_channel(const std::string& rule_name) const;

    /// @brief 获取规则模式（0-4）
    /// @param rule_name 规则名称
    /// @return 模式值，规则不存在时返回 -1
    int get_rule_mode(const std::string& rule_name) const;

    /// @brief 获取规则的值计算表达式
    /// @param rule_name 规则名称
    /// @return 表达式字符串，规则不存在时返回空字符串
    std::string get_rule_value_pattern(const std::string& rule_name) const;

    /// @brief 获取规则序号（1 起始，按加载顺序编号）
    /// @param rule_name 规则名称
    /// @return 规则序号，规则不存在返回 -1
    int get_rule_index(const std::string& rule_name) const;

    /// @brief 按规则序号获取规则名称
    /// @param rule_index 规则序号
    /// @return 规则名称，序号无效返回空字符串
    std::string get_rule_name_by_index(int rule_index) const;

    /// @brief 获取规则启用状态（用户设置值）
    /// @param rule_name 规则名称
    /// @return 启用返回 true，规则不存在返回 false
    bool get_rule_enabled(const std::string& rule_name) const;

    /// @brief 获取规则有效启用状态（考虑父级与通道可用性）
    /// @param rule_name 规则名称
    /// @return 有效启用返回 true
    bool is_rule_effectively_enabled(const std::string& rule_name) const;

    /// @brief 获取规则的通道父级列表
    /// @param rule_name 规则名称
    /// @return 通道父级列表
    std::vector<RuleParent> get_rule_parents(const std::string& rule_name) const;

    /// @brief 获取规则父级显示文本（如 "A"、"rule:1,2"、"A;rule:1,2"、"无"）
    /// @param rule_name 规则名称
    /// @return 父级显示文本
    std::string get_rule_parents_display(const std::string& rule_name) const;

    /// @brief 获取规则最近一次计算结果
    /// @param rule_name 规则名称
    /// @return 最近结果（可选），未计算过返回空
    std::optional<int> get_rule_last_result(const std::string& rule_name) const;

    /// @brief 获取规则模式适用性（用于模式列灰显）
    /// @param rule_name 规则名称
    /// @return 0=父级全部为通道（正常显示）；1=父级无通道（不适用）；2=父级混合（部分不适用）
    int get_rule_mode_applicability(const std::string& rule_name) const;

    // 规则修改
    /// @brief 设置规则启用状态
    /// @param rule_name 规则名称
    /// @param enabled 是否启用
    void set_rule_enabled(const std::string& rule_name, bool enabled);

    /// @brief 设置规则的通道父级（执行通道唯一性：其余声明同通道的规则父级置空）
    /// @param rule_name 规则名称
    /// @param channel 通道（"A"/"B"/空）
    void set_rule_channel(const std::string& rule_name, const std::string& channel);

    /// @brief 设置规则的值模式表达式（重建规则对象并刷新引用索引）
    /// @param rule_name 规则名称
    /// @param pattern 新的值模式表达式
    void set_rule_value_pattern(const std::string& rule_name, const std::string& pattern);

    /// @brief 获取引用指定规则的规则序号列表（规则父级，由值模式 {rule:xx} 推导）
    /// @param rule_name 规则名称
    /// @return 引用该规则的规则序号列表
    std::vector<int> get_rule_parent_rules(const std::string& rule_name) const;

    /// @brief 在指定规则的值模式中添加对另一规则的引用（{rule:xx}，追加到末尾）
    /// @param rule_name 要修改值模式的规则名称
    /// @param referenced_index 被引用的规则序号
    /// @return 成功返回 true，引用已存在或规则不存在返回 false
    bool add_rule_reference(const std::string& rule_name, int referenced_index);

    /// @brief 从指定规则的值模式中移除对另一规则的引用（{rule:xx}，含前导运算符清理）
    /// @param rule_name 要修改值模式的规则名称
    /// @param referenced_index 被引用的规则序号
    /// @return 成功返回 true，引用不存在或规则不存在返回 false
    bool remove_rule_reference(const std::string& rule_name, int referenced_index);

    // 通道启用状态
    /// @brief 设置通道启用状态（通道启用时触发直连规则计算）
    /// @param channel 通道（"A"/"B"）
    /// @param enabled 是否启用
    void set_channel_enabled(const std::string& channel, bool enabled);

    /// @brief 获取通道启用状态
    /// @param channel 通道（"A"/"B"）
    /// @return 启用返回 true
    bool get_channel_enabled(const std::string& channel) const;

    // 计算
    /// @brief 计算指定规则（检查启用 → 解析占位符 → 求值 → 缓存 → 级联推送）
    /// @param rule_name 规则名称
    /// @return 计算结果（可选），未启用或存在空值时返回空
    std::optional<int> compute_rule(const std::string& rule_name);

    /// @brief 手动计算规则并发送命令（供测试/手动触发使用）
    /// @param rule_name 规则名称
    /// @return 计算结果（可选）
    std::optional<int> trigger_rule(const std::string& rule_name);

    /// @brief 根据规则名称和参数生成命令（旧式 {} 占位符传参）
    /// @tparam Args 参数类型（int）
    /// @param rule_name 规则名称
    /// @param args 参数列表（数量需匹配规则占位符）
    /// @return JSON 命令对象
    template<typename... Args>
    QJsonObject evaluate_command(const std::string& rule_name, Args... args);

    // 辅助（JSON 文件读写）
    /// @brief 从文件加载 JSON
    /// @param filename 文件名
    /// @return 解析后的 JSON
    nlohmann::json load_json_file(const std::string& filename) const;

signals:
    /// @brief 规则计算完成且父级为通道时发出（携带待下发的命令 JSON）
    /// @param cmd 完整的命令 JSON 对象
    void rule_command_ready(const QJsonObject& cmd);

    /// @brief 规则集发生变化时发出（用于刷新界面）
    void rules_changed();

    /// @brief 启用级联集合发生变化时发出（事件运行时据此重建运行期启用集合）
    void cascade_changed();

    /// @brief 规则计算完成且父级为通道时发出（用于首页通道规则卡片刷新）
    /// @param rule_name 规则名称
    /// @param channel 通道（"A"/"B"）
    /// @param value 计算结果
    void rule_result_changed(const QString& rule_name, const QString& channel, int value);

private:
    RuleManager();
    ~RuleManager() override;

    std::map<int, std::string> index_to_name_;      ///< 规则序号 → 名称（有序）
    std::unordered_map<std::string, Rule> rules_;   ///< 规则映射
    mutable std::mutex mutex_;                      ///< 保护规则映射
    std::shared_ptr<ConfigManager> config_manager_; ///< 配置管理器（用于从配置加载）
    std::string rules_dir_;                         ///< 规则目录
    std::string keyword_;                           ///< 规则文件关键字
    std::string current_file_;                      ///< 当前加载的文件名
    std::vector<std::string> available_files_;      ///< 可用规则文件列表

    /// @brief 规则结果事件（规则名、通道、计算结果）
    using ResultEvent = std::tuple<std::string, std::string, int>;

    std::map<int, std::vector<int>> referrers_;        ///< 规则序号 → 引用它的规则序号列表（{rule:xx}）
    std::map<std::string, std::vector<int>> id_users_; ///< 数值 ID → 引用它的规则序号列表（{id:xxx}）
    std::map<int, std::optional<int>> last_results_;   ///< 规则序号 → 最近计算结果
    std::map<std::string, bool> channel_enabled_;      ///< 通道启用状态（A/B）
    int compute_depth_ = 0;                            ///< 级联计算深度（防循环引用）
    static constexpr int MAX_COMPUTE_DEPTH = 16;       ///< 最大级联深度

    std::map<std::string, GraphDependency> active_cascades_; ///< 级联来源（"channel:A" / "graph:<图标识>"）→ 依赖集合
    std::set<std::string> cascade_rules_;                    ///< 级联视为启用的规则名（由 active_cascades_ 派生）
    std::set<std::string> cascade_events_;                   ///< 级联视为启用的事件（同上，写作 <插件标识>/<事件 ID>）
    std::map<std::string, int> plugin_graph_outputs_;        ///< 插件标识 → 插件图默认输出最近求值结果
    std::map<std::string, int> channel_graph_outputs_;       ///< 通道 → 通道节点最近求值结果

    /// @brief 扫描插件图文件并列出插件标识（需已持有锁）
    /// @return 插件标识列表
    std::vector<std::string> plugin_graph_plugins_locked() const;
    /// @brief 读取规则图 JSON（需已持有锁）
    /// @param filename 规则图文件名
    /// @return 规则图 JSON
    nlohmann::json read_rule_graph_json_locked(const std::string& filename) const;
    /// @brief 载入指定插件的规则图（需已持有锁）
    /// @param plugin_id 插件标识
    /// @return 规则图
    RuleGraph load_plugin_rule_graph_locked(const std::string& plugin_id) const;
    bool write_plugin_rule_graph(const std::string& plugin_id, const RuleGraph& graph,
        bool& cascade_dirty);                                                    ///< 写插件图文件并按需重算级联（不重建引用列表）
    /// @brief 载入总规则图（需已持有锁）
    /// @return 规则图
    RuleGraph load_top_rule_graph_locked() const;
    /// @brief 按图标识载入规则图（需已持有锁）
    /// @param graph_ref 图标识
    /// @return 规则图
    RuleGraph load_rule_graph_by_ref_locked(const std::string& graph_ref) const;
    GraphDependency get_graph_dependencies_locked(const RuleGraph& graph,
        int from_node_id) const; ///< 依赖集合（需已持有锁）
    void apply_cascade_locked(const std::string& key, const RuleGraph& graph, int from_node_id,
        bool enabled, bool& changed); ///< 更新单个级联来源（需已持有锁）
    /// @brief 由级联来源重算派生集合（需已持有锁）
    void rebuild_cascade_locked();
    /// @brief 图变化后按新图重算已启用来源（需已持有锁）
    /// @return 有变化返回 true
    bool refresh_cascades_locked();
    void evaluate_graphs_locked(std::vector<QJsonObject>& pending_commands,
        std::vector<ResultEvent>& pending_results);                                        ///< 多图求值（需已持有锁）
    /// @brief 扫描目录获取可用规则文件
    void scan_directory();
    /// @brief 取文件的完整路径
    /// @param filename 文件名
    /// @return 完整路径
    std::string get_full_path(const std::string& filename) const;
    /// @brief 保存 JSON 文件
    /// @param filename 文件名
    /// @param content JSON 内容
    /// @return 保存成功返回 true
    bool save_json_file(const std::string& filename, const nlohmann::json& content) const;
    /// @brief 解析规则配置
    /// @param config 规则配置 JSON
    void parse_config(const nlohmann::json& config);
    /// @brief 重建序号映射与引用索引
    void rebuild_indexes();
    /// @brief 通道父级唯一性去重（加载时）
    void deduplicate_channel_parents();
    void deduplicate_channel_parents_keep(const std::string& keep_name,
        const std::string& channel); ///< 通道父级唯一性去重（手动设置时保留指定规则）
    bool is_rule_effectively_enabled_locked(const std::string& rule_name,
        std::vector<std::string>& visiting) const; ///< 有效启用判定（需已持有锁）
    std::optional<int> compute_rule_locked(const std::string& rule_name,
        std::vector<QJsonObject>& pending_commands,
        std::vector<ResultEvent>& pending_results); ///< 计算规则（需已持有锁，收集待发送命令与结果事件）
    std::optional<int> resolve_placeholder_locked(const Placeholder& placeholder,
        std::vector<QJsonObject>& pending_commands,
        std::vector<ResultEvent>& pending_results); ///< 解析单个占位符（需已持有锁）

private slots:
    /// @brief 模块数值变化时触发值模式中引用该数值的规则计算
    /// @param module_name 模块名称
    /// @param value_id 数值 ID
    /// @param new_value 最新数值
    void on_module_value_changed(const QString& module_name, const QString& value_id,
        int new_value);
};

// 模板成员实现：模板必须在接口单元里可见
export template<typename... Args>
inline QJsonObject RuleManager::evaluate_command(const std::string& rule_name, Args... args) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = rules_.find(rule_name);
    if (it == rules_.end()) {
        throw std::runtime_error("规则不存在: " + rule_name);
    }
    std::vector<int> values = {args...};
    return it->second.generate_command(values);
}
