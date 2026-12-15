# How it works

The app targets 30 frames per second. It skips rendering a hidden or fully covered window when macOS reports it as occluded. The desktop windows use AppKit and Core Animation. They are separate from the macOS widget gallery. The preview movie includes a studio background and contact shadows. The app itself uses transparent cutouts.

Passage.hpp models the visitors using a segmented spine, individual fin surfaces and flexing tail flukes. The humpback’s mottling and throat grooves follow its body as the spine flexes. The renderer reduces fine detail at small sizes to limit flicker. The visitors’ movements use the playback position of the bundled Ocean.wav when sound is enabled. The stereo loops in Sound are synthesized locally. Replay resets the ocean track and the visitors while other animation continues independently.

The four 1254 × 1254 PNGs in Art were made with the built-in ImageGen tool using Prompts.txt. The enclosures and landscapes have a fixed viewpoint. Garden.hpp models the branching corals and fan as rooted 3D surfaces. The green anemone has 54 articulated tentacles. The shared current also guides the shadows, light patterns, bubble drift and jellyfish filaments. Shadow projection is approximate, and some polyps move as groups. Canopy.hpp uses articulated geometry for the tree crowns, boughs, vine, leaves and fronds. It maps material from the original globe onto those surfaces. A wind field moves from left to right with more flex at the tips. The same geometry drives soft cast shadows, and the gap in the canopy controls the sunbeams. Some foliage is grouped on shared branches, and the lighting is an approximation. Life.hpp animates insects, river flow, the frog's eyelid and throat, and the crab's gait. Aquatic.hpp draws the pulsing jellyfish bells and trailing tentacles. It also renders the river fish beneath the surface highlights and foam. Flight.hpp animates two macaws from approach through takeoff. The feather pattern uses surface coordinates on the body, wings and tail so it stays in place through each wingbeat. At smaller sizes the renderer softens fine feather detail to reduce flicker. Their feet track the branch as it bends under their weight. Trunk silhouettes hide individual feathers as the birds enter and leave the clearing. World.hpp shades each fish in its own texture coordinates, animates the aquarium and renders the 3D fish and butterfly meshes with depth testing and procedural color. The animals use authored motion and short reactions to clicks. The prototype uses a CPU renderer, so large windows cost more energy.

## Snowfall Lodge

Lodge.hpp renders flames, embers and sparks inside the original fireplace. The distribution of light in the fire drives the brightness and position of the shadows. LodgeLife.hpp animates the candle wicks, lights, snow, steam and the retriever’s breathing. The room uses a fixed viewpoint. The shadow positions and window mask approximate the cabin geometry, and the dog’s coat follows a mesh anchored at the shoulders, hips and tail.

LodgeAudio.h starts three 144-second stereo loops on a shared device clock. Hearth.wav carries the flames and wood crackles. WinterWind.wav contains the low chimney draft and gusts beyond the windows. Carols.wav is an original instrumental arrangement of the traditional carol *Silent Night*. The starting linear gains are 100% fire, 54% wind and 48% song, multiplied by the master volume. The mixer saves levels and mutes separately. Muting one channel fades its gain to zero while keeping playback in sync. Hiding or muting the whole widget pauses all three after a short fade.

Run `python3 tools/lodge.py` with NumPy and FFmpeg installed to regenerate all three files in `tools/`. Use the argument `fire` or `wind` to regenerate the two ambient tracks together, or `music` for the carol alone.

To render the preview, run the following from the repository root. The arguments to the renderer set the square resolution, frame count and starting time in seconds. Add `raw` as a fourth argument for transparent, premultiplied BGRA frames.

```sh
clang++ -O3 -ffast-math -std=c++17 Lodge.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o /tmp/under-glass-lodge
/tmp/under-glass-lodge 1254 1260 0 | ffmpeg -f rawvideo -pix_fmt bgra -s 1254x1254 -framerate 30 -i - -i Sound/Hearth.wav -i Sound/WinterWind.wav -i Sound/Carols.wav -filter_complex "[2:a]volume=0.54[w];[3:a]volume=0.48[c];[1:a][w][c]amix=inputs=3:normalize=0,afade=in:st=0:d=1.1,afade=out:st=39:d=3[a]" -map 0:v -map "[a]" -t 42 -vf "scale=1080:1080:out_color_matrix=bt709,format=yuv420p" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -preset fast -crf 15 -c:a aac -b:a 256k -movflags +faststart Fireside.mp4
```

