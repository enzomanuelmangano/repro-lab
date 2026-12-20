# webgpu-feature-level

`navigator.gpu.requestAdapter({ featureLevel: 'compatibility' })` is treated as a core request. On an Android
GPU that misses one WebGPU core limit, both calls resolve to `null` and nothing can be drawn.

**Versions:** `react-native-webgpu` 0.28.0, `react-native-skia` 3.14.0, React Native 0.88.0, Expo 58.0.16.
**Upstream:** wcandillon/react-native-webgpu#671, fix in wcandillon/react-native-webgpu#672 (branch `fix/webgpu-feature-level` here).
**Platform:** Android. The option is ignored on iOS too, not tested there.

This is a missing optional feature, not a spec violation: the spec lets an implementation treat
`"compatibility"` as `"core"`.

## GPUs concerned

From vulkan.gpuinfo.org reports:

| GPU | Has | Core needs |
| --- | --- | --- |
| PowerVR Rogue GE8300, GE8320, GE8322 | 4096 px textures | 8192 |
| Mali-G71 | 4 color attachments | 8 |

## Steps

Any Android device shows that the option is ignored:

1. `bun install && npx expo run:android`, open **webgpu-feature-level** (`reprolab://demo/webgpu-feature-level`).
2. The second line reads `featureLevel "compatibility": core device`. A compatibility device does not have the
   `core-features-and-limits` feature.

To see what a GPU below core sees, without owning one, `low-limits-layer.cpp` is a Vulkan layer that makes an
emulator report a GE8320's 4096 px limits. It fakes the limits, not the driver.

```sh
npx expo prebuild -p android
$NDK/toolchains/llvm/prebuilt/*/bin/aarch64-linux-android29-clang++ -shared -fPIC -static-libstdc++ \
  demos/webgpu-feature-level/low-limits-layer.cpp -llog -o libVkLayer_fake_ge8320.so
mkdir -p android/app/src/main/jniLibs/arm64-v8a
mv libVkLayer_fake_ge8320.so android/app/src/main/jniLibs/arm64-v8a/
```

Add this inside `<application>` in `android/app/src/main/AndroidManifest.xml`:

```xml
<meta-data android:name="com.android.graphics.injectLayers.enable" android:value="true"/>
```

Build and install (`cd android && ./gradlew :app:installRelease`), turn the layer on, and open the demo:

```sh
adb shell settings put global enable_gpu_debug_layers 1
adb shell settings put global gpu_debug_app dev.reprolab.app
adb shell settings put global gpu_debug_layers VkLayer_fake_ge8320
```

Set `enable_gpu_debug_layers` back to `0` when done.

## Expected

With the low limits, `"core"` gives `null`, `"compatibility"` gives an adapter, and the triangle is drawn.

## Actual

| | 0.28.0 | `fix/webgpu-feature-level` |
| --- | --- | --- |
| Emulator GPU, `"core"` | core device | core device |
| Emulator GPU, `"compatibility"` | **core device** | compatibility device |
| Low limits, `"core"` | `null` | `null` |
| Low limits, `"compatibility"` | **`null`** | compatibility device, triangle drawn |

![before and after, low limits](../../media/webgpu-feature-level-before-after.png)

Video: [webgpu-feature-level-before-after.mp4](../../media/webgpu-feature-level-before-after.mp4)

On the same low-limits emulator React Native Skia 3.14.0 does find the GPU. It asks for compatibility when there
is no core adapter (wcandillon/react-native-skia#4563).

Checked on an Android 16 emulator (arm64, host GPU), release build. Not checked on a physical PowerVR or Mali-G71.

## Why

`GPURequestAdapterOptions` (`packages/webgpu/cpp/rnwgpu/api/descriptors/GPURequestAdapterOptions.h`) reads
`powerPreference` and `forceFallbackAdapter` only, so Dawn is always asked for its default level, core.
