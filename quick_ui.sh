#!/bin/bash
# Quick UI rebuild - only rebuilds changed files

echo "🎨 Quick UI rebuild..."

cd build
make -j$(nproc) MoogVST_Standalone 2>&1 | grep -E "(Building|Linking|Built|Error|error)" || echo "✓ No changes needed"

if [ $? -eq 0 ]; then
    echo "✓ Done! Launching..."
    cd ..
    bash -c '"build/MoogVST_artefacts/Release/Standalone/Moog Synth"'
else
    echo "✗ Build failed"
fi
