name: Build SkyrimAdventureJournal DLL

on:
  push:
  workflow_dispatch:

jobs:
  build:
    runs-on: windows-latest

    steps:
      - name: Checkout repository
        uses: actions/checkout@v4

      - name: Clone CommonLibSSE-NG
        shell: pwsh
        run: |
          git clone --depth 1 https://github.com/CharmedBaryon/CommonLibSSE-NG.git extern/CommonLibSSE-NG

      - name: Setup vcpkg and install dependencies
        shell: pwsh
        run: |
          $vcpkgRoot =$env:VCPKG_INSTALLATION_ROOT
          if (-not $vcpkgRoot -or -not (Test-Path "$vcpkgRoot\vcpkg.exe")) {
            if (Test-Path "C:\vcpkg\vcpkg.exe") {
              $vcpkgRoot = "C:\vcpkg"
            } else {
              git clone --depth 1 https://github.com/microsoft/vcpkg.git C:\vcpkg
              & "C:\vcpkg\bootstrap-vcpkg.bat" -disableMetrics
              $vcpkgRoot = "C:\vcpkg"
            }
          }
          "VCPKG_ROOT=$vcpkgRoot" \vert{} Out-File -FilePath $env:GITHUB_ENV -Encoding utf8 -Append
          & "$vcpkgRoot\vcpkg.exe" install spdlog:x64-windows-static-md rapidcsv:x64-windows-static-md xbyak:x64-windows-static-md

      - name: Configure CMake (SE + AE Universal)
        shell: pwsh
        run: |
          cmake -B build -A x64 `
            -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
            -DVCPKG_TARGET_TRIPLET=x64-windows-static-md `
            -DVCPKG_MANIFEST_MODE=OFF `
            -DENABLE_SKYRIM_SE=ON `
            -DENABLE_SKYRIM_AE=ON `
            -DENABLE_SKYRIM_VR=OFF `
            -DSKSE_SUPPORT_XBYAK=OFF `
            -DBUILD_TESTS=OFF

      - name: Build Release DLL
        shell: pwsh
        run: |
          cmake --build build --config Release --parallel

      - name: Package MO2-ready mod folder
        shell: pwsh
        run: |
          New-Item -ItemType Directory -Force -Path "dist/SKSE/Plugins" | Out-Null
          $dll = Get-ChildItem -Path "build" -Filter "SkyrimAdventureJournal.dll" -Recurse | Select-Object -First 1
          if (-not $dll) {
            Write-Error "SkyrimAdventureJournal.dll was not found!"
            exit 1
          }
          Copy-Item $dll.FullName -Destination "dist/SKSE/Plugins/SkyrimAdventureJournal.dll"
          Copy-Item "SkyrimAdventureJournal.ini" -Destination "dist/SKSE/Plugins/SkyrimAdventureJournal.ini"
          if (Test-Path "SkyrimAdventureJournal_Book.html") {
            Copy-Item "SkyrimAdventureJournal_Book.html" -Destination "dist/SkyrimAdventureJournal_Book.html"
          }

      - name: Upload SkyrimAdventureJournal (SE+AE Universal)
        uses: actions/upload-artifact@v4
        with:
          name: SkyrimAdventureJournal-v2.1-Universal
          path: dist/
