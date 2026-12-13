# Isolated pet-only measurement. The aura is a command to our own process.
[CmdletBinding()]
param([ValidateSet('smooth','pixel')][string[]]$Style=@('smooth','pixel'),[switch]$Quiet)
$ErrorActionPreference='Stop'
if(Get-Process -Name PixelDrift -ErrorAction SilentlyContinue){throw 'Close PixelDrift before measuring.'}
if(!('PetMeter' -as [type])) {
    Add-Type -TypeDefinition 'using System;
    using System.Runtime.InteropServices;
    public static class PetMeter {
        [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string cls,IntPtr title);
        [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr wnd, out int id);
        [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr wnd,int m,IntPtr w,IntPtr l);
    }'
}
$exe=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\PixelDrift.exe')).Path
function Get-PetMeterStatus {
    $s=ConvertFrom-StringData -StringData (& $exe --status | Out-String)
    if([int]$s.pid -ne $proc.Id -or $s.pet_only -ne 1 -or $s.frames -ne 0 -or $s.pet_visible -ne 1) { throw 'Unexpected process or pet state' }
    return $s
}
function Invoke-PetMeterCommand([int]$Code) {
    $ctl=[PetMeter]::FindWindow('PixelDrift.Controller.6D19',[IntPtr]::Zero)
    [int]$owner=0
    [void][PetMeter]::GetWindowThreadProcessId($ctl,[ref]$owner)
    if($proc.HasExited -or $owner -ne $proc.Id){throw 'Controller changed'}
    if(![PetMeter]::PostMessage($ctl,0x8003,[IntPtr]$Code,[IntPtr]::Zero)){throw 'Command failed'}
}
function Measure-PetInterval([string]$Mode,[int]$Seconds) {
    $start=Get-PetMeterStatus
    $proc.Refresh()
    $before=$proc.TotalProcessorTime.TotalSeconds
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $samples=for($i=0;$i -lt $Seconds*2;$i++){
        if($Mode -eq 'aura'){Invoke-PetMeterCommand 155}
        Start-Sleep -Milliseconds 500
        $proc.Refresh()
        $proc.WorkingSet64
    }
    $duration=$clock.Elapsed.TotalSeconds
    $cpu=$proc.TotalProcessorTime.TotalSeconds-$before
    $end=Get-PetMeterStatus
    $n=[long]$end.pet_frames-[long]$start.pet_frames
    if($Mode -eq 'paused' -and ($end.pet_registered -ne '0' -or $n -ne 0)){throw 'Did not pause.'}
    if($Mode -ne 'paused' -and ([int]$end.pet_registered -ne [int](!$Quiet) -or $n -le 0)){throw 'Unexpected input or render state.'}
    if($Quiet -and $Mode -eq 'after21s' -and $n/$duration -gt 2.4){throw 'Did not reach sleep cadence.'}
    [pscustomobject]@{Style=$current;Input=$react;Mode=$Mode;Seconds=[math]::Round($duration,2);Frames=$n
        Fps=[math]::Round($n/$duration,2)
        CpuPct=[math]::Round(100*$cpu/$duration/[Environment]::ProcessorCount,4)
        WsMiB=[math]::Round(($samples | Measure-Object -Average).Average/1MB,2)
        LogicalProcessors=[Environment]::ProcessorCount}
}
$react=if($Quiet){'off'}else{'on'}
foreach($current in $Style){
    $proc=Start-Process -FilePath $exe -ArgumentList @('--pet-only','--pet-style',$current,'--pet-theme','jade','--pet-input',$react,'--pet-size','medium','--pet-lock','on') -PassThru -WindowStyle Hidden
    try {
        Start-Sleep -Seconds 3
        Measure-PetInterval 'idle' 8
        Start-Sleep -Seconds 10
        Measure-PetInterval 'after21s' 6
        Measure-PetInterval 'aura' 6
        Invoke-PetMeterCommand 11
        Start-Sleep -Milliseconds 600
        Measure-PetInterval 'paused' 3
    } finally {
        if(!$proc.HasExited) {
            Invoke-PetMeterCommand 13
            if(!$proc.WaitForExit(4000)){throw 'Cannot exit'}
        }
        $proc.Dispose()
    }
}
