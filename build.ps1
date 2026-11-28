$env:PATH = 'C:\msys64\mingw64\bin;' + $env:PATH
& c++ -O2 -std=c++20 -static -o a_d_mouse.exe a_d_mouse.cpp -lwinmm
if ($LASTEXITCODE -ne 0) { throw 'Derleme başarısız.' }
Write-Host 'a_d_mouse.exe hazır.'
