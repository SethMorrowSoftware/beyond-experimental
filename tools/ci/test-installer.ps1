<#
.SYNOPSIS
    Installs the OXT-Beyond setup program silently for the current user,
    checks the installation, runs the smoke test on it and uninstalls it.

.DESCRIPTION
    1. Refuses to run when OXT-Beyond is already installed for the current
       user: the test would replace that installation and then remove it.
    2. Runs the setup program with
         /CURRENTUSER /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /SP- /NOCANCEL
         /DIR=<new temporary folder> /LOG=<file> /MERGETASKS="desktopicon"
       The folder is under RUNNER_TEMP on GitHub Actions, otherwise under the
       user's temporary folder. Then it writes into the folder the files
       that an older version and a user leave in the dictionaries' data,
       and runs the setup program again, as a newer version is installed
       over an older one: the older version's entries must be gone
       afterwards, and the entries the user added to the text dictionary
       must still be there.
    3. Checks the exit codes, the older version's and the user's entries,
       the key files, that every file of the staged layout was installed
       with the same size (when the staged layout is found), .version, the
       uninstall registration in HKCU, the Start menu and desktop
       shortcuts, the .oxtstack and .oxtscript associations, and that the
       Users group has Modify on the folders and files the IDE writes to
       at run time.
    4. Runs tools/ci/smoke-test.ps1 -InstallDir on the installed folder.
    5. Runs the uninstaller silently and checks that the registration, the
       installed files, the shortcuts and the associations are gone. Files
       that were not installed but are left in the folder are listed as a
       warning (the program created them at run time).

    If a check fails after the installation, the uninstaller still runs, so
    the machine is left as it was. When .oxtstack or .oxtscript are already
    associated with another program for this user, the association task is
    left out (and not checked) so that the test does not remove it.

    The setup and uninstall logs are written to -LogDir. Exits with 0 when
    every check passed, 1 otherwise. Under GitHub Actions it adds a short
    report to the job summary.

    Written to run under Windows PowerShell 5.1 and PowerShell 7.

.PARAMETER Setup
    The OXT-Beyond-<version>-win-x86_64-setup.exe (or -core-setup.exe) to test.

.PARAMETER InstallDir
    Folder to install into. It must not exist or be empty. Default: a new
    folder OXT-Beyond-test-<random> under RUNNER_TEMP or the temporary folder.

.PARAMETER Stage
    Staged installed layout to compare the installed files with. Default:
    stage\OXT-Beyond-<version> next to the setup program, if it exists.

.PARAMETER RepoRoot
    Repository root. Default: two levels up from this script.

.PARAMETER LogDir
    Folder for the setup, uninstall and smoke test logs. Default:
    <RUNNER_TEMP>\build-logs\installer under GitHub Actions, otherwise a new
    temporary folder (printed).

.PARAMETER TimeoutSeconds
    How long to wait for the setup program and for the uninstaller.
    Default: 900.

.PARAMETER SkipSmokeTest
    Do not run the smoke test on the installed program.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Setup,
    [string]$InstallDir,
    [string]$Stage,
    [string]$RepoRoot,
    [string]$LogDir,
    [ValidateRange(60, 7200)]
    [int]$TimeoutSeconds = 900,
    [switch]$SkipSmokeTest
)

Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'

$ProductName = 'OXT-Beyond'
# beyond-experimental's Start menu folder and desktop shortcut (InstallName in
# oxt-beyond.iss), kept apart from a released OXT-Beyond's
$InstallName = 'OXT-Beyond Experimental'
$ExeName = 'OXT-Beyond.exe'
$Publisher = 'OXT-Beyond contributors'
$RepoUrl = 'https://github.com/SethMorrowSoftware/beyond-experimental'
# The file types' programmatic identifiers (oxt-beyond.iss): its own, never a
# released OXT-Beyond's OXTBeyond.*
$ProgIds = @(@('.oxtstack', 'OXTBeyondExperimental.Stack'), @('.oxtscript', 'OXTBeyondExperimental.Script'))
$UsersSid = 'S-1-5-32-545'
$utf8 = New-Object System.Text.UTF8Encoding($false)

