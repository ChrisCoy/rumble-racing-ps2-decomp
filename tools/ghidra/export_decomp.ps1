# Imports a PS2 ELF into a private Ghidra project under work/ghidra_project and exports decompiled C
# into work/ghidra/<ADDR8>.c (optional hints for tools/agent.py).
param(
    [Parameter(Mandatory = $true)]
    [string]$Elf,
    [string]$GhidraHome = $env:GHIDRA_INSTALL_DIR,
    [string]$JavaHome = $env:JAVA_HOME
)
$ErrorActionPreference = "Stop"
if (-not $GhidraHome) { throw "Set -GhidraHome or `$env:GHIDRA_INSTALL_DIR" }
if ($JavaHome) {
    $env:JAVA_HOME = $JavaHome
    $env:PATH = "$JavaHome\bin;$env:PATH"
}
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$ghidra = Join-Path $GhidraHome "support\analyzeHeadless.bat"
$proj = Join-Path $root "work\ghidra_project"
New-Item -ItemType Directory -Force $proj, (Join-Path $root "work\ghidra") | Out-Null
& $ghidra $proj RRTranslate -import $Elf -processor "r5900:LE:32:default" -overwrite `
    -scriptPath $PSScriptRoot -postScript ExportDecomp.java (Join-Path $root "work\ghidra") `
    *>&1 | Tee-Object (Join-Path $root "work\ghidra_export.log")
