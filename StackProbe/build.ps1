$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot
.\build.cmd
if($LASTEXITCODE){throw "native build"}
$refs=Get-ChildItem "C:\Program Files\dotnet\packs\Microsoft.NETCore.App.Ref\11.0.0\ref\net11.0\*.dll" | ForEach-Object {"/r:"+$_.FullName}
dotnet "C:\Program Files\dotnet\sdk\11.0.100\Roslyn\bincore\csc.dll" /nologo /optimize+ /out:probe.dll /target:exe $refs probe.cs
if($LASTEXITCODE){throw "C# build"}
