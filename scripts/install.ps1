<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  install.ps1

File Description:
##  Install xdraft on Windows from its zip (release or local), for the current user: files, PATH, Start menu
#>
[CmdletBinding()]
param(
    [string]$Zip = "",                  # local xdraft-windows-x64.zip (default: the folder of this script, else the latest release)
    [string]$Repo = "TsukiNi22/xdraft",
    [string]$Prefix = "$env:LOCALAPPDATA\Programs\xdraft",
    [switch]$Uninstall
)
$ErrorActionPreference = "Stop"

function Say([string]$Text) { Write-Host "xdraft " -ForegroundColor Green -NoNewline; Write-Host $Text }
$StartMenu = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\xdraft"
$List = Join-Path $Prefix "installed.txt"   # the files copied there: all the removal deletes

# ===== Uninstall =====
if ($Uninstall) {
    # Only a folder holding the program is taken
    if (-not (Test-Path (Join-Path $Prefix "xdraft.exe"))) { throw "no xdraft.exe in $Prefix" }
    Get-Process xdraft -ErrorAction SilentlyContinue | Stop-Process -Force
    Remove-Item -Recurse -Force $StartMenu -ErrorAction SilentlyContinue
    # Only the listed files, then their folders when nothing else is in them: -Prefix may hold other files
    if (Test-Path -LiteralPath $List) {
        $files = @(Get-Content -LiteralPath $List -Encoding UTF8)
        foreach ($file in $files) { Remove-Item -LiteralPath (Join-Path $Prefix $file) -Force -ErrorAction SilentlyContinue }
        Remove-Item -LiteralPath $List -Force
        $folders = foreach ($file in $files) {
            for ($parent = Split-Path -Parent $file; $parent; $parent = Split-Path -Parent $parent) { $parent }
        }
        $deepest = @($folders | Sort-Object -Unique -Descending | ForEach-Object { Join-Path $Prefix $_ }) + $Prefix
        foreach ($folder in $deepest) {
            # The current folder of a terminal cannot be removed: left empty, the rest goes on
            if ((Test-Path -LiteralPath $folder) -and -not (Get-ChildItem -LiteralPath $folder -Force)) {
                Remove-Item -LiteralPath $folder -Force -ErrorAction SilentlyContinue
            }
        }
    } else {
        Say "no list of installed files in ${Prefix}: nothing deleted there"
    }
    $path = [Environment]::GetEnvironmentVariable("Path", "User") -split ";" | Where-Object { $_ -and $_ -ne $Prefix }
    [Environment]::SetEnvironmentVariable("Path", ($path -join ";"), "User")
    Say "removed (the settings stay in your user folders)"
    exit 0
}

# ===== Files =====
# A folder of its own or an update: never mixed with files of something else
if ((Test-Path -LiteralPath $Prefix) -and (Get-ChildItem -LiteralPath $Prefix -Force) -and -not (Test-Path -LiteralPath (Join-Path $Prefix "xdraft.exe"))) {
    Say "$Prefix is not empty: choose a folder of its own"
    exit 2
}
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $Zip -and (Test-Path (Join-Path $here "xdraft.exe"))) {
    $source = $here                     # run from the extracted zip
} else {
    if (-not $Zip) {
        Say "downloading the latest release of $Repo"
        $Zip = Join-Path $env:TEMP "xdraft-windows-x64.zip"
        # The newest release carrying the zip (pre-releases included: releases/latest skips them)
        $asset = Invoke-RestMethod "https://api.github.com/repos/$Repo/releases" | ForEach-Object { $_.assets } |
            Where-Object { $_.name -eq "xdraft-windows-x64.zip" } | Select-Object -First 1
        if (-not $asset) { throw "No xdraft-windows-x64.zip in the releases of $Repo" }
        Invoke-WebRequest $asset.browser_download_url -OutFile $Zip
    }
    $extract = Join-Path $env:TEMP "xdraft-install"
    Remove-Item -Recurse -Force $extract -ErrorAction SilentlyContinue
    Expand-Archive -Path $Zip -DestinationPath $extract -Force
    $source = (Get-ChildItem $extract -Recurse -Filter xdraft.exe | Select-Object -First 1).DirectoryName
}
Get-Process xdraft -ErrorAction SilentlyContinue | Stop-Process -Force
New-Item -ItemType Directory -Force $Prefix | Out-Null
Copy-Item -Recurse -Force (Join-Path $source "*") $Prefix
Push-Location -LiteralPath $source
$files = @(Get-ChildItem -Recurse -File | Resolve-Path -Relative | ForEach-Object { $_ -replace '^\.\\', '' } |
    Where-Object { $_ -ne "installed.txt" })
Pop-Location
# What an older version installed and this one no longer has, then its folders left empty; nothing else
if (Test-Path -LiteralPath $List) {
    foreach ($file in @(Get-Content -LiteralPath $List -Encoding UTF8)) {
        if (-not $file -or $files -contains $file) { continue }
        if ([IO.Path]::IsPathRooted($file) -or ($file -split "[\\/]") -contains "..") { continue }
        Remove-Item -LiteralPath (Join-Path $Prefix $file) -Force -ErrorAction SilentlyContinue
        for ($parent = Split-Path -Parent $file; $parent; $parent = Split-Path -Parent $parent) {
            $path = Join-Path $Prefix $parent
            if ((Test-Path -LiteralPath $path) -and -not (Get-ChildItem -LiteralPath $path -Force)) {
                Remove-Item -LiteralPath $path -Force
            }
        }
    }
}
$files | Sort-Object -Unique | Set-Content -LiteralPath $List -Encoding UTF8
Say "files in $Prefix"

# ===== PATH =====
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
if (($userPath -split ";") -notcontains $Prefix) {
    [Environment]::SetEnvironmentVariable("Path", "$userPath;$Prefix", "User")
    Say "added to the PATH (new terminals): xdraft"
}

# ===== Shortcut =====
$shell = New-Object -ComObject WScript.Shell
New-Item -ItemType Directory -Force $StartMenu | Out-Null
$link = $shell.CreateShortcut((Join-Path $StartMenu "xdraft.lnk"))
$link.TargetPath = Join-Path $Prefix "xdraft.exe"
$link.Arguments = "gui"
$link.WorkingDirectory = $Prefix
$link.Description = "Design, check and map the architecture of a project"
$link.Save()
Say "installed: $(& (Join-Path $Prefix 'xdraft.exe') --version)"
