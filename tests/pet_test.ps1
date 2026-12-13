# Isolated integration test. Sends control/query and synthetic notifications only to its own PID.
# No real input, session locking, display power changes, or Explorer operations.
[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
if(Get-Process -Name 'PixelDrift' -ErrorAction SilentlyContinue){throw 'Close PixelDrift before integration testing.'}
if(!('PixelDriftPetTest' -as [type])){
    Add-Type -TypeDefinition @'
using System;
using System.Text;
using System.Runtime.InteropServices;
public static class PixelDriftPetTest {
  public delegate bool EnumProc(IntPtr hwnd,IntPtr arg);
  [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left,Top,Right,Bottom; }
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc callback,IntPtr arg);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr hwnd,out int pid);
  [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr hwnd,StringBuilder name,int count);
  [DllImport("user32.dll")] public static extern IntPtr SendMessageTimeout(IntPtr hwnd,int msg,IntPtr wp,IntPtr lp,int flags,int timeout,out IntPtr value);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hwnd,int msg,IntPtr wp,IntPtr lp);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hwnd);
  [DllImport("user32.dll")] public static extern int GetWindowLong(IntPtr hwnd,int index);
  [DllImport("user32.dll")] public static extern IntPtr GetParent(IntPtr hwnd);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hwnd,out Rect rect);
  [DllImport("user32.dll")] public static extern int GetGuiResources(IntPtr process,int kind);
  public static IntPtr FindOwned(int pid,string className) {
    IntPtr result=IntPtr.Zero;
    EnumWindows((hwnd,arg)=> {
      int owner; GetWindowThreadProcessId(hwnd,out owner);
      if(owner!=pid) return true;
      var name=new StringBuilder(256); GetClassName(hwnd,name,name.Capacity);
      if(name.ToString()!=className) return true;
      result=hwnd; return false;
    },IntPtr.Zero);
    return result;
  }
}
'@
}
$buildDir=if($env:PIXELDRIFT_BUILD){$env:PIXELDRIFT_BUILD}else{Join-Path $PSScriptRoot '..\build'}
$dir=[IO.Path]::GetFullPath((Join-Path $buildDir ('PixelDriftPetTest_'+[guid]::NewGuid().ToString('N'))))
$stage=$null
$proc=$null
$ctrl=[IntPtr]::Zero
$exe=Join-Path $dir 'PixelDrift.exe'
$ini=Join-Path $dir 'PixelDrift.ini'
function Assert-PetValue($Actual,$Expected,[string]$Message){
    if($Actual -ne $Expected){throw "$Message (actual $Actual, expected $Expected)"}
}
function Assert-PetOwner([IntPtr]$Window){
    [int]$owner=0
    if($Window -eq [IntPtr]::Zero){throw 'Missing owned window'}
    [void][PixelDriftPetTest]::GetWindowThreadProcessId($Window,[ref]$owner)
    Assert-PetValue $owner $proc.Id 'Unrecognized window owner'
    if($proc.HasExited){throw 'Test process exited unexpectedly'}
}
function Get-PetField([int]$Index){
    Assert-PetOwner $ctrl
    [IntPtr]$reply=[IntPtr]::Zero
    if([PixelDriftPetTest]::SendMessageTimeout($ctrl,0x8002,[IntPtr]$Index,[IntPtr]::Zero,3,2000,[ref]$reply) -eq [IntPtr]::Zero){throw "State query timed out: $Index"}
    return $reply.ToInt64()
}
function Send-PetCommand([int]$Command,[int]$Message=0x8003){
    Assert-PetOwner $ctrl
    [IntPtr]$reply=[IntPtr]::Zero
    if([PixelDriftPetTest]::SendMessageTimeout($ctrl,$Message,[IntPtr]$Command,[IntPtr]::Zero,3,2000,[ref]$reply) -eq [IntPtr]::Zero){throw "Control timed out: $Command"}
    Start-Sleep -Milliseconds 180
}
function Wait-PetField([int]$Index,[long]$Expected,[string]$Message){
    for($i=0;$i -lt 30;++$i){
        $actual=Get-PetField $Index
        if($actual -eq $Expected){return}
        Start-Sleep -Milliseconds 100
    }
    Assert-PetValue $actual $Expected $Message
}
function Get-PetWindow {
    $window=[PixelDriftPetTest]::FindOwned($proc.Id,'PixelDrift.Pet.6D19')
    Assert-PetOwner $window
    return $window
}
function Assert-PetStyles([bool]$Transparent){
    $window=Get-PetWindow
    Assert-PetValue ([PixelDriftPetTest]::IsWindowVisible($window)) $true 'Pet visibility'
    Assert-PetValue ([PixelDriftPetTest]::GetParent($window)) ([IntPtr]::Zero) 'Pet must be a top-level window'
    $style=[PixelDriftPetTest]::GetWindowLong($window,-20)
    foreach($bit in @(0x80000,0x8,0x8000000)){
        if(($style -band $bit) -eq 0){throw ('Missing pet extended style 0x{0:X}' -f $bit)}
    }
    Assert-PetValue (($style -band 0x20) -ne 0) $Transparent 'Click-through window style'
}
function Get-PetWidth {
    $rect=New-Object PixelDriftPetTest+Rect
    if(![PixelDriftPetTest]::GetWindowRect((Get-PetWindow),[ref]$rect)){throw 'Cannot read pet rectangle'}
    return $rect.Right-$rect.Left
}
function Assert-PetStopped([string]$Message){
    Start-Sleep -Milliseconds 250
    $frames=Get-PetField 20
    Start-Sleep -Milliseconds 600
    Assert-PetValue (Get-PetField 20) $frames $Message
}
function Assert-PetAnimating {
    $frames=Get-PetField 20
    for($i=0;$i -lt 20;++$i){
        Start-Sleep -Milliseconds 100
        if((Get-PetField 20) -gt $frames){return}
    }
    throw 'Pet did not resume drawing'
}
function Start-PetCopy([string[]]$Arguments){
    $script:ctrl=[IntPtr]::Zero
    $script:proc=Start-Process -FilePath $exe -ArgumentList $Arguments -PassThru -WindowStyle Hidden
    for($i=0;$i -lt 60;++$i){
        Start-Sleep -Milliseconds 100
        if($proc.HasExited){throw "Engine exited at startup: $($proc.ExitCode)"}
        $script:ctrl=[PixelDriftPetTest]::FindOwned($proc.Id,'PixelDrift.Controller.6D19')
        if($ctrl -ne [IntPtr]::Zero){
            Assert-PetOwner $ctrl
            Wait-PetField 13 1 'Pet enabled at startup'
            Wait-PetField 21 1 'Pet visible at startup'
            return
        }
    }
    throw 'No controller belonging to test process'
}
function Stop-PetCopy {
    Assert-PetOwner $ctrl
    if(![PixelDriftPetTest]::PostMessage($ctrl,0x8003,[IntPtr]13,[IntPtr]::Zero)){throw 'Quit post failed'}
    if(!$proc.WaitForExit(4000)){throw 'Exit timeout'}
    Assert-PetValue $proc.ExitCode 0 'Unexpected exit'
    $proc.Dispose()
    $script:proc=$null
    $script:ctrl=[IntPtr]::Zero
}
try {
    $stage=New-Item -Path $dir -ItemType Directory
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '..\PixelDrift.exe') -Destination $exe
    Start-PetCopy @('--pet-only','--pet-style','smooth','--pet-theme','jade','--pet-size','medium','--pet-lock','off','--pet-input','on')
    Assert-PetValue (Get-PetField 14) 1 'Pet-only mode'
    Assert-PetValue (Get-PetField 7) 0 'Pet-only must not attach wallpaper'
    Assert-PetValue (Get-PetField 1) 0 'Pet-only wallpaper frames'
    Assert-PetStyles $false
    Assert-PetAnimating
    Assert-PetValue (Get-PetField 19) 1 'Pet input enabled'
    Assert-PetValue (Get-PetField 22) 1 'Pet input registered'
    Send-PetCommand 11
    Wait-PetField 22 0 'Pause releases input'
    Assert-PetStopped 'Pause with interactive pet'
    Send-PetCommand 161
    Assert-PetValue (Get-PetField 15) 1 'Paused style change'
    $before=Get-PetWidth
    Send-PetCommand 180
    if((Get-PetWidth) -ge $before){throw 'Size change not applied while paused'}
    Assert-PetStopped 'Paused after resize'
    Send-PetCommand 12
    Wait-PetField 22 1 'Resume registers input'
    Send-PetCommand 7 0x02B1
    Wait-PetField 22 0 'Lock releases input'
    Send-PetCommand 8 0x02B1
    Wait-PetField 22 1 'Unlock registers input'
    foreach($style in @(1,0,1)){
        Send-PetCommand (160+$style)
        Assert-PetValue (Get-PetField 15) $style 'Live style change'
        Assert-PetStyles $false
    }
    foreach($coat in @(1,0,2)){
        Send-PetCommand (170+$coat)
        Assert-PetValue (Get-PetField 16) $coat 'Live coat change'
    }
    $previousWidth=0
    foreach($size in @(0,1,2)){
        Send-PetCommand (180+$size)
        Assert-PetValue (Get-PetField 17) $size 'Live size change'
        $width=Get-PetWidth
        if($width -le $previousWidth){throw 'Pet rectangle did not grow with size setting'}
        $previousWidth=$width
    }
    Send-PetCommand 152
    Assert-PetValue (Get-PetField 18) 1 'Click-through setting'
    Assert-PetStyles $true
    Send-PetCommand 153
    Wait-PetField 19 0 'Pet input disabled'
    Wait-PetField 22 0 'Raw input released'
    Send-PetCommand 11
    Wait-PetField 0 1 'Manual pause'
    Assert-PetValue (Get-PetField 21) 1 'Pause preserves pet picture'
    Assert-PetStopped 'Manual pause frame count'
    Send-PetCommand 12
    Wait-PetField 0 0 'Manual resume'
    Assert-PetAnimating
    # Synthetic notifications target only this controller, exactly as desktop_test.ps1.
    Send-PetCommand 7 0x02B1
    Wait-PetField 0 3 'Synthetic lock'
    Wait-PetField 21 0 'Lock hides pet'
    Assert-PetStopped 'Lock frame count'
    Send-PetCommand 4 0x0218
    Send-PetCommand 8 0x02B1
    Wait-PetField 0 4 'Display-off survives unlock'
    Wait-PetField 21 0 'Display-off hides pet'
    Assert-PetStopped 'Display-off frame count'
    Send-PetCommand 7 0x0218
    Wait-PetField 0 0 'Synthetic display resume'
    Wait-PetField 21 1 'Display resume shows pet'
    Assert-PetAnimating
    Assert-PetValue (Get-PetField 1) 0 'Pet-only never draws wallpaper'
    Assert-PetValue (Get-PetField 7) 0 'Pet-only never attaches wallpaper'
    Stop-PetCopy
    if(!(Test-Path -LiteralPath $ini)){throw 'Settings file was not saved'}
    Start-PetCopy @('--pet-only')
    foreach($pair in @(@(15,1),@(16,2),@(17,2),@(18,1),@(19,0))){
        Assert-PetValue (Get-PetField $pair[0]) $pair[1] 'Persisted pet setting'
    }
    Assert-PetStyles $true
    Assert-PetValue (Get-PetField 22) 0 'Persisted disabled input registration'
    Send-PetCommand 156
    Wait-PetField 14 0 'Live switch from standalone to combined'
    Wait-PetField 7 1 'Live wallpaper attachment'
    Wait-PetField 21 1 'Pet survives wallpaper attachment'
    & $exe --scene sect --pet off | Out-Null
    Wait-PetField 4 7 'Switch existing instance to Sect'
    Wait-PetField 10 1280 'Sect canvas width'
    Wait-PetField 21 0 'Landscape without pet'
    Wait-PetField 7 1 'Landscape remains attached'
    & $exe --scene sect --pet on --pet-style smooth | Out-Null
    Wait-PetField 21 1 'Pet back over Sect'
    Wait-PetField 15 0 'Original portrait selected by launcher'
    & $exe --pet-only --pet-style pixel | Out-Null
    Wait-PetField 15 1 'Pixel chibi switches live'
    Assert-PetValue (Get-PetField 7) 1 'Style change keeps the scene attached'
    Assert-PetValue (Get-PetField 22) 0 'Launcher preserves disabled input'
    Assert-PetValue (Get-PetField 4) 7 'Stay in Sect'
    Stop-PetCopy
    foreach($mode in @('off','on')){
        Start-PetCopy @('--pet-only')
        Assert-PetValue (Get-PetField 14) 1 'Standalone before launcher'
        & $exe --scene sect --pet $mode | Out-Null
        if($LASTEXITCODE -ne 0){throw "Failed to apply Sect launcher $mode"}
        Wait-PetField 14 0 'Launcher promotes standalone pet'
        Wait-PetField 4 7 'Sect launcher scene'
        Wait-PetField 10 1280 'Sect launcher width'
        Wait-PetField 11 800 'Sect launcher height'
        Wait-PetField 7 1 'Sect launcher attachment'
        Wait-PetField 21 ([int]($mode -eq 'on')) 'Sect launcher visibility'
        Assert-PetValue (Get-PetField 22) 0 'Launcher respects opt-out'
        Stop-PetCopy
    }
    Start-PetCopy @('--scene','sect','--pet','on','--no-occlusion')
    Assert-PetValue (Get-PetField 14) 0 'Wallpaper plus pet mode'
    Wait-PetField 7 1 'Wallpaper attached'
    # Warm the hide/show path before measuring resource stability.
    Send-PetCommand 151
    Send-PetCommand 150
    $gdi=[PixelDriftPetTest]::GetGuiResources($proc.Handle,0)
    $usr=[PixelDriftPetTest]::GetGuiResources($proc.Handle,1)
    for($i=0;$i -lt 8;++$i){
        Send-PetCommand 151
        Wait-PetField 13 0 'Pet disabled'
        Wait-PetField 21 0 'Pet hidden'
        Assert-PetStopped 'Hidden pet frame count'
        Send-PetCommand 150
        Wait-PetField 13 1 'Pet re-enabled'
        Wait-PetField 21 1 'Pet shown'
        Assert-PetStyles $true
    }
    $gd=[PixelDriftPetTest]::GetGuiResources($proc.Handle,0)-$gdi
    $ud=[PixelDriftPetTest]::GetGuiResources($proc.Handle,1)-$usr
    if($gd -gt 2 -or $ud -gt 2){throw "Objects grew across pet toggles: GDI $gd, USER $ud"}
    Send-PetCommand 151
    Wait-PetField 21 0 'Pet closed independently'
    Assert-PetValue (Get-PetField 7) 1 'Wallpaper remains attached after closing pet'
    $frames=Get-PetField 1
    Start-Sleep -Milliseconds 700
    if((Get-PetField 1) -le $frames){throw 'Wallpaper stopped after closing pet'}
    Stop-PetCopy
    "PASS: Pet-only, live settings, persistence, pause, synthetic notifications and independent wallpaper; resource delta GDI $gd, USER $ud"
} finally {
    if($proc){
        if(!$proc.HasExited){
            [int]$owner=0
            if($ctrl -ne [IntPtr]::Zero -and [PixelDriftPetTest]::GetWindowThreadProcessId($ctrl,[ref]$owner) -and $owner -eq $proc.Id){
                [void][PixelDriftPetTest]::PostMessage($ctrl,0x8003,[IntPtr]13,[IntPtr]::Zero)
            }
            if(!$proc.WaitForExit(4000) -and $proc.Path -eq $exe){$proc.Kill(); $proc.WaitForExit()}
        }
        $proc.Dispose()
    }
    if($stage -and $stage.FullName -eq $dir){
        foreach($file in @($ini,$exe)){if(Test-Path -LiteralPath $file){Remove-Item -LiteralPath $file}}
        if(!(Get-ChildItem -LiteralPath $dir -Force)){Remove-Item -LiteralPath $dir}
    }
}
