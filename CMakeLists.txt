cmake_minimum_required(VERSION 3.15)

project(GUI_APP_EXAMPLE VERSION 0.0.1)

# JUCE setup
add_subdirectory("D:/OOP/JUCE" JUCE)

# === TagLib Integration (Local Copy) ===
add_subdirectory("D:/OOP/taglib-2.1.1/taglib-2.1.1" "${CMAKE_BINARY_DIR}/taglib-build")

# juce_add_gui_app defines the GUI executable target
juce_add_gui_app(GuiAppExample
        PRODUCT_NAME "Gui App Example")

juce_generate_juce_header(GuiAppExample)

target_sources(GuiAppExample
        PRIVATE
        Main.cpp
        MainComponent.cpp
        MainComponent.h
        PlayerAudio.cpp
        PlayerAudio.h
        PlayerGUI.cpp
        PlayerGUI.h)

target_compile_definitions(GuiAppExample
        PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:GuiAppExample,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:GuiAppExample,JUCE_VERSION>")

# ✅ Correct include paths for TagLib (so internal headers like tfile.h are found)
target_include_directories(GuiAppExample PRIVATE
        "D:/OOP/taglib-2.1.1/taglib-2.1.1"
        "D:/OOP/taglib-2.1.1/taglib-2.1.1/taglib"
        "D:/OOP/taglib-2.1.1/taglib-2.1.1/taglib/toolkit"
)


# Link JUCE + TagLib
target_link_libraries(GuiAppExample
        PRIVATE
        juce::juce_gui_extra
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_devices
        juce::juce_audio_utils
        tag   # TagLib’s CMake target

        PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
