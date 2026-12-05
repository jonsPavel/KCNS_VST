param([Parameter(Mandatory=$true)][ValidateSet("Install","Undo")][string]$Action)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$known=@{Chaos='67c4492436c5191cec9ed10004f32190c129d7b538e753cedd6f9cf70a690545,f0cf6b86bd897bf4a838e49a3122eeb6ae4273a68c016c8d244181b09db8ccdf,9008ee6b3a2f732e7e262599f38b39fbdb521f82144d37544c0ef3dbc90040a9,0132936452039778d83e10fd4721ed68afbc17f2c2f0cf8d4bae08aa990b880c'; Prism='26c7b9c48723fd5f2b17f48a3bc5b554b63a18f151b32930d31a6f04f4a8ab44'; Landing='62acb0a2b1cb69f10285965ca30a79cb9ce4bee365a9b26e3337f2fb0bdb0f9b,b929abec22417b73e24576ba2bbf31153fc3c65983a0bf0ea099a37e864f4824,9b84453d0f4594d57f3e2a933f220155698378321672f85bae3bf6d846020489'; Stars='07b92f4dfffe03d7249c45e45b137eb6cb1fa0cb209e512a67436b17a0003284,e42684ba1f85bd60560e122b4edf4b204f83b78e80699fc70ae78eb71eadcd6e'}
$new=@{Chaos='0132936452039778d83e10fd4721ed68afbc17f2c2f0cf8d4bae08aa990b880c'; Stars='e42684ba1f85bd60560e122b4edf4b204f83b78e80699fc70ae78eb71eadcd6e'; Landing='9b84453d0f4594d57f3e2a933f220155698378321672f85bae3bf6d846020489'}
$names=@('Chaos','Landing','Prism','Stars')
$base=[Environment]::GetFolderPath([Environment+SpecialFolder]::CommonProgramFiles)
if(![Environment]::Is64BitProcess -or !$base){throw 'Use 64-bit Windows PowerShell.'}
$live=Join-Path $base 'VST3'
$store=Join-Path $base 'KillingCNS-Recovery'
function folder($p){[void][IO.Directory]::CreateDirectory($p)}
function checkPath($p){
 if(Test-Path -LiteralPath $p){
   $entry=Get-Item -LiteralPath $p -Force
   if($entry.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Linked path refused: $p"}
 }
}
function bundle($dir,$n){Join-Path $dir "$n.vst3"}
function binary($dir,$n){Join-Path (bundle $dir $n) "Contents\x86_64-win\$n.vst3"}
function inspect($dir,$n){
 $b=bundle $dir $n
 if(!(Test-Path -LiteralPath $b)){return '-'}
 foreach($q in @($b,"$b\Contents","$b\Contents\x86_64-win",(binary $dir $n))){checkPath $q}
 $sha=[System.Security.Cryptography.SHA256]::Create()
 try{$h=[BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes((binary $dir $n)))).Replace('-','').ToLowerInvariant()}finally{$sha.Dispose()}
 if($h -notin ($known[$n].Split(','))){throw "Unknown version of $n in $dir. Nothing will be overwritten."}
 return $h
}
function scan($d){
 foreach($item in (Get-ChildItem -LiteralPath $d -Force)){
   if($item.Name -in @('Chaos.vst3','Landing.vst3','Stars.vst3','Prism.vst3')){
     if($d -ne $live){throw "Duplicate or custom installation found at $($item.FullName). Resolve before continuing."}
   }elseif($item.PSIsContainer -and $item.Extension -ne '.vst3' -and !($item.Attributes -band [IO.FileAttributes]::ReparsePoint)){scan $item.FullName}
 }
}
function moveBundle($src,$dest,$n){
 $from=bundle $src $n
 $to=bundle $dest $n
 [IO.Directory]::Move($from,$to)
 $log.Push(@($to,$from))
}
$log=New-Object System.Collections.Stack
try{
 checkPath $base
 checkPath $live
 checkPath $store
 if(Test-Path -LiteralPath $live){scan $live}
 $now=@{}
 foreach($n in $names){$now[$n]=inspect $live $n}
 $changes=@()
 if($Action -eq 'Install'){
   foreach($n in $new.Keys){if((inspect $PSScriptRoot $n) -ne $new[$n]){throw "Missing or corrupt $n. Extract the entire archive first."}}
   foreach($n in $names){
     $target=if($n -eq 'Prism'){'-'}else{$new[$n]}
     if($now[$n] -ne $target){$changes+=$n}
   }
   if(!$changes.Count){Write-Host 'Already installed.';exit 0}
   folder $live
   folder $store
   $run=Join-Path $store ((Get-Date -Format 'yyyyMMdd-HHmmss-fff')+'-'+[guid]::NewGuid().ToString('N'))
   $prev=Join-Path $run 'Before'
   $stage=Join-Path $run 'Staged'
   folder $prev
   folder $stage
   foreach($n in $changes){
     if($n -eq 'Prism'){continue}
     $dst=binary $stage $n
     folder ([IO.Path]::GetDirectoryName($dst))
     [IO.File]::Copy((binary $PSScriptRoot $n),$dst,$false)
     if((inspect $stage $n) -ne $new[$n]){throw "Staging verification failed for $n"}
   }
   $rows=foreach($n in $changes){"$n $($now[$n])"}
   [IO.File]::WriteAllLines("$run\manifest.txt",[string[]]$rows)
   foreach($n in $changes){if($now[$n] -ne '-'){moveBundle $live $prev $n}}
   foreach($n in $changes){if($n -ne 'Prism'){moveBundle $stage $live $n}}
   foreach($n in $new.Keys){if((inspect $live $n) -ne $new[$n]){throw "Installed $n failed verification"}}
   [IO.File]::WriteAllText("$run\ready",'OK')
   Write-Host "KillingCNS installed. Backup: $run"
   Write-Host 'FL Studio > Options > Manage plugins > Find installed plugins. Rescan previously verified plugins.'
 }else{
   $r=Get-ChildItem -LiteralPath $store -Directory | Where-Object {$_.Name -match '^\d{8}-\d{6}-\d{3}-[a-f0-9]{32}$' -and (Test-Path -LiteralPath "$($_.FullName)\ready")} | Sort-Object Name -Descending | Select-Object -First 1
   if(!$r){throw 'No installation to undo.'}
   $run=$r.FullName
   $prev=Join-Path $run 'Before'
   checkPath $run
   checkPath $prev
   foreach($line in [IO.File]::ReadAllLines("$run\manifest.txt")){
     $n,$hash=$line.Split(' ')
     if($n -notin $names -or $n -in $changes){throw 'Invalid backup manifest.'}
     $expected=if($n -eq 'Prism'){'-'}else{$new[$n]}
     if($now[$n] -ne $expected -or (inspect $prev $n) -ne $hash){throw "Changed or incomplete installation: $n"}
     $changes+=$n
   }
   if(!$changes.Count){throw 'Empty backup manifest.'}
   $retired=Join-Path $run ('Retired-'+[guid]::NewGuid().ToString('N'))
   folder $retired
   foreach($n in $changes){if($now[$n] -ne '-'){moveBundle $live $retired $n}}
   foreach($n in $changes){if(Test-Path -LiteralPath (bundle $prev $n)){moveBundle $prev $live $n}}
   [IO.File]::Move("$run\ready","$run\undone")
   Write-Host "Previous state restored. Updated copies retained in $retired"
 }
}catch{
 [Console]::Error.WriteLine($_.Exception.Message)
 while($log.Count){
   $pair=$log.Pop()
   try{[IO.Directory]::Move($pair[0],$pair[1])}catch{[Console]::Error.WriteLine("Manual recovery needed: $($pair[0]) -> $($pair[1])")}
 }
 [Console]::Error.WriteLine("Close DAWs, extract the ZIP and run as administrator. Recovery area: $store")
 exit 1
}

