# WSL GUI Manager - MSIX package build script (Windows only)
# Copyright (c) 2026 Hikaproj - MIT License
#
# Builds a Desktop Bridge (full trust) MSIX package with makeappx.exe.
# Optional self-signed signing with signtool.exe for local sideload testing.
#
# Examples:
#   pwsh -File scripts\build-msix.ps1
#   pwsh -File scripts\build-msix.ps1 -ExePath build\Release\WSL-GUI-Manager.exe
#   pwsh -File scripts\build-msix.ps1 -Sign -Trust
#   pwsh -File scripts\build-msix.ps1 -PfxPath cert.pfx -PfxPassword secret -Trust
#
# Notes:
#   An unsigned .msix cannot be installed by double-click. It must be signed
#   with a trusted certificate (self-signed for local testing via -Sign -Trust,
#   or a Store / code-signing certificate for distribution).

[CmdletBinding()]
param(
    [string]$ExePath = "",
    [string]$OutputPath = "",
    [switch]$Sign,
    [switch]$Trust,
    [string]$PfxPath = "",
    [string]$PfxPassword = "",
    [string]$CertSubject = "CN=Hikaproj"
)

$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Version = (Get-Content (Join-Path $Root "VERSION") -Raw).Trim()
if (-not $ExePath) {
    $candidates = @(
        (Join-Path $Root "dist\windows\WSL-GUI-Manager.exe"),
        (Join-Path $Root "build\Release\WSL-GUI-Manager.exe"),
        (Join-Path $Root "build\cross\WSL-GUI-Manager.exe")
    )
    foreach ($c in $candidates) {
        if (Test-Path $c) { $ExePath = $c; break }
    }
}
if (-not $ExePath -or -not (Test-Path $ExePath)) {
    throw "WSL-GUI-Manager.exe not found. Build the app first or pass -ExePath."
}
if (-not $OutputPath) {
    $OutputPath = Join-Path $Root "dist\WSL-GUI-Manager-$Version-unsigned.msix"
}

$ManifestDir = Join-Path $Root "packaging\msix"
$Manifest = Join-Path $ManifestDir "AppxManifest.xml"
$AssetsDir = Join-Path $ManifestDir "Assets"
$Stage = Join-Path $Root "build\msix-stage"

# Locate makeappx.exe / signtool.exe from the Windows SDK.
function Find-SdkTool([string]$Name) {
    $cmd = Get-Command $Name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $roots = @(
        "${env:ProgramFiles(x86)}\Windows Kits\10\bin",
        "$env:ProgramFiles\Windows Kits\10\bin"
    )
    foreach ($r in $roots) {
        if (Test-Path $r) {
            $found = Get-ChildItem -Path $r -Recurse -Filter $Name -ErrorAction SilentlyContinue |
                Where-Object { $_.FullName -match "\\x64\\" } |
                Sort-Object FullName -Descending | Select-Object -First 1
            if ($found) { return $found.FullName }
        }
    }
    return $null
}

$makeappx = Find-SdkTool "makeappx.exe"
if (-not $makeappx) { throw "makeappx.exe was not found. Install the Windows SDK." }

if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
New-Item -ItemType Directory -Force -Path $Stage | Out-Null
Copy-Item $Manifest (Join-Path $Stage "AppxManifest.xml")
Copy-Item -Recurse $AssetsDir (Join-Path $Stage "Assets")
Copy-Item $ExePath (Join-Path $Stage "WSL-GUI-Manager.exe")

$outDir = Split-Path -Parent $OutputPath
if ($outDir -and -not (Test-Path $outDir)) { New-Item -ItemType Directory -Force -Path $outDir | Out-Null }
if (Test-Path $OutputPath) { Remove-Item -Force $OutputPath }

Write-Host "Packing MSIX with $makeappx"
& $makeappx pack /d $Stage /p $OutputPath /o
if ($LASTEXITCODE -ne 0) { throw "makeappx pack failed with exit code $LASTEXITCODE" }

if ($Sign -or $PfxPath) {
    $signtool = Find-SdkTool "signtool.exe"
    if (-not $signtool) { throw "signtool.exe was not found. Install the Windows SDK." }
    $cert = $null
    if ($PfxPath) {
        if (-not (Test-Path $PfxPath)) { throw "PFX file not found: $PfxPath" }
        $cert = Get-PfxCertificate -FilePath $PfxPath
    } else {
        $existing = Get-ChildItem Cert:\CurrentUser\My | Where-Object { $_.Subject -eq $CertSubject } | Select-Object -First 1
        if (-not $existing) {
            $existing = New-SelfSignedCertificate -Type CodeSigningCert -Subject $CertSubject `
                -CertStoreLocation "Cert:\CurrentUser\My" -KeyUsage DigitalSignature `
                -TextExtension @("2.5.29.37={text}1.3.6.1.5.5.7.3.3", "2.5.29.19={text}")
        }
        $cert = $existing
    }
    Write-Host "Signing $OutputPath with certificate $($cert.Subject) ($($cert.Thumbprint))"
    if ($PfxPath) {
        if ($PfxPassword) {
            & $signtool sign /fd SHA256 /f $PfxPath /p $PfxPassword $OutputPath
        } else {
            & $signtool sign /fd SHA256 /f $PfxPath $OutputPath
        }
    } else {
        & $signtool sign /fd SHA256 /sha1 $cert.Thumbprint $OutputPath
    }
    if ($LASTEXITCODE -ne 0) { throw "signtool sign failed with exit code $LASTEXITCODE" }

    if ($Trust) {
        $cerPath = Join-Path $Root "build\Hikaproj-msix-test.cer"
        Export-Certificate -Cert $cert -FilePath $cerPath | Out-Null
        Write-Host "Trusting certificate for the current user: $cerPath"
        Import-Certificate -FilePath $cerPath -CertStoreLocation "Cert:\CurrentUser\Root" | Out-Null
        $renamed = Join-Path $outDir ("WSL-GUI-Manager-{0}-signed.msix" -f $Version)
        Copy-Item $OutputPath $renamed -Force
        Write-Host "Signed package ready: $renamed"
    }
}

Write-Host "MSIX package ready: $OutputPath"
