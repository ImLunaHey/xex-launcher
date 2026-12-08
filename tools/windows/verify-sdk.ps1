$ErrorActionPreference = 'Stop'

$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$installerPath = Join-Path $projectRoot 'XBOX360 SDK 21256.3.exe'
$reportPath = Join-Path $projectRoot 'build\windows-sdk-verification.json'

if (-not (Test-Path -LiteralPath $installerPath)) {
    throw "SDK installer not found at $installerPath"
}

$signature = Get-AuthenticodeSignature -LiteralPath $installerPath
$hash = Get-FileHash -LiteralPath $installerPath -Algorithm SHA256
$file = Get-Item -LiteralPath $installerPath

$report = [ordered]@{
    path = $installerPath
    size = $file.Length
    sha256 = $hash.Hash.ToLowerInvariant()
    signatureStatus = [string]$signature.Status
    signatureMessage = $signature.StatusMessage
    signer = if ($signature.SignerCertificate) { $signature.SignerCertificate.Subject } else { $null }
    signerThumbprint = if ($signature.SignerCertificate) { $signature.SignerCertificate.Thumbprint } else { $null }
    timestampSigner = if ($signature.TimeStamperCertificate) { $signature.TimeStamperCertificate.Subject } else { $null }
}

$report | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $reportPath -Encoding UTF8
$report | Format-List
Write-Host "Verification written to $reportPath"
