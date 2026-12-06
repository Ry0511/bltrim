# bltrim

A series of native patches that are aimed at reducing the overall memory usage of the Borderlands
game. Also included here are various config file tweaks you can do to further reduce memory usage.

# Installation

> Ensure you have the [plugin loader](https://github.com/bl-sdk/pluginloader/releases) installed (comes with the PythonSDK)

1. Grab the latest version of the [blcore](https://github.com/Ry0511/blcore/releases/latest)
2. Grab the latest version of [bltrim](https://github.com/Ry0511/bltrim/releases/latest)
3. Extract both archives into the root of your game install

## Dependencies

| Library                                                                                                  | License                            | Reason                 |
|----------------------------------------------------------------------------------------------------------|------------------------------------|------------------------|
| [LAME](https://lame.sourceforge.io/) 3.100                                                               | LGPL (vendored, statically linked) | Vorbis to MP3 encoding |
| [stb_vorbis](https://github.com/nothings/stb/blob/6b5799bae8a1fe3792691ef4b72ae26434c3e799/stb_vorbis.c) | public domain (vendored)           | Vorbis decoding        |
| [toml++](https://github.com/marzer/tomlplusplus)                                                         | MIT                                | Config files are hard  |

# DXVK Settings

I recommend that you install dxvk (x86 d3d9.dll for BL1) and create a dxvk.conf file with the below
as that will further reduce memory.

```txt
dxvk.numCompilerThreads = 2
dxvk.enableGraphicsPipelineLibrary = False
```

> Place the dxvk.conf in Borderlands\Binaries

## AMD Vulkan Driver

If you have an AMD GPU but play on a different one (an AMD integrated GPU next to an NVIDIA card,
for
example), then with dxvk you are probably paying ~80MB for `amdvlk32.dll`, AMD's Vulkan driver, even
though the game never uses it. You can disable this with the following PowerShell snippet:

```ps1
[Environment]::SetEnvironmentVariable('VK_LOADER_DRIVERS_DISABLE', 'amd-vulkan32.json', 'User')
[Environment]::SetEnvironmentVariable('DISABLE_LAYER_AMD_SWITCHABLE_GRAPHICS_1', '1', 'User')
```

To restore it:

```ps1
[Environment]::SetEnvironmentVariable('VK_LOADER_DRIVERS_DISABLE', [NullString]::Value, 'User')
[Environment]::SetEnvironmentVariable('DISABLE_LAYER_AMD_SWITCHABLE_GRAPHICS_1', [NullString]::Value, 'User')
```

> This requires you to restart steam for it to apply

I wouldn't recommend this one unless you are still hitting the memory limit even with bltrim
installed. It is here for documentation purposes only.