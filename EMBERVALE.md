# Embervale Launcher

Embervale is an independent Minecraft Java Edition launcher based on Prism Launcher. Open **Build** to create a fresh installation or switch to **Import archive**. **Discover** has tabs for Modrinth, CurseForge, and the other catalogs. The same window contains the library, launcher settings, instance management, logs, and release notes. Search filters the library by instance name or group.

Browse modpacks shows pack cards and opens details when you select a result. Expand **Install options** for the name, group, and install location. In **Manage instance → Version**, use the search field to find components and **More actions** for component maintenance, advanced installation, and instance folders. Preferences opens an adaptive, searchable directory. Open **Library and storage** for storage, mod, and console options, or **Appearance** for theme, motion, and display customization. In **New instance**, use the version and mod loader controls, then expand **Instance options** to change the group, storage location, or template. Change between **Embervale Dark** and **Embervale Light**, or turn off animations, in **Settings → Launcher → Appearance**.

## Screen map

| Screen | What you can do there |
| --- | --- |
| **Library → Play space** | Find and group instances. Use the selection strip to launch, manage, rename, duplicate, export, remove, or open an instance folder. |
| **Build** | Create a vanilla or modded instance, choose a Minecraft version and loader, or import an archive or FTB App instance. |
| **Discover** | Pick a catalog, search for a modpack, and open its details to choose a release before adding it to the library. |
| **Manage instance → All sections** | Change the runtime and loaders, manage mods and packs, work with worlds and servers, and view live or saved logs. |
| **Preferences** | Search the category directory. Set game and Java defaults, manage player accounts and service connections, find a display language, and configure storage, appearance, external tools, or the network. Advanced Java and service options open on demand. |
| **Locations, Commands, and What’s new** | Open launcher folders, find secondary commands, and read Embervale releases. |

## Run on Windows

Download the portable Windows x64 ZIP from Releases. Extract the whole ZIP into a writable folder and open `embervalelauncher.exe`. Keep `portable.txt` and the bundled files alongside the executable. Portable mode stores launcher data in that folder. [Embervale releases](https://github.com/SstickJ/EmbervaleLauncher/releases)

Open **What’s new** to read release notes and check the installed version against the latest Embervale release. Use the download button to get the new ZIP.

## Online services

Microsoft sign-in requires an Embervale application approved by Mojang for Minecraft services. Release maintainers can supply the public Application (client) ID at configure time through `EMBERVALE_MSA_CLIENT_ID` or `Launcher_MSA_CLIENT_ID`. In a preview build without a bundled ID, use **Configure Microsoft sign-in** in **Accounts** to open **Services**, enter the approved ID, and save. Return to **Accounts** to add your Microsoft account. Setup uses a public application registration and never needs a client secret. [Minecraft app approval](https://aka.ms/mce-reviewappid)

On **Browse modpacks → CurseForge**, Embervale opens public search results in your browser when this build has no developer connection. CurseForge's Core API requires a developer key for in-app results and for resolving CurseForge dependencies in ZIP imports. If you already have an approved key, save it under **Settings → Connections → Services**, then return to **Browse modpacks → CurseForge**. [CurseForge developer access](https://support.curseforge.com/support/solutions/articles/9000208346-about-the-curseforge-api-and-how-to-apply-for-a-key)

Release maintainers can provision API access for everyone by configuring with `EMBERVALE_CURSEFORGE_API_KEY` set in the private build environment. For a controlled local build, CMake also accepts the `Launcher_CURSEFORGE_API_KEY` cache entry. The key is compiled into the executable, so use a credential CurseForge has approved for distribution with Embervale. Keep the key out of committed configuration, release logs, and source archives. Check the packaged launcher with a fresh portable profile and no local overrides. The CurseForge tab should show in-app results for a search such as `RLCraft`.

The `Launcher_IMGUR_CLIENT_ID` CMake option enables Imgur screenshot uploads with your own client ID. Modrinth browsing uses Prism’s existing integration. For a shared CurseForge profile, use the exported ZIP through **New instance → Import archive**.

To move an existing instance from Prism Launcher, export it as a ZIP in Prism and open that archive with **New instance → Import archive** in Embervale.

## Build on Windows

Install Git for Windows, Visual Studio 2022 Build Tools with the C++ workload and Windows SDK, a 64-bit Temurin 17 JDK, CMake 3.28 or newer, Ninja, and Qt 6.11 for MSVC 2022 x64 with Qt Network Authorization, Qt Image Formats, and Qt SVG. For a Git checkout, run `git submodule update --init --recursive` first. A complete source archive already includes the submodule files.

From an x64 Visual Studio Developer PowerShell in the source folder, adjust the Qt directory to match your installation and run the following commands.

```powershell
cmake --preset default -D CMAKE_PREFIX_PATH="C:/Qt/6.11.2/msvc2022_64" -D VCPKG_TARGET_TRIPLET=x64-windows -D VCPKG_HOST_TRIPLET=x64-windows -D ENABLE_LTO=OFF
cmake --build --preset default --config Release
cmake --install build --config Release --prefix "$PWD/portable"
cmake --install build --config Release --prefix "$PWD/portable" --component portable
```

Open `portable/embervalelauncher.exe`. See the upstream build guide for dependency setup on other toolchains and operating systems. [Prism Launcher build guide](https://prismlauncher.org/wiki/development/build-instructions/)

To build with MSYS2 CLANG64, install Qt and the dependencies from the build guide in CLANG64. Then use the following commands in place of the Visual Studio preset.

```bash
cmake -S . -B build -G Ninja -D CMAKE_BUILD_TYPE=Release \
  -D CMAKE_C_COMPILER=clang -D CMAKE_CXX_COMPILER=clang++ \
  -D CMAKE_RC_COMPILER=llvm-windres -D ENABLE_LTO=OFF
cmake --build build
cmake --install build --prefix portable
cmake --install build --prefix portable --component portable
```

## Credits

Embervale builds on work by the Prism Launcher, PolyMC, and MultiMC contributors. The launcher code is distributed under GPL-3.0-only. See [LICENSE](LICENSE) and [COPYING.md](COPYING.md) for license details and attribution. [Upstream Prism Launcher source](https://github.com/PrismLauncher/PrismLauncher/tree/88c670d143435007d1757436d38e393d063bc82b)

The library banner in `launcher/resources/backgrounds/embervale.png` was made with the built-in OpenAI ImageGen tool using this prompt.

> Use case: stylized-concept. Create a panoramic 3:1 original voxel fantasy landscape as a background for a desktop Minecraft launcher. Luminous amber sunset over an immense misty canyon with block-built basalt cliffs, spruce silhouettes and layered mountains. Densest detail and glowing sky entirely on the right-hand half, with the left almost black eggplant purple, spacious, subdued, and readable under an overlay. Cinematic wide shot with immersive perspective, rich burgundy, dark violet, muted orange, carefully sculpted block geometry. No words, logos, UI, watermarks, characters or recognizable game assets.
