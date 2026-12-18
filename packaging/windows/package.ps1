param(
    [string]$Version = "1.1.0",
    [string]$BuildDirectory = "build\DEHERZ_artefacts\Release\VST3",
    [switch]$SkipInstaller
)

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$artifactDirectory = (Resolve-Path (Join-Path $repoRoot $BuildDirectory)).Path
$pluginBundle = Join-Path $artifactDirectory "DEHERZ.vst3"
if (-not (Test-Path -LiteralPath $pluginBundle -PathType Container)) {
    throw "Missing VST3 bundle: $pluginBundle"
}

$distDirectory = Join-Path $repoRoot "dist\windows"
New-Item -ItemType Directory -Force -Path $distDirectory | Out-Null

$manualDirectory = Join-Path $distDirectory "manual"
New-Item -ItemType Directory -Force -Path $manualDirectory | Out-Null
Copy-Item -LiteralPath $pluginBundle -Destination $manualDirectory -Recurse -Force
Copy-Item -LiteralPath (Join-Path $repoRoot "docs\QuickStart.txt"), `
                       (Join-Path $repoRoot "docs\ThirdPartyNotices.txt"), `
                       (Join-Path $repoRoot "docs\JUCE.spdx.json"), `
                       (Join-Path $repoRoot "LICENSE"), `
                       (Join-Path $repoRoot "Assets\OFL.txt") `
    -Destination $manualDirectory -Force
Copy-Item -LiteralPath (Join-Path $repoRoot "docs\licenses") -Destination $manualDirectory -Recurse -Force
$archive = Join-Path $distDirectory "DEHERZ-$Version-Windows-VST3.zip"
if (Test-Path -LiteralPath $archive) {
    Remove-Item -LiteralPath $archive -Force
}
Compress-Archive -Path (Join-Path $manualDirectory "*") -DestinationPath $archive -CompressionLevel Optimal

if ($SkipInstaller) {
    Write-Output "Created manual installation archive: $archive"
    return
}

$compiler = @(
    "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
    "C:\Program Files\Inno Setup 6\ISCC.exe"
) | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (-not $compiler) {
    throw "Inno Setup 6 is required to create the Windows installer."
}

$scriptPath = Join-Path $PSScriptRoot "DEHERZ.iss"
& $compiler "/DMyAppVersion=$Version" "/DArtifactDir=$pluginBundle" $scriptPath
if ($LASTEXITCODE -ne 0) {
    throw "Inno Setup failed with exit code $LASTEXITCODE"
}
