<p align="center">
  <img src="docs/img/banner.png" alt="Mirezepam Lite — stream your PC to your Nintendo DS, DS Lite or DSi XL" width="100%">
</p>

<h1 align="center">Mirezepam Lite — stream your PC to your DS / Lite / XL</h1>

<p align="center">
  <b>See and control your Windows PC from an original Nintendo DS.</b><br>
  Top screen: your PC. Bottom screen: a touch trackpad, a keyboard and buttons. Over your home Wi-Fi.
</p>

<p align="center">
  <a href="https://github.com/Mirezepam/mirezepam-lite-stream-your-PC-to-your-DS-Lite-XL/releases/latest"><img alt="Download" src="https://img.shields.io/badge/download-latest%20release-1e5aa8?style=for-the-badge"></a>
  <img alt="Made for DS" src="https://img.shields.io/badge/made%20for-DS%20%C2%B7%20DS%20Lite%20%C2%B7%20DSi%20XL-0b2a57?style=for-the-badge">
  <img alt="Windows" src="https://img.shields.io/badge/PC-Windows%2010%20%2F%2011-3d8bd9?style=for-the-badge">
</p>

<p align="center">
  <a href="#-download">Download</a> ·
  <a href="#-install">Install</a> ·
  <a href="#-first-connection">First connection</a> ·
  <a href="#-how-to-use-it">How to use it</a> ·
  <a href="#-troubleshooting">Troubleshooting</a>
</p>

---

## 💊 What is it?

