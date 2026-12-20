import type { ComponentType } from 'react';

import * as alternateIconsMainActivity from './alternate-icons-main-activity';
import * as bottomTabsSurfaceRebuild from './bottom-tabs-surface-rebuild';
import * as expoBlurTransition from './expo-blur-transition';
import * as expoUiSheetNavBar from './expo-ui-sheet-nav-bar';
import * as expoUiSecureTextInput from './expo-ui-secure-text-input';
import * as screensAndroidBackReattach from './screens-android-back-reattach';
import * as screensHeaderItemsMorph from './screens-header-items-morph';
import * as screensInteractivePopRelease from './screens-interactive-pop-release';
import * as screensSystemBackButton from './screens-system-back-button';
import * as skiaAtlasPerspective from './skia-atlas-perspective';
import * as webgpuFeatureLevel from './webgpu-feature-level';
import * as webgpuSkiaSharedInstance from './webgpu-skia-shared-instance';

export type Demo = {
  name: string;
  description: string;
  component: ComponentType<any>;
  options?: object;
};

export const demos: Demo[] = [
  screensHeaderItemsMorph,
  expoUiSecureTextInput,
  webgpuSkiaSharedInstance,
  screensInteractivePopRelease,
  bottomTabsSurfaceRebuild,
  screensAndroidBackReattach,
  screensSystemBackButton,
  expoBlurTransition,
  alternateIconsMainActivity,
  expoUiSheetNavBar,
  skiaAtlasPerspective,
  webgpuFeatureLevel,
];
