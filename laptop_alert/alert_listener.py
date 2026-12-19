# ============================================================
#  alert_listener.py – Laptop Sound Alert for WiFi-CSI RX
#  Configured for: ELEPHANT DETECTION ONLY!
#
#  If you get "ModuleNotFoundError: No module named 'serial'":
#    Option 1 (Instant, No installs):
#       In PowerShell, run:  .\alert_listener.ps1 COM6
#    Option 2 (Python):
#       Run:  pip install pyserial
#       Then: python alert_listener.py COM6
# ============================================================

import sys
import os
import time
import subprocess

try:
    import serial
except ModuleNotFoundError:
    print("\n" + "="*60)
    print(" [ERROR] 'pyserial' is not installed in this Python environment.")
    print("="*60)
    print(" Option 1 (EASIEST - ZERO INSTALLS):")
    print("   Just run the PowerShell script directly in this folder:")
    port_arg = sys.argv[1] if len(sys.argv) > 1 else 'COM6'
    print(f"   .\\alert_listener.ps1 {port_arg}")
    print("\n Option 2 (Install pyserial for Python):")
    print("   pip install pyserial")
    print(f"   python alert_listener.py {port_arg}")
    print("="*60 + "\n")
    sys.exit(1)

PORT = sys.argv[1] if len(sys.argv) > 1 else 'COM6'
AUDIO_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'alarm.mp3')
COOLDOWN_S = 4.0

print("=====================================================")
print("   WIFI-CSI PERIMETER RADAR - LAPTOP SOUND ALERT     ")
print("=====================================================")
print(f"Target Port : {PORT}")
print(f"Alarm Sound : {AUDIO_FILE} (Found: {os.path.exists(AUDIO_FILE)})")
print("Filter Mode : ELEPHANT ONLY (Level >= 70% or 3 beams)")
print("=====================================================")

def play_alarm():
    if os.path.exists(AUDIO_FILE):
        abs_path = os.path.abspath(AUDIO_FILE).replace('\\', '/')
        try:
            ps_cmd = (
                f"$w = New-Object -ComObject wmplayer.ocx; "
                f"$w.settings.volume = 100; "
                f"$w.URL = '{abs_path}'; "
                f"$w.controls.play(); "
                f"Start-Sleep -Seconds 5"
            )
            subprocess.Popen(["powershell", "-NoProfile", "-WindowStyle", "Hidden", "-Command", ps_cmd])
            return
        except Exception:
            pass

    try:
        import winsound
        for freq in (1800, 1200, 1800, 1200):
            winsound.Beep(freq, 200)
    except Exception:
        print('\a\a\a')

def read_status(ser):
    try:
        line = ser.readline().decode(errors='ignore').strip()
    except Exception:
        return None
    if not line or not line.startswith('S,'):
        return None
    parts = line.split(',')
    if len(parts) < 6:
        return None
    try:
        return dict(
            ms    = int(parts[1]),
            state = int(parts[2]),
            level = int(parts[3]),
            n     = int(parts[4]),
            side  = int(parts[5]),
        )
    except (ValueError, IndexError):
        return None

def main():
    print(f"\n[INIT] Connecting to RX on {PORT} at 115200 baud...")
    ser = serial.Serial()
    ser.port = PORT
    ser.baudrate = 115200
    ser.timeout = 1
    ser.dtr = False
    ser.rts = False

    try:
        ser.open()
        print(f"[READY] Connected to {PORT}! Listening for ELEPHANT detections...\n")
    except Exception as e:
        print(f"\n[ERROR] Could not open port {PORT}: {e}")
        print("Please check Device Manager for your ESP32 COM port and run:")
        print(f"  python alert_listener.py COM<your_port>\n")
        return

    prev_state = 0
    last_alert_time = 0.0

    while True:
        try:
            f = read_status(ser)
            if f:
                state = f['state']
                level = f['level']
                n_dist = f['n']

                # State 3 = ST_INTRUSION
                if state == 3 and prev_state != 3 and (time.time() - last_alert_time > COOLDOWN_S):
                    is_elephant = (level >= 70 or n_dist >= 3)

                    if is_elephant:
                        print(f"\n🐘🚨 >>> ELEPHANT DETECTED! <<<")
                        print(f"   Disturbance Level : {level}%")
                        print(f"   Corridor Beams    : {n_dist}/3 beams blocked simultaneously")
                        print(f"   🔊 Playing elephant alert sound ({os.path.basename(AUDIO_FILE)})...")
                        play_alarm()
                        last_alert_time = time.time()
                    else:
                        print(f"[NOTICE] Human Crossing ({level}%, {n_dist}/3 beams) -> Elephant alarm suppressed.")

                    ser.reset_input_buffer()

                prev_state = state
        except KeyboardInterrupt:
            print("\n[STOPPED] Alert listener terminated by user.")
            break
        except Exception:
            time.sleep(0.1)

if __name__ == '__main__':
    main()
