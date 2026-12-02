# Assassin's Creed (PC) – Android-Port (Lazy JIT & Statische Rekompilierung)

Die PC-Version von **Assassin's Creed: Director's Cut** als native Android-App (arm64), offline
spielbar — verfügbar in **zwei Editionen**:

- **Lazy JIT Edition (`--lazy`) — Direkter APK-Download**: **Direkt unter
  [GitHub Releases](https://github.com/zwaetschge/assassins-creed-android/releases) verfügbar**
  (~4 MB, 100 % Clean-Room, null Spieldateien, kein PC- oder Docker-Build nötig). Auf deinem
  ARM64-Android-Gerät installieren, deine legal erworbene GOG-Kopie im Launcher importieren und
  losspielen — der x86-Code aus `AssassinsCreed_Dx9.exe` und `binkw32.dll` wird direkt auf dem
  Gerät über einen Clean-Room-Rust-JIT (`iced-x86` + Cranelift ARM64 mit nativem 128-Bit-NEON)
  kompiliert und in einem persistenten, ASLR-sicheren Cache gespeichert.
- **Expert AOT Edition (zum Selberbauen)**: Vollständige statische Vorab-Rekompilierung aller
  151.315 Funktionen aus `AssassinsCreed_Dx9.exe` + `binkw32.dll` (x86 → C → Clang `-O2`/`-O1`)
  auf deinem PC für maximale Framerate. **Expert-AOT-APKs niemals weitergeben**, da sie aus deiner
  EXE abgeleiteten Code enthalten.

Beide Editionen nutzen dieselbe eigene Windows-Laufzeit (`kernel32`/`user32`/Winsock/DirectInput/
XInput/DirectSound), Direct3D 9 → DXVK-Native → Vulkan und AAudio. Kein Emulator, kein Wine, kein
Box64.

> [!IMPORTANT]
> **Rechtliches / Bring Your Own Game (BYOG)**
> Dieses Repository und die Lazy-JIT-Release-APK enthalten **keinerlei urheberrechtlich geschützte
> Spieldateien, Ubisoft-Assets oder rekompilierten Spielcode**. Du benötigst deine eigene legal
> erworbene PC-Kopie von **Assassin's Creed: Director's Cut (GOG 1.02)**. *Assassin's Creed* ist
> eine Marke von Ubisoft; dieses Projekt steht in keiner Verbindung zu Ubisoft oder GOG.

*English version: [README.md](README.md)*

## Schnellstart (ohne PC): Direkte Lazy-JIT-APK

1. **`AssassinsCreed-Android-0.5.0-lazy.apk`** (~4 MB) aus den
   **[GitHub Releases](https://github.com/zwaetschge/assassins-creed-android/releases/latest)**
   herunterladen und auf deinem ARM64-Android-Gerät installieren.
2. **AC Recomp** öffnen → **Spieldaten importieren** → deinen legal erworbenen **GOG-Spielordner**
   oder eine ZIP-Datei davon auswählen (~6,5 GB).
3. **Spielen** antippen. Beim ersten Start kompiliert der On-Device-JIT die benötigten Funktionen
   in den persistenten Cache (Live-Fortschritt im Startbildschirm); ab dem zweiten Start lädt alles
   direkt aus dem Cache.

| | **Lazy JIT Edition** (`--lazy`) | **Expert AOT Edition** (`<Spielordner>`) |
| :--- | :--- | :--- |
| **APK-Größe** | **~4 MB** (100 % Clean-Room, null Spielbytes) | ~153 MB (enthält statisch gelifteten ARM64-Code) |
| **PC-Build nötig?** | **Nein** (fertig bei GitHub Releases oder `./build.sh --lazy` ohne Spieldaten) | Ja (Docker-Build mit ≥ 32 GB RAM & GOG-Kopie) |
| **Code-Ausführung** | On-Device **Cranelift ARM64 JIT** + **persistenter Cache** (`acjit-v1`) | Alle 151.315 EXE- + 876 Bink-Funktionen vorab mit Clang kompiliert |
| **Vulkan / Audio / Steuerung** | Identisch (DXVK-Native D3D9, DirectSound 8 + AAudio, XInput + Touch) | Identisch |

## Bilder

<table>
  <tr>
    <td width="50%"><img src="docs/images/masyaf.jpg" alt="Altaïr auf dem Dorfplatz von Masyaf (AYN Odin 3)"><br><sub>Dorfplatz in Masyaf auf der AYN Odin 3</sub></td>
    <td width="50%"><img src="docs/images/animus-training.jpg" alt="Animus-Training mit Menschenmenge und Controller-Symbolen"><br><sub>Animus-Training mit Menschenmenge und Controller-HUD</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/abstergo-lab.jpg" alt="Abstergo-Labor"><br><sub>Abstergo-Labor</sub></td>
    <td width="50%"><img src="docs/images/animus-menu.jpg" alt="Animus-Hauptmenü"><br><sub>Animus-Hauptmenü</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/intro-bink.jpg" alt="Intro-Video über die rekompilierte binkw32.dll"><br><sub>Intro-Video über die statisch rekompilierte binkw32.dll</sub></td>
    <td width="50%"><img src="docs/images/launcher.jpg" alt="Startbildschirm der App"><br><sub>Startbildschirm der App (Deutsch, English, Français, Italiano, Español)</sub></td>
  </tr>
</table>

## Stand

Spielbar, experimentell. Auf dem Gerät verifiziert (**AYN Odin 3**, Snapdragon 8 Elite / Adreno
830, Android 15): Bink-Introvideos, Titelbildschirm, Profilerstellung mit Bildschirmtastatur,
Animus-Hauptmenü, Spielstände, Abstergo-Labor-Dialog mit 3D-Audio, Animus-Training sowie Laufen und
Kamera auf dem Dorfplatz von Masyaf mit stabilen 30,0 fps — bzw. 60,0 fps in Menüs/Animus/Innenräumen
und 49–51 fps in großen Menschenmengen im Standard-Modus (3,07 GHz; stabile 60 fps im High-Performance-Modus
bei 4,32 GHz). Details und Nachweise (englisch): [`port/RECOMP_STATUS.md`](port/RECOMP_STATUS.md).

Noch nicht durchgängig getestet: Kämpfe, Klettern/Parcours in späteren Erinnerungen und ein
kompletter Durchlauf. Geräte mit Mali-GPUs sind ungetestet.

## Was du brauchst

- Deine PC-Kopie von **Assassin's Creed: Director's Cut (GOG 1.02)**, entpackt (z. B. mit
  `innoextract setup_assassins_creed_1.02_v2_(german)_(28524).exe`), mit genau diesen
  SHA-256-Prüfsummen (`port/ref-hashes.sha256`):
  - `AssassinsCreed_Dx9.exe`: `2fa8d50c60398cc249c6d908de46b15f48e445dd0c605b5956e94fa2f445a713`
  - `binkw32.dll`: `603d0a96d1f27422f88d78b20ca525975ebe5e0d7667e62b98a3db80766702b4`
  - `eax.dll`: `70c38f00d9fb722bcee85e4de6b30edbe580adefb49925c641978deb01a2601b`
- Zum Bauen: einen PC mit **Docker** (Linux, macOS oder Windows mit WSL2; auf Macs mit Apple-Chip
  emuliert Docker x86-64, das dauert deutlich länger), **≥ 32 GB RAM**, **~40 GB freien Platz** und
  Internet (der Build lädt Android-SDK/NDK und Fremdquellen).
- Zum Spielen: ein Android-Gerät mit 64-Bit-ARM, **Vulkan 1.1+**, Android 10+ und **~7,5 GB freiem
  Speicher** für APK und Spieldaten.

## Bauen

```sh
git clone https://github.com/zwaetschge/assassins-creed-android.git
cd assassins-creed-android

# Clean-Room Lazy JIT APK (~4 MB, ohne Spieldaten baubar):
./build.sh --lazy

# ODER Expert AOT APK (~153 MB, statische Clang-Rekompilierung aus deiner GOG-Kopie):
./build.sh "/pfad/zu/Assassins Creed"        # entpackter GOG-Spielordner
#  oder: ./build.sh "/pfad/zu/AssassinsCreed.zip"
```

Ergebnis: `out/AssassinsCreed-Android-<version>-lazy.apk` (~4 MB) oder `out/AssassinsCreed-Android-<version>.apk` (~153 MB).

Was `build.sh` macht (in Docker; Details in `tools/build_all.sh`):

1. `AssassinsCreed_Dx9.exe`, `binkw32.dll` und `eax.dll` aus deinem Spielordner/ZIP nach `ref/`
   kopieren und per SHA-256 prüfen
2. Fremdquellen in festen Versionen holen (`tools/fetch_deps.sh`): DXVK native 1.9.2b und der
   Lifter `pcrecomp` samt den Patches dieses Ports (`tools/patches/pcrecomp`)
3. die Funktionslisten entpacken (`port/catalog/*.json.xz`, nur Adressen: 151.315 Haupt- + 2
   Zusatzfunktionen)
4. **Liften:** x86 → C in 8 Teilen für `AssassinsCreed_Dx9.exe`, Zusatzfunktionen und `binkw32.dll`
   (876 Funktionen) nach `gen/` (bleibt lokal)
5. DXVK-D3D9 für Android vorbereiten und die eingebauten SPIR-V-Shader bauen
6. `libacrecomp.so` für `arm64-v8a` mit dem Android-NDK kompilieren (127 heiße Dateien mit `-O2`
   inkl. profilgesteuerter Symbol-Sortierung, 3 riesige kalte Dateien nacheinander mit `-O0`, der Rest mit `-O1`)
7. APK mit Gradle bauen und signieren (der Schlüssel bleibt in `work/` und wird bei späteren Builds
   wiederverwendet, sodass Updates über die alte Version installierbar sind)

Weniger Speicher? `JOBS=2 LIFT_JOBS=2 ./build.sh …` begrenzt parallele Compiler und Lifter-Prozesse.
Docker Desktop (macOS/Windows) gibt seiner VM anfangs wenig RAM – in den Einstellungen auf ≥ 32 GB
erhöhen (auf 16-GB-Rechnern mit `JOBS=1`, dauert entsprechend länger).
Linux ohne Docker: dieselben Werkzeuge wie in `build/Dockerfile` installieren, dann
`tools/build_all.sh "/pfad/zu/Assassins Creed"`.

## Installieren und Spielen

1. `out/AssassinsCreed-Android-<version>.apk` aufs Gerät kopieren und installieren (Installation aus
   unbekannten Quellen erlauben, oder `adb install -r`).
2. **AC Recomp** starten → **Spieldaten importieren** → den entpackten Spielordner **oder** eine
   ZIP-Datei davon wählen. Die App prüft `AssassinsCreed_Dx9.exe` und kopiert nur die benötigten
   Dateien (`AssassinsCreed_Dx9.exe`, DLLs, `.map`, `DataPC*.forge`, `Resources/`, `Videos/`,
   ~6,5 GB).
3. **Spielen** antippen.

Spielstände und Profile liegen unter `Android/data/ch.plum.acrecomp/files/user/`. Ein neuer Build
aus demselben `work/`-Ordner behält denselben Signaturschlüssel und installiert sich über die alte
Version, ohne Spieldaten oder Spielstände zu löschen.

## Was geht

- **Sprache:** Startbildschirm sowie Texte und Untertitel im Spiel auf **Deutsch, English,
  Français, Italiano und Español** (folgt standardmäßig der Systemsprache; umstellbar unter
  **Einstellungen → Sprache**). Die Sprachausgabe nutzt die Spracharchive deiner Installation
  (GOG DE: Deutsch; fehlende Sprachpakete fallen automatisch auf die installierte Sprache zurück).
- **Steuerung:** eingebauter Handheld-Controller oder USB-/Bluetooth-Gamepad im Xbox-Layout
  (Sticks, Trigger, D-Pad, alle Tasten, Vibration). Ohne Controller erscheint automatisch eine
  **Touch-Steuerung**: linker Stick (bewegen), rechts wischen (Kamera), A/B/X/Y, **ZIEL** (LT,
  halten), **HOCH** (RT-Umschalter für das hohe Profil), LB/RB, D-Pad, ☰/◫. Unter
  *Einstellungen → Touch-Steuerung*: automatisch / immer / aus.
- **Texteingabe** (Profilname): ⌨-Knopf oben rechts öffnet die Android-Bildschirmtastatur.
- **Videos und Ton:** Bink-Videos nativ über die statisch rekompilierte `binkw32.dll`;
  DARE-Soundengine und Bink-Ton über den DirectSound-8-Softwaremixer mit 3D-Positionierung auf
  AAudio (inkl. automatischer Wiederherstellung bei Audio-Routenwechsel).
- **Bildrate:** 30 fps (Standard, wie das Original) oder 60 fps (60 fps in Menüs/Innenräumen;
  42–45 fps in großen Menschenmengen im Odin-3-Standard-Modus, ~60 fps im High-Performance-Modus), immer mit VSync.

## Was nicht geht / Einschränkungen

- Unterstützt wird nur die **DX9**-EXE der GOG-Director's-Cut-Version 1.02 (Funktionskatalog und
  C++-Exception-Tabelle sind auf diesen Build abgestimmt; die DX10-EXE wird nicht genutzt).
- Spätere Erinnerungen, Kämpfe und ein kompletter Durchlauf sind auf dem Gerät noch nicht
  systematisch getestet.
- Geräte mit Mali- oder PowerVR-GPUs sind ungetestet.

## Für Entwickler

- `runtime/` portable Windows-Laufzeit (`tm_`-Basis + `ac_*.c` für Assassin's Creed: ANSI-Win32,
  INI/Registry, XInput 1.3, D3DX9-Konstantentabellen, DirectSound-8-/DS3D-Mixer, Bink-Anbindung)
- `gfx/d3d9/` Direct3D-9-COM-Brücke (Vtable-Thunks, Shadowing dynamischer Buffer, Adreno-Fix für
  Vollbild-Quads), `gfx/dxvk9/` DXVK-native-1.9.2b-D3D9-Build mit Android-WSI
- `android/` Android-App (mehrsprachiger Startbildschirm, SAF-Ordner-/ZIP-Import, Touch-Gamepad,
  JNI-Brücke)
- `host/` Linux-x86-64-Debug-Host mit derselben Laufzeit auf Xvfb + Mesa lavapipe
- `config/` Lifter-Einstellungen (`eh_wrap.txt`, `extra_funcs.txt`, `hot_files.txt`, `cold_files.txt`)
- `tools/` Lifter-Treiber, DLL-Lifter, Katalog-Packer, Unicorn-Orakel (`tools/diag/replay.py`),
  Build- und Geräte-Skripte (lokale Pfade/Seriennummer in `work/local.env`, siehe `tools/env.sh`)
- Vor dem Pushen `python3 tools/audit_clean_tree.py` ausführen: prüft auf Spieldateien, Binaries,
  private Pfade, LAN-IPs und Schlüssel.
- Vollständiges Entwicklungsprotokoll und Nachweise (englisch):
  [`port/RECOMP_STATUS.md`](port/RECOMP_STATUS.md).

## Rechtliches & Lizenz

Dieses Repository enthält keine Dateien und keinen Code von Assassin's Creed, sondern nur eigenen
Code, Adresslisten, Patches und Werkzeuge. Du baust mit deiner eigenen, rechtmäßig erworbenen
Kopie; die erzeugte APK ist nur für dich. *Assassin's Creed* ist eine Marke von Ubisoft; dieses
Projekt steht in keiner Verbindung zu Ubisoft oder GOG.

Der Code dieses Projekts steht unter der **MIT-Lizenz** ([`LICENSE`](LICENSE)).
Fremdsoftware und Lizenzen: [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).
