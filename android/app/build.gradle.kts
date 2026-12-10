import java.util.Properties

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.plugin.compose")
}

// The upload key comes from release/keystore.properties on this machine and
// from the environment in CI. Without a key there is no signed release build.
val keystoreValues = Properties().apply {
    val file = rootProject.file("release/keystore.properties")
    if (file.exists()) file.inputStream().use { load(it) }
}

fun keystoreValue(env: String, key: String): String? =
    System.getenv(env) ?: keystoreValues.getProperty(key)

val keystoreFile = System.getenv("ANDROID_KEYSTORE_FILE")?.let { rootProject.file(it) }
    ?: rootProject.file("release/" + keystoreValues.getProperty("storeFile", "dgscope-upload.jks"))
val hasUploadKey = keystoreFile.exists() &&
    keystoreValue("ANDROID_KEYSTORE_PASSWORD", "storePassword") != null

android {
    namespace = "nl.dgscope.remote"
    compileSdk = 36

    defaultConfig {
        applicationId = "nl.dgscope.remote"
        minSdk = 26
        targetSdk = 36
        // The release run passes the DGscope version and build number.
        versionCode = (providers.gradleProperty("dgscopeBuild").orNull ?: "1").toInt()
        versionName = providers.gradleProperty("dgscopeVersion").orNull ?: "1.0"
    }

    buildFeatures {
        compose = true
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    signingConfigs {
        if (hasUploadKey) {
            create("release") {
                storeFile = keystoreFile
                storePassword = keystoreValue("ANDROID_KEYSTORE_PASSWORD", "storePassword")
                keyAlias = keystoreValue("ANDROID_KEY_ALIAS", "keyAlias") ?: "dgscope"
                keyPassword = keystoreValue("ANDROID_KEY_PASSWORD", "keyPassword")
            }
        }
    }

    buildTypes {
        getByName("release") {
            isMinifyEnabled = false
            if (hasUploadKey) {
                signingConfig = signingConfigs.getByName("release")
            }
        }
    }
}

dependencies {
    implementation(project(":shared"))
    implementation(platform("androidx.compose:compose-bom:2026.02.01"))
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.activity:activity-compose:1.10.1")
    implementation("com.squareup.okhttp3:okhttp:4.12.0")
    implementation("androidx.camera:camera-core:1.4.2")
    implementation("androidx.camera:camera-camera2:1.4.2")
    implementation("androidx.camera:camera-lifecycle:1.4.2")
    implementation("androidx.camera:camera-view:1.4.2")
    implementation("com.google.zxing:core:3.5.3")
}
