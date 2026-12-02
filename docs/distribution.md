# 分发链路

应用与插件各有一条发布线：应用打 `v<版本>` 标签，插件打 `<插件>-v<版本>` 标签。两条线的产物都落在 GitHub Release 上，再由 Cloudflare 上的同一个静态资源 Worker 汇总成两份清单交给宿主读取。

两条线的产物互不包含：应用安装包与压缩包里没有插件（app 构建固定 `-DDGLAB_BUILD_PLUGINS=OFF`，各工作流断言安装目录与包内都不存在 `plugins/`），插件只经插件线构建，用户从插件市场装到 `<程序目录>/plugins/` 下。唯一同时属于两者的是共享库 `dglab_plugin_sdk`：随应用分发，不随插件 zip 分发。

## 两条发布线

| 维度 | 应用发布 | 插件发布 |
| --- | --- | --- |
| 触发标签 | `v<主>.<次>.<修订>`，如 `v2.5.0` | `<插件>-v<主>.<次>.<修订>`，如 `warthunder-v0.1.0` |
| 工作流 | `.github/workflows/release-all.yml` | `.github/workflows/plugin-release.yml` |
| 构建范围 | 全部平台的全部产物 | 只有标签点名的那个插件 |
| 插件动态库 | 不含 | 每个插件一份 `<插件>-<版本>-<平台>.zip` |
| 产物落点 | 主仓库 Release | 插件仓库 `DG-LAB-Client-Plugin` 的 Release |
| 生成的清单 | `manifest.json`（应用自更新） | `registry.json`（插件市场） |
| 消费方 | 客户端自更新 | 客户端插件市场 |

两条线互斥：`plugin-release.yml` 对 `^v[0-9]` 开头的标签有守卫，遇到 `v1.2.3` 这类标签直接以「标签归属错误」失败。

## 插件发布

### 标签与校验

标签格式 `<插件>-v<主>.<次>.<修订>`，`<插件>` 为 `plugins/` 下的目录名，版本必须是三段数字。工作流解析标签后校验四项：`plugins/<插件>/meta/plugin.json` 存在、其中 `id` 等于标签里的插件名、`version` 等于标签里的版本、`plugins/<插件>/CMakeLists.txt` 含 `dgl_add_plugin(dgl_<插件>_plugin ...)`（根 `CMakeLists.txt` 按 `plugins/*/CMakeLists.txt` 扫描，见 [architecture.md](architecture.md)）。

`workflow_dispatch` 手动填插件名与版本，效果等价于打同名标签。

侧车 `plugin.json` 的 `version` 是 zip 内的版本依据，与标签版本不一致时 CI 以「版本不一致」失败；`id` 与目录名不一致时以「标识不一致」失败。

### 四个平台与产物结构

每个插件出四个 zip：`windows-x64`、`linux-x64`、`macos-x64`、`macos-arm64`，资产名 `<插件>-<版本>-<平台>.zip`（如 `warthunder-0.1.0-macos-arm64.zip`）。

zip 根目录是插件的 CMake 目标名，解压目标为宿主程序目录下的 `plugins/`：

```text
warthunder-0.1.0-windows-x64.zip
└── dgl_warthunder_plugin/
    ├── dgl_warthunder_plugin.dll     # 动态库，主干名恒等于目标名
    └── plugin.json                   # 侧车展示元数据
```

打包脚本校验根目录为 `<目标名>/` 且含 `plugin.json`；根目录或侧车不合规时报「zip 结构错误」。侧车目录（`META_DIR`）下的其它文件递归打进 `<目标名>/`，图片后缀与 `banner*` 文件名被过滤：封面不随 zip 分发。

插件自带 Python 脚本时放 `plugins/<插件>/meta/python/`，随侧车目录落到 `<目标名>/python/`；zip 内不含解释器与 `dglab_plugin_sdk`，解释器取宿主配置 `python.path`。运行时约定见 [plugin-development.md](plugin-development.md)。

### 发布到插件仓库

