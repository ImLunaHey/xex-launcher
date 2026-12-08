$ErrorActionPreference = 'Stop'

$downloads = Join-Path $env:USERPROFILE 'Downloads'
$iso = Get-ChildItem -LiteralPath $downloads -Filter '*.iso' -File -Recurse |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1

if (-not $iso) {
    throw "No ISO was found under $downloads"
}

$hash = Get-FileHash -LiteralPath $iso.FullName -Algorithm SHA256
$diskImage = Get-DiskImage -ImagePath $iso.FullName -ErrorAction SilentlyContinue
if (-not $diskImage -or -not $diskImage.Attached) {
    $diskImage = Mount-DiskImage -ImagePath $iso.FullName -PassThru
}

$volume = $diskImage | Get-Volume
if (-not $volume.DriveLetter) {
    throw 'The Visual Studio ISO mounted without a drive letter.'
}

$root = "$($volume.DriveLetter):\"
$setup = Get-Item -LiteralPath (Join-Path $root 'setup.exe') -ErrorAction SilentlyContinue
if (-not $setup) {
    $setup = Get-ChildItem -LiteralPath $root -Filter 'setup.exe' -File -Recurse |
        Select-Object -First 1
}
if (-not $setup) {
    throw "No setup.exe was found on mounted image $root"
}

$signature = Get-AuthenticodeSignature -LiteralPath $setup.FullName
if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'Microsoft') {
    throw "Setup signature validation failed: status=$($signature.Status) signer=$($signature.SignerCertificate.Subject)"
}

[ordered]@{
    iso = $iso.FullName
    isoSize = $iso.Length
    isoSha256 = $hash.Hash.ToLowerInvariant()
    mountedRoot = $root
    setup = $setup.FullName
    signatureStatus = [string]$signature.Status
    signer = $signature.SignerCertificate.Subject
} | ConvertTo-Json
