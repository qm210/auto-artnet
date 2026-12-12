param(
    [Parameter(Position = 0)]
    [ValidatePattern('^COM\d+$')]
    [string]$Port,

    [Parameter(Position = 1)]
    [string]$Chip = "esp32c3"
)

if (-not $Port) {
    $Port = [System.IO.Ports.SerialPort]::GetPortNames() |
        Where-Object { $_ -match '^COM\d+$' } |
        Sort-Object { [int]($_ -replace '^COM', '') } -Descending |
        Select-Object -First 1

    if (-not $Port) {
        Write-Error "No COM ports found."
        exit 1
    }

    Write-Host "No port specified; guess: $Port"
}

Write-Host "Running flash-id on $Port..."
python -m esptool --chip $Chip --port $Port flash-id

exit $LASTEXITCODE
