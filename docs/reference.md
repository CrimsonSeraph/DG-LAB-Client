# 数据与规则参考

## 规则文件

规则把数值换算成命令（强度、波形）或引用其它规则的结果。规则引擎提供 `Rule` 类（支持 `{}`、`{id:xxx(名称)}`、`{rule:xx}` 占位符）与单例 `RuleManager`，可从指定目录扫描 JSON 规则文件（文件名含关键字 `rule`）、加载规则集、创建 / 删除 / 切换规则文件。

- **存放**：默认规则目录 `config/rules/`（可由 `rule.path` 修改），文件名含 `rule.key` 配置的关键字（缺省 `rule`）的 JSON 文件出现在规则文件列表里。
- **格式**：文件含一个 `rules` 对象，键为规则名称，值为规则对象。

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `enabled` | bool | 启用状态（默认 true），关闭后不参与计算 |
| `parents` | array | 父级列表：`"A"` / `"B"` 为通道父级（结果发送给该通道），整数为规则序号（结果推送给对应规则） |
| `mode` | int | 模式 0-4（递减 / 递增 / 设为 / 连减 / 连增） |
| `valuePattern` | string | 值计算表达式，支持 `{id:xxx(名称)}` 引用模块数值、`{rule:xx}` 引用规则结果、`{}` 外部占位符 |

未提供 `parents` 时用 `channel` 字段（`"A"` / `"B"` / 空）作为唯一父级。

```json
{
    "rules": {
        "wave_short": "{\"cmd\":\"send_pulse\",\"channel\":1,\"pulses\":[\"01020304\"],\"duration\":{}}",
        "strength_up": "{\"cmd\":\"send_strength\",\"channel\":{},\"mode\":1}"
    }
}
```

- **占位符**：`{}` 按顺序替换为参数；`{id:xxx(名称)}` 经 `ModuleManager` 查询数值（括号内为名称注释，界面显示为灰色）；`{rule:xx}` 引用序号为 xx 的规则结果。任一引用为空值时本次计算被忽略（不推送、不发送）。
- **级联**：模块数值变化时触发引用该数值的规则计算；结果推送给所有父级——父级为通道时经 `rule_command_ready` 下发，父级为规则且启用时同样触发计算（带深度保护，防循环引用）。通道启用时整条调用链运转，关闭时停止，不影响其它分支。

### 规则编辑器

「配置」页的规则表：

- 从下拉列表切换规则文件，新建 / 删除 / 保存规则文件。
- 规则名称用普通文本输入，「父级」（原「通道」列）与「模式」用下拉选择，「值模式」双击后弹出公式构建对话框（按钮快速插入符号、实时括号合法性检查、「显示可用数值」按钮插入 `{id:xxx(名称)}` / `{rule:xx}` 引用）。
- 「显示可用数值」的规则列表包含除当前编辑规则外的所有规则（含父级为通道的规则），因此一个规则可以有通道与其它规则的混合父级；父级含通道的规则是否启用由独立的通道启用变量决定，引用它不要求对应通道已启用。
- 表格首列「启用」是勾选框，点击即启用 / 停用。
- 「编辑父级」弹出父级编辑对话框：通道父级单选（无 / A / B，含通道唯一性去重），规则父级多选（勾选后对应规则的值模式引用本规则 `{rule:xx}`，取消勾选则移除引用）；确认后自动保存规则文件。
- 父级列：通道父级显示 `A` / `B`，规则父级显示 `rule:xx,xx`（超出显示 `...`），混合显示 `A;rule:xx,xx`，无父级显示「无」。
- 模式列：父级全部为通道时正常显示；父级无通道时文本后加「(不适用)」并整列灰色；父级混合时加「(部分不适用)」并用更接近主题文本色的灰色（只影响显示，规则文件内容不变）。
- 通道唯一性：同一通道只允许一个规则作为直连父级——从文件加载时保留序号最小的规则，其余置为「无」；手动设置时保留最后设置的规则。

代码侧入口：

```cpp
#include "RuleManager.h"
RuleManager::instance().init();                       // AppConfig 初始化后调用
RuleManager::instance().load_rule_file("rules.json"); // 加载规则文件
std::string result = RuleManager::instance().evaluate("strength_up", 1);
```

规则文件里的命令原样生成并下发。

## 规则图

规则层分两级：总规则图（全局）与插件规则图（每个插件一张）。

### 文件与格式

| 文件 | 内容 | 读写入口 |
| --- | --- | --- |
| `config/rules/rules.json` | 总规则图：`graph` 字段；`rules` 字段为兼容旧格式的规则集合 | `RuleGraph::load/save`、`RuleManager::read_rule_graph_json/write_rule_graph_json` |
| `config/rules/plugin_<插件标识>.json` | 插件规则图：`graph`（图）加 `rules`（由规则节点派生的规则集合）；插件标识取 `IPlugin::name()`，文件名随之而定（本机 CS2 插件的规则图是 `plugin_CS2 GSI 模块.json`） | `RuleManager::get_plugin_rule_graph/save_plugin_rule_graph` |
| `config/rules/<规则文件>.graph.json` | 旧版规则图侧车，只读兼容，保存时不再写回 | `RuleGraph::load` 的兜底分支 |

```json
{
    "version": "1.0",
    "plugin": "my_plugin",
    "nextNodeId": 6,
    "nextEdgeId": 4,
    "nodes": [ ... ],
    "edges": [ { "id": 3, "from": 4, "to": 5, "port": 0 } ]
}
```

总规则图的 `plugin` 写空字符串。规则文件内嵌图时该对象位于 `graph` 字段；插件图文件额外带 `plugin`、`kind: "pluginRuleGraph"` 与派生的 `rules`。

### 节点类型

| 类型 | JSON `type` | 语义 | 输入端口 |
| --- | --- | --- | --- |
| `Rule` | `rule` | 规则节点，端口数等于表达式里 `{}` 的个数 | N |
| `Module` | `module` | 模块数值源 | 0 |
| `Operator` | `operator` | `+ - * /` | 2 |
| `Advanced` | `advanced` | `abs` / `square` / `sqrt` / `expression` | 1 或 N |
| `Channel` | `channel` | 通道输出 `A` / `B`，数据汇，单来源 | 1 |
| `PluginOutput` | `pluginOutput` | 插件输出节点，只出现在总规则图，代表某插件规则图的最终输出 | 0 |
| `DefaultOutput` | `defaultOutput` | 默认输出节点，每个插件规则图恰好一个，本图唯一出口 | 1 |

两个输出节点都携带插件标识与引用列表：

```json
{
    "id": 5,
    "type": "defaultOutput",
    "name": "默认输出",
    "pluginId": "my_plugin",
    "references": ["top"]
}
```

数据层不变量：

- 插件规则图恰好一个默认输出节点：载入时多余的节点被丢弃（保留首个），`RuleGraph::add_node` 不新增第二个，`RuleGraph::remove_node` 拒绝删除默认输出节点。
- 插件输出节点没有输入端口，`RuleGraph::connect_nodes` 拒绝连入。
- 默认输出节点单来源，新连线替换该端口上的既有连线。

### 通道节点

通道节点是图的数据汇，只有一个输入端口：上游任意节点（数值源、运算、高级、规则、插件输出、默认输出）把输出端口连到它上面，数据流入后由它负责下发。它带目标设备字段 `targetDevice`：

| 取值 | 含义 |
| --- | --- |
| 空字符串（缺省） | 跟随默认设备：求值时按当时评选出的默认设备解析 |
| 设备 MAC（归一为大写） | 指定该设备，可以是已连接设备，也可以是已记忆但离线（`app.devices` 里出现过）的设备 |

