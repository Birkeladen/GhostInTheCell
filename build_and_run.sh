#!/bin/bash
# Build and run the synth

echo "🚀 Building..."
cmake --build build --target GhostInBirk_Standalone -j6

if [ $? -eq 0 ]; then
    echo "✅ Build successful!"
    echo "🎹 Launching synth..."
    pkill -9 "Ghost In The Cell" 2>/dev/null
    sleep 0.5
    "./build/GhostInBirk_artefacts/Release/Standalone/Ghost In The Cell" &
    echo "✨ Synth is running!"
else
    echo "❌ Build failed!"
    exit 1
fi
