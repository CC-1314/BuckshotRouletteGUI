Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force -Path build | Out-Null
$appCpp = Get-ChildItem -Path src -Filter *.cpp | Where-Object { $_.Name -ne 'main.cpp' } | Select-Object -ExpandProperty FullName
g++ -std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -Iinclude $appCpp src\main.cpp -o build\Buckshot_V3.exe -mwindows -static -static-libgcc -static-libstdc++
if ($LASTEXITCODE -eq 0) { .\build\Buckshot_V3.exe }