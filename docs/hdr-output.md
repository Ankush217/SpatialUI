# HDR output in the Tensor renderer

Tensor windows default to SDR. To request 10-bit HDR10 (PQ over BT.2020)
through the ordinary Tensor render path, create the window as follows:

```cpp
spatialui::glass::Config config;
config.assets = spatialui::glass::Runtime::executableDirectory(argv[0]);
config.output = spatialui::glass::OutputMode::hdr10;
config.referenceWhiteNits = 203.f;  // white text and ordinary UI
config.peakNits = 1000.f;           // authored highlight ceiling
spatialui::tensor::Window window(config, std::move(scene));
const auto output = window.diagnostics().runtime;
```

The two output flags describe different parts of the path:

- `hdr10Active` means Vulkan selected a 10-bit PQ/BT.2020 swapchain. If
  the surface does not expose that exact format/color-space pair, the
  runtime stays in SDR.
- `hdrMetadataActive` means the runtime submitted static metadata through
  `VK_EXT_hdr_metadata`. It does not prove that the compositor or display
  applied the metadata. The declared content peak and frame-average
  ceiling are conservative mastering bounds, not measured scene statistics.

SDR uses the original output transfer. The HDR path decodes authored
sRGB-like colors (including highlight headroom), converts linear RGB to
BT.2020 and applies ST 2084 before writing to a 10-bit UNORM framebuffer.
The UI color inputs still use the existing authoring gamut. This is HDR
**presentation**, not a guarantee that every internal texture and blend
uses floating-point linear light. The old 8-bit PPM screenshot format
remains SDR-only; HDR captures are rejected rather than mislabeled.

**HDR10 is not HDR10+.** HDR10+ uses SMPTE ST 2094-40 scene/frame
metadata. The portable Vulkan window path used here exposes HDR10 PQ
and static metadata, not an ST 2094-40 presentation contract. The newer
Vulkan extension for ST 2094-50 describes a different format. A physical
HDR test needs a compatible display, GPU driver, and compositor
configuration. A driver offering an HDR format on Wayland does not turn
an SDR panel into an HDR panel.

References: [Vulkan WSI](https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html),
[Vulkan static HDR metadata](https://docs.vulkan.org/refpages/latest/refpages/source/VK_EXT_hdr_metadata.html),
[HDR10+ dynamic metadata](https://hdr10plus.org/where-does-hdr10s-dynamic-metadata-actually-come-from/).