## Solar System

Solar/Scene.hpp keeps independent clocks for orbital motion and surface rotation. The speed control multiplies both clocks. Spin applies another multiplier just to rotation. At 1× for both, Earth rotates once in 18 seconds and orbits in 54 seconds. The Moon stays synchronized with its orbit. Solar/Stage.hpp caches the glass, base, Milky Way and optional orbit paths. Solar/Bodies.hpp renders the lit planets, rings, moving dust and Sun. Hidden globes release texture memory while preserving their clocks.

The model uses circular orbits, approximate axial tilts, enlarged planets and compressed orbital radii. Timing and positions are illustrative. See [credits](../Solar/Credits.txt).

Run the renderer tests from the project root.

```sh
clang++ -O3 -ffast-math -std=c++17 Solar/Test.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o /tmp/under-glass-test
/tmp/under-glass-test
```

Generate the four-widget README image with FFmpeg.

```sh
clang++ -O3 -ffast-math -std=c++17 Gallery.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o /tmp/under-glass-gallery
/tmp/under-glass-gallery 768 | ffmpeg -f rawvideo -pix_fmt bgra -s 3456x1008 -i - -frames:v 1 -pix_fmt yuvj444p -q:v 1 worlds.jpg
```

## Sound design

In addition to the three Snowfall Lodge tracks, the app includes two 150-second nature soundscapes and a 192-second stereo score for Solar System. The score uses synthesized organ, bowed strings, glass tones, piano and choir. Reverb wraps into the start of the loop. Its clock runs independently of the speed and spin controls. To reproduce them locally, install Python 3, NumPy and FFmpeg, then run these optional commands from the repository root.

```sh
python3 tools/worlds.py river reef
python3 tools/export.py river reef
python3 tools/solar.py
```

Outputs go to `tools/` so you can compare them with the bundled tracks before making changes. The first two commands create and level the nature tracks. The last generates the complete Solar.wav score at −24 LUFS.

## Rendering previews

To render the 20-second two-world demo with FFmpeg installed, run the following from the repository root. The demo simulates clicks at 6 and 8 seconds.

```sh
clang++ -O3 -ffast-math -std=c++17 Preview.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o preview
./preview 768 600 0 stage | ffmpeg -f rawvideo -pix_fmt bgra -s 1920x1080 -framerate 30 -i - -vf "scale=out_color_matrix=bt709,format=yuv420p" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -preset fast -crf 16 -movflags +faststart demo.mp4
```

## Jungle preview

Run these commands in the source folder. The four arguments to the preview executable are globe width in pixels before padding, frame count, start time in seconds and breeze strength. Use 0.5 for Light, 1 for Gentle and 1.45 for Breezy.

```sh
clang++ -O3 -ffast-math -std=c++17 Breeze.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o breeze
./breeze 960 480 0 1 | ffmpeg -f rawvideo -pix_fmt bgra -s 1080x1080 -framerate 30 -i - -vf "scale=out_color_matrix=bt709,format=yuv420p" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -preset fast -crf 15 -movflags +faststart breeze.mp4
```

## Reef preview

Run these commands in the source folder. The four arguments are tank width before padding, frame count, start time in seconds and current strength. Use 0.5 for Light, 1 for Gentle and 1.45 for Strong.

```sh
clang++ -O3 -ffast-math -std=c++17 Lagoon.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o lagoon
./lagoon 960 480 0 1 | ffmpeg -f rawvideo -pix_fmt bgra -s 1080x1080 -framerate 30 -i - -vf "scale=out_color_matrix=bt709,format=yuv420p" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -preset fast -crf 15 -movflags +faststart reef.mp4
```

## Ocean preview with sound

Run these commands from the repository root to render the opening whale and dolphin passages.

```sh
clang++ -O3 -ffast-math -std=c++17 Lagoon.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o lagoon
./lagoon 960 840 0 | ffmpeg -f rawvideo -pix_fmt bgra -s 1080x1080 -framerate 30 -i - -i Sound/Ocean.wav -t 28 -vf "scale=out_color_matrix=bt709,format=yuv420p" -af "afade=t=in:st=0:d=0.45,afade=t=out:st=26.5:d=1.5" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -preset fast -crf 15 -c:a aac -b:a 256k -movflags +faststart OceanPassage.mp4
```