- **同一设备同一通道只允许一条入边**：作用域键为 `<通道>@<设备>`（`rule_graph_channel_scope_key`）。往某设备某通道连入新连线时，`RuleGraph::connect_nodes` 断开同作用域下其它通道节点上的入边并记一条 INFO；不同设备的同名通道、同一设备的不同通道互不影响。「跟随默认设备」在连入时按当时的默认设备落成具体设备，与「指定该设备」落在同一作用域；默认设备之后改变不回改已有连线（唯一性只在连入时判定）。
- **属性面板按节点类型构建**：编辑器右侧检查器用 `Loader` 只构建适用控件——规则节点显示规则名 / 值模式 / 启用，自定义表达式节点显示表达式，通道节点只显示「目标设备」下拉与说明，不适用的控件不创建。设备下拉的模型来自 `RuleGraphBridge::channelDeviceOptions`（第 0 项「跟随默认设备」，其余为在线输出设备加已记忆设备，离线项名称带「离线」），与设备管理页的上下限下拉同一份实现（`DeviceController::outputDeviceTargets()`）。
- **求值按目标设备分发**：求值器按输入端口取上游值，命令里额外带 `device` 字段（`{"cmd":"send_strength","channel":"A","mode":2,"value":47,"device":"D3:3B:5A:FA:43:0C"}`，空串表示跟随默认设备）。解析集中在 `DeviceController::send_device_strength()`：目标就是默认设备时沿用「规则与事件取较大值 → 通道上限」的合并下发；目标是另一台在线设备时按该设备的通道上下限直接下发，不参与默认设备的合并状态。
- **离线处理**：目标设备不在在线输出设备列表（含跟随默认设备但没有默认设备）时不下发、不更新通道状态，只记一条按「通道加目标」限流的 WARN（日志面板可查）。该判定会在每次求值帧重复出现，因此不弹 Toast。

### 引用关系

图标识：总规则图 `top`，插件规则图 `plugin:<插件标识>`；显示文本由 `rule_graph_ref_display` 给出（`总规则图` / `<插件标识> 规则图`）。

- 总规则图的插件输出节点写 `references: ["plugin:my_plugin"]`，表示引用该插件图。
- 插件规则图的默认输出节点写 `references: ["top"]`，表示被总规则图引用；被多个图引用时按「总规则图在前、其余按插件标识排序」排列。

`references` 由 `RuleManager::sync_output_references` 在每次保存后重建：扫描总规则图与全部插件图里的插件输出节点，写回被引用插件的默认输出节点。读取用 `RuleManager::get_output_referrers(plugin_id)` 与 `RuleGraph::output_references()`。

### 依赖集合与启用级联

`RuleManager::get_graph_dependencies(graph, from_node_id)` 返回 `GraphDependency`：

| 字段        | 含义                                            |
| ----------- | ----------------------------------------------- |
| `rules`     | 上游可达的规则节点名                            |
| `value_ids` | 上游可达的模块数值 ID                           |
| `channels`  | 上游可达的通道（`A` / `B`）                     |
| `plugins`   | 图涉及的插件标识（输出节点归属与引用）          |
| `events`    | 依赖插件声明的事件，写作 `<插件标识>/<事件 ID>` |

起点为通道节点或输出节点时得到「该输出依赖的子规则 / 事件」；`from_node_id = 0` 表示整图。总规则图查询并入其插件输出节点对应插件图的依赖（只展开一层），因此启动总规则图的通道 A 即可拿到 `my_plugin` 图里的规则与事件。事件来自插件侧车声明（`ModuleManager::get_plugins()`），只参与启用级联判定，不改变求值流程。

启动通道或图输出时，依赖集合里的子规则与事件一并视为启用，停止时解除；级联状态只存在于运行期，不写入任何存储字段。

- 来源键：通道 `channel:A` / `channel:B`，图输出 `graph:top` / `graph:plugin:<插件标识>`；各来源的依赖集合并集得到 `cascade_rules_` 与 `cascade_events_`，查询入口 `get_cascade_enabled_rules()` / `get_cascade_enabled_events()`。
- 规则侧：`is_rule_effectively_enabled` 对集合内规则判定为启用，插件图里的规则节点名未载入规则集合同样如此。
- 事件侧：`EventRuntime` 维护白名单集合，`read_event_configs` 之后由 `apply_cascade_enabled` 覆盖 `enabled`，随后重新 `configure` 引擎，下一帧生效；`EventBridge` 按运行期集合显示为启用。
- 依赖集合为空时该来源不改变任何判定。

### 多图求值

顺序固定为「先插件图、后总规则图」，由 `RuleManager::evaluate_graph_outputs()` 统一驱动，与规则计算同一周期：

| 时机         | 触发点                                                               |
| ------------ | -------------------------------------------------------------------- |
| 模块数值变化 | `RuleManager::on_module_value_changed`（与规则级联计算同一次回调）   |
| 通道启用     | `RuleManager::set_channel_enabled(channel, true)` 解锁后立即求值一帧 |
| 图输出启用   | `RuleManager::set_graph_output_enabled(graph_ref, true)`             |
| 手动         | `RuleManager::evaluate_graph_outputs()`                              |

1. 插件图：以默认输出节点的上游子图为起点求值（`RuleGraph::evaluate`），结果缓存为 `get_plugin_graph_output(plugin_id)`。
2. 总规则图：`pluginOutput` 节点取对应插件图的上一步结果作为输入；通道节点据此得到强度，结果缓存为 `get_graph_channel_output(channel)`。
3. 通道节点在通道已启用时生成 `send_strength`（`mode = 2`，绝对强度，另带 `device` = 该节点的 `targetDevice`）经 `rule_command_ready` 下发；通道未启用时只记录求值结果。设备解析与离线判定在 `DeviceController::send_device_strength()` 里完成。

| 节点 | 求值 |
| --- | --- |
| `module` | 由数值 ID 查模块当前值；无数据源或尚未取到值时为空（不产出） |
| `rule` | 按端口取值后走 `Rule::compute_value`（空值语义加模式钳位） |
| `operator` / `advanced` | 生成 `Math.floor(...)` 表达式，复用 `valuePattern` 的 QJSEngine 求值路径 |
| `channel` / `defaultOutput` | 取端口 0 的上游值（通道节点的目标设备不参与求值，只决定下发到哪台设备） |
| `pluginOutput` | 总图取对应插件图结果，插件图没有该值按空处理；插件图内出现插件输出节点按 0 处理并记一条限流 WARN |

插件图每次求值都从 `plugin_<插件标识>.json` 读取，保存后下一次求值即生效。

### 编辑器草稿与批量保存

编辑器（`RuleGraphBridge` 加 `dialogs/RuleEditorDialog.qml`）打开期间持有内存草稿，切图不重读磁盘、也不写盘：当前图在 `graph_`，非当前图存进 `drafts_`（图标识 → 图），`dirty_graphs_` 按图记脏并提供聚合的 `dirty` 与显示名列表 `dirtyGraphs`。

