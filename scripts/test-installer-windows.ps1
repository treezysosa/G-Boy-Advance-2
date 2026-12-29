param([string]$Installer='', [string]$BuildDirectory='', [string]$PreviousInstaller='', [ValidateSet('x64')][string]$Architecture='x64', [string]$PreviousVersion='0.19.3')
$ErrorActionPreference='Stop'
$Architecture='x64'
$root=Split-Path $PSScriptRoot -Parent
if (-not $Installer) { $Installer=Join-Path $root "dist/G-Boy-Advance-2-Setup-$Architecture.exe" }
if (-not $BuildDirectory) { $BuildDirectory=Join-Path $root 'build' }
if(-not [IO.Path]::IsPathRooted($BuildDirectory)){$BuildDirectory=Join-Path $root $BuildDirectory}
$currentVersion=[regex]::Match((Get-Content (Join-Path $root 'CMakeLists.txt') -Raw),'project\(GBoyAdvance2\s+VERSION\s+(\d+\.\d+\.\d+)').Groups[1].Value
$Installer=(Resolve-Path -LiteralPath $Installer).Path
$logs=Join-Path $BuildDirectory 'validation-logs'
New-Item -ItemType Directory -Force $logs | Out-Null
$app=Join-Path $BuildDirectory 'installer-acceptance-app'
$common=${env:CommonProgramFiles};$binaryFolder='x86_64-win'
$vst=Join-Path $common 'VST3/G Boy Advance 2.vst3' 
# Refuse to touch an existing installation; run this on a disposable Windows VM.
$key='HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\{2C50A781-6FD5-4B9C-BC20-C0CF1C2D8CA2}_is1'
if ((Test-Path -LiteralPath $vst) -or (Test-Path -LiteralPath $app) -or (Test-Path $key)) {
    throw 'Installer acceptance requires a clean VM with no G Boy Advance 2 installation.'
}
$bank=Join-Path $env:APPDATA 'Treezy Audio/G Boy Advance 2/Presets'
New-Item -ItemType Directory -Force $bank | Out-Null
$sentinel=Join-Path $bank ('installer-test-'+[guid]::NewGuid().ToString()+'.gba2preset')
[IO.File]::WriteAllText($sentinel,'{"format":"gba2.preset","schemaVersion":2,"sample":{"source":"preservation-fixture"},"parameters":{"volume":0.371}}')
$sentinelHash=(Get-FileHash -LiteralPath $sentinel -Algorithm SHA256).Hash
$audioSentinel=[IO.Path]::ChangeExtension($sentinel,'.wav')
[IO.File]::WriteAllBytes($audioSentinel,[byte[]](82,73,70,70,0,0,0,0,87,65,86,69))
$audioSentinelHash=(Get-FileHash -LiteralPath $audioSentinel -Algorithm SHA256).Hash
$sfDirectory=Join-Path (Split-Path $bank -Parent) 'SoundFonts'
New-Item -ItemType Directory -Force $sfDirectory | Out-Null
$sfSentinel=Join-Path $sfDirectory ('installer-test-'+[guid]::NewGuid().ToString()+'.sf2')
[IO.File]::WriteAllBytes($sfSentinel,[byte[]](82,73,70,70,4,0,0,0,115,102,98,107))
$sfSentinelHash=(Get-FileHash -LiteralPath $sfSentinel -Algorithm SHA256).Hash
$appearance=Join-Path (Split-Path $bank -Parent) 'appearance.json'
$createdAppearance=-not (Test-Path -LiteralPath $appearance)
if($createdAppearance) { [IO.File]::WriteAllText($appearance,'{"format":"gba2.appearance","schemaVersion":1,"lastSkin":"gold"}') }
$appearanceHash=(Get-FileHash -LiteralPath $appearance -Algorithm SHA256).Hash
$libraryFolder=Join-Path (Split-Path $bank -Parent) 'SoundFont Library'
New-Item -ItemType Directory -Force $libraryFolder | Out-Null
$libraryBank=Join-Path $libraryFolder ('installer-test-'+[guid]::NewGuid().ToString()+'.sf2')
[IO.File]::WriteAllBytes($libraryBank,[byte[]](82,73,70,70,4,0,0,0,115,102,98,107))
$libraryBankHash=(Get-FileHash -LiteralPath $libraryBank -Algorithm SHA256).Hash
$libraryPreferences=Join-Path (Split-Path $bank -Parent) 'soundfont-library.json'
$createdLibraryPreferences=-not (Test-Path -LiteralPath $libraryPreferences)
if($createdLibraryPreferences) { [IO.File]::WriteAllText($libraryPreferences,'{"format":"gba2.soundfont-library","version":1,"rememberLast":false}') }
$libraryPreferencesHash=(Get-FileHash -LiteralPath $libraryPreferences -Algorithm SHA256).Hash
$loopExportFolder=Join-Path (Split-Path $bank -Parent) 'Loop Exports'
New-Item -ItemType Directory -Force $loopExportFolder | Out-Null
$loopExportSentinel=Join-Path $loopExportFolder ('installer-test-'+[guid]::NewGuid().ToString()+'.mid')
[IO.File]::WriteAllBytes($loopExportSentinel,[byte[]](77,84,104,100,0,0,0,6))
$loopExportHash=(Get-FileHash -LiteralPath $loopExportSentinel -Algorithm SHA256).Hash
$sceneFolder=Join-Path (Split-Path $bank -Parent) 'Loop Scenes'
New-Item -ItemType Directory -Force $sceneFolder | Out-Null
$sceneSentinel=Join-Path $sceneFolder ('installer-test-'+[guid]::NewGuid().ToString()+'.gba2loop')
[IO.File]::WriteAllText($sceneSentinel,'{"format":"gba2.loop.scene","preservation-fixture":true}')
$sceneHash=(Get-FileHash -LiteralPath $sceneSentinel -Algorithm SHA256).Hash
$customDirectory=Join-Path (Split-Path $bank -Parent) 'Custom Sounds/Assets'
New-Item -ItemType Directory -Force $customDirectory | Out-Null
$customSentinel=Join-Path $customDirectory ('installer-test-'+[guid]::NewGuid().ToString()+'.mse')
[IO.File]::WriteAllText($customSentinel,'custom-bank-preservation-fixture')
$customHash=(Get-FileHash -LiteralPath $customSentinel -Algorithm SHA256).Hash
$report=[System.Collections.Generic.List[string]]::new()
function Run-Setup([string]$Exe,[string[]]$SetupArguments) {
    $p=Start-Process -FilePath $Exe -ArgumentList $SetupArguments -Wait -PassThru
    if ($p.ExitCode -ne 0) { throw "Setup process failed: $($p.ExitCode)" }
}
function Check-Installed {
    if((Get-FileHash -LiteralPath $customSentinel).Hash -ne $customHash){throw 'Installer changed managed Custom Sounds data.'}
    if((Get-FileHash -LiteralPath $sceneSentinel).Hash -ne $sceneHash){throw 'Installer changed saved loop scenes.'}
    $built=Join-Path $BuildDirectory 'GBoyAdvance2_artefacts/Release'
    $pairs=@(
        @((Join-Path $built "VST3/G Boy Advance 2.vst3/Contents/$binaryFolder/G Boy Advance 2.vst3"),(Join-Path $vst "Contents/$binaryFolder/G Boy Advance 2.vst3")),
        @((Join-Path $built 'Standalone/G Boy Advance 2.exe'),(Join-Path $app 'G Boy Advance 2.exe'))
    )
    foreach($pair in $pairs) {
        if (-not (Test-Path -LiteralPath $pair[1])) { throw "Installed binary missing: $($pair[1])" }
        if ((Get-FileHash -LiteralPath $pair[0]).Hash -ne (Get-FileHash -LiteralPath $pair[1]).Hash) { throw 'Installed binary hash mismatch.' }
    }
    foreach($name in @('USER_MANUAL.md','RELEASE_0_28_1.md','RELEASE_0_28_0.md','RELEASE_0_27_2.md','RELEASE_0_27_1.md','RELEASE_0_27_0.md','RELEASE_0_26_1.md','RELEASE_0_26_0.md','RELEASE_0_25_0.md','RELEASE_0_24_0.md','RELEASE_0_23_1.md','RELEASE_0_23_0.md','FL_STUDIO.md','collect-windows-diagnostics.ps1','LICENSING.md','Factory Presets/factory.json','Third-party notices/manifest.json','unins000.exe')) {
        if (-not (Test-Path -LiteralPath (Join-Path $app $name))) { throw "Installed file missing: $name" }
    }
    $factory=Get-Content -LiteralPath (Join-Path $app 'Factory Presets/factory.json') -Raw | ConvertFrom-Json
    $categories=@($factory.presets.category | Sort-Object -Unique)
    if($factory.presets.Count -ne 634 -or $categories.Count -ne 19 -or $categories -contains 'Vocals - Pop and Indie' -or $categories -contains 'Vocals - Southern and West Coast' -or $categories -contains 'Vocals - Cartoon and Gaming' -or $categories -contains 'Vocals - Soul and R&B') {throw 'Installed factory bank did not remove the requested vocal categories.'}
    if($categories -contains 'Woodwinds') {throw 'Removed Woodwinds category remains installed.'}
    if($categories -contains 'Percussion') {throw 'Removed Percussion category remains installed.'}
    if(@($factory.presets | Where-Object category -eq 'Vocals').Count -ne 86 -or $categories -contains 'Vocals - Global Pop Textures' -or $categories -contains 'Vocals - Horror' -or $categories -contains 'Vocals - Choirs and Textures') {throw 'Installed Vocals folder is incomplete or still split into old categories.'}
    if(@($factory.presets | Where-Object category -eq 'Brass').Count -ne 40 -or @($factory.presets | Where-Object { $_.category -eq 'Brass' -and $_.subcategory -eq 'Sax-Style Leads' }).Count -ne 16 -or $categories -contains 'Sax-Style Leads') {throw 'Installed Brass folder lost sax sounds or new brass presets.'}
    $folderCounts=@{'Detroit'=60;'West Coast'=40;'Florida'=40;'Chicago'=24;'Milwaukee'=24}
    foreach($folder in $folderCounts.Keys) { if(@($factory.presets | Where-Object category -eq $folder).Count -ne $folderCounts[$folder]) {throw ('Installed preset folder is missing or incomplete: '+$folder)} }
    if(@($categories | Where-Object { $_ -like 'Hip-Hop - *' }).Count -ne 0) {throw 'Installed factory bank still uses the old Hip-Hop folder labels.'}
    if ((Get-FileHash -LiteralPath $sentinel).Hash -ne $sentinelHash) { throw 'Installer changed user preset data.' }
    if ((Get-FileHash -LiteralPath $audioSentinel).Hash -ne $audioSentinelHash) { throw 'Installer changed personal audio data.' }
    if ((Get-FileHash -LiteralPath $sfSentinel).Hash -ne $sfSentinelHash) { throw 'Installer changed the SoundFont cache.' }
    if ((Get-FileHash -LiteralPath $appearance).Hash -ne $appearanceHash) { throw 'Installer changed launch appearance preferences.' }
    if ((Get-FileHash -LiteralPath $libraryBank).Hash -ne $libraryBankHash -or (Get-FileHash -LiteralPath $libraryPreferences).Hash -ne $libraryPreferencesHash) { throw 'Installer changed the default SoundFont folder or library preferences.' }
}
$installed=$false
try {
    if($PreviousInstaller) {
        $previous=(Resolve-Path -LiteralPath $PreviousInstaller).Path
        Run-Setup $previous @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-',"/DIR=`"$app`"","/LOG=`"$(Join-Path $logs 'install-previous.txt')`"")
        $installed=$true
        if(-not (Test-Path -LiteralPath (Join-Path $vst "Contents/$binaryFolder/G Boy Advance 2.vst3"))) {throw 'Previous-version VST3 was not installed.'}
        if((Get-ItemProperty $key).DisplayVersion -ne $PreviousVersion) {throw "Upgrade test requires the pinned $PreviousVersion installer."}
        if ((Get-FileHash -LiteralPath $sentinel).Hash -ne $sentinelHash) {throw 'Previous installer changed user data.'}
        $report.Add("PASS pinned $PreviousVersion installation before upgrade, default VST3 path and user-data preservation")
    }
    Run-Setup $Installer @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-',"/DIR=`"$app`"","/LOG=`"$(Join-Path $logs 'install.txt')`"")
    $installed=$true;Check-Installed
    if((Get-ItemProperty $key).DisplayVersion -ne $currentVersion) {throw 'Installed registry version does not match the release candidate.'}
    $kind=if($PreviousInstaller){"${PreviousVersion}-to-${currentVersion} upgrade"}else{'clean install'}
    $report.Add('PASS silent '+$kind+': default common VST3 path, standalone, manual, factory bank, binary hashes')
    $diagnostics=Join-Path $logs 'diagnostics-smoke.txt'
    & (Join-Path $app 'collect-windows-diagnostics.ps1') -OutputPath $diagnostics -Architecture $Architecture
    $diagnosticText=Get-Content -LiteralPath $diagnostics -Raw
    $expectedHash=(Get-FileHash -LiteralPath (Join-Path $vst "Contents/$binaryFolder/G Boy Advance 2.vst3") -Algorithm SHA256).Hash
    if ($diagnosticText -notmatch [regex]::Escape($expectedHash)) {throw 'Installed diagnostic script did not report the installed binary hash.'}
    $report.Add('PASS installed read-only diagnostic script writes the actual VST3 hash to its local report')
    Run-Setup $Installer @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-',"/DIR=`"$app`"","/LOG=`"$(Join-Path $logs 'reinstall.txt')`"")
    Check-Installed;$report.Add('PASS same-version reinstall and user-preset/launch-appearance preservation')
    # No audio device or human interaction is claimed by this liveness check.
    $standalone=Start-Process -FilePath (Join-Path $app 'G Boy Advance 2.exe') -PassThru
    try {
        Start-Sleep -Seconds 3
        if($standalone.HasExited) { throw 'Installed standalone exited during launch smoke test.' }
        $report.Add('PASS installed standalone process survived 3-second launch smoke test (audio device untested)')
    } finally {
        if(-not $standalone.HasExited) { Stop-Process -Id $standalone.Id -Force }
    }
    # Opening the standalone may legitimately update lastSkin. Uninstall must
    # preserve this new history rather than resetting it to the earlier value.
    $appearanceHash=(Get-FileHash -LiteralPath $appearance -Algorithm SHA256).Hash
    Run-Setup (Join-Path $app 'unins000.exe') @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART',"/LOG=`"$(Join-Path $logs 'uninstall.txt')`"")
    $installed=$false
    if ((Test-Path -LiteralPath $vst) -or (Test-Path -LiteralPath (Join-Path $app 'G Boy Advance 2.exe')) -or (Test-Path $key)) { throw 'Uninstall left product binaries or registry entry.' }
    if ((Get-FileHash -LiteralPath $sentinel).Hash -ne $sentinelHash) { throw 'Uninstall changed user preset data.' }
    if ((Get-FileHash -LiteralPath $audioSentinel).Hash -ne $audioSentinelHash) { throw 'Uninstall changed personal audio data.' }
    if ((Get-FileHash -LiteralPath $sfSentinel).Hash -ne $sfSentinelHash) { throw 'Uninstall changed the SoundFont cache.' }
    if ((Get-FileHash -LiteralPath $appearance).Hash -ne $appearanceHash) { throw 'Uninstall changed launch appearance history.' }
    if ((Get-FileHash -LiteralPath $libraryBank).Hash -ne $libraryBankHash -or (Get-FileHash -LiteralPath $libraryPreferences).Hash -ne $libraryPreferencesHash) { throw 'Uninstall changed the default SoundFont folder or library preferences.' }
    if((Get-FileHash -LiteralPath $loopExportSentinel).Hash -ne $loopExportHash){throw 'Uninstall changed DAW-referenced loop exports.'}
    if((Get-FileHash -LiteralPath $sceneSentinel).Hash -ne $sceneHash){throw 'Uninstall changed saved loop scenes.'}
    if((Get-FileHash -LiteralPath $customSentinel).Hash -ne $customHash){throw 'Uninstall changed managed Custom Sounds data.'}
    $report.Add('PASS persistent Custom Sounds, Loop Exports and Loop Scenes preserved')
    $report.Add('PASS silent uninstall: product binaries/registry removed, old sample preset, personal audio, SoundFont cache preserved; launch appearance history preserved; default SoundFont library and preferences preserved')
} finally {
    if($installed -and (Test-Path -LiteralPath (Join-Path $app 'unins000.exe'))) {
        Run-Setup (Join-Path $app 'unins000.exe') @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART')
    }
    Remove-Item -LiteralPath $customSentinel -Force
    Remove-Item -LiteralPath $sentinel -Force
    Remove-Item -LiteralPath $audioSentinel -Force
    Remove-Item -LiteralPath $sfSentinel -Force
    if($createdAppearance) { Remove-Item -LiteralPath $appearance -Force }
    Remove-Item -LiteralPath $libraryBank -Force
    if($createdLibraryPreferences) { Remove-Item -LiteralPath $libraryPreferences -Force }
    if(Test-Path -LiteralPath $loopExportSentinel){Remove-Item -LiteralPath $loopExportSentinel -Force}
    if(Test-Path -LiteralPath $sceneSentinel){Remove-Item -LiteralPath $sceneSentinel -Force}
    $report | Set-Content -Encoding utf8 (Join-Path $logs 'installer-acceptance.txt')
}
$report | Write-Host
