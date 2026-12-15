#!/bin/bash
set -eu
cd "$(dirname "$0")"
app="${1:-Under Glass.app}"
d="$app/Contents"
mkdir -p "$d/MacOS" "$d/Resources"
arch_args=()
if [[ "${UNIVERSAL:-0}" == 1 ]]; then
  arch_args=(-arch arm64 -arch x86_64)
else
  arch_args=(-arch "$(uname -m)")
fi
clang++ "${arch_args[@]}" -O3 -ffast-math -std=c++17 -fobjc-arc -mmacosx-version-min=14.0 App.mm -framework AVFAudio -framework Cocoa -framework QuartzCore -framework ImageIO -framework CoreGraphics -o "$d/MacOS/UnderGlass"
cp Info.plist "$d/"
cp Sound/*.wav Art/*.png "$d/Resources/"
cp -R Solar/Maps "$d/Resources/"
cp Solar/Credits.txt "$d/Resources/SolarCredits.txt"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
icons="$tmp/UnderGlass.iconset"
mkdir -p "$icons"
for i in 16 32 128 256 512; do
 sips -z "$i" "$i" Art/river.png --out "$icons/icon_${i}x${i}.png" >/dev/null
 sips -z "$((2*i))" "$((2*i))" Art/river.png --out "$icons/icon_${i}x${i}@2x.png" >/dev/null
done
perl -e '
 my $icons=shift;
 my %keys=("icp4"=>"16x16","icp5"=>"32x32","icp6"=>"32x32\@2x","ic07"=>"128x128","ic08"=>"256x256","ic09"=>"512x512","ic10"=>"512x512\@2x","ic11"=>"16x16\@2x","ic12"=>"32x32\@2x","ic13"=>"128x128\@2x","ic14"=>"256x256\@2x");
 my $data="";
 for my $tag (sort keys %keys){
  open(my $f,"<","$icons/icon_$keys{$tag}.png") or die $!;
  local $/;
  my $img=<$f>;
  $data.=pack("a4N",$tag,length($img)+8).$img;
 }
 print pack("a4N","icns",length($data)+8),$data;
' "$icons" > "$d/Resources/UnderGlass.icns"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
