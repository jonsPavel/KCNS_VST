param([ValidateSet('Audient USB Audio ASIO Driver','FL Studio ASIO','Realtek ASIO')][string]$Driver='Audient USB Audio ASIO Driver')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
  if (!(Test-Path 'sdk\ASIOSDK\common\iasiodrv.h')) {
    if (!(Test-Path 'sdk.zip')) { Invoke-WebRequest 'https://download.steinberg.net/sdk_downloads/ASIO-SDK_2.3.4_2025-10-15.zip' -OutFile sdk.zip }
    if ((Get-FileHash sdk.zip).Hash -ne 'D5EBF0C20DD2C5F43771FD0C1418F4B361BF52434EE670097CFA6B3A335E2ECA'){throw 'Unexpected ASIO SDK hash'}
    Expand-Archive sdk.zip sdk
  }
  if (!(Test-Path '.\live.exe')) {
    & .\build.cmd
    if ($LASTEXITCODE) {throw 'Host build failed'}
  }
  $file = ($Driver -replace ' ','_')+'_'+[datetime]::UtcNow.ToString('yyyyMMddTHHmmssZ')+'.csv'
  if (Test-Path $file) {throw 'Output already exists'}
  & .\live.exe $Driver $file
  if ($LASTEXITCODE){throw 'ASIO test stopped without a complete measurement'}
  python .\analyze.py $file
  if ($LASTEXITCODE){throw 'Summary failed'}
} finally { Pop-Location }
