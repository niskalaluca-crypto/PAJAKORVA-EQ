# PAJAKORVA EQ assets

The repository currently provides the three original artwork files at the repository root as `plugin-background.jpg`, `plugin-logo.jpg`, and `knob.jpg`. CMake embeds these exact originals as JUCE BinaryData in both VST3 and Standalone builds; they are not loaded from a URL or from a runtime path.

The requested `.webp` filenames are not present in the repository as inspected. The implementation therefore uses the available original image files without converting or modifying them. Replace these JPEG files with the requested WebP originals when those files are available, and update the CMake asset list and generated BinaryData identifiers accordingly.