# --- Arguments ---
if (-not $RepoRoot) { $RepoRoot = Join-Path $PSScriptRoot '..\..' }
$RepoRoot = (Resolve-Path -LiteralPath $RepoRoot).ProviderPath.TrimEnd('\')
$Setup = (Resolve-Path -LiteralPath $Setup).ProviderPath
$Version = ([System.IO.File]::ReadAllText((Join-Path $RepoRoot 'ide\.version'))).Trim()
# The full setup program, or the Core one (build-installer.ps1 -Flavor Core)
$expectedSetupNames = @("$ProductName-$Version-win-x86_64-setup.exe", "$ProductName-$Version-win-x86_64-core-setup.exe")
if ($expectedSetupNames -notcontains (Split-Path -Leaf $Setup)) {
    Write-Warning "Expected a setup program named $($expectedSetupNames -join ' or ') (ide\.version is $Version)."
}

# The uninstall registry key is named after the fixed AppId in the script
$issPath = Join-Path $RepoRoot 'Installer\oxt-beyond\oxt-beyond.iss'
$appIdMatch = [regex]::Match([System.IO.File]::ReadAllText($issPath), '(?m)^\s*AppId\s*=\s*\{\{([0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12})\}')
if (-not $appIdMatch.Success) { throw "AppId not found in $issPath" }
$UninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{' + $appIdMatch.Groups[1].Value + '}_is1'

$tempBase = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { [System.IO.Path]::GetTempPath() }
$suffix = [guid]::NewGuid().ToString('N').Substring(0, 8)
$createdInstallDir = $false
if (-not $InstallDir) {
    $InstallDir = Join-Path $tempBase "$ProductName-test-$suffix"
    $createdInstallDir = $true
}
$InstallDir = [System.IO.Path]::GetFullPath($InstallDir).TrimEnd('\')
if ((Test-Path -LiteralPath $InstallDir) -and @(Get-ChildItem -LiteralPath $InstallDir -Force).Count -gt 0) {
    throw "Install folder $InstallDir exists and is not empty."
}
if (-not $LogDir) {
    $LogDir = if ($env:RUNNER_TEMP) { Join-Path $env:RUNNER_TEMP 'build-logs\installer' } else { Join-Path $tempBase "$ProductName-test-logs-$suffix" }
}
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$LogDir = (Resolve-Path -LiteralPath $LogDir).ProviderPath.TrimEnd('\')
$installLog = Join-Path $LogDir 'setup-install.log'
$reinstallLog = Join-Path $LogDir 'setup-install-again.log'
$uninstallLog = Join-Path $LogDir 'setup-uninstall.log'

if (-not $Stage) {
    $candidate = Join-Path (Split-Path -Parent $Setup) "stage\$ProductName-$Version"
    if (Test-Path -LiteralPath $candidate -PathType Container) { $Stage = $candidate }
}
if ($Stage) { $Stage = (Resolve-Path -LiteralPath $Stage).ProviderPath.TrimEnd('\') }

# --- Helpers ---

$checks = New-Object System.Collections.Generic.List[object]
function Add-Check([string]$Name, [bool]$Passed, [string]$Detail) {
    $checks.Add((New-Object PSObject -Property @{ Name = $Name; Passed = $Passed; Detail = $Detail }))
    $mark = if ($Passed) { 'ok  ' } else { 'FAIL' }
    $text = if ($Detail) { "$Name ($Detail)" } else { $Name }
    Write-Host "  [$mark] $text"
}

# 64-bit registry view, as used by the 64-bit install mode
$registryView = if ([Environment]::Is64BitOperatingSystem) { [Microsoft.Win32.RegistryView]::Registry64 } else { [Microsoft.Win32.RegistryView]::Default }
function Open-RegKey([Microsoft.Win32.RegistryHive]$Hive, [string]$SubKey) {
    $base = [Microsoft.Win32.RegistryKey]::OpenBaseKey($Hive, $registryView)
    try { return $base.OpenSubKey($SubKey) } finally { $base.Dispose() }
}
function Test-RegKey([Microsoft.Win32.RegistryHive]$Hive, [string]$SubKey) {
    $key = Open-RegKey $Hive $SubKey
    if ($null -eq $key) { return $false }
    $key.Dispose()
    return $true
}
# $null when the key or value does not exist; '' is the default value
function Get-RegValue([Microsoft.Win32.RegistryHive]$Hive, [string]$SubKey, [string]$Name) {
    $key = Open-RegKey $Hive $SubKey
    if ($null -eq $key) { return $null }
    try {
        if (@($key.GetValueNames()) -notcontains $Name) { return $null }
        return $key.GetValue($Name)
    }
    finally { $key.Dispose() }
}
$HKCU = [Microsoft.Win32.RegistryHive]::CurrentUser
$HKLM = [Microsoft.Win32.RegistryHive]::LocalMachine

function Test-SamePath([string]$A, [string]$B) {
    if ($null -eq $A -or $null -eq $B) { return $false }
    return ($A.Trim('"').TrimEnd('\') -ieq $B.Trim('"').TrimEnd('\'))
}

# Run a GUI-subsystem program and wait for it; returns the exit code
function Invoke-Program([string]$File, [string]$Arguments) {
    Write-Host "> `"$File`" $Arguments"
    $process = Start-Process -FilePath $File -ArgumentList $Arguments -PassThru
    # Read the handle now, or ExitCode is empty after the process has exited
    $null = $process.Handle
    if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
        Stop-Process -Id $process.Id -Force -ErrorAction SilentlyContinue
        throw "$File did not finish within $TimeoutSeconds seconds"
    }
    $process.WaitForExit()
    return $process.ExitCode
}

# Whether a file or folder is there, for one the uninstaller may be
# deleting. Windows keeps a deleted file's name until its last handle is
# closed (the uninstaller's own program, which a copy of itself in TEMP
# deletes), and answers "access denied" for it meanwhile; Test-Path then
# fails with "Access to the path ... is denied", which under
# $ErrorActionPreference = 'Stop' ended the whole test in the wait for
# that file to go (run 50422229562, after "Uninstaller exit code is 0").
# Such a file is still there: the caller waits for it to go, and one that
# stays is found by the checks that follow
function Test-PathThere([string]$Path) {
    try { return (Test-Path -LiteralPath $Path) }
    catch {
        if ($_.Exception -is [System.UnauthorizedAccessException]) { return $true }
        throw
    }
}

# Relative paths of the files under a folder
function Get-RelativeFiles([string]$Dir) {
    $prefix = $Dir.TrimEnd('\').Length + 1
    foreach ($f in @(Get-ChildItem -LiteralPath $Dir -Recurse -File -Force)) {
        New-Object PSObject -Property @{ Path = $f.FullName.Substring($prefix); Length = $f.Length }
    }
}

# Whether the Users group has an Allow rule with Modify on a file or folder
# (explicit or inherited)
function Test-UsersModify([string]$Path) {
    $modify = [System.Security.AccessControl.FileSystemRights]::Modify
    foreach ($rule in @((Get-Acl -LiteralPath $Path).Access)) {
        if ($rule.AccessControlType -ne [System.Security.AccessControl.AccessControlType]::Allow) { continue }
        if (($rule.FileSystemRights -band $modify) -ne $modify) { continue }
        try { $sid = $rule.IdentityReference.Translate([System.Security.Principal.SecurityIdentifier]).Value } catch { continue }
        if ($sid -eq $UsersSid) { return $true }
    }
    return $false
}

function Get-ShortcutTarget([string]$Path) {
    $shell = New-Object -ComObject WScript.Shell
    try { return $shell.CreateShortcut($Path).TargetPath }
    finally { [void][System.Runtime.InteropServices.Marshal]::ReleaseComObject($shell) }
}

# --- Before installing ---
Write-Host "Setup      : $Setup"
Write-Host "Version    : $Version"
Write-Host "Install to : $InstallDir"
Write-Host "Stage      : $(if ($Stage) { $Stage } else { '(not found; staged files are not compared)' })"
Write-Host "Logs       : $LogDir"
Write-Host ''

if (Test-RegKey $HKCU $UninstallKey) {
    $existing = Get-RegValue $HKCU $UninstallKey 'InstallLocation'
    throw "$ProductName is already installed for this user ($existing). Uninstall it first: this test would replace it and then remove it."
}
if (Test-RegKey $HKLM $UninstallKey) {
    Write-Warning "$ProductName is installed for all users on this machine; the test installs a separate copy for the current user."
}

$testAssociations = $true
# Whether Applications\OXT-Beyond.exe is there before the test (a released
# OXT-Beyond's): it must be the same after it
$applicationsKeyBefore = Test-RegKey $HKCU "Software\Classes\Applications\$ExeName"
foreach ($pair in $ProgIds) {
    $current = Get-RegValue $HKCU "Software\Classes\$($pair[0])" ''
    if ($current -and $current -ne $pair[1]) {
        Write-Warning "$($pair[0]) is associated with '$current' for this user; the file association task is left out of the test."
        $testAssociations = $false
    }
}
$programsDir = [Environment]::GetFolderPath('Programs')
$desktopDir = [Environment]::GetFolderPath('DesktopDirectory')
$groupDir = Join-Path $programsDir $InstallName
$appLink = Join-Path $groupDir "$InstallName.lnk"
$uninstallLink = Join-Path $groupDir "Uninstall $InstallName.lnk"
$desktopLink = Join-Path $desktopDir "$InstallName.lnk"
$testDesktopLink = -not (Test-Path -LiteralPath $desktopLink)
if (-not $testDesktopLink) {
    Write-Warning "$desktopLink exists already; the desktop shortcut task is left out of the test."
}
if (Test-Path -LiteralPath $groupDir) {
    throw "The Start menu folder $groupDir exists already; remove it first (the test would remove it)."
}
$taskList = @()
$taskList += $(if ($testDesktopLink) { 'desktopicon' } else { '!desktopicon' })
# fileassoc is unticked by default in beyond-experimental, so ask for it
$taskList += $(if ($testAssociations) { 'fileassoc' } else { '!fileassoc' })
$tasks = $taskList -join ','

$installed = $false
$uninstalled = $false
$installedFiles = @{}
try {
    # --- Install ---
    Write-Host 'Installing ...'
    $timer = [System.Diagnostics.Stopwatch]::StartNew()
    $arguments = "/CURRENTUSER /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /SP- /NOCANCEL /DIR=`"$InstallDir`" /LOG=`"$installLog`" /MERGETASKS=`"$tasks`""
    $code = Invoke-Program $Setup $arguments
    $installed = $true
    Write-Host ('Setup finished in {0:N0} s with exit code {1}' -f $timer.Elapsed.TotalSeconds, $code)
    Add-Check 'Setup exit code is 0' ($code -eq 0) "$code"
    if ($code -ne 0) { throw "Setup failed with exit code $code; see $installLog" }

    # --- Install again, over an older version's dictionary data ---
    # Setup deletes the dictionaries' data before it installs ([InstallDelete]
    # in the .iss), so that the entries an older version installed do not
    # show up next to the new ones, and leaves the entries a user added to
    # the text dictionary (exports\<...>\plugins).
    Write-Host ''
    $data = 'Documentation\html_viewer\resources\data'
    $oldFiles = @(
        "$data\api_livecode_script\old.js",
        "$data\api_livecode_builder\old.js",
        "$data\api_script\script.js",
        "$data\api_builder\builder.js",
        "$data\api\exports\xtalk\resaved\old entry.txt",
        "$data\api\exports\builder\resaved\old entry.txt",
        "$data\api\exports\datagrid\resaved\old entry.txt"
    )
    $userFiles = @(
        "$data\api\exports\xtalk\plugins\my entry.txt",
        "$data\api\exports\builder\plugins\my entry.txt"
    )
    foreach ($rel in ($oldFiles + $userFiles)) {
        $path = Join-Path $InstallDir $rel
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $path) | Out-Null
        [System.IO.File]::WriteAllText($path, "written by test-installer.ps1`n", $utf8)
    }
    Write-Host "Installing again, over $($oldFiles.Count) entries of an older version and $($userFiles.Count) of a user ..."
    $timer = [System.Diagnostics.Stopwatch]::StartNew()
    $arguments = "/CURRENTUSER /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /SP- /NOCANCEL /DIR=`"$InstallDir`" /LOG=`"$reinstallLog`" /MERGETASKS=`"$tasks`""
    $code = Invoke-Program $Setup $arguments
    Write-Host ('Setup finished in {0:N0} s with exit code {1}' -f $timer.Elapsed.TotalSeconds, $code)
    Add-Check 'Setup over the installed copy exit code is 0' ($code -eq 0) "$code"
    if ($code -ne 0) { throw "Setup failed with exit code $code; see $reinstallLog" }
    $left = @($oldFiles | Where-Object { Test-Path -LiteralPath (Join-Path $InstallDir $_) })
    Add-Check "Older version's dictionary entries removed ($($oldFiles.Count))" ($left.Count -eq 0) ($left -join ', ')
    $lost = @($userFiles | Where-Object { -not (Test-Path -LiteralPath (Join-Path $InstallDir $_) -PathType Leaf) })
    Add-Check "Text dictionary entries the user added kept ($($userFiles.Count))" ($lost.Count -eq 0) ($lost -join ', ')
    # Setup did not install these, so they are not among the installed files
    foreach ($rel in ($left + $userFiles)) {
        Remove-Item -LiteralPath (Join-Path $InstallDir $rel) -Force -ErrorAction SilentlyContinue
    }

    Write-Host ''
    Write-Host 'Installed files:'
    $keyFiles = @(
        $ExeName, '.version', '.buildnumber', 'edition.txt', 'about.dat',
        'LICENSE', 'LICENSE-EXCEPTION.md', 'ADDITIONAL-TERMS.md', 'THIRD-PARTY-NOTICES.md',
        'revsecurity.dll', 'revpdfprinter.dll', 'unins000.exe', 'unins000.dat',
        'Toolset\home.livecodescript',
        'Externals\Externals.txt', 'Externals\revdb.dll', 'Externals\revxml.dll', 'Externals\revzip.dll',
        'Externals\Database Drivers\dbsqlite.dll',
        'Toolchain\lc-compile.exe',
        'Runtime\Windows\x86-64\Standalone',
        'Documentation\html_viewer\resources\data\api\exports\xtalk\index.txt'
    )
    $missing = @($keyFiles | Where-Object { -not (Test-Path -LiteralPath (Join-Path $InstallDir $_) -PathType Leaf) })
    Add-Check "Key files present ($($keyFiles.Count))" ($missing.Count -eq 0) ($missing -join ', ')
    $emptyDirs = @('builder', 'datagrid') | ForEach-Object { "Documentation\html_viewer\resources\data\api\exports\$_\plugins" }
    $missingDirs = @($emptyDirs | Where-Object { -not (Test-Path -LiteralPath (Join-Path $InstallDir $_) -PathType Container) })
    Add-Check 'Empty dictionary plugin folders present' ($missingDirs.Count -eq 0) ($missingDirs -join ', ')

    $versionFile = Join-Path $InstallDir '.version'
    $installedVersion = if (Test-Path -LiteralPath $versionFile) { ([System.IO.File]::ReadAllText($versionFile)).Trim() } else { '' }
    Add-Check ".version is $Version" ($installedVersion -eq $Version) $installedVersion
    $buildFile = Join-Path $InstallDir '.buildnumber'
    $buildNumber = if (Test-Path -LiteralPath $buildFile) { ([System.IO.File]::ReadAllText($buildFile)).Trim() } else { '' }
    Add-Check '.buildnumber is a number' ($buildNumber -match '^\d+$') $buildNumber

    foreach ($f in @(Get-RelativeFiles $InstallDir)) { $installedFiles[$f.Path] = $f.Length }
    if ($Stage) {
        $absent = New-Object System.Collections.Generic.List[string]
        $differ = New-Object System.Collections.Generic.List[string]
        $staged = @{}
        foreach ($f in @(Get-RelativeFiles $Stage)) {
            $staged[$f.Path] = $true
            if (-not $installedFiles.ContainsKey($f.Path)) { $absent.Add($f.Path) }
            elseif ($installedFiles[$f.Path] -ne $f.Length) { $differ.Add($f.Path) }
        }
        $extra = @($installedFiles.Keys | Where-Object { -not $staged.ContainsKey($_) -and $_ -notlike 'unins000.*' })
        Add-Check "All $($staged.Count) staged files installed" ($absent.Count -eq 0) ((@($absent) | Select-Object -First 10) -join ', ')
        Add-Check 'Installed sizes match the staged files' ($differ.Count -eq 0) ((@($differ) | Select-Object -First 10) -join ', ')
        # The installer stores the IDE's CEF once, from the runtime's copy,
        # when the two are identical (build-installer.ps1, SharedCefSource):
        # both installed folders must hold the staged bytes exactly.
        $cefDiffer = New-Object System.Collections.Generic.List[string]
        $cefCount = 0
        foreach ($cef in @('Externals\CEF', 'Runtime\Windows\x86-64\Externals\CEF')) {
            $stagedCef = Join-Path $Stage $cef
            if (-not (Test-Path -LiteralPath $stagedCef -PathType Container)) { continue }
            foreach ($f in @(Get-RelativeFiles $stagedCef)) {
                $cefCount++
                $installed = Join-Path (Join-Path $InstallDir $cef) $f.Path
                $want = (Get-FileHash -LiteralPath (Join-Path $stagedCef $f.Path) -Algorithm SHA256).Hash
                $got = if (Test-Path -LiteralPath $installed -PathType Leaf) { (Get-FileHash -LiteralPath $installed -Algorithm SHA256).Hash } else { '' }
                if ($got -ne $want) { $cefDiffer.Add("$cef\$($f.Path)") }
            }
        }
        Add-Check "CEF files installed byte for byte ($cefCount)" ($cefDiffer.Count -eq 0) ((@($cefDiffer) | Select-Object -First 10) -join ', ')
        # Setup replaces the copies under Runtime that are the same as
        # another installed file with hard links to it (LinkIdenticalFiles
        # in the script's [Code], build-installer.ps1 HardLinkList), here
        # after an install over an installed copy whose links Setup had made
        # already. When the IDE's CEF is the runtime's, the runtime's
        # libcef.dll must be one; the bytes of every file were checked
        # above.
        $ideCef = Join-Path $Stage 'Externals\CEF\libcef.dll'
        $runtimeCef = Join-Path $Stage 'Runtime\Windows\x86-64\Externals\CEF\libcef.dll'
        if ((Test-Path -LiteralPath $ideCef -PathType Leaf) -and (Test-Path -LiteralPath $runtimeCef -PathType Leaf) -and
            ((Get-FileHash -LiteralPath $ideCef -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath $runtimeCef -Algorithm SHA256).Hash)) {
            $linkedFiles = 0
            $linkedBytes = [int64]0
            foreach ($f in @(Get-ChildItem -LiteralPath (Join-Path $InstallDir 'Runtime') -Recurse -File -Force)) {
                if ($f.LinkType -eq 'HardLink') { $linkedFiles++; $linkedBytes += $f.Length }
            }
            $installedCef = Join-Path $InstallDir 'Runtime\Windows\x86-64\Externals\CEF\libcef.dll'
            $cefNames = @(& fsutil hardlink list $installedCef 2>$null | Where-Object { $_ })
            $detail = '{0} files under Runtime, {1:N0} MB on the disk once; libcef.dll: {2}' -f $linkedFiles, ($linkedBytes / 1MB), ($cefNames -join ' | ')
            Write-Host "Hard links: $detail"
            Add-Check "The runtime's libcef.dll is a hard link to the IDE's" ($cefNames.Count -eq 2) $detail
        }
        if ($extra.Count -gt 0) {
            Write-Warning ("Installed files that are not in the staged layout: " + ((@($extra) | Select-Object -First 10) -join ', '))
        }
    }

    # --- Registration ---
    Write-Host ''
    Write-Host 'Uninstall registration (HKCU):'
    $registered = Test-RegKey $HKCU $UninstallKey
    Add-Check 'Uninstall key exists' $registered "HKCU\$UninstallKey"
    if ($registered) {
        # Setup adds a suffix to DisplayName when another entry already has
        # the same name (for example an installation for all users)
        $value = Get-RegValue $HKCU $UninstallKey 'DisplayName'
        Add-Check "DisplayName is '$InstallName $Version'" ("$value" -like "$InstallName $Version*") "$value"
        $expect = [ordered]@{
            DisplayVersion = $Version
            Publisher      = $Publisher
            URLInfoAbout   = $RepoUrl
            HelpLink       = "$RepoUrl/issues"
            URLUpdateInfo  = "$RepoUrl/releases"
        }
        foreach ($name in $expect.Keys) {
            $value = Get-RegValue $HKCU $UninstallKey $name
            Add-Check "$name is '$($expect[$name])'" ($value -eq $expect[$name]) "$value"
        }
        $value = Get-RegValue $HKCU $UninstallKey 'InstallLocation'
        Add-Check 'InstallLocation is the install folder' (Test-SamePath $value $InstallDir) "$value"
        $value = Get-RegValue $HKCU $UninstallKey 'DisplayIcon'
        Add-Check "DisplayIcon is $ExeName" (Test-SamePath $value (Join-Path $InstallDir $ExeName)) "$value"
        $value = Get-RegValue $HKCU $UninstallKey 'UninstallString'
        Add-Check 'UninstallString is unins000.exe' (Test-SamePath $value (Join-Path $InstallDir 'unins000.exe')) "$value"
    }

    # --- Shortcuts ---
    Write-Host ''
    Write-Host 'Shortcuts:'
    $links = @($appLink)
    if ($testDesktopLink) { $links += $desktopLink }
    foreach ($link in $links) {
        $exists = Test-Path -LiteralPath $link -PathType Leaf
        $target = if ($exists) { Get-ShortcutTarget $link } else { '' }
        Add-Check "$link points to $ExeName" ($exists -and (Test-SamePath $target (Join-Path $InstallDir $ExeName))) $target
    }
    Add-Check "$uninstallLink exists" (Test-Path -LiteralPath $uninstallLink -PathType Leaf) ''

    # --- File associations ---
    Write-Host ''
    Write-Host 'File associations (HKCU\Software\Classes):'
    $command = "`"$(Join-Path $InstallDir $ExeName)`" `"%1`""
    $icon = "$(Join-Path $InstallDir $ExeName),1"
    if ($testAssociations) {
        foreach ($pair in $ProgIds) {
            $ext = $pair[0]; $progId = $pair[1]
            $value = Get-RegValue $HKCU "Software\Classes\$ext" ''
            Add-Check "$ext opens as $progId" ($value -eq $progId) "$value"
            Add-Check "$ext lists $progId in OpenWithProgids" ($null -ne (Get-RegValue $HKCU "Software\Classes\$ext\OpenWithProgids" $progId)) ''
            $value = Get-RegValue $HKCU "Software\Classes\$progId\shell\open\command" ''
            Add-Check "$progId opens with $ExeName" ($value -eq $command) "$value"
            $value = Get-RegValue $HKCU "Software\Classes\$progId\DefaultIcon" ''
            Add-Check "$progId icon is $ExeName,1" (Test-SamePath $value $icon) "$value"
        }
    }
    else {
        Write-Host '  (association task left out; see the warning above)'
    }
    # Applications\OXT-Beyond.exe is a released OXT-Beyond's (both programs
    # are OXT-Beyond.exe): this installer never writes it
    Add-Check "Applications\$ExeName left to OXT-Beyond" ((Test-RegKey $HKCU "Software\Classes\Applications\$ExeName") -eq $applicationsKeyBefore) ''

    # --- Permissions for the IDE's run-time writes ---
    Write-Host ''
    Write-Host 'Users group has Modify on:'
    $exports = 'Documentation\html_viewer\resources\data\api\exports'
    $writable = @($exports, "$exports\xtalk\index.txt")
    foreach ($optional in @('Toolset\palettes\updates\whatsnew.txt')) {
        if (Test-Path -LiteralPath (Join-Path $InstallDir $optional)) { $writable += $optional }
    }
    $history = Join-Path $InstallDir 'Toolset\palettes\updates\updatehistory'
    if (Test-Path -LiteralPath $history -PathType Container) {
        $first = Get-ChildItem -LiteralPath $history -Filter '*.txt' -File | Select-Object -First 1
        if ($first) { $writable += "Toolset\palettes\updates\updatehistory\$($first.Name)" }
    }
    foreach ($rel in $writable) {
        $path = Join-Path $InstallDir $rel
        $ok = (Test-Path -LiteralPath $path) -and (Test-UsersModify $path)
        Add-Check $rel $ok ''
    }

    # --- Smoke test of the installed program ---
    Write-Host ''
    if ($SkipSmokeTest) {
        Write-Host 'Smoke test skipped (-SkipSmokeTest).'
    }
    else {
        Write-Host 'Smoke test of the installed program:'
        $smokeLog = Join-Path $LogDir 'smoke-test-installed.log'
        $smokePath = Join-Path $PSScriptRoot 'smoke-test.ps1'
        $failedCount = $null
        $detail = ''
        try {
            $global:LASTEXITCODE = 0
            & $smokePath -InstallDir $InstallDir -Exe $ExeName -LogFile $smokeLog
            $failedCount = $LASTEXITCODE
            $detail = "$failedCount failed"
        }
        catch {
            $detail = $_.Exception.Message
        }
        $global:LASTEXITCODE = 0
        Add-Check 'Smoke test of the installed OXT-Beyond.exe' ($failedCount -eq 0) $detail
    }

    # --- Uninstall ---
    Write-Host ''
    Write-Host 'Uninstalling ...'
    $uninstaller = Join-Path $InstallDir 'unins000.exe'
    $timer = [System.Diagnostics.Stopwatch]::StartNew()
    $code = Invoke-Program $uninstaller "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /LOG=`"$uninstallLog`""
    $uninstalled = $true
    Add-Check 'Uninstaller exit code is 0' ($code -eq 0) "$code"
    # The uninstaller hands the work to a copy of itself in TEMP and may
    # return before that copy has finished
    $deadline = (Get-Date).AddSeconds(120)
    while ((Get-Date) -lt $deadline -and ((Test-PathThere $uninstaller) -or (Test-RegKey $HKCU $UninstallKey))) {
        Start-Sleep -Milliseconds 500
    }
    Write-Host ('Uninstall finished in {0:N0} s' -f $timer.Elapsed.TotalSeconds)

    Add-Check 'Uninstall key removed' (-not (Test-RegKey $HKCU $UninstallKey)) ''
    $left = @()
    if (Test-PathThere $InstallDir) { $left = @(Get-RelativeFiles $InstallDir | ForEach-Object { $_.Path }) }
    $leftInstalled = @($left | Where-Object { $installedFiles.ContainsKey($_) })
    $leftOther = @($left | Where-Object { -not $installedFiles.ContainsKey($_) })
    Add-Check 'Installed files removed' ($leftInstalled.Count -eq 0) ((@($leftInstalled) | Select-Object -First 10) -join ', ')
    if ($leftOther.Count -gt 0) {
        Write-Warning ("Files created after installation and left in ${InstallDir}: " + ((@($leftOther) | Select-Object -First 20) -join ', '))
    }
    elseif (Test-PathThere $InstallDir) {
        Write-Host "  (the empty folder $InstallDir is left)"
    }
    $linksLeft = @(@($appLink, $uninstallLink, $groupDir) | Where-Object { Test-Path -LiteralPath $_ })
    if ($testDesktopLink -and (Test-Path -LiteralPath $desktopLink)) { $linksLeft += $desktopLink }
    Add-Check 'Shortcuts removed' ($linksLeft.Count -eq 0) ($linksLeft -join ', ')
    $assocLeft = @()
    foreach ($key in @('Software\Classes\OXTBeyondExperimental.Stack', 'Software\Classes\OXTBeyondExperimental.Script')) {
        if (Test-RegKey $HKCU $key) { $assocLeft += $key }
    }
    foreach ($pair in $ProgIds) {
        if ((Get-RegValue $HKCU "Software\Classes\$($pair[0])" '') -eq $pair[1]) { $assocLeft += "$($pair[0]) (default)" }
        if ($null -ne (Get-RegValue $HKCU "Software\Classes\$($pair[0])\OpenWithProgids" $pair[1])) { $assocLeft += "$($pair[0])\OpenWithProgids" }
    }
    Add-Check 'File associations removed' ($assocLeft.Count -eq 0) ($assocLeft -join ', ')
}
catch {
    Add-Check 'Test ran to completion' $false $_.Exception.Message
}
finally {
    # Leave the machine as it was, whatever failed
    if ($installed -and -not $uninstalled) {
        $uninstaller = Join-Path $InstallDir 'unins000.exe'
        if (Test-PathThere $uninstaller) {
            Write-Host 'Removing the test installation ...'
            try { $null = Invoke-Program $uninstaller "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /LOG=`"$uninstallLog`"" }
            catch { Write-Warning "Uninstall failed: $($_.Exception.Message)" }
            Start-Sleep -Seconds 5
        }
    }
    if ($createdInstallDir -and (Test-PathThere $InstallDir)) {
        Remove-Item -LiteralPath $InstallDir -Recurse -Force -ErrorAction SilentlyContinue
    }
}

# --- Result ---
$failed = @($checks | Where-Object { -not $_.Passed })
$passed = $checks.Count - $failed.Count
Write-Host ''
Write-Host "Logs: $LogDir"
if ($failed.Count -eq 0) {
    Write-Host "Installer test passed ($passed checks)."
}
else {
    Write-Host "Installer test failed: $($failed.Count) of $($checks.Count) checks failed:"
    foreach ($c in $failed) { Write-Host "  - $($c.Name)$(if ($c.Detail) { ": $($c.Detail)" })" }
}
if ($env:GITHUB_STEP_SUMMARY) {
    $md = @('### Installer test', '')
    $result = if ($failed.Count -eq 0) { "all $passed checks passed" } else { "$($failed.Count) of $($checks.Count) checks failed" }
    $md += "Per-user silent install of ``$(Split-Path -Leaf $Setup)``, checks, smoke test of the installed ``$ExeName`` and silent uninstall: $result."
    foreach ($c in $failed) { $md += "- $($c.Name)$(if ($c.Detail) { ": $($c.Detail)" })" }
    $md += ''
    [System.IO.File]::AppendAllText($env:GITHUB_STEP_SUMMARY, ($md -join "`n") + "`n", $utf8)
}
if ($failed.Count -gt 0) { exit 1 }
exit 0
