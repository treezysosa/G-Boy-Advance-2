param([string]$PrivateKeyPath)
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
Add-Type -Path Tools/MaizeProbe/PrivateTransfer.cs
$run=$env:GITHUB_RUN_ID+'-'+$env:GITHUB_RUN_ATTEMPT
$root=Join-Path $env:RUNNER_TEMP ('gba-maize-input-'+$run)
New-Item -ItemType Directory -Force $root | Out-Null
$manifest=Join-Path $root 'manifest.json'
$base='https://raw.githubusercontent.com/'+$env:GITHUB_REPOSITORY+'/refs/heads/support/custom-sounds-private/'
try {
    $received=$false
    foreach($attempt in 1..60) {
        try {
            Invoke-WebRequest ($base+'test-transfer/'+$run+'/manifest.json?attempt='+$attempt) -OutFile $manifest
            $received=$true;break
        } catch {
            if($attempt -eq 60){throw 'Private fixture transfer did not arrive.'}
            Start-Sleep -Seconds 10
        }
    }
    if(!$received){throw 'No fixture envelope.'}
    $config=Get-Content -Raw $manifest | ConvertFrom-Json
    if($config.run -ne $run -or $config.format -ne 'gba2.private-ci-fixture'){throw 'Mismatched private fixture run.'}
    if($config.parts.Count -lt 1 -or $config.parts.Count -gt 100){throw 'Invalid fixture part count.'}
    if($config.fixtureCommit -notmatch '^[0-9a-f]{40}$'){throw 'Invalid immutable fixture revision.'}
    $sourceZip=Join-Path $root 'sealed-source.zip'
    Invoke-WebRequest ('https://api.github.com/repos/'+$env:GITHUB_REPOSITORY+'/zipball/'+$config.fixtureCommit) -MaximumRetryCount 5 -RetryIntervalSec 2 -OutFile $sourceZip
    $sourceFolder=Join-Path $root 'sealed-source'
    Expand-Archive $sourceZip $sourceFolder
    $sourceBase=@(Get-ChildItem -Directory $sourceFolder)
    if($sourceBase.Count -ne 1){throw 'Invalid source archive layout.'}
    $b64=New-Object System.Text.StringBuilder
    foreach($part in $config.parts) {
        if($part.path -notmatch ('^test-transfer/'+$run+'/part-[0-9]{3}\.txt$')){throw 'Invalid fixture part path.'}
        $local=Join-Path $sourceBase[0].FullName $part.path
        [void]$b64.Append(([IO.File]::ReadAllText($local)).Trim())
    }
    $cipher=Join-Path $root 'fixture.enc'
    [IO.File]::WriteAllBytes($cipher,[Convert]::FromBase64String($b64.ToString()))
    $zip=Join-Path $root 'fixture.zip'
    [MaizePrivateTransfer]::Open($PrivateKeyPath,$manifest,$cipher,$zip)
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive=[IO.Compression.ZipFile]::OpenRead($zip)
    try {if($archive.Entries.Count -ne 4 -or @($archive.Entries | Where-Object FullName -notin @('player.dll','instrument.mse','player-name.txt','bank-name.txt')).Count){throw 'Invalid private fixture archive.'}}finally{$archive.Dispose()}
    Expand-Archive $zip (Join-Path $root 'input')
    $playerName=([IO.File]::ReadAllText((Join-Path $root 'input/player-name.txt'))).Trim()
    $bankName=([IO.File]::ReadAllText((Join-Path $root 'input/bank-name.txt'))).Trim()
    if($playerName -ne [IO.Path]::GetFileName($playerName) -or $playerName -notlike '*.dll' -or $bankName -ne [IO.Path]::GetFileName($bankName) -or $bankName -notlike '*.mse'){throw 'Invalid original fixture names.'}
    $native=Join-Path $root 'native-input';New-Item -ItemType Directory -Force $native | Out-Null
    $env:GBA_MAIZE_TEST_PLAYER=Join-Path $native $playerName
    $env:GBA_MAIZE_TEST_BANK=Join-Path $native $bankName
    Copy-Item (Join-Path $root 'input/player.dll') $env:GBA_MAIZE_TEST_PLAYER
    Copy-Item (Join-Path $root 'input/instrument.mse') $env:GBA_MAIZE_TEST_BANK
    New-Item -ItemType Directory -Force build/maize-report | Out-Null
    $env:GBA_MAIZE_HOST_STATE_FILE=Join-Path $root 'private-vst3-state.bin'
    $exe=Join-Path $PWD 'build/gba2-integration_artefacts/Release/gba2-integration.exe'
    $out=Join-Path $root 'raw-stdout.txt'
    $publicOut=Join-Path $PWD 'build/maize-report/custom-integration.txt'
    $err=Join-Path $root 'stderr.txt'
    $process=Start-Process $exe -ArgumentList '--custom-sounds-only' -PassThru -RedirectStandardOutput $out -RedirectStandardError $err
    if(!$process.WaitForExit(180000)){Stop-Process -Id $process.Id -Force;throw 'Custom instrument integration exceeded 180 seconds.'}
    $process.Refresh();$exit=$process.ExitCode
    if(Test-Path $err){Get-Content $err | Add-Content $out}
    [ordered]@{format='gba2.custom-private-result';sourceCommit=$env:GITHUB_SHA;architecture='x64';exitCode=$exit;passed=($exit -eq 0)} | ConvertTo-Json | Set-Content build/maize-report/custom-integration.json
    if(Test-Path $out){Get-Content $out | Where-Object { $_ -match '^(PASS |FAIL custom integration:|Custom integration checks:)' } | Set-Content $publicOut;Get-Content $publicOut}
    if($exit -ne 0){throw ('Custom instrument integration failed with exit code '+$exit)}
    $expected=Get-Content -Raw build/tested-portable/release-verification.json | ConvertFrom-Json
    $bundle=Join-Path $PWD 'build/tested-portable/G Boy Advance 2.vst3'
    $dll=Join-Path $bundle 'Contents/x86_64-win/G Boy Advance 2.vst3'
    if($expected.sourceCommit -ne '6b158442cd0f9560eba778232111783aed842e66' -or (Get-FileHash -LiteralPath $dll).Hash.ToLowerInvariant() -ne $expected.vst3Sha256){throw 'Hosted VST3 payload differs from the tested runtime.'}
    $hostExe=Join-Path $PWD 'build/maize-host/GbaMaizeHostedTest_artefacts/Release/GbaMaizeHostedTest.exe'
    $flHost=Join-Path (Split-Path $hostExe -Parent) 'FL64.exe';Copy-Item $hostExe $flHost
    foreach($kind in @('normal','fl64-name')){
        $binary=if($kind -eq 'normal'){$hostExe}else{$flHost}
        $arguments='"'+$bundle+'" "'+$env:GBA_MAIZE_HOST_STATE_FILE+'"';if($kind -ne 'normal'){$arguments+=' --fl-hostname'}
        $stdout=Join-Path $root ('host-'+$kind+'.txt');$stderr=Join-Path $root ('host-'+$kind+'-err.txt')
        $hosted=Start-Process $binary -ArgumentList $arguments -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
        if(!$hosted.WaitForExit(90000)){Stop-Process -Id $hosted.Id -Force;throw 'Hosted MSE test exceeded 90 seconds.'}
        $hosted.Refresh();Get-Content $stderr | Add-Content $stdout
        Get-Content $stdout | Where-Object {$_ -match '^(PASS actual VST3 MSE:|FAIL hosted MSE:)'} | Set-Content ('build/maize-report/hosted-'+$kind+'.txt')
        Get-Content ('build/maize-report/hosted-'+$kind+'.txt')
        if($hosted.ExitCode -ne 0){throw ('Actual VST3 MSE test failed: '+$kind+' '+$hosted.ExitCode)}
    }
    [ordered]@{format='gba2.hosted-mse-result';runtimeCommit=$expected.sourceCommit;harnessCommit=$env:GITHUB_SHA;runtimeRun=52398504955;vst3Sha256=$expected.vst3Sha256;architecture='x64';normalHostPassed=$true;flFilenameHostPassed=$true;actualFlStudioTested=$false} | ConvertTo-Json | Set-Content build/maize-report/hosted-result.json

} finally {
    Remove-Item -Force -ErrorAction SilentlyContinue $PrivateKeyPath
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $root
    Remove-Item Env:GBA_MAIZE_HOST_STATE_FILE -ErrorAction SilentlyContinue
    Remove-Item Env:GBA_MAIZE_TEST_PLAYER -ErrorAction SilentlyContinue
    Remove-Item Env:GBA_MAIZE_TEST_BANK -ErrorAction SilentlyContinue
}
