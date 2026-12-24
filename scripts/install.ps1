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

# ===== Uninstall =====
if ($Uninstall) {
    # Only a folder holding the program is removed
    if (-not (Test-Path (Join-Path $Prefix "xdraft.exe"))) { throw "no xdraft.exe in $Prefix" }
    Get-Process xdraft -ErrorAction SilentlyContinue | Stop-Process -Force
    Remove-Item -Recurse -Force $Prefix
    Remove-Item -Recurse -Force $StartMenu -ErrorAction SilentlyContinue
    $path = [Environment]::GetEnvironmentVariable("Path", "User") -split ";" | Where-Object { $_ -and $_ -ne $Prefix }
    [Environment]::SetEnvironmentVariable("Path", ($path -join ";"), "User")
    Say "removed (the settings stay in your user folders)"
    exit 0
}

# ===== Files =====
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
