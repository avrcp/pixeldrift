# Run with the desktop engine closed. The process is temporarily attached to
# the primary desktop. --no-occlusion keeps the frame workload comparable.
[CmdletBinding()]
param(
    [ValidateRange(5,300)][int]$Seconds=20,
    [ValidateSet('auto','gdi','gpu','layer')][string[]]$Backend=@('auto'),
    [ValidateSet('harbor','snow','tide','aurora','silk','eclipse','koi','sect','moonvale','wheatnight','matrixrain','matrixalley','matrixgrid','nightlaunch','signals','signals-silk')][string]$Scene='harbor',
    [ValidateSet(6,12,20,30)][int]$Fps=12,
    [switch]$WithPet,
    [ValidateSet('pixel','smooth')][string]$PetStyle='smooth'
)
$ErrorActionPreference='Stop'
$exe=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\PixelDrift.exe')).Path
if(Get-Process -Name 'PixelDrift' -ErrorAction SilentlyContinue) {throw 'Close PixelDrift before measuring.'}
$logical=[Environment]::ProcessorCount
function Read-DriftStatus {
    $data=& $exe --status | Out-String
    if($LASTEXITCODE -ne 0){throw 'Cannot read status.'}
    $status=ConvertFrom-StringData -StringData $data
    if([int]$status.pid -ne $proc.Id){throw 'Controller PID changed.'}
    return $status
}
function Measure-DriftProcess([bool]$Paused) {
    $initial=Read-DriftStatus
    $expected=if($Paused){1}else{0}
    if([int]$initial.state -ne $expected -or [int]$initial.zorder_ok -ne 1){throw 'Unexpected playback or desktop state.'}
    if([int]$initial.pet_visible -ne [int]$WithPet.IsPresent){throw 'Unexpected pet state.'}
    $proc.Refresh()
    $cpu0=$proc.TotalProcessorTime.TotalSeconds
    $sw=[Diagnostics.Stopwatch]::StartNew()
    $samples=for($i=0;$i -lt $Seconds;++$i) {
        Start-Sleep -Milliseconds 1000
        $proc.Refresh()
        if ($proc.HasExited) {throw 'Engine exited while sampling.'}
        [pscustomobject]@{Ws=$proc.WorkingSet64;Private=$proc.PrivateMemorySize64}
    }
    $cpu1=$proc.TotalProcessorTime.TotalSeconds
    $duration=$sw.Elapsed.TotalSeconds
    $final=Read-DriftStatus
    $count=[long]$final.frames-[long]$initial.frames
    if([int]$final.state -ne $expected -or [int]$final.zorder_ok -ne 1 -or $initial.backend -ne $final.backend) {throw 'State changed during measurement.'}
    if(($Paused -and $count -ne 0) -or (!$Paused -and $count -le 0)){throw 'Frame count inconsistent with state.'}
    $petFrames=[long]$final.pet_frames-[long]$initial.pet_frames
    if(($Paused -or !$WithPet) -and $petFrames -ne 0){throw 'Unexpected pet frames'}
    if(!$Paused -and $WithPet -and $petFrames -le 0){throw 'Pet failed to animate'}
    [pscustomobject]@{
        Pet=$WithPet.IsPresent;PetStyle=$PetStyle;PetFrames=$petFrames
        Scene=$Scene;Requested=$current;Actual=@('none','gdi','gpu','layer')[[int]$final.backend]
        Paused=$Paused;Seconds=[math]::Round($duration,2);Frames=$count
        TargetFPS=[int]$final.fps;MeasuredFPS=[math]::Round($count/$duration,2)
        MeanCpuPct=[math]::Round(100*($cpu1-$cpu0)/$duration/$logical,4)
        WsMiB=[math]::Round(($samples | Measure-Object Ws -Average).Average/1MB,2)
        PrivateMiB=[math]::Round(($samples | Measure-Object Private -Average).Average/1MB,2)
        LogicalProcessors=$logical
    }
}
foreach($current in $Backend) {
    $params=@('--no-occlusion','--backend',$current,'--scene',$Scene,'--fps',"$Fps",'--density','100','--speed','100','--interaction','on')
    if($WithPet){$params+=@('--pet','on','--pet-style',$PetStyle,'--pet-size','medium','--pet-theme','jade','--pet-lock','on')}
    else {$params+=@('--pet','off')}
    $proc=Start-Process -FilePath $exe -ArgumentList $params -PassThru -WindowStyle Hidden
    try {
        Start-Sleep -Seconds 3
        if($proc.HasExited){throw 'Engine failed to start.'}
        Measure-DriftProcess $false
        & $exe --pause | Out-Null
        Start-Sleep -Milliseconds 1200
        Measure-DriftProcess $true
        & $exe --resume | Out-Null
        Start-Sleep -Milliseconds 1100
        $after=Read-DriftStatus
        if([int]$after.state -ne 0){throw 'Resume failed.'}
    } finally {
        if(!$proc.HasExited) {
            $ours=Read-DriftStatus
            if([int]$ours.pid -eq $proc.Id){& $exe --quit | Out-Null}
            if(!$proc.WaitForExit(5000)) {throw 'Timed out closing the benchmark process.'}
        }
        $proc.Dispose()
    }
}
