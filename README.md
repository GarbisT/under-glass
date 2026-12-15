# Under Glass

Four animated desktop widgets for macOS. Watch macaws land above a cascade, follow a humpback past a reef, see eight planets orbit the Sun or settle in beside a log fire. Choose any combination for your desktop.

**New in 0.13.1** · Snowfall Lodge brings a Christmas cabin to your desktop. Mix crackling logs, winter wind and a quiet instrumental rendition of *Silent Night*.

**[Download 0.13.1 for Mac](https://github.com/GarbisT/under-glass/releases/download/v0.13.1/Under-Glass-0.13.1-macOS.zip)** · [Watch Snowfall Lodge with sound](https://github.com/GarbisT/under-glass/releases/download/v0.13.1/Under-Glass-Preview.mp4) · [Release notes and checksum](https://github.com/GarbisT/under-glass/releases/tag/v0.13.1)

![Río Verde, Sunlit Reef, Solar System and Snowfall Lodge side by side](docs/worlds.jpg)

## Get started

Requires **macOS 14 or later** on Apple silicon or Intel. The Mac download is signed with Developer ID and notarized by Apple. The app uses transparent windows on your desktop and runs offline. It has no account requirement, subscription, or login item. Windows is currently unsupported.

Quit any earlier version, unzip **Under-Glass-0.13.1-macOS.zip** and drag **Under Glass** into Applications.

1. Open **Under Glass** and turn on the worlds you want.
2. Select **Done**. Drag a world to move it. Right-click it to change its size, hide it, or open **Choose Widgets…**.
3. Reopen the app to change your selection, even if all worlds are hidden. The app remembers your settings.

Each widget has its own sound switch and volume slider. All widgets start muted. Hiding a world pauses its sound. Covering it with another window lets you keep listening.

## What to look for

**Río Verde** — Click the stream to send ripples across the water. A blue butterfly drifts closer and the fish dart away. Look for the red-eyed tree frog on the left bank. Above the cascade, two macaws land on a branch, fold their wings and pause for a few seconds before taking off one at a time. Enlarge the globe to see the layers of red, gold and blue feathers on their folded wings. Adjust **Jungle Breeze** to change how the ferns and their shadows move.

**Sunlit Reef** — Click the water to release bubbles. Turn on the speaker, then select **Replay**. A humpback appears about three seconds in. Enlarge the reef to see light moving across its mottled skin and the grooves beneath its chin. Around 19 seconds, listen for whistles as three dolphins arrive from the right. Adjust **Reef Current** to change the sway of the corals and anemone.

**Solar System** — Click the speaker to hear *Far Side of Dawn*. Choose **Replay** to restart the music without resetting the planets. In the chooser, set **Speed** to change how quickly the whole system moves. **Spin** multiplies axial rotation without affecting orbits. Both range from 0.25× to 8×. The music keeps its own tempo. Right-click the globe to toggle orbit lines, choose a lower viewing angle or return to the opening view. The planets are enlarged, distances compressed and time accelerated for visibility.

**Snowfall Lodge** — Snow drifts past the windows as the fire casts moving shadows on the stone and wood. Look for steam above the cocoa and the slow rise of the sleeping retriever’s back. Turn on the speaker to hear the logs crackle. Choose **Mixer…** beside the volume slider or right-click the globe and select **Sound Mixer…**. Fire, Wind and Song each have their own speaker and level. Song plays an instrumental arrangement of *Silent Night*. The master controls all three. **Reset Mix** restores the starting balance while preserving the master volume.

Under **Options…**, choose **Pause Animation** for a quiet desktop, **Click Through** to reach icons underneath, or **Float Above Windows** to keep the widgets in view. **Quit Under Glass** stops the app. You can also use the circled leaf in the menu bar.

## Build from source

On a Mac with Xcode Command Line Tools installed, run the following from the source directory in Terminal.

```sh
./build.sh
open "Under Glass.app"
```

The script compiles for the current Mac and signs the result locally. For a universal build, run `UNIVERSAL=1 ./build.sh`. The app uses the frameworks included with macOS. All artwork and sound are bundled.

[Rendering, sound design and preview instructions](docs/development.md)

## Free to use

You can download, build, and run Under Glass for free.

The [Solar System Scope maps](https://www.solarsystemscope.com/textures/) are licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See [Solar System credits](Solar/Credits.txt) for adaptations and references.
