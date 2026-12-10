# ESP32 Gyro Games 🎮

Tilt a breadboard and play. An **ESP32** reads an **MPU6050 gyro sensor** and sends the tilt to your browser over USB. Three games run in Chrome, with no installs and no app:

| Game | What you do |
|---|---|
| ✈️ **Chennai Flight** | Fly a plane over Chennai: through rings, past gopurams and flyovers |
| 🥭 **Pazham Vettu** (பழம் வெட்டு) | Flick to slice mangoes, bananas and guavas. Don't cut the chilli 🌶 |
| 🪁 **Pattam Fight** (பட்டம் சண்டை) | Fly a kite, cut other kites' strings, and protect yours from red kites |

| | | |
|---|---|---|
| ![Chennai Flight](docs/chennai-flight.png) | ![Pazham Vettu](docs/pazham-vettu.png) | ![Pattam Fight](docs/pattam-fight.png) |

---

## 1. Parts

| Part | Notes |
|---|---|
| ESP32 DevKit (30-pin) | Any ESP32 dev board works. The pin names below are for the common 30-pin one |
| MPU6050 module (GY-521) | About ₹150. It comes with loose header pins, which you solder on (step 2) |
| Breadboard | A full-size one |
| 4 male-to-male jumper wires | Red, black, yellow and blue make it easy to follow |
| USB cable | Must be a **data** cable, not a charge-only one |

## 2. Solder the sensor's pins

1. Push the long ends of the 8-pin header into the breadboard. Put the sensor on top with the **chip side up**. Now the breadboard holds everything straight.
2. Heat the iron to about 330–350 °C. Touch the tip to **the gold pad and the pin together** for 1–2 seconds, then feed in a little solder.
3. Solder **VCC first, then INT** at the other end. Check the board sits flat, then solder the other 6 pins.
4. Each joint should be a **small shiny cone**. Make sure no solder joins two pins together.

> A dull grey ball is a "cold joint". Reheat it for 2–3 seconds until it turns shiny. A bad VCC joint makes the sensor freeze mid-game.

## 3. Wiring

![Wiring](docs/wiring.svg)

Hold the ESP32 with the **USB pointing at you**. All 4 wires go to the **left side**, so nothing needs the crowded right side.

| Wire | Sensor pin | ESP32 pin |
|---|---|---|
| 🔴 Red | VCC | **D25** (the code turns it on at 3.3 V) |
| ⚫ Black | GND | **GND** (2nd leg from the bottom) |
| 🟡 Yellow | SCL | **D26** |
| 🔵 Blue | SDA | **D27** |

Leave XDA, XCL, AD0 and INT empty.

**Breadboard rules:**
- The 5 holes in a row are joined inside. A wire goes in a free hole **in the same row** as the leg it connects to.
- Turn the sensor so **each of its 8 pins sits in a different row**. If two pins share a row, they short together.
- Don't connect anything to **VIN** (bottom-left leg). That pin carries 5 V.
- Push the sensor in firmly. It must tilt together with the breadboard.

## 4. Upload the code

### Option A: Arduino IDE
1. Install [Arduino IDE](https://www.arduino.cc/en/software).
2. **Settings → Additional boards manager URLs**, add:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. **Boards Manager**: search for "esp32" and install **esp32 by Espressif Systems**.
4. Open `firmware/gyro-controller/gyro-controller.ino`.
5. Choose **Tools → Board → ESP32 Dev Module**, and set **Tools → Port** to the usbserial / COM port.
6. Set **Tools → Upload Speed → 115200**. Faster speeds fail on many cheap boards.
7. Click **Upload**. If it gets stuck on `Connecting...`, hold the **BOOT** button on the ESP32 until it starts.

### Option B: arduino-cli
```bash
arduino-cli core install esp32:esp32
arduino-cli compile -b esp32:esp32:esp32 firmware/gyro-controller
arduino-cli upload  -b esp32:esp32:esp32:UploadSpeed=115200 -p /dev/cu.usbserial-XXXX firmware/gyro-controller
```

### Check that it works
Open **Serial Monitor** at **115200** baud. Keep the board **flat and still for the first second**, because it measures the gyro's error then. You should see about 100 lines a second like:
```
0.4,5.0,0
```
That's `roll,pitch,button` in degrees. Tilt the board and the numbers should change.
**Close Serial Monitor before playing.** Only one program can use the port at a time.

## 5. Play

The games use **Web Serial**, which needs **Google Chrome** (or Edge) and a page served from `localhost`:

```bash
cd games
python3 -m http.server 8765
```
Then open one of these:
- http://localhost:8765/chennai-flight.html
- http://localhost:8765/pazham-vettu.html
- http://localhost:8765/pattam-fight.html

1. Click **Connect** and pick the **usbserial / CP210x / COM** port.
2. Hold the board **flat and still for 3 seconds**. The game sets "level" on its own. Press **Set centre** or **C** to redo it.
3. Start: hold the blade or kite in the START circle, or press **Space**. In Chennai Flight, use **Start** or Space.

**Settings in every game:**
- **Tilt range:** a smaller number is more sensitive.
- **Invert:** tick it if left/right or up/down feels backwards.
- **M:** sound on/off.
- The **mouse** (or arrow keys in Chennai Flight) works without the sensor, for testing.

### Controls
| Game | Tilt left/right | Tilt forward/back | Extra |
|---|---|---|---|
| Chennai Flight | Steer | Dive / climb | Space = boost |
| Pazham Vettu | Move blade | Move blade | **Flick fast** to slice. Slow moves only aim |
| Pattam Fight | Move kite | Move kite | Swoop across a string to cut it. Red-glow kites attack your string |

## 6. Troubleshooting

| Problem | Fix |
|---|---|
| Connect fails / "port busy" | Another tab, Serial Monitor or an upload is using the port. Close it. Unplugging and replugging the USB also frees it |
| Connected but nothing moves | Look at the `roll · pitch` line in the panel. `–` means no data: check the port and wires. If the numbers don't change when you tilt: check the sensor wires |
| Serial Monitor says `MPU6050 not found` | Check the VCC/GND/SCL/SDA wires and the VCC solder joint |
| Game freezes after a few seconds | A wobbly wire or solder joint. The code wakes the sensor back up (the panel shows "Sensor: …"), but fix the joint, and hold the breadboard, not the wires |
| Plane or blade drifts by itself | Hold the board level and press **Set centre** (C) |
| Upload fails at high speed | Use Upload Speed **115200** |

## 7. How it works

```
MPU6050 ──I2C──▶ ESP32 ──USB serial "roll,pitch,0"──▶ Chrome (Web Serial) ──▶ game
```
- The **accelerometer** senses gravity, which gives the true tilt, but it's shaky.
- The **gyroscope** senses turning speed, which is smooth, but it slowly drifts.
- A **complementary filter** blends them: `angle = 0.98 × (angle + gyro × dt) + 0.02 × accel_angle`. That gives a smooth tilt that doesn't drift.
- If the sensor stops answering, or repeats the exact same reading (a sign it lost power and restarted asleep), the ESP32 restarts I2C and wakes it.
- Output is limited to ±45°. Any controller that prints `roll,pitch,button` lines at 115200 baud (a joystick, for example) works with all three games.

## Files
```
firmware/gyro-controller/gyro-controller.ino   ESP32 code
games/chennai-flight.html                      3D flight game (three.js)
games/pazham-vettu.html                        fruit slicing
games/pattam-fight.html                        kite fight
docs/wiring.svg                                wiring diagram
```

Joystick version of Chennai Flight: [chennai-flight-esp32](https://github.com/manojkanur/chennai-flight-esp32)