`publish` job 在插件仓库创建或更新同名标签的 Release，用 `gh release upload --clobber` 上传四份 zip；随后重新生成 `registry.json` 并部署 Worker。插件源码与动态库不进主仓库的 Release。

## 应用发布

### 标签与产物

`v<主>.<次>.<修订>` 触发 `release-all.yml`：各平台分别构建，汇总到 `dist/`，`release` job 生成 `manifest.json` 一并上传为 Release 资产。版本号的唯一来源是 `config/main.json` 的 `app.version`；标签与它不一致时只告警，产物文件名与 `manifest.version` 都取该值。

### manifest.json

```json
{
    "version": "2.5.0",
    "release_notes": "本版本的说明正文",
    "release_url": "https://github.com/<仓库>/releases/tag/v2.5.0",
    "platforms": {
        "windows": { "file": "...", "url": "...", "sha256": "..." },
        "macos": { "file": "...", "url": "...", "sha256": "..." },
        "linux": { "file": "...", "url": "...", "sha256": "..." }
    }
}
```

`platforms` 固定三个键，每个键只放一个包：`file` 是资产文件名，`url` 指向该 tag 的 Release 资产，`sha256` 供客户端下载后校验。

### 推荐包选择

`release` job 按固定通配各挑一个文件：Windows 取 `DG-LAB-Client-*-win64*.exe`（NSIS 安装包）、macOS 取 `DG-LAB-Client-*-macos-universal.dmg`、Linux 取 `DG-LAB-Client-*-linux-x64.AppImage`；任一匹配不到，整个 job 失败。

Release 里同时上传的 `zip`、`7z`、`tar.gz`、`tgz`、`deb`、`rpm`、`msi`、`pkg` 供用户手动下载，不参与自更新：客户端只读 `manifest.json` 里那一个 `file` / `url`。换推荐包形态改的是 `release` job 里的挑包规则。

### 插件 SDK 随应用分发

宿主与插件共用 `dglab_plugin_sdk`（Windows `dglab_plugin_sdk.dll`、Linux `libdglab_plugin_sdk.so`、macOS `libdglab_plugin_sdk.dylib`），它属于应用产物：

- 构建后与可执行文件同级（macOS 落在 `DG-LAB-Client.app/Contents/MacOS/`），安装规则把它装进安装目录。
- 各平台安装包（NSIS exe / dmg / AppImage）与手动下载的 zip、7z、tar.gz、deb、rpm、msi 都带着它。
- 插件动态库对它只有一条链接依赖，运行时绑定到宿主进程里那一份；插件 zip 不打包它，插件线也不单独发布 SDK 副本。

插件在自己的 `plugins/<插件>/CMakeLists.txt` 里补一行 `target_link_libraries(<目标名> PRIVATE dglab_plugin_sdk)`，其余交给 `dgl_add_plugin`。

## 两份清单的分工

| 清单 | 服务对象 | 生成方 | 内容要点 |
| --- | --- | --- | --- |
| `registry.json` | 插件市场 | `scripts/gen_registry.py` 扫描插件仓库全部 Release | `schemaVersion` + `generatedAt` + `plugins[]`；每个插件含 `id`/`name`/`version`/`author`/`description`/`tags`/`banner`/`dependencies`/`variants[]`，variant 为 `platform`/`url`/`sha256`/`size` |
| `manifest.json` | 应用自更新 | `release-all.yml` 的 `release` job | `version`/`release_notes`/`release_url`/`platforms` |

