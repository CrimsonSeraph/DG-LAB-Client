# 分发链路

应用与插件各有一条发布线：应用打 `v<版本>` 标签触发发布；插件由手动触发 `workflow_dispatch` 发布，发布标签由工作流按输入拼成、建在插件仓库的 `main` 上，主仓库不打这类标签。两条线的产物都落在 GitHub Release 上，再由 Cloudflare 上的同一个静态资源 Worker 汇总成两份清单交给宿主读取。

两条线的产物互不包含：应用安装包与压缩包里没有插件（app 构建固定 `-DDGLAB_BUILD_PLUGINS=OFF`，各工作流断言安装目录与包内都不存在 `plugins/`），插件只经插件线构建，用户从插件市场装到 `<程序目录>/plugins/` 下。唯一同时属于两者的是共享库 `dglab_plugin_sdk`：随应用分发，不随插件 zip 分发。

## 两条发布线

| 维度       | 应用发布                              | 插件发布                                   |
| ---------- | ------------------------------------- | ------------------------------------------ |
| 触发方式   | 标签 `v<主>.<次>.<修订>`，如 `v1.0.0` | `workflow_dispatch` 手动填插件名与版本     |
| 工作流     | `.github/workflows/release-all.yml`   | `.github/workflows/plugin-release.yml`     |
| 构建范围   | 全部平台的全部产物                    | 只有输入点名的那个插件                     |
| 插件动态库 | 不含                                  | 每个插件一份 `<插件>-<版本>-<平台>.zip`    |
| 产物落点   | 主仓库 Release                        | 插件仓库 `DG-LAB-Client-Plugin` 的 Release |
| 生成的清单 | `manifest.json`（应用自更新）         | `registry.json`（插件市场）                |
| 消费方     | 客户端自更新                          | 客户端插件市场                             |

两条线互斥：应用发布只认 `v*` 标签，插件发布只由 `workflow_dispatch` 触发，互不交叉。主仓库不打 `<插件>-v<版本>` 这类标签——标签只存在于主仓库、插件仓库里没有，会让插件仓库的 Release 标签悬空；发布标签由工作流按输入拼成 `<插件>-v<版本>`，并显式 `--target main` 建在插件仓库自己的 `main` 上。

## 插件发布

### 输入与校验

通过 `workflow_dispatch` 手动填写插件名与版本：`<插件>` 为 `plugins/` 下的目录名，版本必须是三段数字。工作流按输入拼成发布标签 `<插件>-v<版本>`，并校验四项：`plugins/<插件>/meta/plugin.json` 存在、其中 `id` 等于输入的插件名、`version` 等于输入的版本、`plugins/<插件>/CMakeLists.txt` 含 `dgl_add_plugin(dgl_<插件>_plugin ...)`（根 `CMakeLists.txt` 按 `plugins/*/CMakeLists.txt` 扫描，见 [architecture.md](architecture.md)）。

发布标签不来自 `ref` 解析，而是由工作流按输入拼成，并 `--target main` 建在插件仓库自己的 `main` 上；主仓库不产生该标签。

侧车 `plugin.json` 的 `version` 是 zip 内的版本依据，与输入的版本不一致时 CI 以「版本不一致」失败；`id` 与目录名不一致时以「标识不一致」失败。

### 四个平台与产物结构

每个插件最多出四个 zip：`windows-x64`、`linux-x64`、`macos-x64`、`macos-arm64`，资产名 `<插件>-<版本>-<平台>.zip`（如 `warthunder-0.1.0-macos-arm64.zip`）。实际平台取「扩展支持平台 ∩ 插件 `platforms`」：例如声明 `EXTENSIONS unity_bepinex5` 的插件只出 `windows-x64` / `linux-x64` / `macos-x64`（不出 macos-arm64）；交集为空则 resolve 阶段报错、不发起构建。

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

`publish` job 在插件仓库创建或更新标签 `<插件>-v<版本>` 的 Release（`--target main`，指向插件仓库自己的 `main`），用 `gh release upload --clobber` 上传四份 zip；随后重新生成 `registry.json` 并部署 Worker。插件源码与动态库不进主仓库的 Release。

## 应用发布

### 标签与产物

`v<主>.<次>.<修订>` 触发 `release-all.yml`：各平台分别构建，汇总到 `dist/`，`release` job 生成 `manifest.json` 一并上传为 Release 资产。版本号的唯一来源是 `config/main.json` 的 `app.version`；标签与它不一致时只告警，产物文件名与 `manifest.version` 都取该值。

### manifest.json

