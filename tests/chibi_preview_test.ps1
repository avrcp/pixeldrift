# Isolated, window-message-only smoke test. Existing PixelDrift instances may stay running.
# Never sends global input, CLI control commands, or synthetic lock/power notifications.
[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
if(!('PixelDriftChibiTest' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class PixelDriftChibiTest {
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindowEx(IntPtr parent,IntPtr after,string name,IntPtr title);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr hwnd,System.Text.StringBuilder name,int count);
    [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr hwnd,out int pid);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hwnd,int msg,IntPtr wp,IntPtr lp);
    [DllImport("user32.dll")] public static extern IntPtr SendMessageTimeout(IntPtr hwnd,int msg,IntPtr wp,IntPtr lp,int flags,int timeout,out IntPtr value);
}
'@
}
$windowClass='PixelDrift.Preview.6D19'
$tempRoot=[IO.Path]::GetFullPath([IO.Path]::GetTempPath())
$dir=[IO.Path]::GetFullPath((Join-Path $tempRoot ('PixelDriftChibiTest_'+[guid]::NewGuid().ToString('N'))))
if([IO.Path]::GetDirectoryName($dir).TrimEnd('\') -ne $tempRoot.TrimEnd('\')) { throw 'Invalid temporary directory' }
$exe=Join-Path $dir 'PixelDrift.exe'
$ini=Join-Path $dir 'PixelDrift.ini'
$proc=$null
$window=[IntPtr]::Zero
$stage=$null
function Assert-ChibiEqual($Actual,$Expected,[string]$Message) {
    if($Actual -ne $Expected) { throw "$Message (actual $Actual, expected $Expected)" }
}
function Assert-ChibiProcess {
    if(!$proc -or $proc.HasExited) { throw 'The isolated preview process is no longer running' }
    if(![string]::Equals([IO.Path]::GetFullPath($proc.Path),$exe,[StringComparison]::OrdinalIgnoreCase)) {
        throw 'Refusing to access a process outside the isolated executable path'
    }
}
function Assert-ChibiOwner {
    Assert-ChibiProcess
    [int]$owner=0
    [void][PixelDriftChibiTest]::GetWindowThreadProcessId($window,[ref]$owner)
    Assert-ChibiEqual $owner $proc.Id 'Refusing to access a foreign preview window'
    $name=New-Object System.Text.StringBuilder 128
    [void][PixelDriftChibiTest]::GetClassName($window,$name,$name.Capacity)
    Assert-ChibiEqual ($name.ToString()) $windowClass 'Unexpected window class'
}
function Get-ChibiField([int]$Index) {
    Assert-ChibiOwner
    [IntPtr]$reply=[IntPtr]::Zero
    if([PixelDriftChibiTest]::SendMessageTimeout($window,0x8002,[IntPtr]$Index,[IntPtr]::Zero,3,2000,[ref]$reply) -eq [IntPtr]::Zero) {
        throw "Preview query $Index timed out"
    }
    return $reply.ToInt64()
}
function Assert-ChibiIsolation {
    $state=Get-ChibiField 0
    if($state -in @(3,4)) {
        throw "BLOCKED: isolated preview is in real session/display state $state (3=locked, 4=display off). No unlock or resume notification will be sent."
    }
    Assert-ChibiEqual (Get-ChibiField 8) $proc.Id 'Query process identity'
    Assert-ChibiEqual (Get-ChibiField 13) 0 'Global desktop pet must remain disabled'
    Assert-ChibiEqual (Get-ChibiField 22) 0 'Global input registration must remain disabled'
    Assert-ChibiEqual (Get-ChibiField 23) 1 'Chibi preview flag'
}
function Send-ChibiEvent([int]$Message,[long]$WParam=0,[long]$LParam=0,[switch]$ExpectExit) {
    Assert-ChibiIsolation
    if(![PixelDriftChibiTest]::PostMessage($window,$Message,[IntPtr]$WParam,[IntPtr]$LParam)) {
        throw "Preview event $Message failed"
    }
    Start-Sleep -Milliseconds 180
    if(!$ExpectExit -and !$proc.HasExited) { Assert-ChibiIsolation }
}
function Send-ChibiKey([int]$Key,[bool]$Repeat=$false) {
    $bits=if($Repeat){0x40000001L}else{1L}
    Send-ChibiEvent 0x100 $Key $bits -ExpectExit:($Key -eq 27)
    if($Key -ne 27 -and !$proc.HasExited) { Send-ChibiEvent 0x101 $Key 0xC0000001L }
}
function Assert-ChibiIni {
    if(!(Test-Path -LiteralPath $ini -PathType Leaf)) { throw 'Preview removed the isolated INI' }
    Assert-ChibiEqual ((Get-FileHash -LiteralPath $ini -Algorithm SHA256).Hash) $iniHash 'Preview modified the isolated INI'
}
try {
    $stage=New-Item -Path $dir -ItemType Directory
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '..\PixelDrift.exe') -Destination $exe
    # Deliberately request an enabled pet in the private INI: preview must override it.
    [IO.File]::WriteAllText($ini,"[wallpaper]`r`nscene=0`r`nfps=12`r`ndensity=100`r`nauto_pause=0`r`npause_battery=0`r`ninteraction=1`r`n[pet]`r`nenabled=1`r`ninput=1`r`ntheme=0`r`n")
    $iniHash=(Get-FileHash -LiteralPath $ini -Algorithm SHA256).Hash
    $proc=Start-Process -FilePath $exe -ArgumentList '--chibi-preview' -WorkingDirectory $dir -WindowStyle Hidden -PassThru
    # Enumerate matching class windows, then select only the PID we just launched.
    for($attempt=0;$attempt -lt 60;++$attempt) {
        Assert-ChibiProcess
        $candidate=[IntPtr]::Zero
        while($true) {
            $candidate=[PixelDriftChibiTest]::FindWindowEx([IntPtr]::Zero,$candidate,$windowClass,[IntPtr]::Zero)
            if($candidate -eq [IntPtr]::Zero) { break }
            [int]$candidatePid=0
            [void][PixelDriftChibiTest]::GetWindowThreadProcessId($candidate,[ref]$candidatePid)
            if($candidatePid -eq $proc.Id) { $window=$candidate; break }
        }
        if($window -ne [IntPtr]::Zero -and (Get-ChibiField 7) -eq 1) { break }
        Start-Sleep -Milliseconds 100
    }
    if($window -eq [IntPtr]::Zero) { throw 'No preview window owned by the isolated process appeared' }
    Assert-ChibiIsolation
    Assert-ChibiEqual (Get-ChibiField 7) 1 'Preview surface'
    Assert-ChibiEqual (Get-ChibiField 0) 0 'Preview must be active'
    Assert-ChibiEqual (Get-ChibiField 4) 8 'Default Moonvale scene'
    Assert-ChibiEqual (Get-ChibiField 10) 480 'Moonvale canvas width'
    Assert-ChibiEqual (Get-ChibiField 11) 300 'Moonvale canvas height'
    $actions=Get-ChibiField 24
    Send-ChibiKey 65
    Assert-ChibiEqual (Get-ChibiField 24) ($actions+1) 'Local letter action'
    Send-ChibiKey 65 $true
    Assert-ChibiEqual (Get-ChibiField 24) ($actions+1) 'Repeated key must be suppressed'
    Send-ChibiEvent 0x201 1 0x00320032
    Send-ChibiEvent 0x202 0 0x00320032
    Assert-ChibiEqual (Get-ChibiField 24) ($actions+2) 'Local click action'
    Send-ChibiEvent 0x20A (120L -shl 16) 0
    Assert-ChibiEqual (Get-ChibiField 24) ($actions+3) 'Local wheel action'
    Send-ChibiEvent 0x200 0 0x00330033
    Assert-ChibiEqual (Get-ChibiField 24) ($actions+3) 'Pointer movement must not count as an action'
    $theme=Get-ChibiField 25
    if($theme -notin @(0,1,2)) { throw "Invalid preview theme $theme" }
    for($i=1;$i -le 3;++$i) {
        Send-ChibiKey 9
        Assert-ChibiEqual (Get-ChibiField 25) (($theme+$i)%3) 'Tab theme cycle'
    }
    Send-ChibiKey 32
    Assert-ChibiEqual (Get-ChibiField 0) 1 'Space pauses preview'
    $pausedFrames=Get-ChibiField 1
    $pausedActions=Get-ChibiField 24
    Send-ChibiKey 66
    Send-ChibiEvent 0x201 1 0x00320032
    Send-ChibiEvent 0x202 0 0x00320032
    Send-ChibiEvent 0x20A (120L -shl 16) 0
    Assert-ChibiEqual (Get-ChibiField 24) $pausedActions 'Paused preview must ignore local interaction'
    Assert-ChibiEqual (Get-ChibiField 1) $pausedFrames 'Paused frame count'
    Send-ChibiKey 32
    Assert-ChibiEqual (Get-ChibiField 0) 0 'Space resumes preview'
    Start-Sleep -Milliseconds 350
    if((Get-ChibiField 1) -le $pausedFrames) { throw 'Preview frames did not resume' }
    Send-ChibiKey 67
    Assert-ChibiEqual (Get-ChibiField 24) ($pausedActions+1) 'Local interaction resumes'
    Send-ChibiKey 49
    Assert-ChibiEqual (Get-ChibiField 4) 0 'Number 1 selects scene 0'
    Send-ChibiKey 57
    Assert-ChibiEqual (Get-ChibiField 4) 8 'Number 9 selects Moonvale'
    Assert-ChibiEqual (Get-ChibiField 10) 480 'Restored Moonvale canvas width'
    Assert-ChibiEqual (Get-ChibiField 11) 300 'Restored Moonvale canvas height'
    Send-ChibiKey 68
    $activeRate=Get-ChibiField 2
    if($activeRate -notin @(6,20)){throw "Unexpected active preview frame limit $activeRate"}
    Start-Sleep -Milliseconds 2100
    $idleRate=Get-ChibiField 2
    Assert-ChibiEqual $idleRate ([Math]::Min($activeRate,12)) 'Idle frame limit'
    Send-ChibiKey 69
    Assert-ChibiEqual (Get-ChibiField 2) $activeRate 'Input restores preview frame limit'
    "Adaptive preview frame limits active=$activeRate idle=$idleRate"
    Assert-ChibiIni
    Send-ChibiKey 27
    if(!$proc.WaitForExit(4000)) { throw 'Escape did not exit the preview' }
    Assert-ChibiEqual $proc.ExitCode 0 'Preview exit code'
    Assert-ChibiIni
    'PASS: Isolated chibi preview, local actions, themes, pause, scene keys, Escape and unchanged INI'
} finally {
    try {
        if($proc -and !$proc.HasExited) {
            Assert-ChibiProcess
            # Close only the owned window; never resolve another instance by class alone.
            if($window -ne [IntPtr]::Zero) {
                [int]$owner=0
                [void][PixelDriftChibiTest]::GetWindowThreadProcessId($window,[ref]$owner)
                if($owner -eq $proc.Id) {
                    Assert-ChibiOwner
                    [void][PixelDriftChibiTest]::PostMessage($window,0x10,[IntPtr]::Zero,[IntPtr]::Zero)
                }
            }
            if(!$proc.WaitForExit(4000)) {
                Assert-ChibiProcess
                $proc.Kill()
                if(!$proc.WaitForExit(4000)) { throw 'Isolated preview process did not terminate; retaining test files' }
            }
        }
    } finally {
        if(!$proc -or $proc.HasExited) {
            if($proc) { $proc.Dispose() }
            # Delete only files created by this script, and only within its verified directory.
            if($stage -and $stage.FullName -eq $dir -and [IO.Path]::GetDirectoryName($dir).TrimEnd('\') -eq $tempRoot.TrimEnd('\')) {
                foreach($file in @($ini,$exe)) {
                    if(Test-Path -LiteralPath $file -PathType Leaf) { Remove-Item -LiteralPath $file }
                }
                if(!(Get-ChildItem -LiteralPath $dir -Force)) { Remove-Item -LiteralPath $dir }
            }
        }
    }
}
