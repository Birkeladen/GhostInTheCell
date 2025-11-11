#!/bin/bash
# Fast build script - only builds standalone with parallel jobs

echo "🚀 Fast building standalone only..."
cmake --build build --config Release --target GhostInBirk_Standalone -j6

if [ $? -eq 0 ]; then
    echo "✅ Build successful!"
    echo "📦 Standalone: build/GhostInBirk_artefacts/Release/Standalone/Ghost In The Cell"
else
    echo "❌ Build failed!"
    exit 1
fi
