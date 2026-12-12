param(
    [string]$Environment = "esp32c3"
)

$ErrorActionPreference = "Stop"

pio.exe run -e $Environment -t upload

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

pio.exe device monitor -e $Environment

exit $LASTEXITCODE