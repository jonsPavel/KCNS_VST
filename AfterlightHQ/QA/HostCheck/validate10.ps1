param([string]$Label="candidate",[string]$Bundle="")
$ErrorActionPreference="Stop"
if($Label -notmatch '^[A-Za-z0-9_-]+$'){throw "Unexpected label"}
$base=(Resolve-Path "$PSScriptRoot/../../..").Path
if(!$Bundle){$Bundle="$base/AfterlightHQ/Dist/Afterlight Night HQ.vst3"}
$bundlePath=(Resolve-Path $Bundle).Path
$module="$bundlePath/Contents/x86_64-win/Afterlight Night HQ.vst3"
function ModuleHash {return [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([IO.File]::ReadAllBytes($module))).Replace('-','')}
$hash=ModuleHash
$log="$PSScriptRoot/$Label-host.txt"
$p=Start-Process -WindowStyle Hidden -FilePath "$base/DspLab/Lab2/deps/pluginval/pluginval.exe" -ArgumentList @('--strictness-level','10','--skip-gui-tests','--random-seed','123456','--timeout-ms','60000','--validate',('"'+$bundlePath+'"')) -RedirectStandardOutput $log -RedirectStandardError "$PSScriptRoot/$Label-host.err" -Wait -PassThru
if((ModuleHash) -ne $hash){throw 'Module changed'}
"SHA256 $hash / pluginval level 10 headless / exit $($p.ExitCode)"|Set-Content "$PSScriptRoot/$Label-host-summary.txt" -Encoding ascii
Get-Content $log -Tail 10
if($p.ExitCode -ne 0 -or !(Select-String -Path $log -Pattern '^SUCCESS')){throw "Review host validation log"}
