param([string]$PrivateKeyPath)
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
Add-Type -Path Tools/MaizeProbe/PrivateTransfer.cs
$run=$env:GITHUB_RUN_ID+'-'+$env:GITHUB_RUN_ATTEMPT
$root=Join-Path $env:RUNNER_TEMP ('gba-maize-input-'+$run)
New-Item -ItemType Directory -Force $root | Out-Null
$manifest=Join-Path $root 'manifest.json'
$base='https://raw.githubusercontent.com/'+$env:GITHUB_REPOSITORY+'/refs/heads/support/maize-compatibility/'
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
    $player=Join-Path $root 'input/player.dll';$bank=Join-Path $root 'input/instrument.mse'
    New-Item -ItemType Directory -Force build/maize-report | Out-Null
    $report=Join-Path $PWD 'build/maize-report/report.json'
    $probe=Join-Path $PWD 'build/maize-probe/Release/MaizeCompatibilityProbe.exe'
    $monitorZip=Join-Path $root 'monitor.zip'
    Invoke-WebRequest 'https://download.sysinternals.com/files/ProcessMonitor.zip' -MaximumRetryCount 4 -RetryIntervalSec 2 -OutFile $monitorZip
    Expand-Archive $monitorZip (Join-Path $root 'monitor')
    $monitor=Join-Path $root 'monitor/Procmon64.exe'
    if((Get-AuthenticodeSignature $monitor).Status -ne 'Valid'){throw 'The Microsoft diagnostic signature could not be verified.'}
    $trace=Join-Path $root 'file-activity.pml'
    Start-Process $monitor -ArgumentList ('/AcceptEula /Quiet /Minimized /BackingFile "'+$trace+'"') | Out-Null
    Start-Sleep -Seconds 2
    $process=Start-Process -FilePath $probe -ArgumentList ('"'+$player+'" "'+$bank+'" "'+$report+'"') -PassThru -RedirectStandardOutput (Join-Path $root 'probe-stdout.txt') -RedirectStandardError (Join-Path $root 'probe-stderr.txt')
    if(!$process.WaitForExit(60000)) {Stop-Process -Id $process.Id -Force;throw 'Official Maize player did not complete within 60 seconds. Its normal UI or activation may require interaction.'}
    $process.Refresh()
    if(Test-Path (Join-Path $root 'probe-stdout.txt')){Get-Content (Join-Path $root 'probe-stdout.txt')}
    Start-Process $monitor -ArgumentList '/Terminate' -Wait | Out-Null
    $csv=Join-Path $root 'file-activity.csv'
    Start-Process $monitor -ArgumentList ('/AcceptEula /Quiet /OpenLog "'+$trace+'" /SaveAs "'+$csv+'"') -Wait | Out-Null
    if(Test-Path $csv) {
        $rows=Import-Csv $csv
        $selected=@($rows | Where-Object { $_.'Process Name' -eq 'MaizeCompatibilityProbe.exe' -and (($_.Operation -eq 'QueryDirectory' -and $_.Path -like '*instruments*') -or ($_.Operation -eq 'ReadFile' -and $_.Path -like '*private-player*' -and $_.Path -like '*.mse') -or ($_.Result -match 'NOT FOUND|NO SUCH FILE' -and $_.Path -like '*instruments*')) })
        foreach($row in @($selected | Select-Object -First 150)){Write-Output ('PLAYER FILE: '+$row.Operation+' '+$row.Result+' '+($row.Path -replace '[^\\]+\.mse$','[instrument].mse')+' '+($row.Detail -replace '[^,\\]+\.mse','[instrument].mse'))}
    }

    $image=Join-Path $PWD 'build/maize-report/private-ui.bmp'
    if(Test-Path $image){[MaizePrivateTransfer]::SealImage($config.viewerKey,$image,(Join-Path $PWD 'build/maize-report/sealed-ui.json'));Remove-Item -Force $image}
    if(Test-Path $report){Get-Content $report}
    if($process.ExitCode -ne 0){throw ('Official player compatibility probe failed with exit code '+$process.ExitCode)}
} finally {
    if($monitor -and (Test-Path $monitor)){Start-Process $monitor -ArgumentList '/Terminate' -Wait -ErrorAction SilentlyContinue | Out-Null}
    Remove-Item -Force -ErrorAction SilentlyContinue $PrivateKeyPath
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $root
    Remove-Item -Force -ErrorAction SilentlyContinue build/maize-report/private-ui.bmp
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue build/maize-report/private-player
}
