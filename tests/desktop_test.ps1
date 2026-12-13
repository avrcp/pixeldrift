# Integration test. Temporarily runs a copy as the desktop wallpaper.
# Only targets HWNDs owned by the copy. Never restarts Explorer or locks the PC.
[CmdletBinding()]
param([switch]$Visual)
$ErrorActionPreference='Stop'
if(Get-Process -Name 'PixelDrift' -ErrorAction SilentlyContinue) {throw 'Close PixelDrift before integration testing.'}
if(!('PixelDriftTest' -as [type])){
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class PixelDriftTest {
  [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string name,IntPtr title);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr hwnd,out int pid);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hwnd,int msg,IntPtr wp,IntPtr lp);
  [DllImport("user32.dll")] public static extern IntPtr SendMessageTimeout(IntPtr hwnd,int msg,IntPtr wp,IntPtr lp,int flags,int timeout,out IntPtr value);
  [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindowEx(IntPtr hwnd,IntPtr after,string name,IntPtr title);
  [DllImport("user32.dll")] public static extern int GetGuiResources(IntPtr proc,int kind);
}
'@
}
$buildDir=if($env:PIXELDRIFT_BUILD){$env:PIXELDRIFT_BUILD}else{Join-Path $PSScriptRoot '..\build'}
$dir=[IO.Path]::GetFullPath((Join-Path $buildDir ('PixelDriftTest_'+[guid]::NewGuid().ToString('N'))))
$stage=New-Item -Path $dir -ItemType Directory
$exe=Join-Path $dir 'PixelDrift.exe'
$ini=Join-Path $dir 'PixelDrift.ini'
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '..\PixelDrift.exe') -Destination $exe
$proc=$null
function Assert-DriftValue($actual,$expected,[string]$message) {
    if($actual -ne $expected){throw "$message (actual $actual, expected $expected)"}
}
function Assert-DriftOwner([IntPtr]$Window) {
    [int]$owner=0
    [void][PixelDriftTest]::GetWindowThreadProcessId($Window,[ref]$owner)
    Assert-DriftValue $owner $proc.Id 'Unrecognized window'
}
function Get-DriftField([int]$Index) {
    Assert-DriftOwner $ctrl
    [IntPtr]$reply=[IntPtr]::Zero
    if([PixelDriftTest]::SendMessageTimeout($ctrl,0x8002,[IntPtr]$Index,[IntPtr]::Zero,3,2000,[ref]$reply) -eq [IntPtr]::Zero){throw 'State query timed out'}
    return $reply.ToInt64()
}
function Send-DriftEvent([int]$Code,[int]$Arg,[IntPtr]$Window=$ctrl) {
    Assert-DriftOwner $Window
    if(![PixelDriftTest]::PostMessage($Window,$Code,[IntPtr]$Arg,[IntPtr]::Zero)){throw "Post failed $Code"}
    Start-Sleep -Milliseconds 180
}
function Start-DriftCopy([string[]]$Arguments,[bool]$Preview) {
    $class=if($Preview){'PixelDrift.Preview.6D19'}else{'PixelDrift.Controller.6D19'}
    $launch=@{FilePath=$exe;PassThru=$true;WindowStyle='Hidden'}
    if($Arguments.Count){$launch.ArgumentList=$Arguments}
    $script:proc=Start-Process @launch
    for($i=0;$i -lt 50;++$i){
        Start-Sleep -Milliseconds 100
        $script:ctrl=[PixelDriftTest]::FindWindow($class,[IntPtr]::Zero)
        if($ctrl -ne [IntPtr]::Zero -and (Get-DriftField 7) -eq 1){return}
        if($proc.HasExited){throw "Engine exited at startup with $($proc.ExitCode)"}
    }
    throw 'No valid host'
}
function Stop-DriftCopy {
    if(!$proc.HasExited) { Send-DriftEvent 0x10 0 }
    if(!$proc.WaitForExit(4000)){throw 'Exit timeout'}
    Assert-DriftValue $proc.ExitCode 0 'Unexpected exit'
    $proc.Dispose()
    $script:proc=$null
}
try {
    Start-DriftCopy @() $false
    $normal=Get-DriftField 0
    if($normal -notin @(0,2)){throw "Unexpected default state $normal"}
    if($normal -eq 2){
        $before=Get-DriftField 1
        Start-Sleep -Milliseconds 1700
        Assert-DriftValue (Get-DriftField 1) $before 'Coverage did not stop frames'
    }
    "Default state = $normal; selected backend = $(Get-DriftField 3)"
    Send-DriftEvent 0x8003 15
    Assert-DriftValue (Get-DriftField 0) 0 'Could not disable auto-pause'
    Assert-DriftValue (Get-DriftField 12) 1 'Interaction enabled by default'
    for($s=0;$s -lt 9;++$s){
        Send-DriftEvent 0x8003 (100+$s)
        Assert-DriftValue (Get-DriftField 4) $s 'Scene switch'
        $expectedW=if($s -lt 3 -or $s -eq 8){480}elseif($s -eq 7){1280}else{800}
        $expectedH=if($s -lt 3 -or $s -eq 8){300}elseif($s -eq 7){800}else{500}
        Assert-DriftValue (Get-DriftField 10) $expectedW 'Active canvas width'
        Assert-DriftValue (Get-DriftField 11) $expectedH 'Active canvas height'
        Assert-DriftValue (Get-DriftField 7) 1 'Surface after scene switch'
        if($Visual) {
            & (Join-Path $buildDir 'verify.exe') $s
            if($LASTEXITCODE -ne 0){throw "Color test failed for scene $s"}
        }
    }
    foreach($backend in @(1,2,3)){
        Send-DriftEvent 0x8003 (130+$backend)
        foreach($s in @(0,3,7,8,3,2)){
            Send-DriftEvent 0x8003 (100+$s)
            Assert-DriftValue (Get-DriftField 7) 1 'Reattached after format switch'
            Assert-DriftValue (Get-DriftField 3) $backend 'Forced backend'
            $startFrames=Get-DriftField 1
            Start-Sleep -Milliseconds 360
            if((Get-DriftField 1) -le $startFrames){throw "No frames on backend $backend scene $s"}
        }
    }
    Send-DriftEvent 0x8003 130
    Send-DriftEvent 0x8003 18
    Assert-DriftValue (Get-DriftField 12) 0 'Interaction disabled'
    Send-DriftEvent 0x8003 142
    Assert-DriftValue (Get-DriftField 9) 150 'Speed switch'
    Send-DriftEvent 0x8003 110
    Send-DriftEvent 0x8003 122
    Assert-DriftValue (Get-DriftField 2) 6 'FPS switch'
    Assert-DriftValue (Get-DriftField 5) 150 'Density switch'
    & $exe --pause | Out-Null
    Start-Sleep -Milliseconds 220
    Assert-DriftValue (Get-DriftField 0) 1 'CLI pause'
    $paused=Get-DriftField 1
    Start-Sleep -Milliseconds 650
    Assert-DriftValue (Get-DriftField 1) $paused 'Paused frame count'
    & $exe --resume | Out-Null
    Start-Sleep -Milliseconds 500
    if((Get-DriftField 1) -le $paused){throw 'CLI resume failed'}
    # Synthetic notifications exercise only this process's message handler.
    Send-DriftEvent 0x02B1 7
    Assert-DriftValue (Get-DriftField 0) 3 'Lock notification'
    Send-DriftEvent 0x0218 4
    Send-DriftEvent 0x02B1 8
    Assert-DriftValue (Get-DriftField 0) 4 'Display pause survives unlock'
    Send-DriftEvent 0x0218 7
    Assert-DriftValue (Get-DriftField 0) 0 'Resume notification'
    if((Get-DriftField 6) -eq 1){
        $prog=[PixelDriftTest]::FindWindow('Progman',[IntPtr]::Zero)
        $child=[PixelDriftTest]::FindWindowEx($prog,[IntPtr]::Zero,'PixelDrift.Surface.6D19',[IntPtr]::Zero)
        Send-DriftEvent 0x10 0 $child
        Start-Sleep -Milliseconds 1050
        Assert-DriftValue (Get-DriftField 7) 1 'Lost child recovery'
        $newChild=[PixelDriftTest]::FindWindowEx($prog,[IntPtr]::Zero,'PixelDrift.Surface.6D19',[IntPtr]::Zero)
        Assert-DriftOwner $newChild
        if($newChild -eq $child){throw 'Child was not recreated'}
    }
    $gdi=[PixelDriftTest]::GetGuiResources($proc.Handle,0)
    $usr=[PixelDriftTest]::GetGuiResources($proc.Handle,1)
    for($i=0;$i -lt 6;++$i){Send-DriftEvent 0x8003 17}
    Start-Sleep -Milliseconds 500
    Assert-DriftValue (Get-DriftField 7) 1 'Repeated reconnection'
    $gd=[PixelDriftTest]::GetGuiResources($proc.Handle,0)-$gdi
    $ud=[PixelDriftTest]::GetGuiResources($proc.Handle,1)-$usr
    if($gd -gt 1 -or $ud -gt 1){throw "Objects grew across reconnects: GDI $gd, USER $ud"}
    "Reconnect resource delta: GDI $gd, USER $ud"
    Stop-DriftCopy
    Start-DriftCopy @() $false
    Assert-DriftValue (Get-DriftField 4) 2 'Persisted scene'
    Assert-DriftValue (Get-DriftField 2) 6 'Persisted FPS'
    Assert-DriftValue (Get-DriftField 5) 150 'Persisted density'
    Assert-DriftValue (Get-DriftField 9) 150 'Persisted speed'
    Assert-DriftValue (Get-DriftField 12) 0 'Persisted disabled interaction'
    & $exe --quit | Out-Null
    if(!$proc.WaitForExit(3000)){throw 'CLI quit timed out'}
    Stop-DriftCopy
    Start-DriftCopy @('--preview','--scene','sect','--speed','50','--interaction','on') $true
    Assert-DriftValue (Get-DriftField 4) 7 'Sect command line'
    Assert-DriftValue (Get-DriftField 10) 1280 'Sect preview canvas width'
    Assert-DriftValue (Get-DriftField 11) 800 'Sect preview canvas height'
    Assert-DriftValue (Get-DriftField 9) 50 'Half speed'
    Assert-DriftValue (Get-DriftField 12) 1 'Explicit interaction'
    Send-DriftEvent 0x100 39
    Assert-DriftValue (Get-DriftField 4) 8 'Advance to Moonvale'
    Send-DriftEvent 0x100 39
    Assert-DriftValue (Get-DriftField 4) 0 'Wrap forward'
    Send-DriftEvent 0x100 37
    Assert-DriftValue (Get-DriftField 4) 8 'Wrap backward'
    Send-DriftEvent 0x100 55
    Assert-DriftValue (Get-DriftField 4) 6 'Preview key 7'
    Send-DriftEvent 0x100 56
    Assert-DriftValue (Get-DriftField 4) 7 'Preview key 8'
    Send-DriftEvent 0x100 57
    Assert-DriftValue (Get-DriftField 4) 8 'Preview key 9'
    Assert-DriftValue (Get-DriftField 10) 480 'Moonvale preview key canvas width'
    Assert-DriftValue (Get-DriftField 11) 300 'Moonvale preview key canvas height'
    Send-DriftEvent 0x100 49
    Assert-DriftValue (Get-DriftField 4) 0 'Preview key 1'
    Send-DriftEvent 0x100 32
    Assert-DriftValue (Get-DriftField 0) 1 'Preview space'
    Send-DriftEvent 0x100 27
    Stop-DriftCopy
    Start-DriftCopy @('--preview','--scene','moonvale') $true
    Assert-DriftValue (Get-DriftField 4) 8 'Moonvale command line'
    Assert-DriftValue (Get-DriftField 10) 480 'Moonvale preview canvas width'
    Assert-DriftValue (Get-DriftField 11) 300 'Moonvale preview canvas height'
    Send-DriftEvent 0x100 27
    Stop-DriftCopy
    'PASS: Desktop playback, recovery, control, persistence and preview'
} finally {
    if($proc -and !$proc.HasExited) {
        [int]$owner=0
        if($ctrl -and [PixelDriftTest]::GetWindowThreadProcessId($ctrl,[ref]$owner) -and $owner -eq $proc.Id){
            [void][PixelDriftTest]::PostMessage($ctrl,0x10,[IntPtr]::Zero,[IntPtr]::Zero)
        }
        if(!$proc.WaitForExit(4000) -and $proc.Path -eq $exe) { $proc.Kill(); $proc.WaitForExit() }
    }
    if(Test-Path -LiteralPath $ini){Remove-Item -LiteralPath $ini}
    if(Test-Path -LiteralPath $exe){Remove-Item -LiteralPath $exe}
    if($stage.FullName -eq $dir -and !(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
}
