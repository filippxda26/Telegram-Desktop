param(
    [Parameter(Mandatory)] [string] $File,
    [Parameter(Mandatory)] [string] $CertificateThumbprint,
    [Parameter(Mandatory)] [uri] $TimestampServer
)

$ErrorActionPreference = 'Stop'
$filePath = (Resolve-Path -LiteralPath $File).Path
if ([IO.Path]::GetExtension($filePath) -ne '.exe') {
    throw 'Only a built EXE can be signed by this script.'
}
if ($CertificateThumbprint -notmatch '^[0-9A-Fa-f]{40}$') {
    throw 'Expected the Windows certificate thumbprint.'
}
if ($TimestampServer.Scheme -ne 'https' -or $TimestampServer.UserInfo) {
    throw 'Use an HTTPS RFC 3161 timestamp endpoint.'
}

$certificate = Get-Item -LiteralPath "Cert:/CurrentUser/My/$CertificateThumbprint"
if (!$certificate.HasPrivateKey) {
    throw 'The signing certificate has no accessible private key.'
}
$signTool = Get-Command signtool.exe -ErrorAction Stop
& $signTool.Source sign /sha1 $CertificateThumbprint /fd SHA256 /tr $TimestampServer.AbsoluteUri /td SHA256 $filePath
if ($LASTEXITCODE -ne 0) { throw 'Authenticode signing failed.' }
& $signTool.Source verify /pa /all $filePath
if ($LASTEXITCODE -ne 0) { throw 'Windows rejected the Authenticode signature.' }
