plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("org.jetbrains.kotlin.plugin.compose")
}

// Software version: single source of truth is the repo-root VERSION
// file (docs/VERSIONING.md). versionCode is derived and monotonic;
// it is never reused, even for a withdrawn release.
val flitzVersion = file("../../../VERSION").readText().trim()
val flitzParts = flitzVersion.split(".").map { it.toInt() }
require(flitzParts.size == 3 && flitzParts[1] < 100 && flitzParts[2] < 100) {
    "VERSION must be MAJOR.MINOR.PATCH with minor,patch < 100: $flitzVersion"
}
val flitzVersionCode = flitzParts[0] * 10000 + flitzParts[1] * 100 + flitzParts[2]

android {
    namespace = "com.flitzsound.app"
    compileSdk = 36
    // AGP 8.9.1's default build-tools is 35.0.0, so without this pin
    // Gradle never installs 36.0.0 and the CI zipalign step
    // (build-tools/36.0.0/zipalign) would depend on the runner image
    // preinstalling it (wave386 track4). Pinning makes AGP use/install
    // exactly the version CI invokes.
    buildToolsVersion = "36.0.0"

    defaultConfig {
        applicationId = "com.flitzsound.app"
        minSdk = 26
        targetSdk = 36
        versionCode = flitzVersionCode
        versionName = flitzVersion
        ndk {
            abiFilters += listOf("arm64-v8a", "x86_64")
        }
        externalNativeBuild {
            cmake {
                cppFlags += "-std=c++20"
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"))
        }
    }
    buildFeatures {
        compose = true
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
}

dependencies {
    val composeBom = platform("androidx.compose:compose-bom:2024.12.01")
    implementation(composeBom)
    implementation("androidx.activity:activity-compose:1.9.3")
    implementation("androidx.activity:activity-ktx:1.9.3")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.compose.ui:ui")
    implementation("androidx.media3:media3-exoplayer:1.5.1")
    implementation("androidx.media3:media3-session:1.5.1")
    implementation("androidx.media3:media3-ui:1.5.1")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.11.0")
    testImplementation("junit:junit:4.13.2")
}