- 切图（`loadPluginGraph(plugin_id)`，空串为总规则图）：当前图存进草稿，目标图命中草稿就取出，未命中才从磁盘载入；返回同一张图时直接返回。换规则文件（`loadRuleFile`）作废全部草稿。
- 保存（`save()`）：一次写全部脏图，顺序为总规则图在前、插件图按标识排序——插件图写盘要重建默认输出节点的引用列表，需要读到最新的总图。写成功的图清脏，失败的图保留脏标记与草稿，不中断其余写入。
- 关闭确认与放弃改动的交互见 [features.md](features.md#规则编辑器)；保存成功后未脏的草稿按磁盘内容重新载入一次，让默认输出节点的被引用方反映新拓扑。

批量写盘由 `RuleManager::save_rule_graphs(top_file, top_graph, plugin_graphs, failures)` 承担：总图经 `write_rule_graph_json` 加 `modify_rule_file` 写入规则文件的 `graph` 与 `rules` 字段，插件图经 `write_plugin_rule_graph` 写入 `plugin_<插件标识>.json`，全部写完只调用一次 `sync_output_references()`；`failures` 按写入顺序给出失败条目（空串表示总图）。

### 旧格式读取

1. 旧 `rules.json`（只有 `rules` 字段、无 `graph`）：`RuleGraph::load` 依次尝试规则文件的 `graph` 字段 → 旧版 `<规则文件>.graph.json` 侧车 → `import_from_rules()` 从规则集生成图。保存时把图写入规则文件的 `graph` 字段，侧车文件保留但不再更新。
2. `config/rules/rules.json` 的 `rules` 为空对象，预置图只保留一个示例通道节点；插件图在首次编辑插件规则时按 `plugin_<插件标识>.json` 生成。
3. 旧侧车文件里的节点位置在首次保存后迁入规则文件；保存后节点 JSON 补齐缺省字段（`op`、`advanced` 等）。
4. `plugin_*.json` 与 `*.graph.json` 不出现在规则文件列表（`get_available_rule_files`）中。
5. 通道节点的 `targetDevice` 缺失时读作空串（跟随默认设备），读取过程不改写文件，用户保存该图时才写出该字段。

## 事件声明与映射

事件、子选项、输出配置三层嵌套：前者决定何时触发，后者决定触发后输出什么。

| 层 | 定义位置 | 作用 |
| --- | --- | --- |
| 事件 | `plugin.json` → `events[]`，或代码内置的设备声明 | 触发容器：监听该模块已注册的一个数值，按比较规则判定是否触发 |
| 子选项 | `plugin.json` → `events[].options[]` | 事件内的独立输出变体，例如「礼物」下的「小心心」与「玫瑰」 |
| 输出配置 | `user.json` → `events.<事件id>.options.<子选项id>` | 单个子选项的通道、操作、模式、数值或百分比、步长 |

事件与子选项的 `id` 是 `user.json` 的键：改 `id` 会让既有映射失效，改 `label` 只影响界面文字。`options` 可以是空数组，此时事件没有子选项，映射里按隐式子选项 id `default` 配置与读取（`events.<事件id>.options.default`）。数值注册与插件接口见 [plugin-development.md](plugin-development.md)。

### 事件声明

| 字段 | 类型 | 必填 | 说明 |
| --- | --- | --- | --- |
| `events` | object[] | 否 | 事件声明数组，缺省表示该插件不产生事件 |
| `events[].id` | string | 是 | 事件标识，同一插件内唯一 |
| `events[].label` | string | 是 | 事件展示名（事件列表、迷你窗、触发流水） |
| `events[].trigger` | object | 是 | 触发条件 |
| `events[].trigger.value` | string | 是 | 引用该插件已注册的数值 id（`register_module_values` 里的 id，如 `hp`、`altitude`） |
| `events[].trigger.compare` | string | 是 | 比较方式：`any` / `increase` / `decrease` / `cross_above` / `cross_below` |
| `events[].trigger.amount` | number | 否 | 比较阈值或最小变化量，`compare=any` 时忽略 |
| `events[].options` | object[] | 是（可为空数组） | 子选项声明 |
| `events[].options[].id` | string | 是 | 子选项标识，同一事件内唯一 |
| `events[].options[].label` | string | 是 | 子选项展示名 |

```json
{
    "events": [
        {
            "id": "gift",
            "label": "礼物",
            "trigger": { "value": "hp", "compare": "decrease", "amount": 1 },
            "options": [
                { "id": "heart", "label": "小心心" },
                { "id": "rose", "label": "玫瑰" }
            ]
        }
    ]
}
```

### 内置设备声明

设备类模块没有插件侧车，事件声明写在代码里，与插件侧车声明并列为两个来源：

| 来源 | 位置 | 载入方式 |
| --- | --- | --- |
| 插件声明 | 侧车 `plugin.json` 的 `events` 数组 | `ModuleManager::get_plugins()` 的 `PluginInfo::events` |
| 内置声明 | 代码常量（`DeviceValueBridge::builtin_events()` / `civet_builtin_events()`） | `EventRuntime::register_builtin_events(module_name, events)` |

- 注册表以模块标识为键（`builtin_events_`），`reload()` 先载入插件声明、再补内置声明；同一模块标识已由插件声明事件时以插件为准。重复注册同一模块标识是整体替换，`reload()` 先 `engine_.clear()` 再重建。
- 注册后若运行时已 `initialize()`，立即 `reload()` 生效；否则在首次载入时生效。传入空列表等于清除该模块的内置声明。
- 注销走 `EventRuntime::unregister_builtin_events(module_name)`：从注册表移除该模块标识、丢弃引擎里它的运行期状态（`engine_.remove_module()`），再 `reload()` 与注册表对齐；插件仍声明同名模块时只清声明来源。输入设备断开时按「注销数值模块 → 注销内置声明 → 清运行期状态」的顺序调用，日志里每个实例一行。
- 内置声明同样按 `app.plugins.<模块>.events.<事件>` 读映射、同样由级联集合决定是否启用。

每台爪印 / 灵猫各自一个模块标识，等于实例数值模块名 `paw_<MAC 后四位>` / `civet_<MAC 后四位>`（如 `paw_430C`），数值模块与事件模块同名；两台同型号同时在线时各有一份声明。旧的单实例模块名 `paw` / `civet` 不再注册，只作为旧配置迁移的来源（见 [features.md](features.md#输入设备实例名与旧配置迁移)）。

`paw_<MAC 后四位>`（爪印无线按钮传感器 V1.1）：

| 事件 id | 展示名 | 触发条件 | 说明 |
| --- | --- | --- | --- |
| `button_pressed` | 按键按下 | `button`，`compare=increase`，`amount=1` | 设备上报 5A（进入触发状态）时 `button` 由 0 变 1 |
| `button_released` | 按键抬起 | `button`，`compare=decrease`，`amount=1` | 设备上报 5B（取消触发）时 `button` 由 1 变 0 |

两个事件都没有子选项，映射里按隐式子选项 id `default` 配置；驱动启动时首次写入 `button=0` 只登记前值，不触发。

`civet_<MAC 后四位>`（灵猫边缘控制传感器 V1）：

| 事件 id | 展示名 | 触发条件 | 说明 |
| --- | --- | --- | --- |
| `pressure_rise` | 气压上升 | `pressure`，`compare=increase`，`amount=1` | 气压相对上一次落值上升达到 1 个 0.01 kPa 单位 |
| `pressure_drop` | 气压下降 | `pressure`，`compare=decrease`，`amount=1` | 气压相对上一次落值下降达到 1 个 0.01 kPa 单位 |

灵猫只声明上升 / 下降两个事件，不为具体阈值造事件：阈值由规则（`cross_above` / `cross_below` 或规则图条件）配置，事件只区分方向。`pressure` 的单位是 0.01 kPa（设备原始 int16 ÷ 100 即 kPa），映射与规则里的数值口径一致；`battery` / `raw` 不是事件来源。气压每 100 ms 上报一次，只有变化达到 `app.devices.civet.pressure_epsilon`（缺省 10，即 0.1 kPa）时才写数值；驱动启动时写入 `pressure=0` 基线，首帧按同一阈值与基线比较。

### 触发判定

| 取值 | 触发条件 | `amount` 含义 |
| --- | --- | --- |
| `any` | 该数值每次更新都触发 | 忽略 |
| `increase` | 正向变化量的绝对值不小于 `amount` | 最小正向变化量，`amount ≤ 0` 按 1 处理 |
| `decrease` | 负向变化量的绝对值不小于 `amount` | 最小负向变化量，`amount ≤ 0` 按 1 处理 |
| `cross_above` | 本次值越过阈值且上一次值在阈值下方（严格穿越） | 阈值 |
| `cross_below` | 本次值越过阈值且上一次值在阈值上方（严格穿越） | 阈值 |

`cross_above` / `cross_below` 是严格穿越：上一次值与本次值必须分处阈值两侧，等于阈值不触发；该数值首次写入（没有上一次值）也不触发。

高度下穿（数值 id `altitude`，单位米，从 1000 米上方穿到下方时触发）：

```json
{
    "id": "altitude_below_1000",
    "label": "高度下穿 1000 米",
    "trigger": { "value": "altitude", "compare": "cross_below", "amount": 1000 },
    "options": []
}
```

### 映射结构

映射写在 `user.json` 的 `app.plugins.<模块名>` 下，键为插件 `name()` 返回的模块标识（如 `gsi`）。

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `channel` | string | 模块级默认输出通道 `A` / `B` / `AB`，缺省 `AB`；仅为兼容读取，界面不暴露，新配置不写这个键 |
| `events.<事件id>.dataType` | string | 输出数据类型 `strength` / `percent` / `wave`，缺省 `strength`，非法值按 `strength` |
| `events.<事件id>.wave` | string | 事件波形名，空串表示不附加波形 |
| `events.<事件id>.merge` | string | 该事件多路结果的合并规则 `multiply` / `max` / `min` / `weighted` |
| `events.<事件id>.weight` | number | 合并权重，`merge=weighted` 时使用 |
| `events.<事件id>.frames` | number | 事件激活窗口帧数（1 帧 = 100 ms），默认 10（1 秒）；`0` 视为 1 帧，超过 600 截断为 600 |
| `option.channel` | string | 输出通道 `A` / `B`；空串表示跟随模块默认通道 `channel` |
| `option.operation` | string | `increase` / `set` / `decrease` / `ramp_up` / `ramp_down` |
| `option.mode` | string | 取值模式 `value` / `percent` |
| `option.value` | number | `mode=value` 时使用的数值 |
| `option.percent` | number | `mode=percent` 时使用的百分比 |
| `option.step` | number | 每帧步长（帧固定 100 ms），`ramp_up` / `ramp_down` 使用 |
| `option.edited_at` | number | 毫秒时间戳，写配置时刷新；「设为」互斥按它取最后编辑的一条 |
| `output.wave` | string | 输出端附加波形名，空串表示不附加 |
| `output.merge` | string | 输出端的合并规则，取值同 `merge`，默认 `multiply` |

事件没有 `enabled` 字段：是否参与输出只由运行期级联集合决定，写入时不写、读取时也不读，手工写进 `user.json` 的 `enabled` 被忽略。

```json
{
    "app": {
        "channels": { "A": { "limit": 200, "safety": 150 }, "B": { "limit": 200, "safety": 150 } },
        "plugins": {
            "gsi": {
                "channel": "AB",
                "events": {
                    "gift": {
                        "dataType": "strength",
                        "wave": "",
                        "merge": "multiply",
                        "weight": 1.0,
                        "options": {
                            "heart": {
                                "channel": "A",
                                "operation": "increase",
                                "mode": "value",
                                "value": 5,
                                "percent": 0,
                                "step": 1,
                                "edited_at": 0
                            },
                            "rose": {
                                "channel": "A",
                                "operation": "set",
                                "mode": "percent",
                                "value": 0,
                                "percent": 20,
                                "step": 1,
                                "edited_at": 0
                            }
                        }
                    }
                },
                "output": { "wave": "", "merge": "multiply" }
            }
        }
    }
}
```

**触发事件表单的写入口径**：插件详情「触发事件」页签的表单直接写 `events.<事件id>`，三个可写控件经 `EventBridge::setEventConfig(module, eventId, wave, merge, weight, frames, dataType)` 落盘，`merge` 与 `weight` 沿用既有值：

| 表单 | 写入键 | 写入值 |
| --- | --- | --- |
| 波形 | `wave` | 下拉第 0 项「默认（按当前设备）」写空串，表示该事件不附加波形、按设备当前波形照常播放；其余项写波形库里的波形名原文（按名称引用，名字取不到波形时按未绑定处理，包络恒为 1） |
| 激活窗口（秒） | `frames` | 界面按秒输入（1~60 秒），写入前乘 10 换算成帧（1 秒 = 10 帧，即 10~600 帧）；回显时按 `max(1, round(frames / 10))` 折算回秒 |
| 输出数据类型 | `dataType` | `strength` / `percent` / `wave` |

「强度预览」只读：按所选波形的 V3 帧给出 4 个 25 ms 子单元的强度包络（`WaveBridge::wavePoints`，0~100），不写配置；未绑定波形时不画曲线，只显示说明行。

**默认通道与跟随默认**：

- 模块级 `channel` 决定子选项没有显式指定通道时的落点：`A` 只落 A，`B` 只落 B，`AB`（缺省）A 与 B 各一份，两个通道各自独立累计，各自受全局 `app.channels.<通道>` 的 `limit` 与 `safety` 约束。
- 子选项 `option.channel` 留空串表示跟随默认：按模块 `channel` 展开，`AB` 时该子选项在两个通道各生效一次，触发流水记两条（`channel` 字段分别为 `A` 与 `B`）。
- 子选项显式写 `A` / `B` 时以子选项为准；空串映射不改写为具体通道，仍是「跟随」。
- `channel` 取 `A` / `B` / `AB` 之外的值一律按 `AB` 处理。
- 「设为」互斥按实际生效的通道分别判定：一条跟随默认且默认 `AB` 的 `set`，在 A、B 两个通道上各自与同通道的其它 `set` 竞争。

### 输出语义

`operation`：

| 取值        | 行为                                                               |
| ----------- | ------------------------------------------------------------------ |
| `increase`  | 在当前强度上增加，增量取自 `mode` 选中的字段                       |
| `set`       | 直接把强度设为给定值，受「设为」互斥约束                           |
| `decrease`  | 在当前强度上减少，减量取自 `mode` 选中的字段                       |
| `ramp_up`   | 每个 100 ms 帧对累加器增加 `step`，直到到达目标值，仅 `mode=value` |
| `ramp_down` | 每个 100 ms 帧对累加器减少 `step`，直到到达目标值，仅 `mode=value` |

ramp 的目标值是该子选项按 `mode` 算出的值，每帧对累加器 ±`step`，到达目标即结束该 ramp 并归零；单个 ramp 激活最多 100 帧（10 秒），超时同样结束并归零。

事件触发后进入激活窗口（`events.<事件>.frames` 帧）：窗口内累加器保持；窗口到期时该事件在通道上的基底与累加器（含未完成 ramp）整体归零；窗口内再次触发只重置窗口，不清零累加器。窗口剩余帧数逐帧递减，但该事件任一通道上仍有未完成的 ramp 时本帧不递减窗口，ramp 结束后从剩余值继续递减。窗口以事件为单位，两通道共用同一份剩余帧数。

`mode`：`value` 时 `value` 生效、`percent` 忽略；`percent` 时 `percent` 生效、`value` 忽略。

`dataType` 决定触发数值以什么形态折算成输出，缺省 `strength`：

| 取值 | 语义 |
| --- | --- |
| `strength` | 强度：数值直接可用的强度值，落到该通道时不再折算（与 `option.mode=value` 同形，数值按通道上限归一后参与合成） |
| `percent` | 百分比：数值先按该数值的 `min` / `max` 映射到 0~100，再按通道上限折算成强度（与 `option.mode=percent` 对应） |
| `wave` | 波形：数值绑定的波形帧序列参与叠加，逐帧按下文「强度合成」的波形包络乘进结果，同时把波形帧下发到设备播放一次 |

`percent` 的 0~100 映射区间取该事件触发数值的 `min` / `max`（数值未注册 `min` / `max` 时 `min` 按 0、`max` 按通道上限）。三种取值只改变数值的解释方式，不改变触发判定、「设为」互斥与激活窗口的规则。引擎按 `dataType` 折算后写入通道输出（`EventBridge.channelA` / `channelB` 即合成结果）：`strength` / `wave` 的 `value` 直接作强度（按通道上限夹取），`percent` 先按 `min` / `max` 归一为 0~100 再乘通道上限；子选项 `mode=percent` 时直接用 `percent` 字段。

`merge`：`multiply` 各路结果相乘；`max` 取最大值；`min` 取最小值；`weighted` 按 `weight` 加权合并（`Σ(weight_i × v_i) / Σ(weight_i)`，`weight` 缺省 1.0，`Σweight = 0` 时退化为算术平均）。

### 强度合成

最终强度 = `Clamp(通道上限 × 百分比或叠加结果, 安全上限)`：通道上限取 `app.channels.<通道>.limit`，百分比取 `option.percent`，叠加结果由 `merge` 得出，最后按 `app.channels.<通道>.safety` 钳制，下限 0，输出整数。

波形包络（每帧贡献）：

- 绑定了波形的事件，每帧贡献 = 该波形当前帧 4 个强度字节的均值 ÷ 100，得到 0~1 的包络。一帧为 16 进制 8 字节：前 4 字节是 4 个 25 ms 子单元的频率（10~240），后 4 字节是对应强度（0~100），帧长 100 ms（见 [include/README.md](../include/README.md) 的「V3 波形帧」）。
- 未绑定波形的事件帧贡献恒为 1。
- 附加波形（`output.wave`）同样按上述包络计算，并与合并结果逐帧相乘。

合成按事件内 → 通道内 → 输出端 → 终值的顺序固定执行：

1. **事件内**：同通道最多一条 `set` 作为基底，叠加 `increase` 之和、减去 `decrease` 之和、加上 ramp 累加器；结果按通道上限钳到 `[0, limit]`，再乘该事件的波形包络（未绑定波形时为 1）。
2. **通道内多事件**：该通道上参与合成的事件按事件 id 字典序排序，第一个事件的归一值作初值；之后逐个折叠 `acc = merge(rule_i, [acc, v_i], [1.0, weight_i])`，`rule_i` 与 `weight_i` 取当前事件自身的字段，`v_i` 为该事件的归一值（事件内结果 ÷ `limit`）。折叠得到 0~1 的比例后乘通道上限；`multiply` / `max` / `min` 的折叠与顺序无关，只有同一通道上混用不同规则时顺序才影响结果。
3. **输出端附加波形**：与合成结果逐帧相乘，规则取 `output.merge`（默认 `multiply`）。
4. **终值**：`Clamp(结果, 0, min(limit, safety))`，输出整数。

事件引擎每帧算出的 A/B 强度经 `EventRuntime::channelsChanged` 交给 `DeviceController::set_event_output()`；设备下发路径同时保存规则命令的最近值，两者按通道合并：

- 合并取「事件输出」与「规则命令最近值」的较大者。规则命令只有「设为」（`mode=2`，含规则图通道节点与首页通道强度）参与合并；递减 / 递增 / 连减 / 连增是相对量，按原样直发。
- 合并结果按 `min(limit, safety)`（`DeviceController::channel_limit()`）钳到 `[0, 上限]`。
- 最终强度与上一次下发值相同时不重复下发；帧间隔 100 ms，B0 指令本身也每 100 ms 由 `CoyoteBleController` 写入，上层不逐帧刷命令。
- 无输出目标（蓝牙未连接、没有已配对的 APP、没有 V4 被控方）时不触达下发链路，也不产生日志；目标在强度变化后恢复时按当前强度重发，强度整段不变期间重新接入则等下一次变化才下发。
- `dataType` 为 `strength` 与 `percent` 时走同一条路径，`percent` 已在引擎内折算成强度。

### 事件波形下发

`dataType=wave` 且配置了 `events.<事件>.wave` 时，触发会把这个波形下发到设备播放一次；帧按 `app.wave.protocol` 取（`v2` 取 `frames_v2`、`v3` 取 `frames_v3`），协议与缺帧规则见本文「发送协议」。

| 环节 | 行为 |
| --- | --- |
| 触发 | 事件命中后，该事件有输出项的通道切换到该波形并从第一帧播放一次（帧长 100 ms，12 帧的「呼吸」播放 1.2 秒）；波形包络仍乘进该事件的强度 |
| 去重 | 同一波形播放期间再次触发不重启播放，只把剩余帧数续满；换成另一个波形触发则立即替换并从头播放 |
| 播完 | 播放进度按设备实际写入的 B0 帧数推进，写满该波形的帧数即收口 |
| 恢复 | 事件播放期间到达的规则波形命令优先恢复；否则恢复接管前正在播放的规则波形（按剩余时长重新下发，帧位置从第一帧起）；两者都没有时静音该通道 |
| 冲突 | 事件波形优先：规则侧同通道正在播放的波形被临时接管，事件播完恢复；事件播放期间到达的规则波形命令只登记不下发 |
| 缺帧 | 当前协议下没有帧（含波形名不存在）时不发送、也不改变通道状态，记 `LOG_WARN` 并经 `DeviceController::lastError` / `errorOccurred` 走 Toast 提示；同一波形的重复拒绝只提示一次 |
| 通道关闭 / 设备断开 | 正在播放的事件波形立即中止并清空状态（不恢复接管前波形），重连后从下一次触发重新开始 |
| 无输出目标 | 蓝牙未连接、没有已配对的 APP、没有 V4 被控方时整条链路不触达，也不产生日志 |

状态机三态「空闲 → 事件波形播放 → 恢复」：空闲接到事件波形进入播放；播放中接到同一波形只续期、接到新波形则替换；写满帧数收口回恢复；输出目标不可用从中止回到空闲。状态与去重逻辑是 `include/event/EventMath.h` 的纯函数 `advance_event_wave()`，测试目标 `event_wave`。

### 通道上限

通道上限与安全上限属于通道而不是插件：A、B 各一个唯一值，所有插件共用，插件停用或换成另一个插件都不影响它。

- 存储位置：`app.channels.<通道>.{limit, safety}`，缺省 `limit=200`、`safety=150`。
- 它是通道级回退层：默认设备在 `app.devices.<设备 MAC>.{limit_a, safety_a, limit_b, safety_b}` 配了设备特有值时按设备值执行，该键缺失或被删除时回退到这里。整条回退链只有一处实现（`DeviceController::limits_for(mac, channel)`），界面入口是设备管理页的「通道级回退值」卡。
- 事件引擎载入模块时按通道读取同一份全局值，同一通道上的多个模块拿到同一对上限。
- 主页与状态栏展示的上限是 `min(limit, safety)`。
- 旧版本的模块级上限写在 `app.plugins.<模块>.channels.<通道>`：读取时若全局键缺失，按模块名字典序取旧键中首个存在的值写回全局键并返回；写入之后只读全局键，旧键不再参与，也不被清理或改写。

### 设为互斥

`operation=set` 在同一通道内同时只允许一条生效。检测是纯计算（只读内存中的配置，不落盘），只有清理才改写 `user.json`：

- 检测：比较该通道上所有 `set` 配置的 `edited_at`，保留时间戳最大（最后编辑）的一条，其余判为待清理。
- 清理：从 `user.json` 删除待清理子选项的映射条目，该子选项随即回落默认值 `operation=increase`、`value=0`、`percent=0`、`step=1`、`edited_at=0`。
- 提示：清理返回被清理项的「事件 / 子选项」标识，供 UI 提示用户。
- 子选项没有 `enabled` 字段，清理以删除映射条目表达。

### 触发流水

每次触发记录一条流水，供迷你窗展示：

| 记录字段 | 说明                              |
| -------- | --------------------------------- |
| 时间     | 触发时刻                          |
| 模块     | 插件模块标识（`IPlugin::name()`） |
| 事件     | 事件的 `label`                    |
| 子选项   | 子选项的 `label`，无子选项时留空  |
| 通道     | 实际输出的通道 `A` / `B`          |
| 操作     | `operation` 取值                  |
| 变化量   | 本次输出引起的强度变化量          |

## 波形数据

### 波形模型

一条波形同时持有 V2 与 V3 两套帧，两套帧各自是权威数据，互不换算。

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `name` | string | 波形名，波形库的键；官方内置波形不可改名 |
| `source` | string | `official`（官方内置资源）或 `user`（用户波形库） |
| `raw` | string | 设计层原始串，形如 `Dungeonlab+pulse:...`，可为空 |
| `sections` | object[] | 段落（起止频率 / 强度），用于再编辑；官方内置波形不带段落 |
| `frames_v2` | string[] | V2 帧序列 |
| `frames_v3` | string[] | V3 帧序列（8 字节 HEX，帧布局见 [include/README.md](../include/README.md) 的「V3 波形帧」） |
| `tags` | string[] | 标签名列表：用名字引用标签库的分类表，大小写不敏感去重、已 trim，单条最长 32 个字符，按分类顺序显示 |

每帧代表 100 ms，`duration_ms() = 帧数 × 100`，帧数优先取 `frames_v3`，只有 V3 缺失时才取 `frames_v2`。段落只生成 V3 帧（`Wave::generate_frames`）：编辑器改段落会清空草稿的 V2 帧，发送前按协议校验，不做跨版本换算。

### HEX 帧规范

存储与资源中的帧一律大写、无空白、无分隔符、无 `0x` 前缀。

| 版本 | 长度约束                         | 校验入口                             |
| ---- | -------------------------------- | ------------------------------------ |
| V3   | 固定 16 个十六进制字符（8 字节） | `Wave::normalize_hex_frame(text, 8)` |
| V2   | 偶数长度合法 HEX，帧长不固定     | `Wave::normalize_hex_frame(text, 0)` |

`normalize_hex_frame` 先去掉空白与 `, ; : - _` 分隔符、去掉开头的 `0x`，再校验字符集与长度，返回大写帧；任一环节不合规返回空串。读取侧一律走它：`0x0a 0a0a 0a00 000000` 被规范成 `0A0A0A0A00000000`，而 `0A0A0A0A0000ZZ00`（非 HEX）、`0A0A0A0A0000000`（15 字符）、`A1010`（奇数长度）被拒绝。

### 官方内置波形

官方 16 个波形来自官方开源示例，原样落在只读资源 `assets/waves/official_waves.json`（登记在 `DGLABClient.qrc` 的 `/waves` 前缀下，路径 `qrc:/waves/assets/waves/official_waves.json`），启动时由 `WaveLibrary` 读取。

样例字段到内部字段的映射：`name` → `Wave::name`，`raw` → `Wave::raw`，`expectedV2` → `Wave::frames_v2`，`expectedV3` → `Wave::frames_v3`。

16 个波形与帧数（V2 与 V3 相同，合计 693 帧）：呼吸 12、潮汐 23、连击 24、快速按捏 46、按捏渐强 23、心跳节奏 35、压缩 21、节奏步伐 27、颗粒摩擦 28、渐变弹跳 50、波浪涟漪 57、雨水冲刷 78、变速敲击 84、信号灯 40、挑逗1 63、挑逗2 82。加载规则：

- 逐条校验：缺名称、`expectedV2` / `expectedV3` 缺失、任一帧不合规的条目记 `LOG_ERROR` 并跳过，其余条目照常加载。
- 官方条目 `source = official`，`WaveLibrary::save()` 与 `remove()` 都拒绝它们（不可覆盖、不可删除、不可改名）；从官方波形载入编辑器后另存为新名称即得到用户副本。标签不受这条限制（见本文「标签与分类」）。
- 官方资源每次启动都读取，用户库文件里的同名条目被官方数据覆盖。

### 存储结构

`<wave.path>/waves.json`（默认 `config/waves/waves.json`）：

```json
{
    "version": "1.1",
    "current": { "A": "呼吸", "B": "" },
    "waves": {
        "呼吸": {
            "name": "呼吸",
            "source": "official",
            "raw": "Dungeonlab+pulse:...",
            "sections": [],
            "frames_v2": ["210100", "..."],
            "frames_v3": ["0A0A0A0A00000000", "..."]
        }
    }
}
```

- 官方内置波形同样写入库文件，「加载 → 落盘 → 重新加载」后 `raw` / `frames_v2` / `frames_v3` 一致；重新加载时仍以资源为准。
- 旧格式（只有 `frames` 的 V3 数组、没有 `frames_v2` / `source`）按 `frames_v3` 读入，`source` 按 `user` 处理。
- 条目里没有任何合规帧时整条跳过并记 `LOG_WARN`；部分帧不合规只丢那些帧。
- 每条波形条目还带 `tags` 数组（无标签写空数组）；官方内置波形的标签在重新加载时由 `tags.json` 的 `official_wave_tags` 段恢复。

`current` 段（`{"A": "呼吸", "B": ""}`）记录 A/B 各自当前绑定的波形名，空串表示该通道不叠加任何波形。它只是指派记录，不是波形数据的副本：名字解析不到波形时 `frames_for()` 返回空。界面入口与清除语义见 [features.md](features.md#波形库)。

### 发送协议

发送协议写在 `user.json` 的 `app.wave.protocol`，取值 `v2` / `v3`，缺省 `v3`；非法取值忽略并按 `v3` 生效。

- 发送路径按协议取对应帧：`WaveLibrary::frames_of(name, protocol)`，`v2` 取 `frames_v2`、`v3` 取 `frames_v3`。
- 目标版本缺帧时不回落另一版本、也不发送空数据：`WaveBridge` 写 `lastError`（`波形《X》缺少 V2 帧，未发送` / `当前发送协议为 V2，草稿缺少 V2 帧，未发送`）并记 `LOG_WARN`，界面经「`lastError` 由空转非空 → Toast（danger）」路由提示。
- `WaveBridge::waves` 的列表项带 `sendable`、`official`、`frameCountV2` / `frameCountV3`，供界面禁用发送入口。
- 波形预览（`pointsA` / `pointsB` / `amplitudeA` / `amplitudeB` 与事件映射的 `wavePoints`）与事件包络始终取 V3 帧，按 V3 的 4×25 ms 子单元解析强度与频率。
- 事件波形下发（`dataType=wave`）同样按协议取帧，`frames_of()` 返回空时不下发、不回落，记 `LOG_WARN` 并经 `lastError` / Toast 路由提示，见本文「事件波形下发」。

### 导入与导出

接口分层：`wave_io`（[modules/wave/WaveImportExport.cppm](../modules/wave/WaveImportExport.cppm)）只做文本 / 字节与数据结构之间的转换；文件读写与名称冲突判定在 `WaveLibrary`，入口是 `plan_import()`（按扩展名解析，只解析不写入）、`apply_import()`（按冲突策略写入）、`export_json()`、`export_pulse()` 与 `export_zip()`。界面入口在波形设置页的「导入」/「导出」。

**JSON 导出**始终是数组形式（只有一条也包在数组里），每条写五个键 `name` / `raw` / `expectedV2` / `expectedV3` / `tags`：

```json
[
    {
        "name": "呼吸",
        "raw": "Dungeonlab+pulse:35,1,8=0,20,0,1,1/0-1,20-0,40-0,60-0,80-0,100-1,100-1,100-1",
        "expectedV2": ["210100", "210102"],
        "expectedV3": ["0A0A0A0A00000000", "0A0A0A0A14141414"],
        "tags": []
    }
]
```

V2 与 V3 同时写出，缺哪一套就写空数组，界面与日志同时标注该波形缺该版本帧。范围选「全部波形」时一次导出库中全部波形（含官方内置波形），官方波形导出用户视角的完整数据，标签一并写出。

**JSON 导入**：

- 顶层接受单个波形对象或波形数组。
- 字段名 `expectedV2` / `expectedV3` 是主名，同时接受别名 `framesV2` / `framesV3`、存储字段 `frames_v2` / `frames_v3`，以及旧存储的 `frames`（按 V3 读）。
- `tags` 缺失按空数组处理，别名 `labels` 同样接受；标签逐条规范化后自动登记进自定义标签库。
- 只有 `raw` 的条目照常入库（帧为空，标记不可发送并给出原因）；只有一套帧时只存该套，另一套留空。
- 帧逐条校验：任一条不合规（非 HEX、V3 不是 16 个字符、V2 不是偶数长度）该条整条报错跳过，其它条目照常导入。
- 缺 `name`、或既没有 `raw` 也没有帧的条目跳过并记原因。导入条目一律按用户波形入库。

**`.pulse`**：导出为单波形纯文本，文件名默认 `<波形名>.pulse`，内容是该波形的 `raw` 原文；`raw` 为空时拒绝导出并给出原因，不产生空文件。导入读文本后校验以 `Dungeonlab+pulse:` 开头，名称取文件名（去扩展名），可在冲突弹窗里改写；缺少帧属正常情况，条目入库后标记「缺少帧、不可发送」。一个 `.pulse` 只装一个波形。

**zip 批量**：

- 导出：范围选「全部波形」时可把格式改成 zip，归档内每个波形一个 `<文件名>.pulse`，内容是该波形的 `raw` 原文；`raw` 为空的波形不写入归档（汇总里给出一条说明）。
- 文件名规则：波形名里的 `/ \ : * ? " < > |` 与控制字符替换为 `_`，去掉首尾空白与结尾的点，空名回退 `wave`；重名（忽略大小写）依次追加 ` (2)`、` (3)`。
- `index.json` 名称清单（`name` / `file` / `durationMs` / `frameCountV2` / `frameCountV3`）：文件名是有损的，导入时按清单把名称还原成原始波形名；清单缺失或损坏不影响导入，此时名称取文件名。
- 导入：解压后逐个 `.pulse` 走单文件相同的解析与冲突流程，因此 zip 导入的波形同样只有 `raw`、入库后标记不可发送。`.pulse` 以外的条目跳过并在汇总里计数（`index.json` 读后不计入跳过），单个条目损坏只跳过该条。
- 压缩方式：导出固定 deflate；读取同时支持 store 与 deflate。
- 安全限制（超过即拒绝整个归档并在界面报错）：单条目解压后上限 4 MiB（4194304 字节）、归档解压后总量上限 32 MiB（33554432 字节）、条目数上限 512。
- 路径穿越：条目名以 `/` 或反斜杠开头、带盘符前缀、或任一段为 `..` 的条目跳过并记原因。
- 条目名解码优先 UTF-8，非法 UTF-8 时按本地 8 位编码解码（部分压缩工具用 GBK 写文件名）。
- 与官方 App 互操作：归档里是标准 `.pulse` 文本，官方 App 逐个读取 `.pulse` 即可使用；`index.json` 是附加文件。反向（官方 App 导出的 zip 直接导入本应用）的 store / deflate 都已支持。

**名称冲突**：导入前逐条比对库中名称，有重名时弹冲突弹窗，三选一对整批生效：

| 选择 | 行为 |
| --- | --- |
| 覆盖 | 用导入内容替换同名用户波形；同名官方波形拒绝覆盖并跳过（记原因） |
| 重命名 | 单条冲突使用弹窗里改写的新名称（默认建议 `<名称> (2)`）；多条冲突按序号依次生成，新名称仍被占用则继续加序号 |
| 跳过 | 不写入该条，其余条目照常导入 |

结果提示是一条汇总文案（「导入 N 条：新增 a · 覆盖 b · 重命名 c · 跳过 d」），并带跳过与缺帧原因的摘要。

只有 `raw`、没有任何帧的条目（`.pulse` 导入的波形）在 `waves.json` 里保留；既没有帧也没有 `raw` 的条目整条跳过。`sendable` 按当前协议有没有帧计算，这类波形显示为不可发送。

### 标签与分类

标签是波形上的自由分类，用名字引用标签库（不是 id）。所有写入路径都过 `Wave::normalize_tags()`：去首尾空白、丢弃空串与超过 32 个字符的名字、按大小写不敏感去重并保留首次出现的写法，因此 `Sub` 与 `sub` 是同一个标签。

**分类模型**：标签库按分类组织，一个分类持有若干标签，标签名全库唯一（大小写不敏感），一个标签名只能属于一个分类。

- 内置分类固定七类，名称与顺序不可调，永远排在最前：使用部位、使用场景、频率风格、波形时长、播放速率、波形来源、用户自定义。分类顺序决定波形上标签的显示顺序（`WaveLibrary::tags_in_display_order()` 给出排好序的列表）。
- 「用户自定义」也是内置分类（名字不可改），用户在该分类下新建的标签是用户标签，不是内置标签。
- 用户可自建分类：排在内置七类之后，可改名（不得与任何现有分类重名，比较忽略大小写）、可调序（不得插到内置分类之前，顺序即 `tags.json` 里的顺序）。
- 内置数据集中在代码表 `TagCatalog`（[modules/wave/TagCatalog.cppm](../modules/wave/TagCatalog.cppm) 与 [src/wave/TagCatalog.cpp](../src/wave/TagCatalog.cpp)）：`TagCatalog::builtin_categories()` 给七个内置分类与其下的内置标签（顺序即显示顺序，标签列表按官方 App 清单追加），`TagCatalog::builtin_tags_of_official_wave()` 给官方波形名到自动挂载内置标签的映射（当前为空表）。
- `is_builtin_tag(tag)` 的语义是「该标签来自代码内置表」，与它所在分类是否为内置分类无关。

**存储结构（version 2）**：`<wave.path>/tags.json`（默认 `config/waves/tags.json`）只存用户侧数据：

```json
{
    "version": 2,
    "categories": [
        { "name": "使用部位", "tags": ["自定部位"] },
        { "name": "我的分组", "tags": ["自定义甲", "自定义乙"] },
        { "name": "空分组", "tags": [] }
    ],
    "official_wave_tags": {
        "呼吸": ["我的叠加标签"]
    }
}
```

| 字段 | 内容 | 写盘规则 |
| --- | --- | --- |
| `categories` | 自建分类（含空分类）与各内置分类下的用户新增标签 | 内置分类只在该分类下存在用户标签时出现；内置标签一律不写 |
| `official_wave_tags` | 官方波形的用户叠加标签（波形名 → 标签数组） | 只写用户叠加的部分，内置表挂载的标签不写；无叠加的波形不占键 |

内置分类的名称、顺序与内置标签来自代码表，不落盘。标签库是独立文件，不进 `user.json`，也不在 `waves.json` 里重复定义；文件缺失或损坏按空库处理并照常启动，首次新增用户数据时创建。用户波形的标签存在 `waves.json` 每条波形的 `tags` 数组里，旧库没有该字段时按空数组读入。

**version 1 → version 2 迁移**在加载时自动完成：

| 旧（version 1） | 新（version 2） | 说明 |
| --- | --- | --- |
| `tags: ["a", "b"]` | `categories: [{ "name": "用户自定义", "tags": ["a", "b"] }]` | 整条扁平数组进入「用户自定义」分类，逐条规范化并按大小写不敏感去重 |
| `official_wave_tags: { … }` | 同名字段原样保留 | 官方波形的用户叠加标签不变 |
| `version: 1` | `version: 2` | 迁移后立即按 version 2 重写一次文件，旧的 `tags` 键不再出现 |

判断依据是文件里有没有 `categories` 数组：没有就按 version 1 读入并标记迁移，加载结束统一重写；此后每次保存都写 version 2。手工改过的非法项（空串、超长、大小写重复、标签出现在两个分类、分类名与内置分类同名）在加载时丢弃。

**内置标签与用户标签的区别**：

| 标签种类 | 判定 | 可删除 | 进 `tags.json` |
| --- | --- | --- | --- |
| 内置标签（代码表） | `is_builtin_tag(tag)` | 否：`remove_tag()` 返回 -1 并给原因 | 否 |
| 内置分类下的用户标签 | 在库中但非内置 | 是 | 是（写在该内置分类名下） |
| 自建分类下的标签 | 在库中但非内置 | 是 | 是 |
| 官方波形上的内置挂载标签 | `is_tag_builtin_mounted(wave, tag)`（官方波形加内置表） | 否：`detach_tag()` 返回 false 并给原因 | 否（每次加载由内置表重建） |
| 官方波形上的用户叠加标签 | 官方波形上、不在内置表里 | 是 | 是（写入 `official_wave_tags`） |

给用户波形打内置标签是允许的，移除也不受限——内置标签的「不可删」指标签库条目本身，不是波形上的引用。加载顺序是「读 `tags.json` → 读 `waves.json` → 重建官方资源 → 按内置表挂上内置标签 → 应用 `official_wave_tags` 的用户叠加标签」。

**删除语义**：

| 操作 | 标签库条目 | 波形上的标签 |
| --- | --- | --- |
| 波形上取消勾选某个标签 | 保留 | 从该波形移除 |
| 删除标签（无波形在用） | 删除 | 无变化 |
| 删除标签（仍有 N 个波形在用） | 先弹「N 个波形正在使用该标签，仍要删除吗」，确认后删除 | 从这 N 个波形上一并移除 |
| 官方波形上取消勾选用户叠加标签 | 保留 | 从该官方波形的叠加数据里移除，`official_wave_tags` 同步改写 |
| 官方波形上移除内置挂载标签 | — | 拒绝：内置表挂上的标签锁定不可移除 |
| 删除自建分类 | 该分类与其下标签一起删除 | 这些标签从所有波形（含官方波形叠加段）上一并移除 |
| 改自建分类名 | 分类名更名，标签与所属关系不变 | 无变化 |
| 删除波形 | 保留 | 随波形消失 |
| 删除内置标签 / 内置分类 | 拒绝并提示 | 无变化 |

用量（`tag_usage`）与「未入库但被引用的标签」（`all_tags`）按库里的波形条目统计，官方波形同样是条目，因此给官方波形打标签后用量 +1，选择器里显示「N 个波形在用」。

**导入时自动登记**：JSON 导入里出现、且标签库里没有的名字自动登记进「用户自定义」分类（大小写不敏感去重），只有真正写进库的波形上的标签才登记；导入不自建分类，也不把标签塞进内置标签表。`.pulse` 与 zip 归档不带标签。

**界面与写入入口**：`WaveBridge::tagCategories` 投影分类列表（每项含 `name` / `builtin` / `tags`，每个标签带 `builtin` / `usage` / `checked` / `locked`），写入口是 `createTagCategory` / `renameTagCategory` / `moveTagCategory` / `removeTagCategory` / `createTagInCategory`，写后由 `tagsChanged` 让 QML 重绑。新名字重复（大小写不同）沿用库里已有的写法，不产生第二条；已属于别的分类时拒绝并说明；空名字忽略；超过 32 个字符拒绝并弹 Toast 说明。

## 设备协议

蓝牙直连与内置中转服务各自有一套字节级协议，驱动的实现说明见 `src/README.md`，这里只记协议本身。

### 数值与输出通道

| 模块 | 数值定义表 | 字段 |
| --- | --- | --- |
| `paw_<MAC 后四位>` | `paw_values` | `button` / `param` / `event_id` / `accel` / `angle_x,y,z` / `voltage` / `battery`（均带钳制范围） |
| `civet_<MAC 后四位>` | `civet_values` | `pressure`（0.01 kPa）/ `battery` / `raw` |

- 爪印的 `D0` 10Hz 全量数据默认不落值，仅 `app.devices.paw.d0_values` 为 true 时写入；灵猫被阈值丢弃的气压帧计入 `civet_suppressed()`。
- 负鼠 `support_state()` 固定实验性，类声明为 `OpossumBleController : IOutputDevice`；两类输入设备是纯 `QObject`，不实现该接口。
- 输出目标按通道读写 `app.output.<A \| B>.target`（本版只有 `coyote` 一个可选值），入口为 `outputTargets()` / `outputTarget()` / `setOutputTarget()`；输出设备实例经 `attach_output()` / `detach_output()` 动态接入，默认设备评选见 `pick_default_device()`。

### 型号识别

型号按蓝牙名前缀 `47L1xxxx` 查 `kModelTable`（每项含型号段 / 显示名 / 驱动是否已实现 / 是否经实机验证 / 输出能力 / 类型 / 行内提示覆盖）；前缀按**先长后短**匹配，`47L120100` 排在 `47L120` 之前。未登记的 `47L1` 前缀与非 `47L1` 设备标注「暂不支持」且拒绝连接。扫描结果先按该 MAC 记忆的型号（`app.devices.<MAC>.model`）识别，记忆命中时按记忆型号的状态处理。

### 郊狼 V3（`47L121`）

- 每 100ms 写 **B0**：强度 + 双通道波形。
- **BF** 承载软上限与平衡参数；**B1** 为强度回执。
- 电量特征 `0x1500`：订阅通知并主动读取一次，两者回包都解析成百分比；连接期间每 60 秒再读一次，重连后按最近一次绝对强度重发。
- 无回执不重发；蓝牙在线时强度回执只认 BLE 的 B1，中转回执只记录不外发。

### 负鼠 V1（`47L127`）

- 每 100ms 写 **B0**（双通道强度字节）、**B3** 强度指令（`0xFF` 表示该通道不改）、**B2** 屏幕强度同步。
- **B2 三级回退**：24 字节完整形态失败后回退 20 字节截断形态，再失败置「屏幕同步不可用」并只记一条 WARN。
- 波形帧取郊狼 V3 帧的第 4~7 字节（丢弃频率，有损转换）；非法帧跳过并静音。
- **B0 无回执**，每次写入后主动发 `outputWaveChanged`；B3 有回执。
- D0 按键数据本版未接入，只记一次 DEBUG。

### 爪印 V1.1（`47L120`）

- GATT 与郊狼 V3 相同，但**没有电量服务**；纯输入设备，不实现 `IOutputDevice`。
- 服务发现完成后立即写 **50 指令**（17 字节，触发设置长度必须 15），以 `51` 消息为回执；无回执重试一次（共 2 次）后记 `LOG_ERROR` 并经 `errorOccurred` 提示。断连重连走同一条 `write_config()`。
- 触发模式：`trigger_settings_none()` = `0x00`、`trigger_settings_button()` = `0x05`；`button_settings_byte()` 的 bit7 为抬起、bit6 为角度子模式、bit5~3 与 bit2~0 为消抖。
- 消息解析 `parse_message()`：`51/5A/5B/5C/D0/F1`，长度或固定字节不符一律按未识别处理；`F1` 阈值展示时按 `halve_threshold()` 除以 `/2`。
- 解析结果转成 `deviceInfoReceived` / `triggerStarted` / `triggerCancelled` / `paramChanged` / `physicalDataReceived` / `angleThresholdsChanged`。

### 灵猫 V1（`47L124`）

- 服务 `0x180C`、写 `0x150A`、通知 `0x150B`；电量走 `0x180A` / `0x1500`。
- 服务发现完成后立即写 **50 指令**（17 字节，开气压上报）。协议没有定义 50 的回执，以**首帧 D0 视为生效**；无上报重试一次（共 2 次）后记 `LOG_ERROR`。断连重连走同一条 `write_report_command()`。
- `build_report_command()` / `build_report_start()` / `build_report_stop()` 产出 50 指令，`build_command66()` / `build_command66_wide()` 产出 66 指令的两形态；50 指令里的 `0xD0` 开启气压上报。
- **D0 宽容解析**（`parse_report()`）：长度 ≥ 10 字节才取第 8、9 字节（小端），不足 10 字节丢弃并计数；气压 `pressure_kpa()` = 原始值 ÷ 100（单位 kPa），电量 `battery_percent()` 按 1 字节百分比；解析结果转成 `pressureReceived`，电量转成 `batteryReceived`。
- `resetPressureZero()` 写 **66 指令**：13 字节形态失败回退 14 字节形态，两次都失败只记 WARN。
- 数值与事件的落地口径（`pressure` 单位 0.01 kPa、`app.devices.civet.pressure_epsilon` 缺省 10）见 [内置设备声明](#内置设备声明)。

### 中转服务

- 应用内托管 V3（默认 9999）与 V4（默认 9998）两个端口；V4 维护被控方设备列表并下发 `device.op`。
- 处理 clientId 分配、bind 配对、心跳、断开通知，以及强度 / 波形 / 清除指令与回传解析。
- 配对载荷由 `pairing_url()` 按官方终端二维码协议拼成：官网下载地址 + `DGLAB-SOCKET` 标签 + `ws://<ip>:<V3 端口>/<终端 ID>`，载荷里恰好两个 `#`；`pairing_url_display()` 另给界面展示用的裸 V3 地址。V4 端口继续监听，但不进入二维码。
- 地址选择由 `IpSelector`（`app.network.*`）提供：手动选中优先 → 按黑白名单自动 → 回退 `127.0.0.1`。