- 两者挂在同一个 Worker 上，互不引用：插件市场不随应用发版变化，应用更新不随插件发版变化。
- 清单里所有下载 URL 都指向具体的 Release 资产，不经 Worker 中转。
- `registry.json` 的派生规则：同一插件只保留最新版本；tag 不合 `<插件>-v<版本>` 的 Release 跳过并打警告；没有符合命名契约资产的 Release 同样跳过。
- 客户端自更新的默认地址是主仓库最新 Release 上的 `manifest.json` 资产（配置键 `app.update.manifest_url`）；Worker 上那份由 `publish` job 从 Release 取回、校验 sha256 后原样搬运，两边逐字节一致。
- 封面地址由生成脚本改写：抓取侧车 `banner` 指向的图片落到 Worker 静态目录 `banners/`，清单内地址改写为 `<Worker 域名>/banners/<文件名>`；抓取失败默认报错（`--banner-on-error fail`），可显式降级为 `keep` 保留原始地址。

## 宿主如何消费

| 环节 | 宿主侧 | 读取来源 |
| --- | --- | --- |
| 插件市场列表与版本 | `MarketBridge`，配置键 `app.market.registry_url` | `registry.json` |
| 插件安装 | 下载 variant 的 `url`，按 `sha256` 校验 | 插件仓库 Release 资产 |
| 插件封面（市场卡片） | 只认绝对 `http(s)` URL | `registry.json` 的 `banner` |
| 插件封面（已装插件） | 纯文件名走 `image://modulebanner/<插件文件名>/<文件名>`，绝对 URL 直接作 `Image.source` | 插件目录下的侧车与图片 |
| 应用自更新 | 按当前平台取 `platforms.<平台>` 的 `file` / `url`，下载后校验 `sha256` | `manifest.json` |

`registry.json` 的插件条目可选带 `sourceCommit`，记录产出这次构建的主仓库提交；没有该字段的旧清单可正常使用。

### 常驻缓存

- 插件清单：拉取成功后写入 `<程序目录>/config/market/registry.json`（紧凑 JSON，内容不变则不重写，写入走临时文件加原子改名）。启动时只读这份缓存并显示清单时间，不自动联网；只有「刷新清单」会重新拉取并覆盖缓存，网络失败保留现有列表。
- 插件封面：首次显示用清单或侧车里的远程地址，同时异步下载到 `<插件扫描目录>/<动态库主干名>/<文件名>`，此后优先用本地图片。缓存文件名限定 ASCII 字母数字与 `.` `_` `-`。
- 两类缓存都没有 TTL：清单按内容变化决定是否重写，封面在文件存在且非空时命中，随插件卸载或升级一起替换。

## 部署形态

`deploy/cloudflare/` 下有 `wrangler.toml`、`worker.js` 与 CI 写出的 `public/`。`npx wrangler@4 deploy` 走 Direct Upload，把本机 `public/` 整体推为静态资源：没有 build 命令，也没有 Git 集成，构建全部发生在 GitHub Actions 里。`public/` 不入库。

Worker 形态为「脚本 + `ASSETS` 绑定」：

```toml
name = "dglab-registry"
main = "worker.js"
compatibility_date = "2025-06-01"

routes = [{ pattern = "dglab-registry.crimsonseraph.top", custom_domain = true }]

[assets]
directory = "public"
binding = "ASSETS"
```

`worker.js` 只做一次 `env.ASSETS.fetch(request)` 转发。对外用 `custom_domain` 走自定义域名，不暴露账号级的 `*.workers.dev` 子域。客户端插件市场默认指向 `https://dglab-registry.crimsonseraph.top/registry.json`，可用配置键 `app.market.registry_url` 覆盖。

`wrangler deploy` 把 `public/` 当作完整的静态资源集合整体替换：少放一个文件等于删掉线上那一份。应用发布线写 `manifest.json` 与 `registry.json` 并在上传前逐个 `test -f` 校验，插件发布线写 `registry.json` 与镜像后的 `banners/`。

## 常见失败与处置

