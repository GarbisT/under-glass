# Under Glass

Two free animated desktop widgets for macOS. Keep a rainforest by your inbox, watch a whale pass behind a reef, or let both worlds run side by side.

**[Download the free Mac app](https://github.com/GarbisT/under-glass/releases/download/v0.10/Under-Glass-0.10-macOS.zip)** · [Video preview with sound](https://github.com/GarbisT/under-glass/releases/download/v0.10/Under-Glass-Preview.mp4) · [Release notes and checksum](https://github.com/GarbisT/under-glass/releases/tag/v0.10)

![Río Verde in a round glass terrarium and Sunlit Reef in a miniature aquarium](docs/preview.jpg)

## Get started

Requires **macOS 14 or later** on Apple silicon or Intel. The downloadable app is signed with Developer ID and notarized by Apple. The app uses transparent windows on your desktop and runs offline. It has no account requirement, subscription, or login item. Windows is currently unsupported.

Unzip **Under-Glass-0.10-macOS.zip** and drag **Under Glass** into Applications.

1. Open **Under Glass** and turn on either or both worlds.
2. Select **Done**. Drag a world to move it. Right-click it to change its size, hide it, or open **Choose Widgets…**.
3. Reopen the app to change your selection, even if both worlds are hidden. The app remembers your settings.

Each world has its own sound switch and volume slider. Both start muted. Hiding a world pauses its sound. Covering it with another window lets you keep listening.

## What to look for

**Río Verde** — Click the stream to send ripples across the water. A blue butterfly drifts closer and the fish dart away. Look for the red-eyed tree frog on the left bank. Above the cascade, two macaws land on a branch, fold their wings and pause for a few seconds before taking off one at a time. Enlarge the globe to see the layers of red, gold and blue feathers on their folded wings. Adjust **Jungle Breeze** to change how the ferns and their shadows move.

**Sunlit Reef** — Click the water to release bubbles. Turn on the speaker, then select **Replay**. A humpback appears about three seconds in. Enlarge the reef to see light moving across its mottled skin and the grooves beneath its chin. Around 19 seconds, listen for whistles as three dolphins arrive from the right. Adjust **Reef Current** to change the sway of the corals and anemone.

Under **Options…**, choose **Pause Animation** for a quiet desktop, **Click Through** to reach icons underneath, or **Float Above Windows** to keep both worlds in view. **Quit Under Glass** stops the app. You can also use the circled leaf in the menu bar.

## Build from source

On a Mac with Xcode Command Line Tools installed, run the following in Terminal.

```sh
git clone https://github.com/GarbisT/under-glass.git
cd under-glass
./build.sh
open "Under Glass.app"
```

The script compiles for the current Mac and signs the result locally. For a universal build, run `UNIVERSAL=1 ./build.sh`. The app uses the frameworks included with macOS. All artwork and sound are bundled.

[Rendering, sound design and preview instructions](docs/development.md)

## Free to use

You can download, build, and run Under Glass for free.
