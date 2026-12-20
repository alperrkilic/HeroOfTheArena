param([string]$Compiler = 'g++', [switch]$Test)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    if ((& $Compiler -dumpmachine) -notmatch '^x86_64-w64-mingw32') {
        throw 'Use x86_64-w64-mingw32 g++ (w64devkit x64).'
    }
    $flags = @('-std=c++17','-O2','-Wall','-Wextra','-static-libgcc','-static-libstdc++')
    if ($Test) {
        & $Compiler @flags demo/tests.cpp -o bin/campaign-tests.exe
        if ($LASTEXITCODE) {throw 'Test compilation failed'}
        & .\bin\campaign-tests.exe
        if ($LASTEXITCODE) {throw 'Campaign tests failed'}
    }
    & $Compiler @flags -isystem include demo/main.cpp -L lib -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system -mwindows -s -o bin/CanavarAvi.exe
    if ($LASTEXITCODE) {throw 'Demo compilation failed. Close CanavarAvi.exe before rebuilding.'}
    Write-Output 'Ready: bin\CanavarAvi.exe'
} finally {
    Pop-Location
}