| 现象 | 原因 | 处置 |
| --- | --- | --- |
| 插件工作流报「标签归属错误」 | 打了 `v1.2.3` 这类应用标签 | 插件标签改成 `<插件>-v<版本>` |
| 报「版本不一致」 | 标签版本与 `plugins/<插件>/meta/plugin.json` 的 `version` 不同 | 改 `plugin.json` 后重打标签 |
| 报「标识不一致」 | 侧车 `id` 与 `plugins/` 下的目录名不同 | 让两者一致，`id` 同时是市场里的插件键 |
| 报「插件未注册」 | `plugins/<插件>/CMakeLists.txt` 里没有 `dgl_add_plugin(dgl_<插件>_plugin ...)` | 补注册，目标名固定为 `dgl_<插件>_plugin` |
| 报「侧车缺失」或 `build 下没有 */plugins/<目标名>/plugin.json` | `META_DIR` 没指向侧车目录，或 `dgl_add_plugin` 参数漏写 | 检查 `META_DIR` 与构建后的复制路径 |
| 报「产物缺失」 | 动态库没落到 `plugins/` | 看失败日志里的候选路径，确认 CMake 目标构建成功 |
| 报「zip 结构错误」 | 根目录不是 `<目标名>/` 或缺少 `plugin.json` | 回到 `dgl_add_plugin` 的配置 |
| 应用发版报「缺少 Windows 安装包 / macOS dmg / Linux AppImage」 | `dist/` 里没有匹配挑包通配的文件 | 补构建产物，或核对产物命名 |
| `wrangler deploy` 报 `Cannot use assets with a binding in an assets-only Worker` | `[assets]` 里有 `binding` 却没有 `main` | 恢复 `main = "worker.js"` |
| 线上请求 HTTP 500 `error code: 1101` | 部署成了无脚本的纯 assets Worker | 同上，恢复「脚本 + ASSETS 绑定」 |
| 部署后某份清单 404 | 最近一次 deploy 的 `public/` 里没有该文件，整体替换把它删了 | 补齐 `public/` 后重新 `wrangler deploy`，两条线都要确认该带的文件 |
| 插件启用后提示缺少 `dglab_plugin_sdk` | 手动解压时只放了 `<目标名>/`，或用了被裁过的残包 | 重跑应用安装包，确认 SDK 与可执行文件同级 |
| 插件已发布但市场里看不到 | 资产命名不符 `<插件>-<版本>-<平台>.zip`，或 tag 不合契约 | 按契约重命名资产并重传 |

## 插件发布操作清单

1. 在 `plugins/<插件>/` 下写源码，侧车目录放 `plugin.json`，在该目录的 `CMakeLists.txt` 里用 `dgl_add_plugin(dgl_<插件>_plugin ... META_DIR meta)` 注册；用到 SDK 就补 `target_link_libraries(<目标名> PRIVATE dglab_plugin_sdk)`；Python 脚本放 `plugins/<插件>/meta/python/`。
2. 侧车 `id` 与 `plugins/` 下的目录名一致，`version` 与本轮标签版本一致。
3. 封面图片传到插件仓库 `banners/`，侧车 `banner` 填其绝对 https URL。
4. 先本地确认可编译：`cmake --build build --target dgl_<插件>_plugin --config Release`；同步更新 `CHANGELOG.md` 与 [release-notes.md](release-notes.md) 的对应小节。
5. 推送代码，打标签 `<插件>-v<主>.<次>.<修订>` 并 push。
6. 等 `plugin-release.yml` 绿灯：Release 上有四份 `<插件>-<版本>-<平台>.zip`，`publish` job 重新生成 `registry.json` 并部署 Worker。
7. 只改插件、不改应用版本时不碰 `config/main.json` 的 `app.version`，也不打 `v*` 标签。

标签打错需重建时先删远端标签再重推：

```bash
git push origin :refs/tags/warthunder-v0.1.0
git tag -d warthunder-v0.1.0
git tag warthunder-v0.1.0
git push origin warthunder-v0.1.0
```

插件仓库里已有的同名 Release 与旧资产由重跑覆盖；改版本号时把 `plugin.json` 与标签一起改到新版本。

相关文档：[plugin-development.md](plugin-development.md)（接口、侧车字段与构建示例）、[../deploy/cloudflare/README.md](../deploy/cloudflare/README.md)（Worker 目录结构、token 权限与本地预览）。
