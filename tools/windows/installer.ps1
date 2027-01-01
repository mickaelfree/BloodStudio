# SPDX-License-Identifier: GPL-3.0-only
# Blood Studio dans Windows : ouvre Ubuntu 24.04 (WSL2) et y pose l'archive. Rien d'autre.
#   powershell -ExecutionPolicy Bypass -File installer.ps1 BloodStudio-linux-x86_64.tar.gz
# A relancer apres un redemarrage : ce qui est fait reste fait. Sans accents : Windows PowerShell 5.1 les lirait mal.
param([Parameter(Mandatory = $true)][string]$Archive)
$ErrorActionPreference = 'Stop'
$ubuntu = 'Ubuntu-24.04'

$file = Get-Item -LiteralPath $Archive
if ($file.Name -notmatch '^[A-Za-z0-9._-]+$') { Write-Host "Renomme d'abord l'archive : ni espace ni parenthese dans son nom."; exit 2 }
if (-not (Get-Command wsl -ErrorAction SilentlyContinue)) { Write-Host 'Cette version de Windows ne connait pas wsl. Il faut Windows 11, ou Windows 10 a jour.'; exit 2 }

wsl -d $ubuntu -- true
if ($LASTEXITCODE -ne 0) {
    Write-Host "Installation d'Ubuntu. Windows peut demander un redemarrage, Ubuntu un nom et un mot de passe."
    wsl --install -d $ubuntu
    Write-Host 'Quand Ubuntu est pret (redemarre si Windows le demande), tape exit, puis relance cette commande.'
    exit 1
}

# `$HOME` entre apostrophes : c'est Ubuntu qui le lit, pas PowerShell.
wsl -d $ubuntu --cd $file.DirectoryName -- tar xzf $file.Name -C '$HOME'
if ($LASTEXITCODE -ne 0) { Write-Host "L'archive ne s'ouvre pas : telecharge-la de nouveau."; exit 2 }
wsl -d $ubuntu --cd '~' -- BloodStudio/studio doctor
Write-Host "Pret. Ouvre Ubuntu-24.04 dans le menu Demarrer, puis tape : BloodStudio/studio"
