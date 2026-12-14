# SPDX-License-Identifier: GPL-3.0-or-later
# Einseitiger, manueller Abgleich. Vorschau mit -WhatIf.
[CmdletBinding(SupportsShouldProcess)]
param()

$ErrorActionPreference = 'Stop'
$source = Join-Path $PSScriptRoot '..\HeizkalenderInstallation\res'
$target = Join-Path $PSScriptRoot 'res'
$files = foreach ($name in 'HeizkalenderInstallation.ico', 'logo.png', 'SYSVARS-InitValues.txt') {
    Get-Item -LiteralPath (Join-Path $source $name)
}
$templates = @(Get-ChildItem -LiteralPath $source -File -Filter 'Create_*.hsc')
if (!$templates.Count) { throw "Keine Programmvorlagen in $source gefunden." }
$files += $templates

$changed = 0
foreach ($file in $files) {
    $dest = Join-Path $target $file.Name
    $hash = (Get-FileHash -LiteralPath $file.FullName).Hash
    if ((Test-Path -LiteralPath $dest -PathType Leaf) -and
        (Get-FileHash -LiteralPath $dest).Hash -eq $hash) { continue }
    if ($PSCmdlet.ShouldProcess($dest, 'Aus MFC kopieren und lokale Fassung ersetzen')) {
        [void][System.IO.Directory]::CreateDirectory($target)
        Copy-Item -LiteralPath $file.FullName -Destination $dest -Force
        if ((Get-FileHash -LiteralPath $dest).Hash -ne $hash) {
            throw "Kopie stimmt nicht mit der Quelle ueberein: $dest"
        }
        Write-Output "Aktualisiert: $($file.Name)"
        $changed++
    }
}
Write-Output "$($files.Count) Ressourcen geprueft, $changed kopiert."
