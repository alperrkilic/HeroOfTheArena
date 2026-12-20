param([string]$Compiler = 'g++', [switch]$Test, [switch]$DebugBuild)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
$scratch = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
$testExe = Join-Path $scratch 'tests.exe'
$resource = Join-Path $scratch 'hero.o'
$output = 'bin/Hero of the Arena.exe'
try {
    if ((& $Compiler -dumpmachine) -notmatch '^x86_64-w64-mingw32') {
        throw 'Use x86_64-w64-mingw32 g++ (w64devkit x64).'
    }
    $windres = Join-Path (Split-Path (Get-Command $Compiler).Source) 'windres.exe'
    New-Item -ItemType Directory -Path $scratch | Out-Null
    $flags = @('-std=c++17','-Wall','-Wextra','-static-libgcc','-static-libstdc++')
    if ($DebugBuild) { $flags += @('-Og','-g') } else { $flags += @('-O2','-s') }
    if ($Test) {
        & $Compiler @flags demo/tests.cpp -o $testExe
        if ($LASTEXITCODE) {throw 'Test compilation failed'}
        & $testExe
        if ($LASTEXITCODE) {throw 'Campaign tests failed'}
    }
    & $windres -i demo/hero.rc -O coff -o $resource
    if ($LASTEXITCODE) {throw 'Icon compilation failed'}
    & $Compiler @flags -isystem include demo/main.cpp $resource -L lib -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system -mwindows -o $output
    if ($LASTEXITCODE) {throw "Build failed. Close $output before rebuilding."}
    Write-Output "Ready: $output"
} finally {
    Pop-Location
    foreach ($item in @($testExe,$resource,$scratch)) {
        if (Test-Path -LiteralPath $item) {Remove-Item -LiteralPath $item}
    }
}
