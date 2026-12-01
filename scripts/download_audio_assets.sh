#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

mkdir -p "${ROOT_DIR}/assets/audio/music"
mkdir -p "${ROOT_DIR}/assets/audio/engine"
mkdir -p "${ROOT_DIR}/assets/audio/vehicle"
mkdir -p "${ROOT_DIR}/assets/audio/impacts"
mkdir -p "${ROOT_DIR}/assets/audio/environment"
mkdir -p "${ROOT_DIR}/assets/audio/sfx"

TMP_DIR="$(mktemp -d /tmp/hcr_audio_download.XXXXXX)"
trap 'rm -rf "${TMP_DIR}"' EXIT

convert_to_wav() {
    local src="$1"
    local dst="$2"
    local is_music="${3:-0}"
    echo "Converting ${src} -> ${dst}..."
    if command -v ffmpeg >/dev/null 2>&1; then
        if [ "${is_music}" = "1" ]; then
            # Loudness-normalize music to -16 LUFS with gentle fade-in/out for smooth looping
            ffmpeg -y -loglevel error -i "${src}" \
                -af "loudnorm=I=-16:TP=-1.5:LRA=11,afade=t=in:st=0:d=0.4" \
                -ar 22050 -ac 1 -c:a pcm_s16le "${dst}"
        else
            ffmpeg -y -loglevel error -i "${src}" \
                -af "loudnorm=I=-14:TP=-1.5:LRA=9" \
                -ar 22050 -ac 1 -c:a pcm_s16le "${dst}"
        fi
    elif command -v gst-launch-1.0 >/dev/null 2>&1; then
        case "${src}" in
            *.ogg)
                gst-launch-1.0 -q filesrc location="${src}" ! oggdemux ! vorbisdec ! audioconvert ! audioresample ! "audio/x-raw,rate=22050,channels=1,format=S16LE" ! wavenc ! filesink location="${dst}"
                ;;
            *.mp3)
                gst-launch-1.0 -q filesrc location="${src}" ! mpegaudioparse ! mpg123audiodec ! audioconvert ! audioresample ! "audio/x-raw,rate=22050,channels=1,format=S16LE" ! wavenc ! filesink location="${dst}"
                ;;
            *)
                gst-launch-1.0 -q filesrc location="${src}" ! wavparse ! audioconvert ! audioresample ! "audio/x-raw,rate=22050,channels=1,format=S16LE" ! wavenc ! filesink location="${dst}"
                ;;
        esac
    else
        echo "Error: Neither ffmpeg nor gst-launch-1.0 is installed. Install ffmpeg and re-run." >&2
        return 1
    fi
}

download_file() {
    local url="$1"
    local dest="$2"
    echo "Downloading ${url} -> ${dest}..."
    curl -sSL --retry 3 --connect-timeout 15 -A "HillClimbRacingQt-AudioFetcher/1.0" "${url}" -o "${dest}"
    if [ ! -s "${dest}" ]; then
        echo "Error: Failed to download ${url}" >&2
        return 1
    fi
}

echo "=== Downloading Curated Studio-Mastered Soundtracks (Kevin MacLeod / Incompetech, CC BY 4.0) ==="

# Main Menu & Stage Select: warm, breezy, upbeat acoustic groove ("Carefree")
download_file "https://incompetech.com/music/royalty-free/mp3-royaltyfree/Carefree.mp3" "${TMP_DIR}/menu_music.mp3"
convert_to_wav "${TMP_DIR}/menu_music.mp3" "${ROOT_DIR}/assets/audio/music/menu_music.wav" 1

# Garage & Tuning: smooth, relaxed workshop lounge groove ("Chillin Hard")
download_file "https://incompetech.com/music/royalty-free/mp3-royaltyfree/Chillin%20Hard.mp3" "${TMP_DIR}/garage_music.mp3"
convert_to_wav "${TMP_DIR}/garage_music.mp3" "${ROOT_DIR}/assets/audio/music/garage_music.wav" 1

# Countryside / Super Countryside / Seasons: bright, feel-good driving groove ("Cheery Monday")
download_file "https://incompetech.com/music/royalty-free/mp3-royaltyfree/Cheery%20Monday.mp3" "${TMP_DIR}/race_music.mp3"
convert_to_wav "${TMP_DIR}/race_music.mp3" "${ROOT_DIR}/assets/audio/music/race_music.wav" 1

# Desert: upbeat hill-climb country/banjo drive ("Corncob")
download_file "https://incompetech.com/music/royalty-free/mp3-royaltyfree/Corncob.mp3" "${TMP_DIR}/race_desert.mp3"
convert_to_wav "${TMP_DIR}/race_desert.mp3" "${ROOT_DIR}/assets/audio/music/race_desert.wav" 1

# Neon Highway: sleek driving synthwave ("Neon Laser Horizon")
download_file "https://incompetech.com/music/royalty-free/mp3-royaltyfree/Neon%20Laser%20Horizon.mp3" "${TMP_DIR}/race_neon.mp3"
convert_to_wav "${TMP_DIR}/race_neon.mp3" "${ROOT_DIR}/assets/audio/music/race_neon.wav" 1

