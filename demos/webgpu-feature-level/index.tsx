import { useEffect, useState } from 'react';
import { PixelRatio, StyleSheet, Text, View } from 'react-native';
import { Canvas, useCanvasRef } from 'react-native-webgpu';

export const name = 'webgpu-feature-level';
export const description =
  'requestAdapter({ featureLevel: "compatibility" }) is ignored, so a GPU just below WebGPU core gets no adapter.';

const SHADER = /* wgsl */ `
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f {
  var p = array(vec2f(0, 0.7), vec2f(-0.7, -0.6), vec2f(0.7, -0.6));
  return vec4f(p[i], 0, 1);
}
@fragment fn fs() -> @location(0) vec4f { return vec4f(0.2, 0.5, 1, 1); }
`;

// In the WebGPU spec, not in @webgpu/types yet.
const level = (featureLevel: 'core' | 'compatibility') => ({ featureLevel }) as GPURequestAdapterOptions;

// "core-features-and-limits" is the feature a compatibility device does not have.
const describe = async (featureLevel: 'core' | 'compatibility') => {
  const adapter = await navigator.gpu.requestAdapter(level(featureLevel));
  if (!adapter) return 'null';
  const device = await adapter.requestDevice();
  const actual = device.features.has('core-features-and-limits') ? 'core' : 'compatibility';
  device.destroy();
  return `${actual} device, textures up to ${adapter.limits.maxTextureDimension2D} px`;
};

function FeatureLevel() {
  const ref = useCanvasRef();
  const [lines, setLines] = useState<string[]>(['Running…']);

  useEffect(() => {
    const run = async () => {
      const results = [
        `featureLevel "core": ${await describe('core')}`,
        `featureLevel "compatibility": ${await describe('compatibility')}`,
      ];
      const adapter =
        (await navigator.gpu.requestAdapter()) ??
        (await navigator.gpu.requestAdapter(level('compatibility')));
      if (!adapter) return [...results, 'No adapter: nothing can be drawn'];

      const device = await adapter.requestDevice();
      const context = ref.current!.getContext('webgpu')!;
      const canvas = context.canvas as unknown as { width: number; height: number; clientWidth: number; clientHeight: number };
      canvas.width = canvas.clientWidth * PixelRatio.get();
      canvas.height = canvas.clientHeight * PixelRatio.get();
      const format = navigator.gpu.getPreferredCanvasFormat();
      context.configure({ device, format, alphaMode: 'opaque' });
      const module = device.createShaderModule({ code: SHADER });
      const pipeline = device.createRenderPipeline({
        layout: 'auto',
        vertex: { module },
        fragment: { module, targets: [{ format }] },
      });
      const encoder = device.createCommandEncoder();
      const pass = encoder.beginRenderPass({
        colorAttachments: [
          {
            view: context.getCurrentTexture().createView(),
            clearValue: [0.93, 0.95, 1, 1],
            loadOp: 'clear',
            storeOp: 'store',
          },
        ],
      });
      pass.setPipeline(pipeline);
      pass.draw(3);
      pass.end();
      device.queue.submit([encoder.finish()]);
      context.present();
      return [...results, 'Drawn'];
    };
    run().then(
      (result) => {
        console.log(`[webgpu-feature-level] ${result.join(' | ')}`);
        setLines(result);
      },
      (error) => setLines([`Error: ${String(error)}`])
    );
  }, [ref]);

  return (
    <View style={styles.container}>
      <Canvas ref={ref} style={styles.canvas} />
      {lines.map((line) => (
        <Text key={line} style={styles.line}>
          {line}
        </Text>
      ))}
    </View>
  );
}

export const component = FeatureLevel;

const styles = StyleSheet.create({
  container: { flex: 1, padding: 24, gap: 16, backgroundColor: '#fff' },
  canvas: { width: '100%', aspectRatio: 1, backgroundColor: '#e5e5ea' },
  line: { fontSize: 17, color: '#000' },
});