Mirezepam Lite is the **small version of [Mirezepam](https://github.com/Mirezepam/mirezepam-3ds)** (the remote desktop for the Old 3DS), rebuilt for the original **Nintendo DS**:

- **Top screen:** your PC, at 256 × 192. Zoom in with **L / R** to read small text.
- **Bottom screen:** a touch **trackpad** with a scroll strip, a **keyboard**, and buttons for Esc, zoom and mouse/pad mode.
- **Mouse mode** to use Windows, or **Xbox pad mode** to play: the D-pad is the left stick and the touch screen is the right stick.
- **Only what changes travels.** Small JPEG pieces that the DS decodes in its own memory and shows when they're complete, so you never see half-drawn lines. The mouse cursor is a hardware sprite: it costs nothing.
- **Encrypted**, with the same key system as the 3DS version.
- **Lite on purpose:**
  - home Wi-Fi only (no internet relay);
  - one image quality;
  - only a few settings.

It uses **the same PC app** as the 3DS version (v0.8 or newer). If you already have Mirezepam on your PC, you're almost done.

<p align="center"><img src="docs/img/capturas.png" alt="Mirezepam Lite screens: start, key, mouse mode, keyboard, pad mode" width="100%"></p>

> ⚠️ **Honest status:** version 0.1 has been tested in the **melonDS** emulator (Wi-Fi, encryption, video, keyboard, pad mode), **not yet on real hardware**. Feedback from real consoles is very welcome: please open an issue.

## ✅ What you need

| | |
|---|---|
| **Console** | Nintendo DS, DS Lite, DSi or DSi XL (a 3DS can run it too, but use the [3DS version](https://github.com/Mirezepam/mirezepam-3ds) there). |
| **A way to run homebrew** | A **DS flashcart** (R4 and similar) on a DS / DS Lite, or **TWiLight Menu++** / **Unlaunch** on a DSi / DSi XL. |
| **Wi-Fi** | A **2.4 GHz** network that allows **802.11b** devices (most routers do in "b/g/n mixed" mode). WPA/WPA2 is supported; the password is asked once. |
| **PC** | Windows 10 / 11 with the **Mirezepam PC app v0.8+**. Both on the **same Wi-Fi / home network**. |

## ⬇️ Download

From the [latest release](https://github.com/Mirezepam/mirezepam-lite-stream-your-PC-to-your-DS-Lite-XL/releases/latest):

| File | Where it goes |
|---|---|
| **`mirezepam_lite.nds`** | Your DS: copy it to the flashcart / SD card. |
| **`MirezepamSetup.exe`** | Your PC: installs the Mirezepam PC app (the server). It's the same app as the 3DS version. |

## 🛠️ Install

**PC**
1. Run `MirezepamSetup.exe` and click **Install**. If Windows says *"Windows protected your PC"*, click **More info → Run anyway**.
2. Allow it on **private networks** when the firewall asks.
3. The app opens and shows a **key** like `k7qm-2xpd-9hwa`. Leave it open (or in the system tray).
   - Already have Mirezepam? It updates itself to v0.8 when you open it.

**DS**
1. Copy `mirezepam_lite.nds` to your flashcart's microSD (or the DSi's SD card).
2. Start it from your flashcart menu / TWiLight Menu++.

## 🔌 First connection

1. **Wi-Fi.** Mirezepam Lite first tries the network saved in the console (*Nintendo WFC settings*). If there isn't one, it lists the networks around you:
   - Tap yours and type the password.
   - The first time, preparing a WPA password takes a little while; after that it's remembered.
   - Hidden network? Tap **Type name**.
2. **Find my PC.** It finds PCs with Mirezepam open on your network. Tap yours. No luck? Tap **Type IP** and enter the address the PC app shows.
3. **Key.** Type the key the PC app shows (dashes don't matter). Only the first time.
4. You're in! Next time, the start screen has a big **Connect to …** button.

Settings are saved in `mirezepam_lite.txt` on the SD card. The PC key is stored already processed, not as you typed it. Without an SD card (some flashcarts), Mirezepam Lite still works but asks again next time.

## 🎮 How to use it

### Bottom screen

| Button | What it does |
|---|---|
| **Trackpad** | Drag to move the mouse · tap = click · hold still = right click · tap, then tap and drag = drag. |
| **Right strip ▲ ≡ ▼** | Scroll wheel: slide up and down. |
| **ABC** | Keyboard. What you type goes straight to the PC (↵ = Enter, ← = Delete, `#+=` = symbols). Close it with ×. |
| **Esc** | Escape key. |
| **− / +** | Zoom out / in. The zoomed area follows the mouse. |
| **Mouse / Pad** | Switches between mouse mode and Xbox pad mode. |
| **×** | Disconnect. |

### Buttons

| Mouse mode | |
|---|---|
| **A** / **B** | Left / right click |
| **X** / **Y** | Enter / Backspace |
| **D-pad** | Arrow keys |
| **START** | Windows key |
| **L** / **R** | Zoom out / in |
| **SELECT** | Open / close the keyboard |

| Pad mode (needs [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) on the PC) | |
|---|---|
| **D-pad** | Left stick |
| **Touch screen** | Right stick (camera): put your finger down and drag |
| **A B X Y** · **START** | The same Xbox buttons |
| **L** / **R** | LT / RT triggers |
| **Hold ↓ + L / R** | LB / RB |
| **SELECT** | Back |

The PC app's **Mapping** tab (Advanced settings) also applies to the DS.

## 🧯 Troubleshooting

| Problem | Try this |
|---|---|
| **My Wi-Fi isn't in the list** | The DS only sees **2.4 GHz** networks. Check your router allows **802.11b** (b/g/n mixed). For a hidden network, tap **Type name**. |
| **"Couldn't connect to the Wi-Fi"** | Check the password. Some routers set to "WPA3 only" or "802.11n only" don't accept the DS. A guest network in WPA2 mode often works. |
| **No PC found** | Is the Mirezepam app open on the PC? Are both on the same network? Use **Type IP** with the address the app shows. |
| **"Wrong key"** | Type the key the PC app shows right now (it may have been changed in *Security*). |
| **"The PC app is a different version"** | Update the PC app (open it: it offers the update). |
| **Pad mode stays in mouse mode** | Install [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) on the PC and reconnect. |
| **Text is too small** | Zoom in with **R** (or **+**). |

## 🧱 Build it yourself

You need [devkitPro](https://devkitpro.org/) with the `nds-dev` packages (libnds 2 / calico, dswifi, libfat).

```sh
cd cliente_ds
make
```

The font is generated with `python herramientas/generar_fuente.py` and the README art with `herramientas/generar_arte.py`.

## 📜 Credits

- [TJpgDec](http://elm-chan.org/fsw/tjpgd/) by ChaN (JPEG decoder; lightly patched to output DS colors).
- [Monocypher](https://monocypher.org/) (encryption; BSD-2-Clause or CC0).
- Fonts: [Pixelify Sans](https://github.com/eifetx/Pixelify-Sans) and DotGothic16 (SIL Open Font License, see `herramientas/fuentes`).
- [devkitPro](https://devkitpro.org/) toolchain, libnds and calico.

Not affiliated with Nintendo. "Nintendo DS" is a trademark of Nintendo.