# Moon & Arctic: airy, floating atmospheric space ambiance ("Ossuary 6 - Air")
download_file "https://incompetech.com/music/royalty-free/mp3-royaltyfree/Ossuary%206%20-%20Air.mp3" "${TMP_DIR}/race_moon.mp3"
convert_to_wav "${TMP_DIR}/race_moon.mp3" "${ROOT_DIR}/assets/audio/music/race_moon.wav" 1

# Mountain & Volcano: energetic rhythmic driving loop ("Townie Loop")
download_file "https://incompetech.com/music/royalty-free/mp3-royaltyfree/Townie%20Loop.mp3" "${TMP_DIR}/race_mountain.mp3"
convert_to_wav "${TMP_DIR}/race_mountain.mp3" "${ROOT_DIR}/assets/audio/music/race_mountain.wav" 1

echo "=== Downloading OpenGameArt Engine Loops (CC0 by domasx2) ==="
download_file "https://opengameart.org/sites/default/files/loop_0.wav" "${TMP_DIR}/engine_idle.wav"
convert_to_wav "${TMP_DIR}/engine_idle.wav" "${ROOT_DIR}/assets/audio/sfx/engine_idle.wav" 0
cp "${ROOT_DIR}/assets/audio/sfx/engine_idle.wav" "${ROOT_DIR}/assets/audio/engine/engine_idle.wav"

for tier in 1 2 3 4 5; do
    download_file "https://opengameart.org/sites/default/files/loop_${tier}_0.wav" "${TMP_DIR}/engine_tier${tier}.wav"
    convert_to_wav "${TMP_DIR}/engine_tier${tier}.wav" "${ROOT_DIR}/assets/audio/sfx/engine_tier${tier}.wav" 0
    cp "${ROOT_DIR}/assets/audio/sfx/engine_tier${tier}.wav" "${ROOT_DIR}/assets/audio/engine/engine_tier${tier}.wav"
done

echo "=== Downloading Kenney Racing Assets (CC0 by KenneyNL) ==="
download_file "https://raw.githubusercontent.com/KenneyNL/Starter-Kit-Racing/main/audio/engine.ogg" "${TMP_DIR}/engine_kenney.ogg"
convert_to_wav "${TMP_DIR}/engine_kenney.ogg" "${ROOT_DIR}/assets/audio/sfx/engine_kenney.wav" 0
cp "${ROOT_DIR}/assets/audio/sfx/engine_kenney.wav" "${ROOT_DIR}/assets/audio/engine/engine_kenney.wav"

download_file "https://raw.githubusercontent.com/KenneyNL/Starter-Kit-Racing/main/audio/engine-motorcycle.ogg" "${TMP_DIR}/engine_motorcycle.ogg"
convert_to_wav "${TMP_DIR}/engine_motorcycle.ogg" "${ROOT_DIR}/assets/audio/sfx/engine_motorcycle.wav" 0
cp "${ROOT_DIR}/assets/audio/sfx/engine_motorcycle.wav" "${ROOT_DIR}/assets/audio/engine/engine_motorcycle.wav"

download_file "https://raw.githubusercontent.com/KenneyNL/Starter-Kit-Racing/main/audio/skid.ogg" "${TMP_DIR}/skid.ogg"
convert_to_wav "${TMP_DIR}/skid.ogg" "${ROOT_DIR}/assets/audio/sfx/skid.wav" 0
cp "${ROOT_DIR}/assets/audio/sfx/skid.wav" "${ROOT_DIR}/assets/audio/vehicle/skid.wav"

download_file "https://raw.githubusercontent.com/KenneyNL/Starter-Kit-Racing/main/audio/impact.ogg" "${TMP_DIR}/impact_soft.ogg"
convert_to_wav "${TMP_DIR}/impact_soft.ogg" "${ROOT_DIR}/assets/audio/sfx/impact_soft.wav" 0
cp "${ROOT_DIR}/assets/audio/sfx/impact_soft.wav" "${ROOT_DIR}/assets/audio/impacts/impact_soft.wav"

echo "=== Downloading Crash & Wind SFX (CC0 by qubodup & SketchMan3) ==="
download_file "https://opengameart.org/sites/default/files/qubodup-crash.ogg" "${TMP_DIR}/crash.ogg"
convert_to_wav "${TMP_DIR}/crash.ogg" "${ROOT_DIR}/assets/audio/sfx/crash.wav" 0
cp "${ROOT_DIR}/assets/audio/sfx/crash.wav" "${ROOT_DIR}/assets/audio/impacts/crash.wav"

download_file "https://opengameart.org/sites/default/files/wind%20woosh%20loop.ogg" "${TMP_DIR}/wind.ogg"
convert_to_wav "${TMP_DIR}/wind.ogg" "${ROOT_DIR}/assets/audio/sfx/wind_loop.wav" 0
cp "${ROOT_DIR}/assets/audio/sfx/wind_loop.wav" "${ROOT_DIR}/assets/audio/environment/wind_loop.wav"

echo "=== All curated soundtracks and normalized SFX installed successfully! ==="
