# FlitzSound for Android

Kotlin + Jetpack Compose Material 3 + Media3 shell over the shared C++
core via JNI (see ../../docs/ARCHITECTURE.md). Milestone M4 in
../../docs/ROADMAP.md: MediaSessionService background playback, custom
Media3 FlitzSound extractor/decoder, MediaStore + SAF library, USB-DAC
bit-perfect output on Android 14+.

The scaffold project builds the shell UI; playback wiring lands in M4.
