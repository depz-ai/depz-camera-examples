# iPhone and iPad example

A small SwiftUI app: the straightened left picture of a DEPZ stereo camera, the depth map, and the distance in the middle. The depth is
computed on the device.

| Device | Camera | Sample recording |
|---|---|---|
| iPad with USB-C | yes: the camera's cable goes into the iPad | yes |
| iPhone with USB-C | yes: a DEPZ Varius (firmware 12 or newer), a Varius V (13), a Minima (5) or a Clarity (4) | yes |
| the simulator of Xcode | no | yes |

The example was run in the simulator with the sample recording. It has not been tried with a camera on an iPad
or an iPhone yet.

An iPhone gives an app no USB video, so there the camera sends its pictures over USB MIDI 2.0 instead; the SDK asks it to. There is one size
and one rate: 640x360 per eye, 30 pictures a second, fewer in the dark. The start takes about 3 seconds. While the camera runs, the app
cannot play sound. When the app stops the camera or leaves the screen, the camera is an ordinary webcam again.

## Build and run

You need a Mac with Xcode 16 or newer; the app runs on iOS 17 and iPadOS 17 or newer.

1. Download `DepzCameraSdk-ios-0.9.8.zip` from the [SDK's release](https://github.com/depz-ai/depz-camera-sdk/releases/tag/v0.9.8),
   unpack it, and put the folder `DepzCameraSdk` here, beside `DepthExample.xcodeproj`.
2. Open `DepthExample.xcodeproj` in Xcode.
3. For a real device choose your team under **Signing & Capabilities** and give the app an identifier of your own.
4. Choose a device or a simulator, and run. Tap **Sample recording**, or **Camera** with a camera plugged in.

The first start loads the depth model (24 MB) from depz.ai; the app keeps it.

## The code

- [DepthReader.swift](DepthExample/DepthReader.swift) is everything that uses the SDK. One thread opens the camera or the recording, reads
  the frames and stops. On an iPad `requestCameraAccess()` asks the person first; an iPhone needs no permission.
- [DepthExampleApp.swift](DepthExample/DepthExampleApp.swift) is the screen. When the app leaves the screen it lets the camera go.

An app of your own needs the package `DepzCameraSdk` and a text for `NSCameraUsageDescription`: iPadOS ends an app that opens a camera
without it. For a camera at an iPhone add a text for `NSMicrophoneUsageDescription` too: the SDK talks to the camera through the volume of the
camera's silent microphone. The person is not asked, and no sound is recorded. The documentation:
[SDK for iPhone and iPad](https://depz.ai/developers/depth-cameras/docs/ios?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=ios-docs).
