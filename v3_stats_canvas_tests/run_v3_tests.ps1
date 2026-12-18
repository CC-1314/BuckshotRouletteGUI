Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force -Path build | Out-Null
$libCpp = Get-ChildItem -Path src -Filter *.cpp | Where-Object { $_.Name -ne 'main.cpp' } | Select-Object -ExpandProperty FullName
g++ -std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -Iinclude $libCpp tests\test_engine.cpp -o build\test_engine_v3.exe -static -static-libgcc -static-libstdc++
if ($LASTEXITCODE -eq 0) {
    .\build\test_engine_v3.exe
} else {
    Write-Host "Unit test build failed."
}
Read-Host "Press Enter to return"