```json
{
    "version": "1.0.0",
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

`release` job 按固定通配各挑一个文件：Windows 取 `DG-LAB-Client-*-win64*.exe`（NSIS 安装包）、macOS 取 `DG-LAB-Client-*-macos-arm64.dmg`、Linux 取 `DG-LAB-Client-*-linux-x64.AppImage`；任一匹配不到，整个 job 失败。

Release 里同时上传的 `zip`、`7z`、`tar.gz`、`tgz`、`deb`、`rpm`、`msi`、`pkg` 供用户手动下载，不参与自更新：客户端只读 `manifest.json` 里那一个 `file` / `url`。换推荐包形态改的是 `release` job 里的挑包规则。

### 插件 SDK 随应用分发

宿主与插件共用 `dglab_plugin_sdk`（Windows `dglab_plugin_sdk.dll`、Linux `libdglab_plugin_sdk.so`、macOS `libdglab_plugin_sdk.dylib`），它属于应用产物：

- 构建后与可执行文件同级（macOS 落在 `DG-LAB-Client.app/Contents/MacOS/`），安装规则把它装进安装目录。SDK 属代码项，`config/`、`python/`、`assets/` 这类资源在 macOS 上另有落点，见下节。
- 各平台安装包（NSIS exe / dmg / AppImage）与手动下载的 zip、7z、tar.gz、deb、rpm、msi 都带着它。
- 插件动态库对它只有一条链接依赖，运行时绑定到宿主进程里那一份；插件 zip 不打包它，插件线也不单独发布 SDK 副本。

插件在自己的 `plugins/<插件>/CMakeLists.txt` 里补一行 `target_link_libraries(<目标名> PRIVATE dglab_plugin_sdk)`，其余交给 `dgl_add_plugin`。

### 包内布局

可执行文件与代码项留在 `DG-LAB-Client.app/Contents/MacOS/`，资源类文件由 `DG-LAB-Client.app/Contents/Resources/` 承载：

| 文件 | macOS 落点 | Windows / Linux 落点 |
| --- | --- | --- |
| 可执行文件、插件 SDK（`libdglab_plugin_sdk.dylib`）、插件 dylib | `Contents/MacOS/` | 可执行文件同级 |
| `config/`、`python/`、`assets/` | `Contents/Resources/` | 可执行文件同级 |

app 构建固定 `-DDGLAB_BUILD_PLUGINS=OFF`，产物里的 `Contents/MacOS/` 只允许 Mach-O 与脚本，不放子目录；插件目录是运行时由插件市场装出来的，不在这道断言范围内。macOS 构建工作流对前者有硬断言。

### 运行期路径解析

资源根与可写配置根的分界由 `Dglab.Core:AppPaths`（`modules/core/AppPaths.cppm`）给出：

| 用途                      | macOS                               | Windows / Linux             |
| ------------------------- | ----------------------------------- | --------------------------- |
| 资源根 `resource_root()`  | `Contents/Resources`                | 可执行文件目录              |
| 可写配置根 `config_dir()` | `QStandardPaths::AppConfigLocation` | 可执行文件目录下的 `config` |

- macOS 首次启动把包内 `Resources/config/*.json` 复制到可写配置目录，已存在的文件不覆盖（`seed_config_dir`）；取不到 `AppConfigLocation` 时回退到资源根下的 `config`。
- 日志、日志导出目录与插件目录属于可写或代码项，按可执行文件目录解析（`resolve_app_relative`）。macOS 上这个基准是 `Contents/MacOS`，插件目录就是 `Contents/MacOS/plugins`。
- 取资源文件统一走 `resolve_resource`：空串返回资源根，绝对路径原样返回，相对路径按资源根拼接。
- 业务代码取资源路径一律走 `AppPaths`，不用 `QCoreApplication::applicationDirPath()` 手拼：它在 macOS 上指向 `Contents/MacOS`，拼出的路径会越过资源根。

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

- 插件清单：拉取成功后写入可写配置目录（`AppPaths::config_dir()`）下的 `market/registry.json`，Windows / Linux 即 `<程序目录>/config/market/registry.json`，macOS 落用户配置目录（紧凑 JSON，内容不变则不重写，写入走临时文件加原子改名）。启动时只读这份缓存并显示清单时间，不自动联网；只有「刷新清单」会重新拉取并覆盖缓存，网络失败保留现有列表。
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

## 插件发布操作清单

1. 在 `plugins/<插件>/` 下写源码，侧车目录放 `plugin.json`，在该目录的 `CMakeLists.txt` 里用 `dgl_add_plugin(dgl_<插件>_plugin ... META_DIR meta)` 注册；用到 SDK 就补 `target_link_libraries(<目标名> PRIVATE dglab_plugin_sdk)`；Python 脚本放 `plugins/<插件>/meta/python/`。
2. 侧车 `id` 与 `plugins/` 下的目录名一致，`version` 与本轮输入的版本一致。
3. 封面图片传到插件仓库 `banners/`，侧车 `banner` 填其绝对 https URL。
4. 先本地确认可编译：`cmake --build build --target dgl_<插件>_plugin --config Release`；同步更新 `plugins/<插件>/CHANGELOG.md` 与 `plugins/<插件>/docs/release-notes.md` 的对应版本小节（与侧车 `version` 同名）。
5. 推送代码，在 GitHub Actions 里手动触发 `plugin-release.yml`，填入插件名与本轮版本。
6. 等 `plugin-release.yml` 绿灯：Release 正文取自 `plugins/<插件>/docs/release-notes.md` 的当前版本小节（未命中回退 `CHANGELOG.md`，再未命中用元信息与安装说明）；Release 上有四份 `<插件>-<版本>-<平台>.zip`，`publish` job 重新生成 `registry.json` 并部署 Worker。
7. 只改插件、不改应用版本时不碰 `config/main.json` 的 `app.version`，也不打 `v*` 标签。

输入版本填错需重建时，先在插件仓库删掉对应 Release 与标签（标签由工作流建在插件仓库，主仓库没有可删的标签），再重新触发 `plugin-release.yml`：

```bash
gh release delete myplugin-v0.1.0 --repo CrimsonSeraph/DG-LAB-Client-Plugin --yes --cleanup-tag
```

插件仓库里已有的同名 Release 与旧资产由重跑覆盖；改版本号时把 `plugin.json` 与输入版本一起改到新版本，再触发工作流。

相关文档：[plugin-development.md](plugin-development.md)（接口、侧车字段与构建示例）、[../deploy/cloudflare/README.md](../deploy/cloudflare/README.md)（Worker 目录结构、token 权限与本地预览）。
