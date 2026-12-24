<p align="center">
  <a href="https://zaidshaikh-2005.github.io/Portfolio/projects.html#lifilink">
    <img src="https://zaidshaikh-2005.github.io/Portfolio/assets/images/lifilink-cover.webp" width="100%" alt="LiFiLink — a visible-light communication project">
  </a>
</p>

<p align="center">
  <strong>Text and images sent through light, one bit at a time.</strong><br>
  ESP32 · Arduino C++ · On-off keying · 128×64 graphics
</p>

<p align="center">
  <a href="#prototype">Prototype</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#hardware">Hardware</a> ·
  <a href="#first-message">First message</a> ·
  <a href="#image-transfer">Image transfer</a> ·
  <a href="#team">Team</a>
</p>

---

## Prototype

Type **HELLO** into a serial monitor and watch it appear on a second ESP32 across the table. LiFiLink uses a separate light pulse to tell the receiver when to start reading. The data LED then switches on for a `1` and off for a `0`. The same link can carry a monochrome picture.

<p align="center">
  <a href="https://zaidshaikh-2005.github.io/Portfolio/assets/lifilink-hardware.webp"><img src="https://zaidshaikh-2005.github.io/Portfolio/assets/lifilink-hardware.webp" width="33%" alt="LiFiLink hardware with the two ESP32 boards and displays"></a>
  <a href="https://zaidshaikh-2005.github.io/Portfolio/assets/lifilink-demo.webp"><img src="https://zaidshaikh-2005.github.io/Portfolio/assets/lifilink-demo.webp" width="58%" alt="The assembled prototype with its red LEDs lit and the receiver display on"></a>
</p>

<p align="center">
  <a href="https://zaidshaikh-2005.github.io/Portfolio/assets/lifilink-demo.mp4"><strong>Watch the prototype</strong></a> ·
  <a href="https://zaidshaikh-2005.github.io/Portfolio/assets/lifilink-report.pdf">Read the diploma report</a> ·
  <a href="https://zaidshaikh-2005.github.io/Portfolio/projects.html#lifilink">View portfolio</a>
</p>

**What we learned.** Ambient light made the receiver threshold as important as the code. In our diploma experiments, a small solar panel gave steadier readings than an LDR. The report describes that setup with infrared synchronization. This repository brings together our two analog sensor sketches for text and images. Both inputs expect a higher reading under illumination.

## How it works

The [transmitter](transmitter.cpp) sends a start pulse followed by the payload, most significant bit first. The [receiver](receiver.cpp) detects the rising edge and samples the centre of each data slot. For example, `A` is `0x41`, so the data LED sends **0 1 0 0 0 0 0 1**.

| Mode | One start pulse precedes | Slot duration | Nominal time over light |
| --- | --- | ---: | ---: |
| Text | 1 ASCII character · 8 bits | 100 ms | 0.9 s per character |
| Image | 1 chunk · 64 bits | 50 ms | 3.25 s per chunk |

A full picture needs 128 chunks. At these [firmware timings](LiFiLink.h), the optical transfer takes **416 seconds (6 min 56 s)**. The USB serial connection runs at 9,600 baud. It only carries data between the computer and its ESP32.

## Hardware

Use two ESP32 DOIT DevKit V1 boards, two independently driven LEDs, two light-sensing circuits and the displays below. Keep the sync and data paths aligned separately so light from one LED does not trigger both sensors.

| Connection | Transmitter GPIO | Receiver GPIO |
| --- | --- | --- |
| Start channel | 13 · sync LED | 2 · analog sync input |
| Data channel | 14 · data LED | 35 · analog data input |
| Display | SH1106 OLED · hardware SPI | ST7920 LCD · software SPI |
| Clock / data | 18 / 23 | 18 / 16 |
| Display control | CS 5 · DC 4 · reset 16 | CS 23 · external reset |

Use current limiting for the LEDs and condition each sensor output for the ESP32 ADC. GPIO 2 is reserved for the sync input in this firmware. A demodulating IR receiver would require different sync handling.

## First message

1. Open this folder in **VS Code with PlatformIO**. The [build configuration](platformio.ini) selects the Arduino framework and U8g2 library for both boards.
2. Connect the receiver and upload `rx-text`. Connect the transmitter and upload `tx-text`. If both boards are connected, select the correct serial port for each upload.
3. Set the serial monitors to **9600 baud** and **LF** line endings. Send `?` to the idle receiver to inspect both sensor readings. Record dark and illuminated readings separately, then set each threshold in [receiver.cpp](receiver.cpp) halfway between its two readings and upload the receiver again.
4. Aim the LEDs, let the receiver see an idle sync channel, then send `HELLO` to the transmitter. The five characters take about **4.5 seconds** over light. Check the receiver LCD and its serial output.

Text mode accepts up to 126 printable ASCII characters per line. Wait for `Transmission complete` before sending another line.

<details>
<summary>Build and upload from a terminal</summary>

Run these commands from the repository root with PlatformIO Core installed. Replace the example COM ports with your own.

```sh
pio run
pio run -e rx-text -t upload --upload-port COM4
pio run -e tx-text -t upload --upload-port COM5
pio device monitor --port COM5 --baud 9600 --echo
```

For image transfer, use `rx-image` and `tx-image` in the upload commands.

</details>

## Image transfer

Upload **rx-image** and **tx-image**. Check the image-mode threshold, close the transmitter's serial monitor and send an image with [image_bits.py](image_bits.py).

```sh
python -m pip install pillow pyserial
python image_bits.py logo.png --port COM5
```

The helper resizes the source to 128×64, maps dark pixels to lit dots and packs eight pixels per XBM byte. Run it without `--port` to print the 8,192-bit line. The transmitter previews the frame on its OLED. The receiver updates its LCD after the last chunk.

**Limits.** This is a one-way optical link. There is no acknowledgment or error correction. A missed start pulse can interrupt an image, and a disturbed data bit can change a pixel or character. If a transfer breaks, wait for the transmitter to finish, realign the sensors and resend.

## Team

**Zaid Shaikh** and **Akshat Gaud** · Guided by **Mrs. Pooja Nikhade**  
Diploma in Electronics and Telecommunication Engineering · 2024–25  
Shri Bhagubhai Mafatlal Polytechnic and College of Engineering, Mumbai

*Li-Fi: A Fast and Emerging Cordless Communication Technology*

[Zaid's GitHub](https://github.com/ZaidShaikh-2005) · [Portfolio](https://zaidshaikh-2005.github.io/Portfolio/)
