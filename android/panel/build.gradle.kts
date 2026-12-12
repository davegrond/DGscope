import java.util.Properties

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.plugin.compose")
}

// The same upload key as the main app: both APKs ship in one release.
val keystoreValues = Properties().apply {
    val file = rootProject.file("release/keystore.properties")
    if (file.exists()) file.inputStream().use { load(it) }
}

fun keystoreValue(env: String, key: String): String? =
    System.getenv(env) ?: keystoreValues.getProperty(key)

// The version of the tree, from the header that the desktop app also uses. A
// build by hand then reports the same version as a release, so the panel does
// not offer an update that the phone already has. The tag workflow still
// passes -PdgscopeVersion and -PdgscopeBuild.
val coreHeader = rootProject.file("../core/version.h")
val coreText = if (coreHeader.exists()) coreHeader.readText() else ""
fun coreValue(pattern: String): String? =
    Regex(pattern).find(coreText)?.groupValues?.get(1)

val keystoreFile = System.getenv("ANDROID_KEYSTORE_FILE")?.let { rootProject.file(it) }
    ?: rootProject.file("release/" + keystoreValues.getProperty("storeFile", "dgscope-upload.jks"))
val hasUploadKey = keystoreFile.exists() &&
    keystoreValue("ANDROID_KEYSTORE_PASSWORD", "storePassword") != null

android {
    namespace = "nl.dgscope.remote.panel"
    compileSdk = 36

    defaultConfig {
        applicationId = "nl.dgscope.remote.panel"
        minSdk = 26
        targetSdk = 36
        versionCode = (providers.gradleProperty("dgscopeBuild").orNull
            ?: coreValue("#define DGSCOPE_BUILD ([0-9]+)")
            ?: "1").toInt()
        versionName = providers.gradleProperty("dgscopeVersion").orNull
            ?: coreValue("#define DGSCOPE_VERSION \"([0-9.]+)\"")
            ?: "0.0"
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
}
