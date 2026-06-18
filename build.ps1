Write-Host "====== Begin Compiling Vending Machine System ======" -ForegroundColor Cyan
if (Get-Command g++ -ErrorAction SilentlyContinue) {
    g++ -std=c++17 main.cpp Product.cpp VendingMachine.cpp -o VendingMachine.exe
    if ($LASTEXITCODE -eq 0) {
        Write-Host "Compile Success! VendingMachine.exe has been generated." -ForegroundColor Green
        Write-Host "You can run: .\VendingMachine.exe to start the application." -ForegroundColor Green
    } else {
        Write-Host "Compile Failed! Please check compilation errors above." -ForegroundColor Red
    }
} else {
    Write-Host "Error: g++ not found. Please install MinGW or add g++ to PATH environment variable." -ForegroundColor Red
}
