param([Parameter(Mandatory=$true)][ValidateSet("x64","Win32","ARM64","ARM")][string]$Platform,
      [Parameter(Mandatory=$true)][string]$Output)
$ErrorActionPreference="Stop"
$zip=Join-Path $PSScriptRoot "Xray-core-main.zip"
if((Get-FileHash -LiteralPath $zip).Hash -ne "268287D0E3742C13949C395DFC37559C114378ABB048B2237F84D2F1142DEBDB"){throw "Xray source digest mismatch"}
$go=(Get-Command go.exe -CommandType Application).Source
$env:GOTOOLCHAIN='local'
$env:GOPROXY='off'
$env:GOWORK='off'
$env:GOOS="windows"
$env:CGO_ENABLED="0"
$env:GOARCH=@{x64="amd64";Win32="386";ARM64="arm64";ARM="arm"}[$Platform]
$base=Join-Path $PSScriptRoot "obj"
$work=Join-Path $base $Platform
$src=Join-Path $work "Xray-core-main"
Expand-Archive -LiteralPath $zip -DestinationPath $work -Force
Push-Location -LiteralPath $src
try {
  & $go build -mod=readonly -buildvcs=false -trimpath -o $Output ./main
  if($LASTEXITCODE -ne 0){throw "Xray build failed. Requires Go 1.27 and locally cached modules."}
} finally { Pop-Location }
