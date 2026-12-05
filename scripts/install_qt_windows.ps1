<#
.SYNOPSIS
    从 Qt 官方仓库安装 Windows 版 Qt。

.DESCRIPTION
    Qt 6.11 起 Windows 包改为按架构分目录（qt6_6121/qt6_6121_msvc2022_64），而 aqtinstall
    仍按旧路径 qt6_6121/qt6_6121 拼 URL，install-qt-action 因此装不上 6.12.x。
    这里直接读该目录的 Updates.xml，下载基础包与指定模块的 7z 归档并解包。

    归档内路径相对，按 Updates.xml 的 Extract 目标（@TargetDir@/<版本>/<架构>）落地。
#>
param(
    [Parameter(Mandatory = $true)] [string] $Version,
    [string] $Arch = 'win64_msvc2022_64',
    [Parameter(Mandatory = $true)] [string] $TargetDir,
    [string[]] $Modules = @('qtwebsockets', 'qtconnectivity')
)

$ErrorActionPreference = 'Stop'

$compact = $Version -replace '\.', ''
$subArch = $Arch -replace '^win64_', ''
$installDir = Join-Path $TargetDir "$Version/$subArch"

function Normalize-Path {
    param([string] $Path)
    ($Path -replace '/', '\').TrimEnd('\')
}

function Export-QtEnv {
    param([string] $Dir)
    "QT_ROOT_DIR=$Dir" >> $env:GITHUB_ENV
    "QTDIR=$Dir" >> $env:GITHUB_ENV
    "$Dir\bin" >> $env:GITHUB_PATH
}

if (Test-Path (Join-Path $installDir 'bin/qmake.exe')) {
    Write-Host "Qt $Version 已就绪（缓存命中）：$installDir"
    Export-QtEnv $installDir
    exit 0
}

$sevenZip = 'C:\Program Files\7-Zip\7z.exe'
if (-not (Test-Path $sevenZip)) { throw "找不到 7z：$sevenZip" }

$folder = "qt6_$compact"
$baseUrl = "https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/$folder/${folder}_$subArch"

$updates = Join-Path $env:RUNNER_TEMP "qt-$compact-updates.xml"
Write-Host "下载 Qt 仓库元数据：$baseUrl/Updates.xml"
curl.exe -fsSL --retry 3 -o "$updates" "$baseUrl/Updates.xml"
if ($LASTEXITCODE -ne 0) { throw "下载 Updates.xml 失败" }

[xml] $doc = Get-Content -LiteralPath $updates -Raw

$prefix = "qt.qt6.$compact"
$wanted = @("$prefix.$Arch")
foreach ($m in $Modules) { $wanted += "$prefix.addons.$m.$Arch" }

$packages = @($doc.Updates.PackageUpdate | Where-Object { $wanted -contains $_.Name })
if ($packages.Count -ne $wanted.Count) {
    $found = ($packages | ForEach-Object { $_.Name }) -join ', '
    throw "归档清单不全：期望 $($wanted -join ', ')，实际 $found"
}

foreach ($pkg in $packages) {
    $extract = @($pkg.Operations.Operation | Where-Object { $_.name -eq 'Extract' }) | Select-Object -First 1
    if ($null -eq $extract) { throw "$($pkg.Name) 没有 Extract 操作" }
    $declared = Normalize-Path ("$($extract.Argument[0])" -replace '@TargetDir@', $TargetDir)
    if ($declared -ne (Normalize-Path $installDir)) {
        # 版本/架构换名时这里先失败，避免解到别处
        throw "Extract 目标与预期不符：仓库给 $declared，预期 $installDir"
    }

    foreach ($archive in ($pkg.DownloadableArchives -split ',')) {
        $name = $archive.Trim()
        if (-not $name) { continue }
        # 仓库里的归档文件名带包版本前缀（<Version><归档名>）
        $url = "$baseUrl/$($pkg.Name)/$($pkg.Version)$name"
        $file = Join-Path $env:RUNNER_TEMP "$($pkg.Version)$name"
        Write-Host "下载 $($pkg.Version)$name"
        curl.exe -fsSL --retry 3 -o "$file" "$url"
        if ($LASTEXITCODE -ne 0) { throw "下载失败：$url" }

        # 归档旁的 .sha1 只含 40 位摘要；缺失时只告警，不拦
        $expected = (& curl.exe -fsSL --retry 2 "$url.sha1" 2>$null)
        if ($LASTEXITCODE -eq 0 -and $expected) {
            $actual = (Get-FileHash -LiteralPath $file -Algorithm SHA1).Hash.ToLower()
            if ($actual -ne $expected.Trim().ToLower()) {
                Remove-Item -LiteralPath $file -Force
                throw "校验和不符：$name（期望 $($expected.Trim())，实际 $actual）"
            }
            Write-Host "  校验通过"
        } else {
            Write-Host "::warning title=缺少校验和::$name 没有 sha1 旁文件，跳过校验"
        }
        New-Item -ItemType Directory -Force -Path $installDir | Out-Null
        Write-Host "解包 $name"
        & $sevenZip x -y "-o$installDir" "$file" | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "解包 $name 失败" }
        Remove-Item -LiteralPath $file -Force
    }
}

$qmake = Join-Path $installDir 'bin/qmake.exe'
if (-not (Test-Path $qmake)) {
    Write-Host "解包后目录内容："
    Get-ChildItem -LiteralPath $installDir | Select-Object -First 20 | ForEach-Object { Write-Host "  $($_.Name)" }
    throw "安装目录缺少 bin/qmake.exe：$installDir"
}
& $qmake -query QT_VERSION
if ($LASTEXITCODE -ne 0) { throw "qmake 无法运行" }

Export-QtEnv $installDir
Write-Host "Qt $Version 安装完成：$installDir"
