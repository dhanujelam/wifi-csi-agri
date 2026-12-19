# ============================================================
#  alert_listener.ps1 – Native Windows PowerShell Alert Listener
#  ZERO INSTALLS REQUIRED (No Python or pip packages needed!)
#
#  Usage:
#    .\alert_listener.ps1 COM6    (or whichever COM port your RX uses)
# ============================================================

param(
    [string]$Port = "COM6"
)

$SoundFile = Join-Path $PSScriptRoot "alarm.mp3"
$CooldownSeconds = 4.0
$LastAlertTime = [DateTime]::MinValue

Write-Host "=====================================================" -ForegroundColor Cyan
Write-Host "   WIFI-CSI ELEPHANT RADAR ALERT (PowerShell Native)  " -ForegroundColor Cyan
Write-Host "=====================================================" -ForegroundColor Cyan
Write-Host "Target COM Port : $Port" -ForegroundColor White
Write-Host "Sound File      : $SoundFile" -ForegroundColor White
Write-Host "Filter Mode     : ELEPHANT ONLY (Level >= 70% or 3 beams)" -ForegroundColor Yellow
Write-Host "=====================================================" -ForegroundColor Cyan

if (-not (Test-Path $SoundFile)) {
    Write-Host "[WARNING] alarm.mp3 not found at $SoundFile!" -ForegroundColor Red
}

# Initialize Media Player via Windows Media Player COM
$wmp = New-Object -ComObject wmplayer.ocx
$wmp.settings.volume = 100

function Play-ElephantAlarm {
    Write-Host "`n🐘 >>> ELEPHANT DETECTED! PLAYING ALARM SOUND <<< 🔊" -ForegroundColor Red
    try {
        $wmp.URL = $SoundFile
        $wmp.controls.play()
    } catch {
        [Console]::Beep(1800, 300)
        [Console]::Beep(1200, 300)
    }
}

# Open Serial Port using .NET
$serial = New-Object System.IO.Ports.SerialPort $Port, 115200, None, 8, One
$serial.ReadTimeout = 1000
$serial.DtrEnable = $false
$serial.RtsEnable = $false

try {
    $serial.Open()
    Write-Host "[READY] Connected to $Port! Listening for radar detections...`n" -ForegroundColor Green
} catch {
    Write-Host "`n[ERROR] Could not open port $Port." -ForegroundColor Red
    Write-Host "Check your ESP32 COM port in Device Manager/Arduino, and run:" -ForegroundColor Yellow
    Write-Host "  .\alert_listener.ps1 COM<your_port>`n" -ForegroundColor Yellow
    exit 1
}

$prevState = 0

try {
    while ($true) {
        try {
            $line = $serial.ReadLine().Trim()
            if ($line.StartsWith("S,")) {
                $parts = $line.Split(",")
                if ($parts.Length -ge 6) {
                    $state = [int]$parts[2]
                    $level = [int]$parts[3]
                    $nDist = [int]$parts[4]
                    $side  = [int]$parts[5]

                    # State 3 = ST_INTRUSION
                    if ($state -eq 3 -and $prevState -ne 3) {
                        $now = [DateTime]::Now
                        $elapsed = ($now - $LastAlertTime).TotalSeconds

                        if ($elapsed -ge $CooldownSeconds) {
                            $isElephant = ($level -ge 70 -or $nDist -ge 3)

                            if ($isElephant) {
                                Write-Host "[ALERT] ELEPHANT INTRUSION! Mass Index: $level% | Beams: $nDist/3" -ForegroundColor Red
                                Play-ElephantAlarm
                                $LastAlertTime = $now
                            } else {
                                Write-Host "[NOTICE] Human Crossing ($level%, $nDist/3 beams) -> Elephant alarm suppressed." -ForegroundColor DarkYellow
                            }
                        }
                    }
                    $prevState = $state
                }
            }
        } catch [TimeoutException] {
            # Serial read timeout, continue loop
        }
    }
} finally {
    if ($serial.IsOpen) {
        $serial.Close()
        Write-Host "`n[INFO] Serial port closed." -ForegroundColor Gray
    }
}
