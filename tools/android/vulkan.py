#!/usr/bin/env python3
"""Compare the Vulkan driver of a phone with what the SDK needs.

  adb shell cmd gpu vkjson > phone.json      only reads, changes nothing on the phone
  tools/android/vulkan.py phone.json
"""
import json
import sys

# CreateIfSupported in refs/rexglue-sdk/src/gpu/xenos/host/vulkan/vulkan_device.cpp refuses a device without these.
REQUIRED = ['independentBlend', 'fragmentStoresAndAtomics', 'vertexPipelineStoresAndAtomics']
DEFAULT = ['geometryShader', 'fillModeNonSolid']  # only with vulkan.require_*
LIMITS = ['maxImageDimension2D', 'maxStorageBufferRange', 'maxPerStageDescriptorSampledImages',
          'maxPerStageDescriptorStorageBuffers', 'maxBoundDescriptorSets']

for device in json.load(open(sys.argv[1])).get('devices', []):
    properties, features = device['properties'], device['features']
    version = int(properties['apiVersion'])
    print(f"{properties['deviceName']}, Vulkan {version >> 22}.{version >> 12 & 1023}.{version & 4095}")
    for name in REQUIRED + DEFAULT:
        print(f"  {'yes' if features.get(name) else 'NO '} {name}{'' if name in REQUIRED else ' (optional)'}")
    print('  missing features:', ', '.join(sorted(k for k, v in features.items() if not v)))
    for name in LIMITS:
        print(f"  {name} {int(properties['limits'][name])}")
    names = sorted(e['extensionName'] for e in device['extensions'])
    print(f'  {len(names)} extensions:', ' '.join(n.removeprefix('VK_') for n in names))
