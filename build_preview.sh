#!/bin/bash
# Fast UI preview builder - only recompiles UI code

echo "Building UI Preview..."

g++ -std=c++17 -O0 -g \
    UIPreview.cpp \
    Source/PluginEditor.cpp \
    Source/PluginProcessor.cpp \
    Source/SynthVoice.cpp \
    -I. \
    -IJUCE/modules \
    -DJUCE_STANDALONE_APPLICATION=1 \
    -lpthread -ldl -lX11 -lXext -lfreetype -lcurl \
    -o ui_preview \
    $(pkg-config --cflags --libs freetype2 x11 xext) \
    && echo "✓ Build complete! Run with: ./ui_preview"
