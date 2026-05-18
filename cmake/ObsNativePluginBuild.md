# OBS Native Plugin — Build Reference

## Build Commands (Windows / MSVC)

```powershell
# 1. Configure
cmake -S apps/obs-native-plugin -B apps/obs-native-plugin/build `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/msvc2022_64"

# 2. Build
cmake --build apps/obs-native-plugin/build --config RelWithDebInfo

# 3. Deploy (admin prompt)
Copy-Item apps/obs-native-plugin/build/RelWithDebInfo/crypto-lunaticos-obs.dll `
  "C:\Program Files\obs-studio\obs-plugins\64bit\"

C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe `
  --no-translations --no-opengl-sw `
  "C:\Program Files\obs-studio\obs-plugins\64bit\crypto-lunaticos-obs.dll"
```

## Layout

```
.obs-sdk/                          # SDK (not committed)
├── include/
│   ├── obs.h, obs-module.h, ...
│   ├── obs-frontend-api.h
│   ├── util/, graphics/, media-io/, callback/
│   └── obsconfig.h
└── lib/
    ├── obs.lib                    # Import lib for obs.dll
    └── obs-frontend-api.lib       # Import lib for obs-frontend-api.dll
```

## SDK Regeneration

To regenerate the `.lib` files from the installed OBS DLLs:

```powershell
# From a VS 2022 x64 developer prompt:
lib /machine:x64 /def:.obs-sdk/lib/obs.def /out:.obs-sdk/lib/obs.lib
lib /machine:x64 /def:.obs-sdk/lib/obs-frontend-api.def /out:.obs-sdk/lib/obs-frontend-api.lib
```

The `.def` files can be regenerated from the DLLs:

```powershell
dumpbin /exports "C:\Program Files\obs-studio\bin\64bit\obs.dll" | ...
```
