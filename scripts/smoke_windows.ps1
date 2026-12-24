<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  Test of the release files on a real Windows (CI): the zip unzipped in an empty folder, then the silent install:
##  --version, --help, a project made, checked and exported, the web editor answers, the window stays open,
##  silent uninstall, nothing left
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Setup,
    [Parameter(Mandatory = $true)][string]$Zip
)
$ErrorActionPreference = "Stop"

$folder = Join-Path $env:ProgramFiles "xdraft"
$menu = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\xdraft"
$keys = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\xdraft", "HKLM:\Software\xdraft"
$port = 47650

# A folder with a space and an accent: the zip, the projects
$work = Join-Path $env:TEMP "xdraft smoke é"
Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $work | Out-Null

function Run([string]$Program, [string[]]$Arguments) {
    $output = & $Program @Arguments 2>&1 | Out-String
    Write-Host $output
    if ($LASTEXITCODE -ne 0) { throw "xdraft $Arguments failed ($LASTEXITCODE)" }
    return $output
}

function InPath() {
    return ([Environment]::GetEnvironmentVariable("Path", "Machine") -split ";") -contains $folder
}

function Test-Program([string]$Program, [string]$Name) {
    $null = Run $Program "--version"
    $null = Run $Program "--help"

    # The core: a project made, edited, checked and exported; the node packs are found next to the program
    $place = Join-Path $work "$Name projet é"
    $null = Run $Program "new", $place, "--name", "shop", "--packs", "object"
    $project = Join-Path $place "shop.xdraft"
    $added = Run $Program "-C", $project, "add", "core/Store", "class"
    if ($added -match "no pack of the project declares") { throw "the packs are not found next to the program" }
    $null = Run $Program "-C", $project, "check"
    $picture = Join-Path $place "design é.svg"
    $null = Run $Program "-C", $project, "export", "svg", $picture
    if (-not (Test-Path $picture)) { throw "no export written: $picture" }

    # Start-Process joins its arguments: the paths are quoted here
    $quoted = "`"$project`""

    # The web editor answers on the loopback
    $web = Start-Process -FilePath $Program -ArgumentList "-C", $quoted, "web", "--port", "$port" -PassThru -NoNewWindow `
        -RedirectStandardOutput (Join-Path $work "$Name-web.txt") -RedirectStandardError (Join-Path $work "$Name-web-errors.txt")
    $status = 0
    for ($i = 0; $i -lt 30 -and $status -ne 200 -and -not $web.HasExited; ++$i) {
        Start-Sleep -Seconds 1
        try { $status = (Invoke-WebRequest "http://127.0.0.1:$port/" -TimeoutSec 5).StatusCode } catch { $status = 0 }
    }
    if (-not $web.HasExited) { Stop-Process -Id $web.Id -Force; $web.WaitForExit() }
    if ($status -ne 200) {
        Get-Content (Join-Path $work "$Name-web-errors.txt") | Write-Host
        throw "the web editor does not answer"
    }

    # The window: still there after a few seconds (a missing dll or plugin ends it at once)
    $window = Start-Process -FilePath $Program -ArgumentList "-C", $quoted, "gui" -PassThru
    Start-Sleep -Seconds 8
    if ($window.HasExited) { throw "the window closed by itself ($($window.ExitCode))" }
    Stop-Process -Id $window.Id -Force
    $window.WaitForExit()
}

# ===== The zip: unzipped in an empty folder, nothing of MinGW on this machine =====
Expand-Archive -Path $Zip -DestinationPath (Join-Path $work "zip") -Force
$unzipped = Join-Path $work "zip\xdraft-windows-x64"
Test-Program (Join-Path $unzipped "xdraft.exe") "zip"

# Its install script, then its removal
$prefix = Join-Path $work "installed é"
& (Join-Path $unzipped "install.ps1") -Prefix $prefix
$null = Run (Join-Path $prefix "xdraft.exe") "--version"
& (Join-Path $unzipped "install.ps1") -Prefix $prefix -Uninstall
if (Test-Path $prefix) { throw "left after install.ps1 -Uninstall: $prefix" }

# ===== The setup =====
# A folder holding something else is refused (the uninstaller removes its folder)
$other = Join-Path $work "other"
New-Item -ItemType Directory -Force $other | Out-Null
Set-Content -Path (Join-Path $other "keep.txt") -Value "not of xdraft"
$refused = Start-Process -FilePath $Setup -ArgumentList "/S", "/D=$other" -Wait -PassThru
if ($refused.ExitCode -eq 0 -or (Test-Path (Join-Path $other "xdraft.exe"))) { throw "installed over a folder in use" }

$install = Start-Process -FilePath $Setup -ArgumentList "/S" -Wait -PassThru
if ($install.ExitCode -ne 0) { throw "the setup failed ($($install.ExitCode))" }
if (-not (Test-Path (Join-Path $folder "xdraft.exe"))) { throw "not installed: $folder" }
if (-not (InPath)) { throw "not in the PATH: $folder" }
if (-not (Test-Path $menu)) { throw "no Start menu entry" }
Test-Program (Join-Path $folder "xdraft.exe") "setup"

# The uninstaller runs from a copy of itself and returns at once: the folder is waited for
Start-Process -FilePath (Join-Path $folder "uninstall.exe") -ArgumentList "/S" -Wait
for ($i = 0; $i -lt 60 -and (Test-Path $folder); ++$i) { Start-Sleep -Seconds 1 }
$left = @($folder, $menu) + $keys | Where-Object { Test-Path $_ }
if ($left) { throw "left after the uninstall: $($left -join ', ')" }
if (InPath) { throw "left in the PATH: $folder" }

Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
Write-Host "setup and zip ok: install, run, uninstall"
exit 0 # else pwsh ends with the code of the last program, an expected failure included
