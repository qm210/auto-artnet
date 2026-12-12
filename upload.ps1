param(
    [string]$Environment = "esp32c3"
)

pio.exe run -e $Environment -t upload

exit $LASTEXITCODE