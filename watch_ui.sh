#!/bin/bash
# Auto-rebuild and reload UI when files change

echo "👁️  Watching for UI changes... (Ctrl+C to stop)"
echo "Monitoring: Source/PluginEditor.cpp, Source/PluginEditor.h, Source/CustomLookAndFeel.h"
echo ""

while true; do
    inotifywait -e modify Source/PluginEditor.cpp Source/PluginEditor.h Source/CustomLookAndFeel.h 2>/dev/null
    
    if [ $? -eq 0 ]; then
        echo ""
        echo "🔄 Change detected! Rebuilding..."
        cd build
        make -j$(nproc) MoogVST_Standalone 2>&1 | grep -E "(Building|Linking|error|Error)" | head -20
        
        if [ ${PIPESTATUS[0]} -eq 0 ]; then
            echo "✓ Build successful!"
            echo "💡 Restart the plugin to see changes"
            echo ""
        else
            echo "✗ Build failed - fix errors and save again"
            echo ""
        fi
        cd ..
    else
        echo "⚠️  inotifywait not found. Install with: sudo apt install inotify-tools"
        echo "Falling back to manual mode. Run ./quick_ui.sh to rebuild."
        break
    fi
done
