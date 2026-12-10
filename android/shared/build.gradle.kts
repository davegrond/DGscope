plugins {
    id("com.android.library")
    id("org.jetbrains.kotlin.plugin.compose")
}

// Code both phone apps use: the protocol, the socket, the connect dialog, the
// scanner, the keys and the CRT and chalk overlays.
android {
    namespace = "nl.dgscope.shared"
    compileSdk = 36

    defaultConfig {
        minSdk = 26
    }

    buildFeatures {
        compose = true
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
}

dependencies {
    implementation(platform("androidx.compose:compose-bom:2026.02.01"))
    api("androidx.compose.ui:ui")
    api("androidx.compose.foundation:foundation")
    api("androidx.compose.material3:material3")
    api("androidx.activity:activity-compose:1.10.1")
    api("com.squareup.okhttp3:okhttp:4.12.0")
    api("androidx.camera:camera-core:1.4.2")
    api("androidx.camera:camera-camera2:1.4.2")
    api("androidx.camera:camera-lifecycle:1.4.2")
    api("androidx.camera:camera-view:1.4.2")
    api("com.google.zxing:core:3.5.3")
}
